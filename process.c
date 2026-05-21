
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The RGB values of a pixel. */
struct Pixel {
    int red;
    int green;
    int blue;
};

/* an image loaded from a file. */
struct Image {
    int width;
    int height;
    struct Pixel *data; /* length = width * height */
};

static inline int clamp_int(int v, int lo, int hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline struct Pixel get_pixel(const struct Image *img, int x, int y)
{
    return img->data[y * img->width + x];
}

static inline void set_pixel(struct Image *img, int x, int y, struct Pixel p)
{
    img->data[y * img->width + x] = p;
}

static int cmp_ints(const void *a, const void *b)
{
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

static int median_of_neighbourhood(const struct Image *img, int x, int y, int channel)
{
    /* channel: 0=red, 1=green, 2=blue */
    int vals[9];
    int n = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int xx = x + dx;
            int yy = y + dy;
            if (xx < 0 || xx >= img->width || yy < 0 || yy >= img->height) {
                continue;
            }
            struct Pixel p = get_pixel(img, xx, yy);
            if (channel == 0) vals[n++] = p.red;
            else if (channel == 1) vals[n++] = p.green;
            else vals[n++] = p.blue;
        }
    }

    qsort(vals, (size_t)n, sizeof(int), cmp_ints);
    return vals[n / 2];
}

/* free a struct image */
void free_image(struct Image *img)
{
    if (img == NULL) return;
    free(img->data);
    free(img);
}

/* opens and reads an image file, returning a pointer to a new struct Image.
 * on error, prints an error message and returns NULL. */
struct Image *load_image(const char *filename)
{
    /* open the file for reading */
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        fprintf(stderr, "File %s could not be opened.\n", filename);
        return NULL;
    }

    /* allocate the Image object, and read the image from the file */
    struct Image *img = calloc(1, sizeof(*img));
    if (img == NULL) {
        fclose(f);
        fprintf(stderr, "Out of memory.\n");
        return NULL;
    }

    char magic[16];
    if (fscanf(f, "%15s", magic) != 1) {
        free_image(img);
        fclose(f);
        return NULL;
    }
    if (strcmp(magic, "HQDEC") != 0) {
        fprintf(stderr, "Unsupported format (expected HQDEC).\n");
        free_image(img);
        fclose(f);
        return NULL;
    }

    int nvalues = 0;
    if (fscanf(f, "%d %d %d", &img->width, &img->height, &nvalues) != 3) {
        free_image(img);
        fclose(f);
        return NULL;
    }
    if (img->width <= 0 || img->height <= 0) {
        fprintf(stderr, "Invalid image dimensions.\n");
        free_image(img);
        fclose(f);
        return NULL;
    }
    if (nvalues != 3) {
        fprintf(stderr, "Invalid nvalues (expected 3).\n");
        free_image(img);
        fclose(f);
        return NULL;
    }

    size_t npix = (size_t)img->width * (size_t)img->height;
    img->data = malloc(npix * sizeof(struct Pixel));
    if (img->data == NULL) {
        fprintf(stderr, "Out of memory.\n");
        free_image(img);
        fclose(f);
        return NULL;
    }

    for (size_t i = 0; i < npix; i++) {
        int r, g, b;
        if (fscanf(f, "%d %d %d", &r, &g, &b) != 3) {
            free_image(img);
            fclose(f);
            return NULL;
        }
        img->data[i].red = clamp_int(r, 0, 255);
        img->data[i].green = clamp_int(g, 0, 255);
        img->data[i].blue = clamp_int(b, 0, 255);
    }

    /* close the file */
    fclose(f);
    return img;
}

/* write img to file filename. Return true on success, false on error. */
bool save_image(const struct Image *img, const char *filename)
{
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        fprintf(stderr, "File %s could not be opened for writing.\n", filename);
        return false;
    }

    fprintf(f, "HQDEC\n%d %d 3\n", img->width, img->height);

    size_t npix = (size_t)img->width * (size_t)img->height;
    for (size_t i = 0; i < npix; i++) {
        int r = clamp_int(img->data[i].red, 0, 255);
        int g = clamp_int(img->data[i].green, 0, 255);
        int b = clamp_int(img->data[i].blue, 0, 255);
        fprintf(f, "%d %d %d\n", r, g, b);
    }

    fclose(f);
    return true;
}

