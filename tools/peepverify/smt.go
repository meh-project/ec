// Package main implements an ARM64 QF_BV / QF_ABV peephole equivalence verifier
// backed by Bitwuzla (default) or Z3 (SOLVER=z3).
package main

import (
	"bytes"
	"fmt"
	"os"
	"os/exec"
	"sort"
	"strconv"
	"strings"
)

// Case describes a single ARM64 peephole equivalence check between LHS and RHS.
type Case struct {
	Name    string   `json:"name"`
	LHS     []string `json:"lhs"`
	RHS     []string `json:"rhs"`
	LiveOut []string `json:"live_out"` // e.g. "x0", "nzcv", "mem"
}

// Result holds the outcome of verifying a Case.
type Result struct {
	Equivalent     bool
	Counterexample string
}

// Builder accumulates SMT-LIB2 declarations and assertions for one equivalence query.
type Builder struct {
	initRegs  map[string]bool
	initFlags bool
	usesMem   bool
	body      strings.Builder
	id        int
}

// State tracks symbolic 64-bit registers, NZCV flags, and optional byte memory.
type State struct {
	b      *Builder
	prefix string
	regs   map[string]string
	n, z   string
	c, v   string
	mem    string
}

func newBuilder() *Builder {
	return &Builder{initRegs: make(map[string]bool)}
}

func (b *Builder) newState(prefix string) *State {
	return &State{b: b, prefix: prefix, regs: make(map[string]string)}
}

func (b *Builder) fresh(tag string) string {
	b.id++
	return fmt.Sprintf("%s_%d", tag, b.id)
}

func (b *Builder) defBV(tag string, width int, expr string) string {
	sym := b.fresh(tag)
	fmt.Fprintf(&b.body, "(declare-const %s (_ BitVec %d))\n(assert (= %s %s))\n", sym, width, sym, expr)
	return sym
}

func (b *Builder) defBool(tag, expr string) string {
	sym := b.fresh(tag)
	fmt.Fprintf(&b.body, "(declare-const %s Bool)\n(assert (= %s %s))\n", sym, sym, expr)
	return sym
}

func (b *Builder) defMem(tag, expr string) string {
	sym := b.fresh(tag)
	fmt.Fprintf(&b.body, "(declare-const %s (Array (_ BitVec 64) (_ BitVec 8)))\n(assert (= %s %s))\n", sym, sym, expr)
	return sym
}

func regWidth(tok string) int {
	if strings.HasPrefix(tok, "w") {
		return 32
	}
	return 64
}

func canonReg(tok string) string {
	if tok == "wzr" || tok == "xzr" {
		return "xzr"
	}
	if strings.HasPrefix(tok, "w") {
		return "x" + tok[1:]
	}
	return tok
}

func bvLit(val uint64, width int) string {
	switch width {
	case 8:
		return fmt.Sprintf("#x%02x", uint8(val))
	case 16:
		return fmt.Sprintf("#x%04x", uint16(val))
	case 32:
		return fmt.Sprintf("#x%08x", uint32(val))
	default:
		return fmt.Sprintf("#x%016x", val)
	}
}

func parseImm(tok string) (uint64, error) {
	s := strings.TrimPrefix(strings.TrimSpace(tok), "#")
	if strings.HasPrefix(s, "-") {
		v, err := strconv.ParseInt(s, 0, 64)
		return uint64(v), err
	}
	return strconv.ParseUint(s, 0, 64)
}

func (s *State) readReg64(tok string) string {
	r := canonReg(tok)
	if r == "xzr" {
		return "#x0000000000000000"
	}
	if cur, ok := s.regs[r]; ok {
		return cur
	}
	s.b.initRegs[r] = true
	return "init_" + r
}

func (s *State) readOp(tok string, width int) (string, error) {
	if strings.HasPrefix(tok, "#") {
		v, err := parseImm(tok)
		if err != nil {
			return "", err
		}
		return bvLit(v, width), nil
	}
	v64 := s.readReg64(tok)
	if width == 32 {
		return fmt.Sprintf("((_ extract 31 0) %s)", v64), nil
	}
	return v64, nil
}

func (s *State) writeReg(tok string, width int, expr string) {
	r := canonReg(tok)
	if r == "xzr" {
		return
	}
	if width == 32 {
		expr = fmt.Sprintf("((_ zero_extend 32) %s)", expr)
	}
	s.regs[r] = s.b.defBV(s.prefix+"_"+r, 64, expr)
}

