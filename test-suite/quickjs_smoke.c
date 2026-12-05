#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "quickjs.h"

static JSValue c_mul_add(JSContext *ctx, JSValueConst this_val,
                         int argc, JSValueConst *argv)
{
    double a = 0, b = 0, c = 0;
    if (argc < 3)
        return JS_ThrowTypeError(ctx, "expected 3 arguments");
    if (JS_ToFloat64(ctx, &a, argv[0]) < 0 ||
        JS_ToFloat64(ctx, &b, argv[1]) < 0 ||
        JS_ToFloat64(ctx, &c, argv[2]) < 0)
        return JS_EXCEPTION;
    return JS_NewFloat64(ctx, a * b + c);
}

static const char *smoke_js =
    "const results = [];\n"
    "function check(name, cond) {\n"
    "  if (!cond) throw new Error('FAIL: ' + name);\n"
    "  results.push(name);\n"
    "}\n"
    "\n"
    "// 1. Arithmetic, floats, Number constants, dtoa\n"
    "check('arith', (1 + 2 * 3 - 4) === 3 && (100 / 4) === 25);\n"
    "check('nan_inf', Number.isNaN(NaN) && !Number.isFinite(Infinity) && (-Infinity < 0));\n"
    "check('dtoa', (0.1 + 0.2).toFixed(4) === '0.3000' && String(Math.PI).startsWith('3.14159265358979'));\n"
    "check('math', Math.abs(Math.sin(Math.PI / 6) - 0.5) < 1e-12 && Math.sqrt(144) === 12);\n"
    "\n"
    "// 2. BigInt\n"
    "const big = (1n << 128n) - 1n;\n"
    "check('bigint', big.toString(16) === 'ffffffffffffffffffffffffffffffff');\n"
    "check('bigint_div', (big / 0xffffffffffffffffn) === 0x10000000000000001n);\n"
    "\n"
    "// 3. Closures & recursion\n"
    "function makeAdder(x) { return y => x + y; }\n"
    "const add10 = makeAdder(10);\n"
    "check('closure', add10(32) === 42);\n"
    "function fib(n) { return n <= 1 ? n : fib(n - 1) + fib(n - 2); }\n"
    "check('fib', fib(15) === 610);\n"
    "\n"
    "// 4. Classes, inheritance, getters, Symbols, Proxy\n"
    "class Animal {\n"
    "  constructor(name) { this.name = name; }\n"
    "  speak() { return this.name; }\n"
    "}\n"
    "class Dog extends Animal {\n"
    "  speak() { return super.speak() + ':woof'; }\n"
    "}\n"
    "check('class', new Dog('Rex').speak() === 'Rex:woof');\n"
    "const px = new Proxy({ a: 1 }, { get(t, k) { return k in t ? t[k] * 10 : -1; } });\n"
    "check('proxy', px.a === 10 && px.b === -1);\n"
    "\n"
    "// 5. Collections & JSON\n"
    "const m = new Map([['k1', 1], ['k2', 2]]);\n"
    "const s = new Set([1, 2, 2, 3]);\n"
    "check('map_set', m.get('k2') === 2 && s.size === 3);\n"
    "const obj = { arr: [3, 1, 4, 1, 5], nested: { ok: true, msg: 'hello' } };\n"
    "const rt = JSON.parse(JSON.stringify(obj));\n"
    "check('json', rt.arr.length === 5 && rt.nested.ok === true && rt.nested.msg === 'hello');\n"
    "\n"
    "// 6. RegExp & Unicode\n"
    "const re = /(\\w+)=(\\d+)/g;\n"
    "const pairs = [];\n"
    "for (const match of 'a=10, b=20, c=30'.matchAll(re)) pairs.push(match[1] + ':' + match[2]);\n"
    "check('regexp', pairs.join('|') === 'a:10|b:20|c:30');\n"
    "check('unicode_re', /^\\p{Letter}+$/u.test('café'));\n"
    "\n"
    "// 7. Arrays, sorting, TypedArrays\n"
    "const sorted = [5, 2, 9, 1, 5, 6].sort((a, b) => a - b);\n"
    "check('sort', sorted.join(',') === '1,2,5,5,6,9');\n"
    "const sum = sorted.map(x => x * 2).filter(x => x > 4).reduce((a, b) => a + b, 0);\n"
    "check('hof', sum === 50);\n"
    "const f64 = new Float64Array([1.5, 2.5, 3.5]);\n"
    "check('typedarray', f64[0] + f64[1] + f64[2] === 7.5);\n"
    "\n"
    "// 8. SharedArrayBuffer + Atomics\n"
    "const sab = new SharedArrayBuffer(16);\n"
    "const i32 = new Int32Array(sab);\n"
    "Atomics.store(i32, 0, 10);\n"
    "check('atomics_add', Atomics.add(i32, 0, 5) === 10 && Atomics.load(i32, 0) === 15);\n"
    "check('atomics_cas', Atomics.compareExchange(i32, 0, 15, 99) === 15 && Atomics.load(i32, 0) === 99);\n"
    "check('atomics_xchg', Atomics.exchange(i32, 0, 42) === 99 && Atomics.load(i32, 0) === 42);\n"
    "\n"
    "// 9. Generators & try/catch/finally\n"
    "function* range(n) { for (let i = 0; i < n; i++) yield i * i; }\n"
    "check('generator', [...range(5)].join(',') === '0,1,4,9,16');\n"
    "let caught = '', fin = false;\n"
    "try { throw new RangeError('boom'); } catch (e) { caught = e.name + ':' + e.message; } finally { fin = true; }\n"
    "check('try_catch', caught === 'RangeError:boom' && fin);\n"
    "\n"
    "// 10. C interop\n"
    "check('c_interop', Math.abs(c_mul_add(3.5, 4.0, 2.5) - 16.5) < 1e-12);\n"
    "\n"
    "// 11. Promises & async/await\n"
    "globalThis.__async_ok = false;\n"
    "(async () => {\n"
    "  const v = await Promise.resolve(21);\n"
    "  globalThis.__async_ok = (v * 2 === 42);\n"
    "})();\n"
    "\n"
    "results.length;\n";

