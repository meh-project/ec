/* Pure C -> Cocoa / Objective-C runtime interop test compiled 100% by ec. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef void *id;
typedef void *Class;
typedef void *SEL;

extern Class objc_getClass(const char *name);
extern SEL sel_registerName(const char *str);
extern void objc_msgSend(void);

/* Typed function-pointer shims over objc_msgSend (required on ARM64 ABI). */
typedef id (*msg_id_0)(id, SEL);
typedef id (*msg_id_cstr)(id, SEL, const char *);
typedef id (*msg_id_id)(id, SEL, id);
typedef void (*msg_void_0)(id, SEL);
typedef void (*msg_void_id)(id, SEL, id);
typedef unsigned long (*msg_ul_0)(id, SEL);
typedef const char *(*msg_cstr_0)(id, SEL);
typedef id (*msg_id_double4)(id, SEL, double, double, double, double);
typedef void (*msg_void_double4ptr)(id, SEL, double *, double *, double *, double *);

int main(void) {
    Class clsPool = objc_getClass("NSAutoreleasePool");
    Class clsStr = objc_getClass("NSString");
    Class clsArr = objc_getClass("NSMutableArray");
    Class clsInfo = objc_getClass("NSProcessInfo");
    Class clsColor = objc_getClass("NSColor");

    if (!clsPool || !clsStr || !clsArr || !clsInfo || !clsColor) {
        fprintf(stderr, "FAIL: missing Cocoa/Foundation classes\n");
        return 1;
    }

    SEL sAlloc = sel_registerName("alloc");
    SEL sInit = sel_registerName("init");
    SEL sDrain = sel_registerName("drain");
    SEL sStrUTF8 = sel_registerName("stringWithUTF8String:");
    SEL sUTF8 = sel_registerName("UTF8String");
    SEL sUpper = sel_registerName("uppercaseString");
    SEL sLen = sel_registerName("length");
    SEL sArray = sel_registerName("array");
    SEL sAddObj = sel_registerName("addObject:");
    SEL sCount = sel_registerName("count");
    SEL sProcInfo = sel_registerName("processInfo");
    SEL sProcName = sel_registerName("processName");
    SEL sColorRGBA = sel_registerName("colorWithSRGBRed:green:blue:alpha:");
    SEL sGetRGBA = sel_registerName("getRed:green:blue:alpha:");

    id pool = ((msg_id_0)objc_msgSend)(((msg_id_0)objc_msgSend)((id)clsPool, sAlloc), sInit);

    /* 1. Foundation NSString round-trip + uppercase */
    id ns = ((msg_id_cstr)objc_msgSend)((id)clsStr, sStrUTF8, "ennui-c");
    id up = ((msg_id_0)objc_msgSend)(ns, sUpper);
    unsigned long nlen = ((msg_ul_0)objc_msgSend)(up, sLen);
    const char *cstr = ((msg_cstr_0)objc_msgSend)(up, sUTF8);
    if (nlen != 7 || strcmp(cstr, "ENNUI-C") != 0) {
        fprintf(stderr, "FAIL: NSString got len=%lu str='%s'\n", nlen, cstr ? cstr : "(null)");
        return 1;
    }

    /* 2. Foundation NSMutableArray */
    id arr = ((msg_id_0)objc_msgSend)((id)clsArr, sArray);
    ((msg_void_id)objc_msgSend)(arr, sAddObj, ns);
    ((msg_void_id)objc_msgSend)(arr, sAddObj, up);
    unsigned long cnt = ((msg_ul_0)objc_msgSend)(arr, sCount);
    if (cnt != 2) {
        fprintf(stderr, "FAIL: NSMutableArray count=%lu\n", cnt);
        return 1;
    }

    /* 3. Foundation NSProcessInfo */
    id info = ((msg_id_0)objc_msgSend)((id)clsInfo, sProcInfo);
    id pname = ((msg_id_0)objc_msgSend)(info, sProcName);
    const char *pname_c = ((msg_cstr_0)objc_msgSend)(pname, sUTF8);
    if (!pname_c || pname_c[0] == '\0') {
        fprintf(stderr, "FAIL: empty NSProcessInfo processName\n");
        return 1;
    }

    /* 4. AppKit NSColor (FP args + pointer out-params via objc_msgSend) */
    id col = ((msg_id_double4)objc_msgSend)((id)clsColor, sColorRGBA, 0.25, 0.5, 0.75, 1.0);
    double r = 0.0, g = 0.0, b = 0.0, a = 0.0;
    ((msg_void_double4ptr)objc_msgSend)(col, sGetRGBA, &r, &g, &b, &a);
    if (r < 0.24 || r > 0.26 || g < 0.49 || g > 0.51 || b < 0.74 || b > 0.76 || a < 0.99) {
        fprintf(stderr, "FAIL: NSColor RGBA=(%.3f, %.3f, %.3f, %.3f)\n", r, g, b, a);
        return 1;
    }

    ((msg_void_0)objc_msgSend)(pool, sDrain);
    printf("COCOA FROM C OK (%s, count=%lu, proc=%s, rgba=%.2f/%.2f/%.2f/%.2f)\n",
           cstr, cnt, pname_c, r, g, b, a);
    return 0;
}