func (s *State) ensureFlags() {
	if s.n == "" {
		s.b.initFlags = true
		s.n, s.z, s.c, s.v = "init_N", "init_Z", "init_C", "init_V"
	}
}

func (s *State) ensureMem() string {
	if s.mem == "" {
		s.b.usesMem = true
		s.mem = "init_mem"
	}
	return s.mem
}

func (s *State) setFlags(a, b, res string, width int, isSub bool) {
	top := width - 1
	sa := fmt.Sprintf("((_ extract %d %d) %s)", top, top, a)
	sb := fmt.Sprintf("((_ extract %d %d) %s)", top, top, b)
	sr := fmt.Sprintf("((_ extract %d %d) %s)", top, top, res)

	s.n = s.b.defBool(s.prefix+"_N", fmt.Sprintf("(= %s #b1)", sr))
	s.z = s.b.defBool(s.prefix+"_Z", fmt.Sprintf("(= %s %s)", res, bvLit(0, width)))
	if isSub {
		// ARM64 SUBS/CMP carry is NOT-borrow: C = 1 iff a >=_u b.
		s.c = s.b.defBool(s.prefix+"_C", fmt.Sprintf("(bvuge %s %s)", a, b))
		s.v = s.b.defBool(s.prefix+"_V", fmt.Sprintf("(and (distinct %s %s) (distinct %s %s))", sa, sb, sa, sr))
	} else {
		extSum := fmt.Sprintf("(bvadd ((_ zero_extend 1) %s) ((_ zero_extend 1) %s))", a, b)
		s.c = s.b.defBool(s.prefix+"_C", fmt.Sprintf("(= ((_ extract %d %d) %s) #b1)", width, width, extSum))
		s.v = s.b.defBool(s.prefix+"_V", fmt.Sprintf("(and (= %s %s) (distinct %s %s))", sa, sb, sa, sr))
	}
}

func (s *State) setLogicFlags(res string, width int) {
	top := width - 1
	sr := fmt.Sprintf("((_ extract %d %d) %s)", top, top, res)
	s.n = s.b.defBool(s.prefix+"_N", fmt.Sprintf("(= %s #b1)", sr))
	s.z = s.b.defBool(s.prefix+"_Z", fmt.Sprintf("(= %s %s)", res, bvLit(0, width)))
	s.c = s.b.defBool(s.prefix+"_C", "false")
	s.v = s.b.defBool(s.prefix+"_V", "false")
}

func (s *State) condExpr(cond string) (string, error) {
	s.ensureFlags()
	switch strings.ToLower(cond) {
	case "eq":
		return s.z, nil
	case "ne":
		return fmt.Sprintf("(not %s)", s.z), nil
	case "cs", "hs":
		return s.c, nil
	case "cc", "lo":
		return fmt.Sprintf("(not %s)", s.c), nil
	case "mi":
		return s.n, nil
	case "pl":
		return fmt.Sprintf("(not %s)", s.n), nil
	case "vs":
		return s.v, nil
	case "vc":
		return fmt.Sprintf("(not %s)", s.v), nil
	case "hi":
		return fmt.Sprintf("(and %s (not %s))", s.c, s.z), nil
	case "ls":
		return fmt.Sprintf("(or (not %s) %s)", s.c, s.z), nil
	case "ge":
		return fmt.Sprintf("(= %s %s)", s.n, s.v), nil
	case "lt":
		return fmt.Sprintf("(distinct %s %s)", s.n, s.v), nil
	case "gt":
		return fmt.Sprintf("(and (not %s) (= %s %s))", s.z, s.n, s.v), nil
	case "le":
		return fmt.Sprintf("(or %s (distinct %s %s))", s.z, s.n, s.v), nil
	case "al":
		return "true", nil
	default:
		return "", fmt.Errorf("unsupported condition %q", cond)
	}
}

