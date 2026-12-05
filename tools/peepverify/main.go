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
