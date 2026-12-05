#include "zlib.h"

int printf(const char *fmt, ...);
void *calloc(unsigned long count, unsigned long size);
void free(void *ptr);

static void *my_alloc(void *opaque, unsigned items, unsigned size) {
    return calloc((unsigned long)items, (unsigned long)size);
}

static void my_free(void *opaque, void *address) {
    free(address);
}

int main(void) {
    const char *msg = "Hello from Ennui C (ec) compiling real-world zlib 1.4! Hello from Ennui C (ec) compiling real-world zlib 1.4!";
    unsigned long len = 0;
    while (msg[len]) len++;

    unsigned long crc = crc32(0, (const unsigned char *)msg, (unsigned)len);
    unsigned long adl = adler32(1, (const unsigned char *)msg, (unsigned)len);

    unsigned char comp[512];
    unsigned char out[512];
    z_stream strm;
    strm.zalloc = my_alloc;
    strm.zfree = my_free;
    strm.opaque = 0;
    int rc = deflateInit(&strm, Z_DEFAULT_COMPRESSION);
    if (rc != Z_OK) { printf("deflateInit failed: %d\n", rc); return 1; }
    strm.next_in = (unsigned char *)msg;
    strm.avail_in = (unsigned)len;
    strm.next_out = comp;
    strm.avail_out = 512;
    rc = deflate(&strm, Z_FINISH);
    if (rc != Z_STREAM_END) { printf("deflate failed: %d\n", rc); return 2; }
    unsigned long comp_len = strm.total_out;
    deflateEnd(&strm);

    z_stream istrm;
    istrm.zalloc = my_alloc;
    istrm.zfree = my_free;
    istrm.opaque = 0;
    istrm.next_in = comp;
    istrm.avail_in = (unsigned)comp_len;
    rc = inflateInit(&istrm);
    if (rc != Z_OK) { printf("inflateInit failed: %d\n", rc); return 3; }
    istrm.next_out = out;
    istrm.avail_out = 512;
    rc = inflate(&istrm, Z_FINISH);
    if (rc != Z_STREAM_END) { printf("inflate failed: %d\n", rc); return 4; }
    unsigned long out_len = istrm.total_out;
    inflateEnd(&istrm);

    int match = (out_len == len);
    for (unsigned long i = 0; i < len && match; i++) {
        if (out[i] != (unsigned char)msg[i]) match = 0;
    }
    printf("zlib %s: raw=%lu -> comp=%lu -> out=%lu match=%d crc=0x%lx adler=0x%lx\n",
           zlibVersion(), len, comp_len, out_len, match, crc, adl);
    return match ? 0 : 5;
}
