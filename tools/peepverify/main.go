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
