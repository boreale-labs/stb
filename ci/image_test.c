// stb_image_write.h writes a picture, stb_image.h reads it back: the same pixels through
// PNG, with and without the conversion to four channels, and close ones through JPEG. The
// two lengths that Aurore computes in size_t (PATCHES.md) are on these paths. Then the
// PNG cut short at every length must be refused or read, never read past its end.
//
//   cc -fsanitize=address,undefined ci/image_test.c -lm && ./a.out
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STB_IMAGE_IMPLEMENTATION
#include "../stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../stb_image_write.h"

#define W 61
#define H 37
static int failures;
static unsigned char file[1 << 16];
static size_t length;

static void check(int ok, const char *what)
{
    printf("%s: %s\n", ok ? "ok" : "FAILED", what);
    if (!ok) failures++;
}

static void append(void *context, void *data, int size)
{
    (void) context;
    if (length + (size_t) size > sizeof file) { fprintf(stderr, "the picture is too big\n"); exit(2); }
    memcpy(file + length, data, (size_t) size);
    length += (size_t) size;
}

int main(void)
{
    static unsigned char pixels[W * H * 3];
    unsigned char *read;
    int x, y, w, h, n, i, same = 1, worst = 0;
    size_t cut;

    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            unsigned char *p = pixels + (y * W + x) * 3;
            p[0] = (unsigned char) (x * 4);
            p[1] = (unsigned char) (y * 6);
            p[2] = (unsigned char) ((x + y) * 2);
        }

    length = 0;
    check(stbi_write_png_to_func(append, NULL, W, H, 3, pixels, W * 3) != 0, "PNG written");
    read = stbi_load_from_memory(file, (int) length, &w, &h, &n, 0);
    check(read && w == W && h == H && n == 3 && !memcmp(read, pixels, sizeof pixels), "PNG read back, same pixels");
    stbi_image_free(read);
    read = stbi_load_from_memory(file, (int) length, &w, &h, &n, 4);
    for (i = 0; read && i < W * H; i++) same &= !memcmp(read + i * 4, pixels + i * 3, 3) && read[i * 4 + 3] == 255;
    check(read && same, "PNG read back as RGBA, same pixels");
    stbi_image_free(read);
    for (cut = 0; cut < length; cut++) {
        // A buffer of the exact size: one byte too far is one the sanitizer sees.
        unsigned char *part = (unsigned char *) malloc(cut ? cut : 1);
        if (!part) return 2;
        memcpy(part, file, cut);
        stbi_image_free(stbi_load_from_memory(part, (int) cut, &w, &h, &n, 0));
        free(part);
    }
    check(1, "PNG cut short: no read past its end");

    length = 0;
    check(stbi_write_jpg_to_func(append, NULL, W, H, 3, pixels, 95) != 0, "JPEG written");
    read = stbi_load_from_memory(file, (int) length, &w, &h, &n, 0);
    for (i = 0; read && i < W * H * 3; i++) if (abs(read[i] - pixels[i]) > worst) worst = abs(read[i] - pixels[i]);
    printf("JPEG, worst difference: %d/255\n", worst);
    check(read && w == W && h == H && n == 3 && worst <= 16, "JPEG read back, close pixels");
    stbi_image_free(read);

    printf("%d failed\n", failures);
    return failures != 0;
}
