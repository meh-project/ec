#!/bin/sh
set -e
EC="${EC:-./ec}"
ZDIR="test-suite/zlib"
PDIR="test-suite/libpng"
WDIR="test-suite/libwebp"
WCFG="test-suite/webp_cfg"
OUT="/tmp/ec_png_webp_suite"
mkdir -p "$OUT/zlib" "$OUT/png" "$OUT/webp"
trap 'rm -rf "$OUT"' EXIT

ZSRCS="adler32.c compress.c crc32.c deflate.c infback.c inffast.c inflate.c inftrees.c trees.c uncompr.c zutil.c"
for f in $ZSRCS; do
	"$EC" $ECFLAGS -c -I"$ZDIR" -o "$OUT/zlib/${f%.c}.o" "$ZDIR/$f"
done

PSRCS="png.c pngerror.c pngget.c pngmem.c pngpread.c pngread.c pngrio.c pngrtran.c pngrutil.c pngset.c pngtrans.c pngwio.c pngwrite.c pngwtran.c pngwutil.c"
for f in $PSRCS; do
	"$EC" $ECFLAGS -c -DPNG_ARM_NEON_OPT=0 -I"$PDIR" -I"$ZDIR" -o "$OUT/png/${f%.c}.o" "$PDIR/$f"
done

WSRCS="
$WDIR/src/dec/alpha_dec.c
$WDIR/src/dec/buffer_dec.c
$WDIR/src/dec/frame_dec.c
$WDIR/src/dec/idec_dec.c
$WDIR/src/dec/io_dec.c
$WDIR/src/dec/quant_dec.c
$WDIR/src/dec/tree_dec.c
$WDIR/src/dec/vp8_dec.c
$WDIR/src/dec/vp8l_dec.c
$WDIR/src/dec/webp_dec.c
$WDIR/src/enc/alpha_enc.c
$WDIR/src/enc/analysis_enc.c
$WDIR/src/enc/backward_references_cost_enc.c
$WDIR/src/enc/backward_references_enc.c
$WDIR/src/enc/config_enc.c
$WDIR/src/enc/cost_enc.c
$WDIR/src/enc/filter_enc.c
$WDIR/src/enc/frame_enc.c
$WDIR/src/enc/histogram_enc.c
$WDIR/src/enc/iterator_enc.c
$WDIR/src/enc/near_lossless_enc.c
$WDIR/src/enc/picture_csp_enc.c
$WDIR/src/enc/picture_enc.c
$WDIR/src/enc/picture_psnr_enc.c
$WDIR/src/enc/picture_rescale_enc.c
$WDIR/src/enc/picture_tools_enc.c
$WDIR/src/enc/predictor_enc.c
$WDIR/src/enc/quant_enc.c
$WDIR/src/enc/syntax_enc.c
$WDIR/src/enc/token_enc.c
$WDIR/src/enc/tree_enc.c
$WDIR/src/enc/vp8l_enc.c
$WDIR/src/enc/webp_enc.c
$WDIR/src/utils/bit_reader_utils.c
$WDIR/src/utils/bit_writer_utils.c
$WDIR/src/utils/color_cache_utils.c
$WDIR/src/utils/filters_utils.c
$WDIR/src/utils/huffman_encode_utils.c
$WDIR/src/utils/huffman_utils.c
$WDIR/src/utils/palette.c
$WDIR/src/utils/quant_levels_dec_utils.c
$WDIR/src/utils/quant_levels_utils.c
$WDIR/src/utils/random_utils.c
$WDIR/src/utils/rescaler_utils.c
$WDIR/src/utils/thread_utils.c
$WDIR/src/utils/utils.c
$WDIR/src/dsp/alpha_processing.c
$WDIR/src/dsp/cost.c
$WDIR/src/dsp/cpu.c
$WDIR/src/dsp/dec.c
$WDIR/src/dsp/dec_clip_tables.c
$WDIR/src/dsp/enc.c
$WDIR/src/dsp/filters.c
$WDIR/src/dsp/lossless.c
$WDIR/src/dsp/lossless_enc.c
$WDIR/src/dsp/rescaler.c
$WDIR/src/dsp/ssim.c
$WDIR/src/dsp/upsampling.c
$WDIR/src/dsp/yuv.c
$WDIR/sharpyuv/sharpyuv.c
$WDIR/sharpyuv/sharpyuv_cpu.c
$WDIR/sharpyuv/sharpyuv_csp.c
$WDIR/sharpyuv/sharpyuv_dsp.c
$WDIR/sharpyuv/sharpyuv_gamma.c
"
for f in $WSRCS; do
	base=$(basename "$f" .c)
	"$EC" $ECFLAGS -c -DHAVE_CONFIG_H -I"$WCFG" -I"$WDIR" -I"$WDIR/src" -o "$OUT/webp/${base}.o" "$f"
done

"$EC" $ECFLAGS -I"$PDIR" -I"$ZDIR" -I"$WDIR/src" -o "$OUT/png_webp_roundtrip" \
	test-suite/png_webp_roundtrip.c "$OUT/zlib"/*.o "$OUT/png"/*.o "$OUT/webp"/*.o
"$OUT/png_webp_roundtrip"
