#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern int64_t objc_roundtrip(const char *tag, int64_t base, int64_t delta, char *out_buf, int out_cap);

int64_t ec_c_callback(int64_t a, int64_t b) {
    return a * 3 + b;
}

int main(void) {
    char buf[128];
    /* "ennui" has length 5; ec_c_callback(10, 7) = 37; 37 + 5 = 42. */
    int64_t res = objc_roundtrip("ennui", 10, 7, buf, (int)sizeof(buf));
    if (res != 42) {
        fprintf(stderr, "FAIL: expected 42, got %lld\n", (long long)res);
        return 1;
    }
    if (strcmp(buf, "ennui:42") != 0) {
        fprintf(stderr, "FAIL: expected 'ennui:42', got '%s'\n", buf);
        return 1;
    }
    printf("OBJC INTEROP OK (%s)\n", buf);
    return 0;
}