// applyModifier applies an optional ARM64 shift/extend modifier (lsl, lsr, asr, sxtw, uxtw, sxth, uxth, sxtb, uxtb).
func (s *State) applyModifier(baseTok string, width int, modArgs []string) (string, error) {
	if len(modArgs) == 0 {
		return s.readOp(baseTok, width)
	}
	mod := strings.ToLower(modArgs[0])
	var sh uint64
	if len(modArgs) >= 2 {
		v, err := parseImm(modArgs[1])
		if err != nil {
			return "", err
		}
		sh = v
	}
	switch mod {
	case "lsl", "lsr", "asr":
		a, err := s.readOp(baseTok, width)
		if err != nil {
			return "", err
		}
		if sh == 0 {
			return a, nil
		}
		smtOp := map[string]string{"lsl": "bvshl", "lsr": "bvlshr", "asr": "bvashr"}[mod]
		return fmt.Sprintf("(%s %s %s)", smtOp, a, bvLit(sh, width)), nil
	case "sxtw", "uxtw", "sxth", "uxth", "sxtb", "uxtb":
		v64 := s.readReg64(baseTok)
		srcBits := 32
		if strings.HasSuffix(mod, "h") {
			srcBits = 16
		} else if strings.HasSuffix(mod, "b") {
			srcBits = 8
		}
		extOp := "zero_extend"
		if strings.HasPrefix(mod, "s") {
			extOp = "sign_extend"
		}
		expr := fmt.Sprintf("((_ extract %d 0) %s)", srcBits-1, v64)
		if width > srcBits {
			expr = fmt.Sprintf("((_ %s %d) %s)", extOp, width-srcBits, expr)
		}
		if sh > 0 {
			expr = fmt.Sprintf("(bvshl %s %s)", expr, bvLit(sh, width))
		}
		return expr, nil
	default:
		return "", fmt.Errorf("unsupported modifier %q", mod)
	}
}

// memAddrResult holds the effective address and optional writeback update
// for pre-indexed ([base, #imm]!) and post-indexed ([base], #imm) operands.
type memAddrResult struct {
	addr   string
	wbBase string // non-empty if base register is written back
	wbVal  string // new 64-bit value for wbBase
}

// parseMemAddr parses an ARM64 memory operand:
//
//	[x1], [x1, #16], [x1, x2], [x1, x2, lsl #3], [x1, w2, sxtw #2],
//	[x1, #1]! (pre-indexed), [x1], #1 (post-indexed).
func (s *State) parseMemAddr(memOp string, postImm string) (memAddrResult, error) {
	inner := strings.TrimSpace(memOp)
	preIndex := false
	if strings.HasSuffix(inner, "]!") {
		preIndex = true
		inner = strings.TrimSuffix(inner, "!")
	}
	if !strings.HasPrefix(inner, "[") || !strings.HasSuffix(inner, "]") {
		return memAddrResult{}, fmt.Errorf("expected bracketed memory operand, got %q", memOp)
	}
	inner = strings.TrimSpace(inner[1 : len(inner)-1])
	parts := strings.Split(inner, ",")
	base := strings.TrimSpace(parts[0])
	baseExpr := s.readReg64(base)

	if postImm != "" {
		if preIndex || len(parts) != 1 {
			return memAddrResult{}, fmt.Errorf("invalid post-indexed operand %q, %q", memOp, postImm)
		}
		imm, err := parseImm(postImm)
		if err != nil {
			return memAddrResult{}, err
		}
		wbVal := baseExpr
		if imm != 0 {
			wbVal = s.b.defBV(s.prefix+"_wb", 64, fmt.Sprintf("(bvadd %s %s)", baseExpr, bvLit(imm, 64)))
		}
		return memAddrResult{addr: baseExpr, wbBase: base, wbVal: wbVal}, nil
	}

	if len(parts) == 1 {
		if preIndex {
			return memAddrResult{}, fmt.Errorf("pre-indexed operand requires immediate offset: %q", memOp)
		}
		return memAddrResult{addr: baseExpr}, nil
	}
	idxTok := strings.TrimSpace(parts[1])
	if strings.HasPrefix(idxTok, "#") {
		imm, err := parseImm(idxTok)
		if err != nil {
			return memAddrResult{}, err
		}
		addr := baseExpr
		if imm != 0 {
			addr = s.b.defBV(s.prefix+"_addr", 64, fmt.Sprintf("(bvadd %s %s)", baseExpr, bvLit(imm, 64)))
		}
		res := memAddrResult{addr: addr}
		if preIndex {
			res.wbBase = base
			res.wbVal = addr
		}
		return res, nil
	}
	if preIndex {
		return memAddrResult{}, fmt.Errorf("pre-indexed operand does not support register index: %q", memOp)
	}
	var modArgs []string
	if len(parts) >= 3 {
		modArgs = strings.Fields(strings.TrimSpace(parts[2]))
	}
	idxExpr, err := s.applyModifier(idxTok, 64, modArgs)
	if err != nil {
		return memAddrResult{}, err
	}
	return memAddrResult{addr: s.b.defBV(s.prefix+"_addr", 64, fmt.Sprintf("(bvadd %s %s)", baseExpr, idxExpr))}, nil
}