int main(void)
{
    JSRuntime *rt = JS_NewRuntime();
    if (!rt) {
        fprintf(stderr, "FAIL: JS_NewRuntime\n");
        return 1;
    }
    JS_SetMaxStackSize(rt, 4 * 1024 * 1024);
    JSContext *ctx = JS_NewContext(rt);
    if (!ctx) {
        fprintf(stderr, "FAIL: JS_NewContext\n");
        JS_FreeRuntime(rt);
        return 1;
    }

    JSValue global = JS_GetGlobalObject(ctx);
    JS_SetPropertyStr(ctx, global, "c_mul_add",
                      JS_NewCFunction(ctx, c_mul_add, "c_mul_add", 3));
    JS_FreeValue(ctx, global);

    JSValue val = JS_Eval(ctx, smoke_js, strlen(smoke_js), "<quickjs_smoke.js>", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(val)) {
        JSValue exc = JS_GetException(ctx);
        const char *s = JS_ToCString(ctx, exc);
        fprintf(stderr, "JS EXCEPTION: %s\n", s ? s : "(null)");
        if (s) JS_FreeCString(ctx, s);
        JS_FreeValue(ctx, exc);
        JS_FreeContext(ctx);
        JS_FreeRuntime(rt);
        return 1;
    }

    int32_t count = 0;
    if (JS_ToInt32(ctx, &count, val) < 0) {
        fprintf(stderr, "FAIL: JS_ToInt32\n");
        JS_FreeValue(ctx, val);
        JS_FreeContext(ctx);
        JS_FreeRuntime(rt);
        return 1;
    }
    JS_FreeValue(ctx, val);

    /* Drain Promise microtask queue */
    JSContext *ctx1 = NULL;
    int err;
    while ((err = JS_ExecutePendingJob(rt, &ctx1)) > 0) {
    }
    if (err < 0) {
        fprintf(stderr, "FAIL: JS_ExecutePendingJob error\n");
        JS_FreeContext(ctx);
        JS_FreeRuntime(rt);
        return 1;
    }

    global = JS_GetGlobalObject(ctx);
    JSValue asyncOk = JS_GetPropertyStr(ctx, global, "__async_ok");
    int ok = JS_ToBool(ctx, asyncOk);
    JS_FreeValue(ctx, asyncOk);
    JS_FreeValue(ctx, global);

    JS_FreeContext(ctx);
    JS_FreeRuntime(rt);

    if (!ok) {
        fprintf(stderr, "FAIL: async/await Promise microtask did not complete\n");
        return 1;
    }
    printf("PASS: QuickJS smoke test (%d JS assertions + async/await microtasks)\n", count);
    return 0;
}
