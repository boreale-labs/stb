// The streaming mode of stb_truetype.h (STBTT_STREAM_TYPE), for ci/truetype_test.c: a
// file of its own, since the mode changes the types of the header.
#include <stdio.h>
#include <string.h>
#define STBTT_STATIC
#define STBTT_STREAM_TYPE FILE *
#define STBTT_STREAM_READ(s, x, y) do { if (fread(x, 1, y, s) != (size_t) (y)) memset(x, 0, y); } while (0);
#define STBTT_STREAM_SEEK(s, x) fseek(s, (long) (x), SEEK_SET);
#define STB_TRUETYPE_IMPLEMENTATION
#include "../stb_truetype.h"

int stream_kern(const char *path, int a, int b);
int stream_draw(const char *path, int codepoint, unsigned char *out, int size);

int stream_kern(const char *path, int a, int b)
{
    FILE *f = fopen(path, "rb");
    stbtt_fontinfo font;
    int advance = 0;
    if (!f) return 0;
    if (stbtt_InitFont(&font, f, 0)) advance = stbtt_GetCodepointKernAdvance(&font, a, b);
    fclose(f);
    return advance;
}

int stream_draw(const char *path, int codepoint, unsigned char *out, int size)
{
    FILE *f = fopen(path, "rb");
    stbtt_fontinfo font;
    int ok = 0;
    if (!f) return 0;
    memset(out, 0, (size_t) size * (size_t) size);
    if (stbtt_InitFont(&font, f, 0)) {
        float scale = stbtt_ScaleForPixelHeight(&font, (float) size);
        stbtt_MakeCodepointBitmap(&font, out, size, size, size, scale, scale, codepoint);
        ok = 1;
    }
    fclose(f);
    return ok;
}