func (s *State) loadBytesLE(addr string, n int) string {
	m := s.ensureMem()
	if n == 1 {
		return fmt.Sprintf("(select %s %s)", m, addr)
	}
	// Little-endian: highest byte at addr+(n-1) is MSB in SMT-LIB concat.
	var parts []string
	for i := n - 1; i >= 0; i-- {
		a := addr
		if i > 0 {
			a = fmt.Sprintf("(bvadd %s %s)", addr, bvLit(uint64(i), 64))
		}
		parts = append(parts, fmt.Sprintf("(select %s %s)", m, a))
	}
	return fmt.Sprintf("(concat %s)", strings.Join(parts, " "))
}

func (s *State) storeBytesLE(addr, val string, n int) {
	m := s.ensureMem()
	cur := m
	for i := 0; i < n; i++ {
		a := addr
		if i > 0 {
			a = fmt.Sprintf("(bvadd %s %s)", addr, bvLit(uint64(i), 64))
		}
		b := fmt.Sprintf("((_ extract %d %d) %s)", i*8+7, i*8, val)
		cur = s.b.defMem(s.prefix+"_mem", fmt.Sprintf("(store %s %s %s)", cur, a, b))
	}
	s.mem = cur
}

func splitInst(line string) (string, []string) {
	line = strings.TrimSpace(line)
	if line == "" {
		return "", nil
	}
	// Preserve bracketed memory operand (including optional trailing '!') as a single argument,
	// and preserve any trailing post-index immediate as an extra argument.
	lb := strings.IndexByte(line, '[')
	if lb >= 0 {
		rb := strings.LastIndexByte(line, ']')
		if rb > lb {
			head := strings.Fields(strings.ReplaceAll(line[:lb], ",", " "))
			end := rb + 1
			if end < len(line) && line[end] == '!' {
				end++
			}
			memOp := strings.TrimSpace(line[lb:end])
			tail := strings.Fields(strings.ReplaceAll(line[end:], ",", " "))
			if len(head) == 0 {
				return "", nil
			}
			out := append(head[1:], memOp)
			out = append(out, tail...)
			return strings.ToLower(head[0]), out
		}
	}
	fields := strings.Fields(strings.ReplaceAll(line, ",", " "))
	if len(fields) == 0 {
		return "", nil
	}
	return strings.ToLower(fields[0]), fields[1:]
}

