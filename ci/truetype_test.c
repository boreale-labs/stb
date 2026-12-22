// What Aurore changes in stb_truetype.h (PATCHES.md), on the two fonts of ci/fonts:
// the kerning of a GPOS table, and of a `kern` one; glyphs damaged in every byte, in a
// buffer of the font's exact size, so that a read past the end is one the address
// sanitizer reports; and the streaming mode, which must draw what the memory mode does.
//
//   cc -fsanitize=address,undefined ci/truetype_test.c ci/truetype_stream.c -lm
//   ./a.out ci/fonts/kern-gpos.ttf ci/fonts/kern-table.ttf
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../stb_truetype.h"

// ci/truetype_stream.c: the same, reading the font from its file.
int stream_kern(const char *path, int a, int b);
int stream_draw(const char *path, int codepoint, unsigned char *out, int size);

#define SIZE 64
static int failures;

static void check(int ok, const char *what)
{
    printf("%s: %s\n", ok ? "ok" : "FAILED", what);
    if (!ok) failures++;
}

static unsigned char *load(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    unsigned char *data;
    long n;
    if (!f) { perror(path); exit(2); }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    rewind(f);
    data = (unsigned char *) malloc((size_t) n);
    if (n <= 0 || !data || fread(data, 1, (size_t) n, f) != (size_t) n) { fprintf(stderr, "%s: not read\n", path); exit(2); }
    fclose(f);
    *size = (size_t) n;
    return data;
}

static stbtt_fontinfo open_font(const unsigned char *data)
{
    stbtt_fontinfo font;
    if (!stbtt_InitFont(&font, data, 0)) { fprintf(stderr, "the font does not open\n"); exit(2); }
    return font;
}

static int draw(const stbtt_fontinfo *font, int codepoint, unsigned char *out)
{
    float scale = stbtt_ScaleForPixelHeight(font, SIZE);
    int i, ink = 0;
    memset(out, 0, SIZE * SIZE);
    stbtt_MakeCodepointBitmap(font, out, SIZE, SIZE, SIZE, scale, scale, codepoint);
    for (i = 0; i < SIZE * SIZE; i++) ink += out[i] != 0;
    return ink;
}

static void test_kerning(const char *gpos_path, const char *kern_path)
{
    size_t size;
    unsigned char *data = load(gpos_path, &size);
    stbtt_fontinfo font = open_font(data);
    check(font.gpos != 0 && font.kern == 0, "the first font kerns by GPOS alone");
    check(stbtt_GetCodepointKernAdvance(&font, 'A', 'V') == -80, "GPOS, a pair of glyphs");
    check(stbtt_GetCodepointKernAdvance(&font, 'V', 'A') == -60, "GPOS, a pair of classes");
    check(stbtt_GetCodepointKernAdvance(&font, 'A', 'A') == 0, "GPOS, no pair");
    free(data);

    data = load(kern_path, &size);
    font = open_font(data);
    check(font.gpos == 0 && font.kern != 0, "the second font kerns by its kern table alone");
    check(stbtt_GetCodepointKernAdvance(&font, 'A', 'V') == -70, "kern table, a pair");
    check(stbtt_GetCodepointKernAdvance(&font, 'V', 'A') == 0, "kern table, no pair");
    free(data);
}

static void test_damaged_glyph(const char *path)
{
    static const unsigned char values[] = { 0x00, 0x01, 0x7f, 0x80, 0xff };
    static unsigned char out[SIZE * SIZE];
    size_t size, at;
    unsigned char *data = load(path, &size);
    stbtt_fontinfo font = open_font(data);
    int glyph = stbtt_FindGlyphIndex(&font, 'V');
    int start = stbtt__GetGlyfOffset(&font, glyph), end = stbtt__GetGlyfEnd(&font, glyph);
    stbtt_vertex *shape = NULL;
    unsigned v;

    check(start > 0 && (size_t) end == size, "V is the last thing in the file");
    check(draw(&font, 'V', out) > 0, "V is drawn when it is sound");

    // More contours than the glyph has bytes for, then more instructions.
    data[start] = 0x7f;
    data[start + 1] = 0xff;
    check(stbtt_GetGlyphShape(&font, glyph, &shape) == 0, "too many contours: no shape");
    stbtt_FreeShape(&font, shape);
    data[start] = 0;
    data[start + 1] = 1;
    data[start + 12] = data[start + 13] = 0xff;
    shape = NULL;
    check(stbtt_GetGlyphShape(&font, glyph, &shape) == 0, "too many instructions: no shape");
    stbtt_FreeShape(&font, shape);
    free(data);

    // Every byte of the glyph after its box, one at a time. Nothing to compare: the
    // sanitizers stop the test on a bad read. Only the outline is read, as a damaged
    // one may be any size.
    data = load(path, &size);
    font = open_font(data);
    for (at = (size_t) start; at < size; at++) {
        unsigned char sound = data[at];
        if (at >= (size_t) start + 2 && at < (size_t) start + 10) continue;
        // A negative count of contours makes another kind of glyph, a composite.
        for (v = 0; v < sizeof values; v++) {
            data[at] = values[v];
            if (at == (size_t) start && values[v] >= 0x80) continue;
            shape = NULL;
            stbtt_GetGlyphShape(&font, glyph, &shape);
            stbtt_FreeShape(&font, shape);
        }
        data[at] = sound;
    }
    check(1, "V damaged in each of its bytes: no read past its end");
    free(data);
}

static void test_stream(const char *path)
{
    static const int codepoints[] = { 'A', 'V', 0xC1, '?' };
    static unsigned char memory[SIZE * SIZE], stream[SIZE * SIZE];
    size_t size;
    unsigned i;
    unsigned char *data = load(path, &size);
    stbtt_fontinfo font = open_font(data);
    for (i = 0; i < sizeof codepoints / sizeof *codepoints; i++) {
        char what[64];
        int ink = draw(&font, codepoints[i], memory);
        snprintf(what, sizeof what, "U+%04X, streamed: same picture", (unsigned) codepoints[i]);
        check(stream_draw(path, codepoints[i], stream, SIZE) && ink > 0 && !memcmp(memory, stream, sizeof memory), what);
    }
    check(stream_kern(path, 'A', 'V') == stbtt_GetCodepointKernAdvance(&font, 'A', 'V'), "A V, streamed: same kerning");
    free(data);
}

int main(int argc, char **argv)
{
    if (argc != 3) { fprintf(stderr, "usage: %s kern-gpos.ttf kern-table.ttf\n", argv[0]); return 2; }
    test_kerning(argv[1], argv[2]);
    test_damaged_glyph(argv[1]);
    test_stream(argv[1]);
    test_stream(argv[2]);
    printf("%d failed\n", failures);
    return failures != 0;
}
