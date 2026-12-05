package main

import (
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"testing"
)

func TestDefaultCases(t *testing.T) {
	for _, c := range defaultCases() {
		wantEq := !strings.HasPrefix(c.Name, "broken rewrite:")
		res, err := Verify(c)
		if err != nil {
			t.Fatalf("%s: Verify error: %v", c.Name, err)
		}
		if res.Equivalent != wantEq {
			t.Fatalf("%s: got Equivalent=%v, want %v (counterexample: %s)", c.Name, res.Equivalent, wantEq, res.Counterexample)
		}
		if !wantEq && res.Counterexample == "" {
			t.Fatalf("%s: expected non-empty counterexample", c.Name)
		}
	}
}

type diffOp struct {
	name       string
	insts      []string
	checkFlags bool
	asmBody    string // operates on x0 (in/out), x1, x2, x3; writes result to x0 and NZCV to x4
}

func TestDifferentialAgainstSilicon(t *testing.T) {
	if runtime.GOARCH != "arm64" {
		t.Skip("differential hardware test requires arm64 host")
	}

	ops := []diffOp{
		{
			name:    "add64",
			insts:   []string{"add x0, x1, x2"},
			asmBody: "add x0, x1, x2",
		},
		{
			name:       "adds64_flags",
			insts:      []string{"adds x0, x1, x2"},
			checkFlags: true,
			asmBody:    "adds x0, x1, x2",
		},
		{
			name:       "subs32_flags",
			insts:      []string{"subs w0, w1, w2"},
			checkFlags: true,
			asmBody:    "subs w0, w1, w2",
		},
		{
			name:    "add_lsl2",
			insts:   []string{"add x0, x1, x2, lsl #2"},
			asmBody: "add x0, x1, x2, lsl #2",
		},
		{
			name:    "add_sxtw",
			insts:   []string{"add x0, x1, w2, sxtw"},
			asmBody: "add x0, x1, w2, sxtw",
		},
		{
			name:       "ands64_flags",
			insts:      []string{"ands x0, x1, x2"},
			checkFlags: true,
			asmBody:    "ands x0, x1, x2",
		},
		{
			name:    "orr64",
			insts:   []string{"orr x0, x1, x2"},
			asmBody: "orr x0, x1, x2",
		},
		{
			name:    "eor64",
			insts:   []string{"eor x0, x1, x2"},
			asmBody: "eor x0, x1, x2",
		},
		{
			name:    "bic64",
			insts:   []string{"bic x0, x1, x2"},
			asmBody: "bic x0, x1, x2",
		},
		{
			name:    "neg64",
			insts:   []string{"neg x0, x1"},
			asmBody: "neg x0, x1",
		},
		{
			name:    "mvn32",
			insts:   []string{"mvn w0, w1"},
			asmBody: "mvn w0, w1",
		},
		{
			name:    "lsl64",
			insts:   []string{"lsl x0, x1, x2"},
			asmBody: "lsl x0, x1, x2",
		},
		{
			name:    "lsr32",
			insts:   []string{"lsr w0, w1, w2"},
			asmBody: "lsr w0, w1, w2",
		},
		{
			name:    "asr64",
			insts:   []string{"asr x0, x1, x2"},
			asmBody: "asr x0, x1, x2",
		},
		{
			name:    "ror64",
			insts:   []string{"ror x0, x1, x2"},
			asmBody: "ror x0, x1, x2",
		},
		{
			name:    "mul64",
			insts:   []string{"mul x0, x1, x2"},
			asmBody: "mul x0, x1, x2",
		},
		{
			name:    "madd64",
			insts:   []string{"madd x0, x1, x2, x3"},
			asmBody: "madd x0, x1, x2, x3",
		},
		{
			name:    "msub32",
			insts:   []string{"msub w0, w1, w2, w3"},
			asmBody: "msub w0, w1, w2, w3",
		},
		{
			name:    "ubfx64",
			insts:   []string{"ubfx x0, x1, #16, #16"},
			asmBody: "ubfx x0, x1, #16, #16",
		},
		{
			name:    "sbfx64",
			insts:   []string{"sbfx x0, x1, #8, #12"},
			asmBody: "sbfx x0, x1, #8, #12",
		},
		{
			name:    "bfi64",
			insts:   []string{"mov x0, x3", "bfi x0, x1, #8, #12"},
			asmBody: `mov x0, x3\n\tbfi x0, x1, #8, #12`,
		},
		{
			name:    "sxtw",
			insts:   []string{"sxtw x0, w1"},
			asmBody: "sxtw x0, w1",
		},
		{
			name:    "sxth",
			insts:   []string{"sxth x0, w1"},
			asmBody: "sxth x0, w1",
		},
		{
			name:    "sxtb",
			insts:   []string{"sxtb x0, w1"},
			asmBody: "sxtb x0, w1",
		},
		{
			name:    "uxth",
			insts:   []string{"uxth x0, w1"},
			asmBody: "uxth x0, w1",
		},
		{
			name:    "uxtb",
			insts:   []string{"uxtb x0, w1"},
			asmBody: "uxtb x0, w1",
		},
		{
			name:    "cmp_cset_lt",
			insts:   []string{"cmp x1, x2", "cset x0, lt"},
			asmBody: `cmp x1, x2\n\tcset x0, lt`,
		},
		{
			name:    "cmp_csel_ge",
			insts:   []string{"cmp w1, w2", "csel x0, x3, x1, ge"},
			asmBody: `cmp w1, w2\n\tcsel x0, x3, x1, ge`,
		},
		{
			name:    "cmp_csinc_hi",
			insts:   []string{"cmp x1, x2", "csinc x0, x3, x2, hi"},
			asmBody: `cmp x1, x2\n\tcsinc x0, x3, x2, hi`,
		},
		{
			name:    "orr_lsl16",
			insts:   []string{"orr x0, x1, x2, lsl #16"},
			asmBody: "orr x0, x1, x2, lsl #16",
		},
		{
			name:    "sub_asr3_32",
			insts:   []string{"sub w0, w1, w2, asr #3"},
			asmBody: "sub w0, w1, w2, asr #3",
		},
		{
			name:    "cmp_csneg_le",
			insts:   []string{"cmp x1, x2", "csneg x0, x3, x1, le"},
			asmBody: `cmp x1, x2\n\tcsneg x0, x3, x1, le`,
		},
		{
			name:    "orr_imm32",
			insts:   []string{"orr w0, w1, #0x20"},
			asmBody: "orr w0, w1, #0x20",
		},
		{
			name:    "eor_imm64",
			insts:   []string{"eor x0, x1, #0x0f0f0f0f0f0f0f0f"},
			asmBody: "eor x0, x1, #0x0f0f0f0f0f0f0f0f",
		},
		{
			name:       "tst_imm32",
			insts:      []string{"tst w1, #0x40"},
			asmBody:    "tst w1, #0x40",
			checkFlags: true,
		},
		{
			name:       "tst_reg64",
			insts:      []string{"tst x1, x2"},
			asmBody:    "tst x1, x2",
			checkFlags: true,
		},
		{
			name:    "add_sxtw3",
			insts:   []string{"add x0, x1, w2, sxtw #3"},
			asmBody: "add x0, x1, w2, sxtw #3",
		},
		{
			name:    "sub_uxtw",
			insts:   []string{"sub x0, x1, w2, uxtw"},
			asmBody: "sub x0, x1, w2, uxtw",
		},
		{
			name:       "cmp_sxtw",
			insts:      []string{"cmp x1, w2, sxtw"},
			asmBody:    "cmp x1, w2, sxtw",
			checkFlags: true,
		},
		{
			name:       "cmp_lsl12",
			insts:      []string{"cmp w1, #1, lsl #12"},
			asmBody:    "cmp w1, #1, lsl #12",
			checkFlags: true,
		},
		{
			name:       "cmn_imm32",
			insts:      []string{"cmn w1, #5"},
			asmBody:    "cmn w1, #5",
			checkFlags: true,
		},
		{
			name:       "cmn_imm64",
			insts:      []string{"cmn x1, #5"},
			asmBody:    "cmn x1, #5",
			checkFlags: true,
		},
		{
			name:    "movn64_lsl16",
			insts:   []string{"movn x0, #5, lsl #16"},
			asmBody: "movn x0, #5, lsl #16",
		},
		{
			name:    "movz_movk64",
			insts:   []string{"movz x0, #0x1234, lsl #16", "movk x0, #0x5678, lsl #48"},
			asmBody: `movz x0, #0x1234, lsl #16\n\tmovk x0, #0x5678, lsl #48`,
		},
		{
			name:    "orr_xzr_bitmask",
			insts:   []string{"orr x0, xzr, #0x80000000"},
			asmBody: "orr x0, xzr, #0x80000000",
		},
		{
			name:    "neg32",
			insts:   []string{"neg w0, w1"},
			asmBody: "neg w0, w1",
		},
		{
			name:    "sbfx_32_8_14",
			insts:   []string{"sbfx w0, w1, #8, #14"},
			asmBody: "sbfx w0, w1, #8, #14",
		},
		{
			name:    "ubfx_32_30_1",
			insts:   []string{"ubfx w0, w1, #30, #1"},
			asmBody: "ubfx w0, w1, #30, #1",
		},
	}

	// Build a single C harness that runs 64 boundary + PRNG vectors per opcode on real silicon.
	var csrc strings.Builder
	csrc.WriteString("#include <stdint.h>\n#include <stdio.h>\n")
	csrc.WriteString("typedef struct { uint64_t r; uint64_t nzcv; } out_t;\n")
	for _, op := range ops {
		fmt.Fprintf(&csrc, `
static out_t run_%s(uint64_t a, uint64_t b, uint64_t c) {
	register uint64_t x0 __asm__("x0") = 0;
	register uint64_t x1 __asm__("x1") = a;
	register uint64_t x2 __asm__("x2") = b;
	register uint64_t x3 __asm__("x3") = c;
	register uint64_t x4 __asm__("x4") = 0;
	__asm__ volatile(
		"%s\n\t"
		"mrs x4, nzcv\n\t"
		"lsr x4, x4, #28\n"
		: "+r"(x0), "+r"(x1), "+r"(x2), "+r"(x3), "=r"(x4)
		:
		: "cc"
	);
	out_t o = { x0, x4 };
	return o;
}
`, op.name, op.asmBody)
	}

	csrc.WriteString(`
static uint64_t splitmix64(uint64_t *s) {
	uint64_t z = (*s += 0x9e3779b97f4a7c15ULL);
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
	z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
	return z ^ (z >> 31);
}
int main(void) {
	static const uint64_t edges[] = {
		0ULL, 1ULL, 2ULL, 7ULL, 15ULL, 16ULL, 31ULL, 32ULL, 63ULL, 64ULL,
		0x7fULL, 0x80ULL, 0xffULL, 0x7fffULL, 0x8000ULL, 0xffffULL,
		0x7fffffffULL, 0x80000000ULL, 0xffffffffULL,
		0x7fffffffffffffffULL, 0x8000000000000000ULL, 0xffffffffffffffffULL
	};
	uint64_t seed = 0x123456789abcdef0ULL;
	const int N = 64;
	uint64_t A[64], B[64], C[64];
	int ne = (int)(sizeof(edges)/sizeof(edges[0]));
	for (int i = 0; i < N; i++) {
		if (i < ne) {
			A[i] = edges[i];
			B[i] = edges[(i * 7 + 3) % ne];
			C[i] = edges[(i * 11 + 5) % ne];
		} else {
			A[i] = splitmix64(&seed);
			B[i] = splitmix64(&seed);
			C[i] = splitmix64(&seed);
		}
	}
`)
	for _, op := range ops {
		fmt.Fprintf(&csrc, "\tfor (int i = 0; i < N; i++) { out_t o = run_%s(A[i], B[i], C[i]); printf(\"%s %%016llx %%016llx %%016llx %%016llx %%llu\\n\", (unsigned long long)A[i], (unsigned long long)B[i], (unsigned long long)C[i], (unsigned long long)o.r, (unsigned long long)o.nzcv); }\n", op.name, op.name)
	}
	csrc.WriteString("\treturn 0;\n}\n")

	dir := t.TempDir()
	cPath := filepath.Join(dir, "harness.c")
	binPath := filepath.Join(dir, "harness")
	if err := os.WriteFile(cPath, []byte(csrc.String()), 0600); err != nil {
		t.Fatalf("write harness.c: %v", err)
	}
	if out, err := exec.Command("cc", "-O1", cPath, "-o", binPath).CombinedOutput(); err != nil {
		t.Fatalf("compile harness: %v\n%s", err, string(out))
	}
	raw, err := exec.Command(binPath).Output()
	if err != nil {
		t.Fatalf("run harness: %v", err)
	}

	type vec struct {
		a, b, c, out, nzcv uint64
	}
	byOp := make(map[string][]vec, len(ops))
	for _, line := range strings.Split(strings.TrimSpace(string(raw)), "\n") {
		f := strings.Fields(line)
		if len(f) != 6 {
			t.Fatalf("unexpected harness output line: %q", line)
		}
		a, _ := strconv.ParseUint(f[1], 16, 64)
		b, _ := strconv.ParseUint(f[2], 16, 64)
		c, _ := strconv.ParseUint(f[3], 16, 64)
		o, _ := strconv.ParseUint(f[4], 16, 64)
		nz, _ := strconv.ParseUint(f[5], 10, 64)
		byOp[f[0]] = append(byOp[f[0]], vec{a, b, c, o, nz})
	}

	// Verify all 64 hardware outputs per opcode in a single SMT query per opcode.
	for _, op := range ops {
		vecs := byOp[op.name]
		if len(vecs) == 0 {
			t.Fatalf("no hardware vectors for %s", op.name)
		}
		b := newBuilder()
		var diffs []string
		for idx, v := range vecs {
			st := b.newState(fmt.Sprintf("v%d", idx))
			st.regs["x0"] = bvLit(0, 64)
			st.regs["x1"] = bvLit(v.a, 64)
			st.regs["x2"] = bvLit(v.b, 64)
			st.regs["x3"] = bvLit(v.c, 64)
			for _, ins := range op.insts {
				if err := st.step(ins); err != nil {
					t.Fatalf("%s: step %q: %v", op.name, ins, err)
				}
			}
			diffs = append(diffs, fmt.Sprintf("(distinct %s %s)", st.readReg64("x0"), bvLit(v.out, 64)))
			if op.checkFlags {
				st.ensureFlags()
				wantN := (v.nzcv>>3)&1 == 1
				wantZ := (v.nzcv>>2)&1 == 1
				wantC := (v.nzcv>>1)&1 == 1
				wantV := v.nzcv&1 == 1
				diffs = append(diffs,
					fmt.Sprintf("(distinct %s %t)", st.n, wantN),
					fmt.Sprintf("(distinct %s %t)", st.z, wantZ),
					fmt.Sprintf("(distinct %s %t)", st.c, wantC),
					fmt.Sprintf("(distinct %s %t)", st.v, wantV),
				)
			}
		}
		smt := "(set-logic QF_BV)\n" + b.body.String() + fmt.Sprintf("(assert (or %s))\n(check-sat)\n", strings.Join(diffs, " "))
		res, err := runSolver(smt)
		if err != nil {
			t.Fatalf("%s: solver failed: %v", op.name, err)
		}
		if res != "unsat" {
			t.Fatalf("%s: SMT semantics diverged from real ARM64 silicon (solver returned %s)", op.name, res)
		}
	}
}