func (s *State) step(line string) error {
	op, args := splitInst(line)
	if op == "" {
		return nil
	}
	switch op {
	case "mov":
		w := regWidth(args[0])
		src, err := s.readOp(args[1], w)
		if err != nil {
			return err
		}
		s.writeReg(args[0], w, src)

	case "movz", "movn":
		w := regWidth(args[0])
		imm, err := parseImm(args[1])
		if err != nil {
			return err
		}
		var shift uint64
		if len(args) >= 4 && strings.EqualFold(args[2], "lsl") {
			shift, err = parseImm(args[3])
			if err != nil {
				return err
			}
		}
		val := (imm & 0xffff) << shift
		if op == "movn" {
			val = ^val
		}
		s.writeReg(args[0], w, bvLit(val, w))

	case "movk":
		w := regWidth(args[0])
		cur, err := s.readOp(args[0], w)
		if err != nil {
			return err
		}
		imm, err := parseImm(args[1])
		if err != nil {
			return err
		}
		var shift uint64
		if len(args) >= 4 && strings.EqualFold(args[2], "lsl") {
			shift, err = parseImm(args[3])
			if err != nil {
				return err
			}
		}
		mask := ^(uint64(0xffff) << shift)
		ins := (imm & 0xffff) << shift
		expr := fmt.Sprintf("(bvor (bvand %s %s) %s)", cur, bvLit(mask, w), bvLit(ins, w))
		s.writeReg(args[0], w, s.b.defBV(s.prefix+"_movk", w, expr))

	case "mvn":
		w := regWidth(args[0])
		src, err := s.applyModifier(args[1], w, args[2:])
		if err != nil {
			return err
		}
		s.writeReg(args[0], w, s.b.defBV(s.prefix+"_mvn", w, fmt.Sprintf("(bvnot %s)", src)))

	case "neg":
		w := regWidth(args[0])
		src, err := s.applyModifier(args[1], w, args[2:])
		if err != nil {
			return err
		}
		s.writeReg(args[0], w, s.b.defBV(s.prefix+"_neg", w, fmt.Sprintf("(bvneg %s)", src)))

	case "add", "adds", "sub", "subs", "cmp", "cmn":
		dst, rn, rm := args[0], args[1], ""
		var modArgs []string
		if op == "cmp" || op == "cmn" {
			w := regWidth(args[0])
			if w == 32 {
				dst = "wzr"
			} else {
				dst = "xzr"
			}
			rn, rm = args[0], args[1]
			if len(args) > 2 {
				modArgs = args[2:]
			}
		} else {
			rm = args[2]
			if len(args) > 3 {
				modArgs = args[3:]
			}
		}
		w := regWidth(dst)
		a, err := s.readOp(rn, w)
		if err != nil {
			return err
		}
		b, err := s.applyModifier(rm, w, modArgs)
		if err != nil {
			return err
		}
		isSub := op == "sub" || op == "subs" || op == "cmp"
		bvOp := "bvadd"
		if isSub {
			bvOp = "bvsub"
		}
		res := s.b.defBV(s.prefix+"_alu", w, fmt.Sprintf("(%s %s %s)", bvOp, a, b))
		if op == "adds" || op == "subs" || op == "cmp" || op == "cmn" {
			s.setFlags(a, b, res, w, isSub)
		}
		s.writeReg(dst, w, res)

	case "and", "ands", "tst", "orr", "eor", "bic", "orn", "eon":
		dst, rn, rm := args[0], args[1], ""
		var modArgs []string
		if op == "tst" {
			w := regWidth(args[0])
			if w == 32 {
				dst = "wzr"
			} else {
				dst = "xzr"
			}
			rn, rm = args[0], args[1]
			if len(args) > 2 {
				modArgs = args[2:]
			}
		} else {
			rm = args[2]
			if len(args) > 3 {
				modArgs = args[3:]
			}
		}
		w := regWidth(dst)
		a, err := s.readOp(rn, w)
		if err != nil {
			return err
		}
		b, err := s.applyModifier(rm, w, modArgs)
		if err != nil {
			return err
		}
		if op == "bic" || op == "orn" || op == "eon" {
			b = fmt.Sprintf("(bvnot %s)", b)
		}
		smtOp := "bvand"
		if op == "orr" || op == "orn" {
			smtOp = "bvor"
		} else if op == "eor" || op == "eon" {
			smtOp = "bvxor"
		}
		res := s.b.defBV(s.prefix+"_"+op, w, fmt.Sprintf("(%s %s %s)", smtOp, a, b))
		if op == "ands" || op == "tst" {
			s.setLogicFlags(res, w)
		}
		s.writeReg(dst, w, res)

	case "lsl", "lsr", "asr", "ror":
		w := regWidth(args[0])
		a, err := s.readOp(args[1], w)
		if err != nil {
			return err
		}
		b, err := s.readOp(args[2], w)
		if err != nil {
			return err
		}
		// ARM64 register shifts mask the shift amount to 5 or 6 bits.
		if !strings.HasPrefix(args[2], "#") {
			b = fmt.Sprintf("(bvand %s %s)", b, bvLit(uint64(w-1), w))
		}
		var expr string
		if op == "ror" {
			inv := fmt.Sprintf("(bvand (bvsub %s %s) %s)", bvLit(uint64(w), w), b, bvLit(uint64(w-1), w))
			expr = fmt.Sprintf("(bvor (bvlshr %s %s) (bvshl %s %s))", a, b, a, inv)
		} else {
			smtOp := map[string]string{"lsl": "bvshl", "lsr": "bvlshr", "asr": "bvashr"}[op]
			expr = fmt.Sprintf("(%s %s %s)", smtOp, a, b)
		}
		res := s.b.defBV(s.prefix+"_"+op, w, expr)
		s.writeReg(args[0], w, res)

	case "mul":
		w := regWidth(args[0])
		a, err := s.readOp(args[1], w)
		if err != nil {
			return err
		}
		b, err := s.readOp(args[2], w)
		if err != nil {
			return err
		}
		res := s.b.defBV(s.prefix+"_mul", w, fmt.Sprintf("(bvmul %s %s)", a, b))
		s.writeReg(args[0], w, res)

	case "madd", "msub":
		w := regWidth(args[0])
		rn, err := s.readOp(args[1], w)
		if err != nil {
			return err
		}
		rm, err := s.readOp(args[2], w)
		if err != nil {
			return err
		}
		ra, err := s.readOp(args[3], w)
		if err != nil {
			return err
		}
		prod := fmt.Sprintf("(bvmul %s %s)", rn, rm)
		comb := "bvadd"
		if op == "msub" {
			comb = "bvsub"
		}
		res := s.b.defBV(s.prefix+"_"+op, w, fmt.Sprintf("(%s %s %s)", comb, ra, prod))
		s.writeReg(args[0], w, res)

	case "ubfx", "sbfx":
		w := regWidth(args[0])
		rn, err := s.readOp(args[1], w)
		if err != nil {
			return err
		}
		lsb, err := parseImm(args[2])
		if err != nil {
			return err
		}
		width, err := parseImm(args[3])
		if err != nil {
			return err
		}
		if width == 0 || lsb+width > uint64(w) {
			return fmt.Errorf("invalid %s range lsb=%d width=%d", op, lsb, width)
		}
		expr := fmt.Sprintf("((_ extract %d %d) %s)", lsb+width-1, lsb, rn)
		if pad := uint64(w) - width; pad > 0 {
			ext := "zero_extend"
			if op == "sbfx" {
				ext = "sign_extend"
			}
			expr = fmt.Sprintf("((_ %s %d) %s)", ext, pad, expr)
		}
		s.writeReg(args[0], w, expr)

	case "bfi":
		w := regWidth(args[0])
		rd, err := s.readOp(args[0], w)
		if err != nil {
			return err
		}
		rn, err := s.readOp(args[1], w)
		if err != nil {
			return err
		}
		lsb, err := parseImm(args[2])
		if err != nil {
			return err
		}
		width, err := parseImm(args[3])
		if err != nil {
			return err
		}
		if width == 0 || lsb+width > uint64(w) {
			return fmt.Errorf("invalid bfi range lsb=%d width=%d", lsb, width)
		}
		var mask uint64
		if width == 64 {
			mask = ^uint64(0)
		} else {
			mask = ((uint64(1) << width) - 1) << lsb
		}
		srcShifted := fmt.Sprintf("(bvshl (bvand %s %s) %s)", rn, bvLit((uint64(1)<<width)-1, w), bvLit(lsb, w))
		if width == 64 {
			srcShifted = rn
		}
		expr := fmt.Sprintf("(bvor (bvand %s %s) %s)", rd, bvLit(^mask, w), srcShifted)
		s.writeReg(args[0], w, s.b.defBV(s.prefix+"_bfi", w, expr))

	case "sxtw", "sxth", "sxtb", "uxtw", "uxth", "uxtb":
		w := regWidth(args[0])
		v64 := s.readReg64(args[1])
		srcBits := 32
		if strings.HasSuffix(op, "h") {
			srcBits = 16
		} else if strings.HasSuffix(op, "b") {
			srcBits = 8
		}
		ext := "zero_extend"
		if strings.HasPrefix(op, "s") {
			ext = "sign_extend"
		}
		expr := fmt.Sprintf("((_ extract %d 0) %s)", srcBits-1, v64)
		if w > srcBits {
			expr = fmt.Sprintf("((_ %s %d) %s)", ext, w-srcBits, expr)
		}
		s.writeReg(args[0], w, expr)

	case "cset":
		w := regWidth(args[0])
		ce, err := s.condExpr(args[1])
		if err != nil {
			return err
		}
		s.writeReg(args[0], w, fmt.Sprintf("(ite %s %s %s)", ce, bvLit(1, w), bvLit(0, w)))

	case "csel", "csinc", "csinv", "csneg":
		w := regWidth(args[0])
		rn, err := s.readOp(args[1], w)
		if err != nil {
			return err
		}
		rm, err := s.readOp(args[2], w)
		if err != nil {
			return err
		}
		ce, err := s.condExpr(args[3])
		if err != nil {
			return err
		}
		alt := rm
		switch op {
		case "csinc":
			alt = fmt.Sprintf("(bvadd %s %s)", rm, bvLit(1, w))
		case "csinv":
			alt = fmt.Sprintf("(bvnot %s)", rm)
		case "csneg":
			alt = fmt.Sprintf("(bvneg %s)", rm)
		}
		s.writeReg(args[0], w, s.b.defBV(s.prefix+"_"+op, w, fmt.Sprintf("(ite %s %s %s)", ce, rn, alt)))

	case "ldr", "ldrb", "ldrh", "ldrsw", "ldrsb", "ldrsh":
		w := regWidth(args[0])
		postImm := ""
		if len(args) >= 3 {
			postImm = args[2]
		}
		ma, err := s.parseMemAddr(args[1], postImm)
		if err != nil {
			return err
		}
		if ma.wbBase != "" && canonReg(args[0]) == canonReg(ma.wbBase) {
			return fmt.Errorf("ARM64 constrained unpredictable: %s target %s aliases writeback base %s", op, args[0], ma.wbBase)
		}
		nBytes := w / 8
		signExt := false
		switch op {
		case "ldrb":
			nBytes = 1
		case "ldrh":
			nBytes = 2
		case "ldrsb":
			nBytes = 1
			signExt = true
		case "ldrsh":
			nBytes = 2
			signExt = true
		case "ldrsw":
			nBytes = 4
			signExt = true
		}
		raw := s.loadBytesLE(ma.addr, nBytes)
		val := raw
		if pad := w - nBytes*8; pad > 0 {
			if signExt {
				val = fmt.Sprintf("((_ sign_extend %d) %s)", pad, raw)
			} else {
				val = fmt.Sprintf("((_ zero_extend %d) %s)", pad, raw)
			}
		}
		s.writeReg(args[0], w, val)
		if ma.wbBase != "" {
			s.writeReg(ma.wbBase, 64, ma.wbVal)
		}

	case "str", "strb", "strh":
		w := regWidth(args[0])
		postImm := ""
		if len(args) >= 3 {
			postImm = args[2]
		}
		ma, err := s.parseMemAddr(args[1], postImm)
		if err != nil {
			return err
		}
		if ma.wbBase != "" && canonReg(args[0]) == canonReg(ma.wbBase) {
			return fmt.Errorf("ARM64 constrained unpredictable: %s source %s aliases writeback base %s", op, args[0], ma.wbBase)
		}
		nBytes := w / 8
		if op == "strb" {
			nBytes = 1
		} else if op == "strh" {
			nBytes = 2
		}
		val, err := s.readOp(args[0], w)
		if err != nil {
			return err
		}
		s.storeBytesLE(ma.addr, val, nBytes)
		if ma.wbBase != "" {
			s.writeReg(ma.wbBase, 64, ma.wbVal)
		}

	case "ldp":
		w := regWidth(args[0])
		if regWidth(args[1]) != w {
			return fmt.Errorf("ldp mismatched register widths %s, %s", args[0], args[1])
		}
		if canonReg(args[0]) == canonReg(args[1]) && canonReg(args[0]) != "xzr" {
			return fmt.Errorf("ARM64 constrained unpredictable: ldp duplicate destination %s", args[0])
		}
		postImm := ""
		if len(args) >= 4 {
			postImm = args[3]
		}
		ma, err := s.parseMemAddr(args[2], postImm)
		if err != nil {
			return err
		}
		nBytes := w / 8
		v1 := s.loadBytesLE(ma.addr, nBytes)
		addr2 := s.b.defBV(s.prefix+"_ldp_addr2", 64, fmt.Sprintf("(bvadd %s %s)", ma.addr, bvLit(uint64(nBytes), 64)))
		v2 := s.loadBytesLE(addr2, nBytes)
		s.writeReg(args[0], w, v1)
		s.writeReg(args[1], w, v2)
		if ma.wbBase != "" {
			s.writeReg(ma.wbBase, 64, ma.wbVal)
		}

	case "stp":
		w := regWidth(args[0])
		if regWidth(args[1]) != w {
			return fmt.Errorf("stp mismatched register widths %s, %s", args[0], args[1])
		}
		postImm := ""
		if len(args) >= 4 {
			postImm = args[3]
		}
		ma, err := s.parseMemAddr(args[2], postImm)
		if err != nil {
			return err
		}
		nBytes := w / 8
		v1, err := s.readOp(args[0], w)
		if err != nil {
			return err
		}
		v2, err := s.readOp(args[1], w)
		if err != nil {
			return err
		}
		s.storeBytesLE(ma.addr, v1, nBytes)
		addr2 := s.b.defBV(s.prefix+"_stp_addr2", 64, fmt.Sprintf("(bvadd %s %s)", ma.addr, bvLit(uint64(nBytes), 64)))
		s.storeBytesLE(addr2, v2, nBytes)
		if ma.wbBase != "" {
			s.writeReg(ma.wbBase, 64, ma.wbVal)
		}

	default:
		return fmt.Errorf("unsupported opcode %q", op)
	}
	return nil
}

