#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "png.h"
#include "webp/encode.h"
#include "webp/decode.h"

typedef struct {
	uint8_t *data;
	size_t size;
	size_t cap;
	size_t pos;
} MemBuf;

static void png_mem_write(png_structp png_ptr, png_bytep data, png_size_t length) {
	MemBuf *mb = (MemBuf *)png_get_io_ptr(png_ptr);
	if (mb->size + length > mb->cap) {
		size_t ncap = mb->cap ? mb->cap * 2 : 4096;
		while (ncap < mb->size + length) {
			ncap *= 2;
		}
		uint8_t *nd = (uint8_t *)realloc(mb->data, ncap);
		if (!nd) {
			png_error(png_ptr, "out of memory");
			return;
		}
		mb->data = nd;
		mb->cap = ncap;
	}
	memcpy(mb->data + mb->size, data, length);
	mb->size += length;
}

static void png_mem_flush(png_structp png_ptr) {
	(void)png_ptr;
}

static void png_mem_read(png_structp png_ptr, png_bytep out, png_size_t length) {
	MemBuf *mb = (MemBuf *)png_get_io_ptr(png_ptr);
	if (mb->pos + length > mb->size) {
		png_error(png_ptr, "unexpected EOF");
		return;
	}
	memcpy(out, mb->data + mb->pos, length);
	mb->pos += length;
}