/* allocate a new struct Image and copy an existing struct Image's contents
 * into it. On error, returns NULL. */
struct Image *copy_image(const struct Image *source)
{
    if (source == NULL) return NULL;

    struct Image *dst = calloc(1, sizeof(*dst));
    if (dst == NULL) return NULL;

    dst->width = source->width;
    dst->height = source->height;

    size_t npix = (size_t)dst->width * (size_t)dst->height;
    dst->data = malloc(npix * sizeof(struct Pixel));
    if (dst->data == NULL) {
        free(dst);
        return NULL;
    }
    memcpy(dst->data, source->data, npix * sizeof(struct Pixel));
    return dst;
}

/* perform your first task.
 * returns a new struct Image containing the result, or NULL on error. */
/* task MEDIAN: apply a 3x3 median filter. Returns a new image. */
struct Image *apply_MEDIAN(const struct Image *source)
{
    if (source == NULL) return NULL;

    struct Image *out = copy_image(source);
    if (out == NULL) return NULL;

    for (int y = 0; y < source->height; y++) {
        for (int x = 0; x < source->width; x++) {
            struct Pixel p;
            p.red = median_of_neighbourhood(source, x, y, 0);
            p.green = median_of_neighbourhood(source, x, y, 1);
            p.blue = median_of_neighbourhood(source, x, y, 2);
            set_pixel(out, x, y, p);
        }
    }

    return out;
}

/* perform your second task.
 * returns true on success, or false on error. */
/* task COMP: compare two images (same dimensions), print report to stdout. */
bool apply_COMP(const struct Image *reference, const struct Image *img)
{
    if (reference == NULL || img == NULL) return false;
    if (reference->width != img->width || reference->height != img->height) {
        fprintf(stderr, "COMP requires images of the same dimensions.\n");
        return false;
    }

    size_t total = (size_t)img->width * (size_t)img->height;
    size_t same = 0;
    for (size_t i = 0; i < total; i++) {
        const struct Pixel a = reference->data[i];
        const struct Pixel b = img->data[i];
        if (a.red == b.red && a.green == b.green && a.blue == b.blue) {
            same++;
        }
    }
    size_t diff = total - same;
    int same_pct = (total == 0) ? 0 : (int)((same * 100) / total);
    int diff_pct = (total == 0) ? 0 : (int)((diff * 100) / total);

    printf("Identical pixels: %zu (%d%%)\n", same, same_pct);
    printf("Different pixels: %zu (%d%%)\n", diff, diff_pct);
    printf("Total pixels: %zu\n", total);
    return true;
}

int main(int argc, char *argv[])
{
    /* heck command-line arguments */
    /* For COMP, we take an extra reference image at the start:
     *   ./process reference.image input.image output.image
     */
    if (argc != 4) {
        fprintf(stderr, "Usage: process REFERENCEFILE INPUTFILE OUTPUTFILE\n");
        return 1;
    }

    /* load the reference image (for COMP) */
    struct Image *ref_img = load_image(argv[1]);
    if (ref_img == NULL) {
        return 1;
    }

    /* load the input image */
    struct Image *in_img = load_image(argv[2]);
    if (in_img == NULL) {
        free_image(ref_img);
        return 1;
    }

    /* apply the first process to the input image */
    struct Image *out_img = apply_MEDIAN(in_img);
    if (out_img == NULL) {
        fprintf(stderr, "First process failed.\n");
        free_image(ref_img);
        free_image(in_img);
        return 1;
    }

    /* apply the second process to the output of the first process */
    if (!apply_COMP(ref_img, out_img)) {
        fprintf(stderr, "COMP failed.\n");
        free_image(ref_img);
        free_image(in_img);
        free_image(out_img);
        return 1;
    }

    if (!save_image(out_img, argv[3])) {
        fprintf(stderr, "Saving image to %s failed.\n", argv[3]);
        free_image(ref_img);
        free_image(in_img);
        free_image(out_img);
        return 1;
    }

    free_image(ref_img);
    free_image(in_img);
    free_image(out_img);
    return 0;
}