func runSolver(smt string) (string, error) {
	solver := os.Getenv("SOLVER")
	if solver == "" {
		solver = "bitwuzla"
	}
	var args []string
	if solver == "z3" {
		args = []string{"-in"}
	}
	cmd := exec.Command(solver, args...)
	cmd.Stdin = strings.NewReader(smt)
	var out, stderr bytes.Buffer
	cmd.Stdout = &out
	cmd.Stderr = &stderr
	if err := cmd.Run(); err != nil {
		return "", fmt.Errorf("%s failed: %v (%s)", solver, err, strings.TrimSpace(stderr.String()))
	}
	return strings.TrimSpace(out.String()), nil
}

// Verify checks whether c.LHS and c.RHS are equivalent on all c.LiveOut outputs.
func Verify(c Case) (Result, error) {
	b := newBuilder()
	lhs, rhs := b.newState("lhs"), b.newState("rhs")
	for _, ins := range c.LHS {
		if err := lhs.step(ins); err != nil {
			return Result{}, fmt.Errorf("LHS %q: %w", ins, err)
		}
	}
	for _, ins := range c.RHS {
		if err := rhs.step(ins); err != nil {
			return Result{}, fmt.Errorf("RHS %q: %w", ins, err)
		}
	}

	var diffs, watch []string
	for _, lo := range c.LiveOut {
		switch strings.ToLower(lo) {
		case "nzcv":
			lhs.ensureFlags()
			rhs.ensureFlags()
			diffs = append(diffs,
				fmt.Sprintf("(distinct %s %s)", lhs.n, rhs.n),
				fmt.Sprintf("(distinct %s %s)", lhs.z, rhs.z),
				fmt.Sprintf("(distinct %s %s)", lhs.c, rhs.c),
				fmt.Sprintf("(distinct %s %s)", lhs.v, rhs.v),
			)
			watch = append(watch, lhs.n, rhs.n, lhs.z, rhs.z, lhs.c, rhs.c, lhs.v, rhs.v)
		case "mem":
			lm, rm := lhs.ensureMem(), rhs.ensureMem()
			diffs = append(diffs, fmt.Sprintf("(distinct %s %s)", lm, rm))
		default:
			lr, rr := lhs.readReg64(lo), rhs.readReg64(lo)
			diffs = append(diffs, fmt.Sprintf("(distinct %s %s)", lr, rr))
			watch = append(watch, lr, rr)
		}
	}
	if len(diffs) == 0 {
		return Result{Equivalent: true}, nil
	}

	logic := "QF_BV"
	if b.usesMem {
		logic = "QF_ABV"
	}

	var header strings.Builder
	fmt.Fprintf(&header, "(set-logic %s)\n(set-option :produce-models true)\n", logic)
	var regNames []string
	for r := range b.initRegs {
		regNames = append(regNames, r)
	}
	sort.Strings(regNames)
	for _, r := range regNames {
		fmt.Fprintf(&header, "(declare-const init_%s (_ BitVec 64))\n", r)
		watch = append([]string{"init_" + r}, watch...)
	}
	if b.initFlags {
		for _, f := range []string{"N", "Z", "C", "V"} {
			fmt.Fprintf(&header, "(declare-const init_%s Bool)\n", f)
			watch = append([]string{"init_" + f}, watch...)
		}
	}
	if b.usesMem {
		header.WriteString("(declare-const init_mem (Array (_ BitVec 64) (_ BitVec 8)))\n")
	}

	// Emit a bare predicate when len(diffs)==1 so strict SMT-LIB2 solvers (Bitwuzla) accept it.
	diffExpr := diffs[0]
	if len(diffs) > 1 {
		diffExpr = fmt.Sprintf("(or %s)", strings.Join(diffs, " "))
	}
	baseSMT := header.String() + b.body.String() + fmt.Sprintf("(assert %s)\n(check-sat)\n", diffExpr)
	res, err := runSolver(baseSMT)
	if err != nil {
		return Result{}, err
	}
	if res == "unsat" {
		return Result{Equivalent: true}, nil
	}
	if len(watch) == 0 {
		return Result{Equivalent: false, Counterexample: res}, nil
	}
	model, err := runSolver(baseSMT + fmt.Sprintf("(get-value (%s))\n", strings.Join(watch, " ")))
	if err != nil {
		return Result{}, err
	}
	return Result{Equivalent: false, Counterexample: model}, nil
}