static int encode_png_rgba(const uint8_t *rgba, int w, int h, MemBuf *out) {
	out->data = NULL;
	out->size = 0;
	out->cap = 0;
	out->pos = 0;

	png_structp png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (!png_ptr) return 0;
	png_infop info_ptr = png_create_info_struct(png_ptr);
	if (!info_ptr) {
		png_destroy_write_struct(&png_ptr, NULL);
		return 0;
	}
	if (setjmp(png_jmpbuf(png_ptr))) {
		png_destroy_write_struct(&png_ptr, &info_ptr);
		return 0;
	}

	png_set_write_fn(png_ptr, out, png_mem_write, png_mem_flush);
	png_set_IHDR(png_ptr, info_ptr, (png_uint_32)w, (png_uint_32)h, 8,
		PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
		PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
	png_write_info(png_ptr, info_ptr);

	png_bytep *rows = (png_bytep *)malloc((size_t)h * sizeof(png_bytep));
	for (int y = 0; y < h; y++) {
		rows[y] = (png_bytep)(rgba + (size_t)y * (size_t)w * 4);
	}
	png_write_image(png_ptr, rows);
	png_write_end(png_ptr, NULL);
	free(rows);
	png_destroy_write_struct(&png_ptr, &info_ptr);
	return 1;
}

static uint8_t *decode_png_rgba(const uint8_t *data, size_t size, int *out_w, int *out_h) {
	MemBuf mb;
	mb.data = (uint8_t *)data;
	mb.size = size;
	mb.cap = size;
	mb.pos = 0;

	png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (!png_ptr) return NULL;
	png_infop info_ptr = png_create_info_struct(png_ptr);
	if (!info_ptr) {
		png_destroy_read_struct(&png_ptr, NULL, NULL);
		return NULL;
	}
	if (setjmp(png_jmpbuf(png_ptr))) {
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		return NULL;
	}

	png_set_read_fn(png_ptr, &mb, png_mem_read);
	png_read_info(png_ptr, info_ptr);

	int w = (int)png_get_image_width(png_ptr, info_ptr);
	int h = (int)png_get_image_height(png_ptr, info_ptr);
	*out_w = w;
	*out_h = h;

	uint8_t *rgba = (uint8_t *)malloc((size_t)w * (size_t)h * 4);
	png_bytep *rows = (png_bytep *)malloc((size_t)h * sizeof(png_bytep));
	for (int y = 0; y < h; y++) {
		rows[y] = rgba + (size_t)y * (size_t)w * 4;
	}
	png_read_image(png_ptr, rows);
	png_read_end(png_ptr, NULL);
	free(rows);
	png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
	return rgba;
}

int main(void) {
	const int W = 64;
	const int H = 48;
	const size_t nbytes = (size_t)W * (size_t)H * 4;
	uint8_t *orig = (uint8_t *)malloc(nbytes);

	for (int y = 0; y < H; y++) {
		for (int x = 0; x < W; x++) {
			size_t idx = ((size_t)y * (size_t)W + (size_t)x) * 4;
			orig[idx + 0] = (uint8_t)((x * 4) & 255);
			orig[idx + 1] = (uint8_t)((y * 5) & 255);
			orig[idx + 2] = (uint8_t)(((x ^ y) * 7) & 255);
			orig[idx + 3] = (uint8_t)(128 + ((x + y) & 127));
		}
	}

	/* 1. RGBA -> PNG */
	MemBuf png1;
	if (!encode_png_rgba(orig, W, H, &png1)) {
		printf("FAIL: encode_png_rgba #1\n");
		return 1;
	}

	/* 2. PNG -> RGBA */
	int w1 = 0, h1 = 0;
	uint8_t *from_png1 = decode_png_rgba(png1.data, png1.size, &w1, &h1);
	if (!from_png1 || w1 != W || h1 != H || memcmp(orig, from_png1, nbytes) != 0) {
		printf("FAIL: decode_png_rgba #1 mismatch (%dx%d)\n", w1, h1);
		return 2;
	}

	/* 3. RGBA (from PNG) -> Lossless WebP */
	uint8_t *webp1 = NULL;
	size_t webp1_size = WebPEncodeLosslessRGBA(from_png1, W, H, W * 4, &webp1);
	if (webp1_size == 0 || !webp1) {
		printf("FAIL: WebPEncodeLosslessRGBA\n");
		return 3;
	}

	/* 4. Lossless WebP -> RGBA */
	int w2 = 0, h2 = 0;
	uint8_t *from_webp1 = WebPDecodeRGBA(webp1, webp1_size, &w2, &h2);
	if (!from_webp1 || w2 != W || h2 != H || memcmp(orig, from_webp1, nbytes) != 0) {
		printf("FAIL: WebPDecodeRGBA lossless mismatch (%dx%d)\n", w2, h2);
		return 4;
	}

	/* 5. RGBA (from WebP) -> PNG #2 -> RGBA */
	MemBuf png2;
	if (!encode_png_rgba(from_webp1, W, H, &png2)) {
		printf("FAIL: encode_png_rgba #2\n");
		return 5;
	}
	int w3 = 0, h3 = 0;
	uint8_t *from_png2 = decode_png_rgba(png2.data, png2.size, &w3, &h3);
	if (!from_png2 || w3 != W || h3 != H || memcmp(orig, from_png2, nbytes) != 0) {
		printf("FAIL: decode_png_rgba #2 mismatch (%dx%d)\n", w3, h3);
		return 6;
	}

	/* 6. Also exercise lossy WebP encode + decode */
	uint8_t *webp_lossy = NULL;
	size_t webp_lossy_size = WebPEncodeRGBA(from_png2, W, H, W * 4, 90.0f, &webp_lossy);
	if (webp_lossy_size == 0 || !webp_lossy) {
		printf("FAIL: WebPEncodeRGBA lossy\n");
		return 7;
	}
	int w4 = 0, h4 = 0;
	uint8_t *from_lossy = WebPDecodeRGBA(webp_lossy, webp_lossy_size, &w4, &h4);
	if (!from_lossy || w4 != W || h4 != H) {
		printf("FAIL: WebPDecodeRGBA lossy (%dx%d)\n", w4, h4);
		return 8;
	}
	long diff_sum = 0;
	for (size_t i = 0; i < nbytes; i++) {
		int d = (int)orig[i] - (int)from_lossy[i];
		if (d < 0) d = -d;
		diff_sum += d;
	}
	double mae = (double)diff_sum / (double)nbytes;
	if (mae > 10.0) {
		printf("FAIL: lossy MAE too high: %.2f\n", mae);
		return 9;
	}

	printf("PNG <-> WebP round-trip OK (%dx%d RGBA, %zu bytes raw):\n", W, H, nbytes);
	printf("  libpng %s | libwebp enc=0x%06x dec=0x%06x\n",
		PNG_LIBPNG_VER_STRING, WebPGetEncoderVersion(), WebPGetDecoderVersion());
	printf("  PNG#1=%zu B -> WebP(lossless)=%zu B -> PNG#2=%zu B (pixel-exact=1)\n",
		png1.size, webp1_size, png2.size);
	printf("  WebP(lossy q=90)=%zu B (MAE=%.2f)\n", webp_lossy_size, mae);

	free(orig);
	free(png1.data);
	free(from_png1);
	WebPFree(webp1);
	WebPFree(from_webp1);
	free(png2.data);
	free(from_png2);
	WebPFree(webp_lossy);
	WebPFree(from_lossy);
	return 0;
}
