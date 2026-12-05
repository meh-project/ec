#include <stdio.h>
#include <string.h>
#include "zlib.h"

int main(void) {
	const char *msg = "The quick brown fox jumps over the lazy dog. "
		"Ennui C (ec) hosted zlib round-trip smoke test! 0123456789";
	unsigned long raw_len = (unsigned long)strlen(msg) + 1;
	unsigned char comp[512];
	unsigned long comp_len = sizeof(comp);
	unsigned char out[512];
	unsigned long out_len = sizeof(out);

	int rc = compress(comp, &comp_len, (const unsigned char *)msg, raw_len);
	if (rc != Z_OK) {
		printf("FAIL: compress rc=%d\n", rc);
		return 1;
	}

	rc = uncompress(out, &out_len, comp, comp_len);
	if (rc != Z_OK) {
		printf("FAIL: uncompress rc=%d\n", rc);
		return 2;
	}

	if (out_len != raw_len || memcmp(msg, out, raw_len) != 0) {
		printf("FAIL: mismatch out_len=%lu raw_len=%lu\n", out_len, raw_len);
		return 3;
	}

	unsigned long c = crc32(0, (const unsigned char *)msg, (unsigned int)raw_len);
	unsigned long a = adler32(0, (const unsigned char *)msg, (unsigned int)raw_len);
	printf("hosted zlib %s: raw=%lu -> comp=%lu -> out=%lu match=1 crc=0x%08lx adler=0x%08lx\n",
		zlibVersion(), raw_len, comp_len, out_len, c, a);
	return 0;
}
