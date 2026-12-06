package main

import (
	"encoding/json"
	"flag"
	"fmt"
	"io"
	"os"
)

func main() {
	stdinJSON := flag.Bool("json", false, "read JSON array of Case objects from stdin")
	flag.Parse()

	var cases []Case
	if *stdinJSON {
		data, err := io.ReadAll(os.Stdin)
		if err != nil {
			fmt.Fprintf(os.Stderr, "read stdin: %v\n", err)
			os.Exit(1)
		}
		if err := json.Unmarshal(data, &cases); err != nil {
			fmt.Fprintf(os.Stderr, "decode json: %v\n", err)
			os.Exit(1)
		}
	} else {
		cases = defaultCases()
	}

	for _, c := range cases {
		res, err := Verify(c)
		if err != nil {
			fmt.Fprintf(os.Stderr, "[ERR ] %s: %v\n", c.Name, err)
			continue
		}
		if res.Equivalent {
			fmt.Printf("[PASS] %s — proven equivalent\n", c.Name)
		} else {
			fmt.Printf("[FAIL] %s — counterexample:\n%s\n", c.Name, res.Counterexample)
		}
	}
}

func defaultCases() []Case {
	return []Case{
		{
			Name:    "shift+mask -> ubfx (adler32 pattern)",
			LHS:     []string{"lsr x0, x1, #16", "and x0, x0, #0xffff"},
			RHS:     []string{"ubfx x0, x1, #16, #16"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "redundant u32->u64 zero-extend after w-op",
			LHS:     []string{"add w0, w1, w2", "ubfx x0, x0, #0, #32"},
			RHS:     []string{"add w0, w1, w2"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 3: low-bitmask AND -> ubfx",
			LHS:     []string{"and x0, x1, #0xff"},
			RHS:     []string{"ubfx x0, x1, #0, #8"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 7: sxtw+add+ldrb -> indexed ldrb [base, widx, sxtw]",
			LHS:     []string{"sxtw x9, w2", "add x9, x1, x9", "ldrb w0, [x9]"},
			RHS:     []string{"ldrb w0, [x1, w2, sxtw]"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 7: sxtw+lsl+add+ldrsw -> scaled ldrsw [base, widx, sxtw #2]",
			LHS:     []string{"sxtw x9, w2", "lsl x9, x9, #2", "add x9, x1, x9", "ldrsw x0, [x9]"},
			RHS:     []string{"ldrsw x0, [x1, w2, sxtw #2]"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 7: lsl+add+strh -> scaled strh [base, xidx, lsl #1]",
			LHS:     []string{"lsl x9, x2, #1", "add x9, x1, x9", "strh w3, [x9]"},
			RHS:     []string{"strh w3, [x1, x2, lsl #1]"},
			LiveOut: []string{"mem"},
		},
		{
			Name:    "candidate: mul by 10 -> add+lsl",
			LHS:     []string{"mov x9, #10", "mul x0, x1, x9"},
			RHS:     []string{"add x0, x1, x1, lsl #2", "lsl x0, x0, #1"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "candidate: mul by 3 -> add shifted",
			LHS:     []string{"mov x9, #3", "mul x0, x1, x9"},
			RHS:     []string{"add x0, x1, x1, lsl #1"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 9: mul by 5 -> add shifted",
			LHS:     []string{"mov x9, #5", "mul x0, x1, x9"},
			RHS:     []string{"add x0, x1, x1, lsl #2"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 9: mul by 9 -> add shifted",
			LHS:     []string{"mov x9, #9", "mul x0, x1, x9"},
			RHS:     []string{"add x0, x1, x1, lsl #3"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 9: pre-indexed ldrb (*++scan in longest_match)",
			LHS:     []string{"add x9, x1, #1", "mov x1, x9", "ldrb w0, [x9]"},
			RHS:     []string{"ldrb w0, [x1, #1]!"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 9: post-indexed ldrb (*buf++ in adler32)",
			LHS:     []string{"mov x9, x1", "add x1, x9, #1", "ldrb w0, [x9]"},
			RHS:     []string{"ldrb w0, [x1], #1"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 9: pre-indexed strb (*++p = v)",
			LHS:     []string{"add x9, x1, #1", "mov x1, x9", "strb w2, [x9]"},
			RHS:     []string{"strb w2, [x1, #1]!"},
			LiveOut: []string{"x1", "mem"},
		},
		{
			Name:    "EC Round 9: post-indexed str (*p++ = v)",
			LHS:     []string{"mov x9, x1", "add x1, x9, #8", "str x2, [x9]"},
			RHS:     []string{"str x2, [x1], #8"},
			LiveOut: []string{"x1", "mem"},
		},
		{
			Name:    "EC Round 9: shifted-register orr (adler32)",
			LHS:     []string{"lsl x9, x2, #16", "orr x0, x1, x9"},
			RHS:     []string{"orr x0, x1, x2, lsl #16"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 9: shifted-register sub (32-bit asr)",
			LHS:     []string{"asr w9, w2, #3", "sub w0, w1, w9"},
			RHS:     []string{"sub w0, w1, w2, asr #3"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 9: redundant sxtw after ldrsw (longest_match)",
			LHS:     []string{"ldrsw x0, [x1, #16]", "sxtw x0, w0"},
			RHS:     []string{"ldrsw x0, [x1, #16]"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 9: redundant ubfx #0,#32 after lsr w (longest_match)",
			LHS:     []string{"lsr w9, w1, #2", "ubfx x0, x9, #0, #32"},
			RHS:     []string{"lsr w0, w1, #2"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: logical immediate orr (32-bit)",
			LHS:     []string{"mov x9, #0x20", "orr w0, w1, w9"},
			RHS:     []string{"orr w0, w1, #0x20"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: logical immediate eor (64-bit repeating mask)",
			LHS:     []string{"mov x9, #0x0f0f0f0f0f0f0f0f", "eor x0, x1, x9"},
			RHS:     []string{"eor x0, x1, #0x0f0f0f0f0f0f0f0f"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: tst immediate + branch condition",
			LHS:     []string{"mov x9, #0x40", "and w10, w1, w9", "cmp w10, #0", "cset w0, ne"},
			RHS:     []string{"tst w1, #0x40", "cset w0, ne"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: tst register + branch condition",
			LHS:     []string{"and x9, x1, x2", "cmp x9, #0", "cset w0, eq"},
			RHS:     []string{"tst x1, x2", "cset w0, eq"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: mul + add -> madd (32-bit)",
			LHS:     []string{"mul w9, w1, w2", "add w0, w3, w9"},
			RHS:     []string{"madd w0, w1, w2, w3"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: mul + sub -> msub (64-bit)",
			LHS:     []string{"mul x9, x1, x2", "sub x0, x3, x9"},
			RHS:     []string{"msub x0, x1, x2, x3"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: mvn + and -> bic (32-bit)",
			LHS:     []string{"mvn w9, w2", "and w0, w1, w9"},
			RHS:     []string{"bic w0, w1, w2"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: mvn + orr -> orn (64-bit)",
			LHS:     []string{"mvn x9, x2", "orr x0, x1, x9"},
			RHS:     []string{"orn x0, x1, x2"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: mvn + eor -> eon (64-bit)",
			LHS:     []string{"mvn x9, x2", "eor x0, x1, x9"},
			RHS:     []string{"eon x0, x1, x2"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: sxtw + add -> add extended (sxtw)",
			LHS:     []string{"sxtw x9, w2", "add x0, x1, x9"},
			RHS:     []string{"add x0, x1, w2, sxtw"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: sxtw + lsl #3 + add -> add extended (sxtw #3)",
			LHS:     []string{"sxtw x9, w2", "lsl x9, x9, #3", "add x0, x1, x9"},
			RHS:     []string{"add x0, x1, w2, sxtw #3"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: uxtw + sub -> sub extended (uxtw)",
			LHS:     []string{"uxtw x9, w2", "sub x0, x1, x9"},
			RHS:     []string{"sub x0, x1, w2, uxtw"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: sxtw + cmp -> cmp extended (swapped lt->gt)",
			LHS:     []string{"sxtw x9, w2", "cmp x9, x1", "cset w0, lt"},
			RHS:     []string{"cmp x1, w2, sxtw", "cset w0, gt"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: cmp shifted imm12 (lsl #12)",
			LHS:     []string{"mov x9, #0x1000", "cmp w1, w9"},
			RHS:     []string{"cmp w1, #1, lsl #12"},
			LiveOut: []string{"nzcv"},
		},
		{
			Name:    "EC Round 10: add negative imm -> sub imm",
			LHS:     []string{"mov w9, #-5", "add w0, w1, w9"},
			RHS:     []string{"sub w0, w1, #5"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 10: cmp negative imm -> cmn imm (full NZCV)",
			LHS:     []string{"mov w9, #-5", "cmp w1, w9"},
			RHS:     []string{"cmn w1, #5"},
			LiveOut: []string{"nzcv"},
		},
		{
			Name:    "EC Round 11: movz+3*movk (-6) -> single movn #5",
			LHS:     []string{"movz x0, #0xfffa", "movk x0, #0xffff, lsl #16", "movk x0, #0xffff, lsl #32", "movk x0, #0xffff, lsl #48"},
			RHS:     []string{"movn x0, #5"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 11: movz+movk (0x80000000) -> single orr xzr, #bitmask",
			LHS:     []string{"movz x0, #0", "movk x0, #0x8000, lsl #16"},
			RHS:     []string{"orr x0, xzr, #0x80000000"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 11: mov #0 + str -> str xzr",
			LHS:     []string{"mov x9, #0", "str x9, [x1, #16]"},
			RHS:     []string{"str xzr, [x1, #16]"},
			LiveOut: []string{"mem"},
		},
		{
			Name:    "EC Round 11: mov #0 + strb -> strb wzr",
			LHS:     []string{"mov w9, #0", "strb w9, [x1, #3]"},
			RHS:     []string{"strb wzr, [x1, #3]"},
			LiveOut: []string{"mem"},
		},
		{
			Name:    "EC Round 11: mov #0 + sub -> neg (64-bit)",
			LHS:     []string{"mov x9, #0", "sub x0, x9, x1"},
			RHS:     []string{"neg x0, x1"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 11: lsl #24 + asr #24 -> sbfx #0,#8 (32-bit)",
			LHS:     []string{"lsl w9, w1, #24", "asr w0, w9, #24"},
			RHS:     []string{"sbfx w0, w1, #0, #8"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 11: lsl #10 + asr #18 -> sbfx #8,#14 (32-bit)",
			LHS:     []string{"lsl w9, w1, #10", "asr w0, w9, #18"},
			RHS:     []string{"sbfx w0, w1, #8, #14"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 11: lsl #1 + lsr #31 -> ubfx #30,#1 (32-bit)",
			LHS:     []string{"lsl w9, w1, #1", "lsr w0, w9, #31"},
			RHS:     []string{"ubfx w0, w1, #30, #1"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 11: add + cmp #0 + cset eq -> adds + cset eq",
			LHS:     []string{"add x0, x1, x2", "cmp x0, #0", "cset w3, eq"},
			RHS:     []string{"adds x0, x1, x2", "cset w3, eq"},
			LiveOut: []string{"x0", "x3"},
		},
		{
			Name:    "EC Round 12: ldr + ldr -> ldp (64-bit forward)",
			LHS:     []string{"ldr x0, [x2, #16]", "ldr x1, [x2, #24]"},
			RHS:     []string{"ldp x0, x1, [x2, #16]"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 12: ldr + ldr -> ldp (64-bit reverse)",
			LHS:     []string{"ldr x1, [x2, #24]", "ldr x0, [x2, #16]"},
			RHS:     []string{"ldp x0, x1, [x2, #16]"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 12: ldr + ldr -> ldp (32-bit forward)",
			LHS:     []string{"ldr w0, [x2, #8]", "ldr w1, [x2, #12]"},
			RHS:     []string{"ldp w0, w1, [x2, #8]"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 12: str + str -> stp (64-bit forward)",
			LHS:     []string{"str x0, [x2, #16]", "str x1, [x2, #24]"},
			RHS:     []string{"stp x0, x1, [x2, #16]"},
			LiveOut: []string{"mem"},
		},
		{
			Name:    "EC Round 12: str xzr + str xzr -> stp xzr, xzr",
			LHS:     []string{"str xzr, [x2, #0]", "str xzr, [x2, #8]"},
			RHS:     []string{"stp xzr, xzr, [x2, #0]"},
			LiveOut: []string{"mem"},
		},
		{
			Name:    "EC Round 12: str + ldr same reg -> drop ldr",
			LHS:     []string{"str x0, [x2, #16]", "ldr x0, [x2, #16]"},
			RHS:     []string{"str x0, [x2, #16]"},
			LiveOut: []string{"x0", "mem"},
		},
		{
			Name:    "EC Round 12: str + ldr diff reg -> str + mov (64-bit)",
			LHS:     []string{"str x0, [x2, #16]", "ldr x1, [x2, #16]"},
			RHS:     []string{"str x0, [x2, #16]", "mov x1, x0"},
			LiveOut: []string{"x0", "x1", "mem"},
		},
		{
			Name:    "EC Round 12: str + ldr diff reg -> str + mov (32-bit)",
			LHS:     []string{"str w0, [x2, #16]", "ldr w1, [x2, #16]"},
			RHS:     []string{"str w0, [x2, #16]", "mov w1, w0"},
			LiveOut: []string{"x0", "x1", "mem"},
		},
		{
			Name:    "EC Round 12: stp + ldr -> drop ldr",
			LHS:     []string{"stp x0, x1, [x2, #16]", "ldr x1, [x2, #24]"},
			RHS:     []string{"stp x0, x1, [x2, #16]"},
			LiveOut: []string{"x0", "x1", "mem"},
		},
		{
			Name:    "EC Round 12: dead str overwrite -> keep second str",
			LHS:     []string{"str x0, [x2, #16]", "str x1, [x2, #16]"},
			RHS:     []string{"str x1, [x2, #16]"},
			LiveOut: []string{"mem"},
		},
		{
			Name:    "EC Round 12: mov x0, x1 + mov x1, x0 -> mov x0, x1",
			LHS:     []string{"mov x0, x1", "mov x1, x0"},
			RHS:     []string{"mov x0, x1"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 13: intra-block SP-slot forward across ALU (same reg)",
			LHS:     []string{"str x0, [x2, #16]", "add x3, x4, #1", "ldr x0, [x2, #16]"},
			RHS:     []string{"str x0, [x2, #16]", "add x3, x4, #1"},
			LiveOut: []string{"x0", "x3", "mem"},
		},
		{
			Name:    "EC Round 13: intra-block SP-slot forward across ALU (diff reg)",
			LHS:     []string{"str x0, [x2, #16]", "add x3, x4, #1", "ldr x1, [x2, #16]"},
			RHS:     []string{"str x0, [x2, #16]", "add x3, x4, #1", "mov x1, x0"},
			LiveOut: []string{"x0", "x1", "x3", "mem"},
		},
		{
			Name:    "EC Round 13: post-index ldr + add -> ldr [x1], #8",
			LHS:     []string{"ldr x0, [x1, #0]", "add x1, x1, #8"},
			RHS:     []string{"ldr x0, [x1], #8"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 13: post-index str + add -> str [x1], #8",
			LHS:     []string{"str x0, [x1, #0]", "add x1, x1, #8"},
			RHS:     []string{"str x0, [x1], #8"},
			LiveOut: []string{"x1", "mem"},
		},
		{
			Name:    "EC Round 13: post-index ldrb + add -> ldrb [x1], #1",
			LHS:     []string{"ldrb w0, [x1, #0]", "add x1, x1, #1"},
			RHS:     []string{"ldrb w0, [x1], #1"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 13: pre-index add + ldr -> ldr [x1, #8]!",
			LHS:     []string{"add x1, x1, #8", "ldr x0, [x1, #0]"},
			RHS:     []string{"ldr x0, [x1, #8]!"},
			LiveOut: []string{"x0", "x1"},
		},
		{
			Name:    "EC Round 13: pre-index sub + str -> str [x1, #-8]!",
			LHS:     []string{"sub x1, x1, #8", "str x0, [x1, #0]"},
			RHS:     []string{"str x0, [x1, #-8]!"},
			LiveOut: []string{"x1", "mem"},
		},
		{
			Name:    "EC Round 13: dead-scratch mov + str -> direct str",
			LHS:     []string{"mov x9, x0", "str x9, [x2, #16]", "mov x9, x1"},
			RHS:     []string{"str x0, [x2, #16]", "mov x9, x1"},
			LiveOut: []string{"x9", "mem"},
		},
		{
			Name:    "EC Round 14: cond ? a : 0 -> csel x0, x1, xzr, eq",
			LHS:     []string{"mov x2, #0", "csel x0, x1, x2, eq"},
			RHS:     []string{"csel x0, x1, xzr, eq"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 14: cond ? a : 1 -> csinc x0, x1, xzr, eq",
			LHS:     []string{"mov x2, #1", "csel x0, x1, x2, eq"},
			RHS:     []string{"csinc x0, x1, xzr, eq"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 14: cond ? a : -1 -> csinv x0, x1, xzr, eq",
			LHS:     []string{"mov x2, #-1", "csel x0, x1, x2, eq"},
			RHS:     []string{"csinv x0, x1, xzr, eq"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "EC Round 14: cond ? a : -a -> csneg x0, x1, x1, ge",
			LHS:     []string{"neg x2, x1", "csel x0, x1, x2, ge"},
			RHS:     []string{"csneg x0, x1, x1, ge"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "broken rewrite: ldr base clobbered before second ldr -> ldp",
			LHS:     []string{"ldr x2, [x2, #0]", "ldr x1, [x2, #8]"},
			RHS:     []string{"ldp x2, x1, [x2, #0]"},
			LiveOut: []string{"x1", "x2"},
		},
		{
			Name:    "broken rewrite: drop 32-bit mov w0, w0 (loses upper-32 zeroing)",
			LHS:     []string{"mov w0, w0"},
			RHS:     []string{},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "broken rewrite: add + cmp #0 + cset lt -> adds + cset lt (V flag overflow)",
			LHS:     []string{"add x0, x1, x2", "cmp x0, #0", "cset w3, lt"},
			RHS:     []string{"adds x0, x1, x2", "cset w3, lt"},
			LiveOut: []string{"x0", "x3"},
		},
		{
			Name:    "broken rewrite: 64-bit sub instead of 32-bit sub",
			LHS:     []string{"sub w0, w1, w2"},
			RHS:     []string{"sub x0, x1, x2"},
			LiveOut: []string{"x0"},
		},
		{
			Name:    "broken rewrite: clobbering live NZCV",
			LHS:     []string{"add x0, x1, #1"},
			RHS:     []string{"adds x0, x1, #1"},
			LiveOut: []string{"x0", "nzcv"},
		},
	}
}
