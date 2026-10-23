/* prog_064 - Grayscale image filters on a synthetic picture (WYEM7U)
 * A 48x24 8-bit image (gradient background, a disc, a rectangle and a
 * diagonal bar) is corrupted with salt-and-pepper noise and processed:
 * box and Gaussian blur (separable), 3x3 median filter, Sobel gradient
 * magnitude, histogram equalisation, Otsu thresholding, erosion and
 * dilation, and PSNR measurements. Results are rendered as ASCII art. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define W 48
#define H 24

typedef unsigned char Img[H][W];

static const char RAMP[] = " .:-=+*#%@";

static void render(const char *title, Img im) {
    printf("%s\n", title);
    for (int y = 0; y < H; y += 2) {
        printf("  |");
        for (int x = 0; x < W; x++) putchar(RAMP[im[y][x] * 9 / 255]);
        printf("|\n");
    }
}

static int clamp255(double v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return (int)(v + 0.5);
}

static void synthesize(Img im) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            double v = 30 + 60.0 * x / (W - 1);                       /* gradient */
            double dx = (x - 12) / 2.0, dy = y - 12;
            if (dx * dx + dy * dy <= 64) v = 220;                       /* disc */
            if (x >= 26 && x <= 40 && y >= 4 && y <= 10) v = 160;       /* rectangle */
            if (abs((x - 24) - (y - 12) * 2) <= 1 && y > 13) v = 250;   /* diagonal bar */
            im[y][x] = (unsigned char)clamp255(v);
        }
}

static unsigned int noise_seed = 2468u;

static void salt_pepper(Img im, int percent) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            noise_seed = noise_seed * 1103515245u + 12345u;
            int r = (int)((noise_seed >> 16) % 100);
            if (r < percent / 2) im[y][x] = 0;
            else if (r < percent) im[y][x] = 255;
        }
}

static int px(Img im, int y, int x) {
    if (x < 0) x = 0;
    if (x >= W) x = W - 1;
    if (y < 0) y = 0;
    if (y >= H) y = H - 1;
    return im[y][x];
}

static void convolve_separable(Img in, Img out, const double *k, int radius) {
    double tmp[H][W];
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            double s = 0;
            for (int i = -radius; i <= radius; i++) s += k[i + radius] * px(in, y, x + i);
            tmp[y][x] = s;
        }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            double s = 0;
            for (int i = -radius; i <= radius; i++) {
                int yy = y + i < 0 ? 0 : (y + i >= H ? H - 1 : y + i);
                s += k[i + radius] * tmp[yy][x];
            }
            out[y][x] = (unsigned char)clamp255(s);
        }
}

static void box_blur(Img in, Img out, int radius) {
    double k[16];
    for (int i = 0; i < 2 * radius + 1; i++) k[i] = 1.0 / (2 * radius + 1);
    convolve_separable(in, out, k, radius);
}

static void gaussian_blur(Img in, Img out, double sigma) {
    int radius = (int)ceil(3 * sigma);
    double k[32], sum = 0;
    for (int i = -radius; i <= radius; i++) {
        k[i + radius] = exp(-(i * i) / (2 * sigma * sigma));
        sum += k[i + radius];
    }
    for (int i = 0; i < 2 * radius + 1; i++) k[i] /= sum;
    convolve_separable(in, out, k, radius);
}

static int cmp_uc(const void *a, const void *b) { return *(const unsigned char *)a - *(const unsigned char *)b; }

static void median3(Img in, Img out) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            unsigned char w[9];
            int n = 0;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) w[n++] = (unsigned char)px(in, y + dy, x + dx);
            qsort(w, 9, 1, cmp_uc);
            out[y][x] = w[4];
        }
}

static void sobel(Img in, Img out, int *strong) {
    static const int gx[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    static const int gy[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};
    *strong = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int sx = 0, sy = 0;
            for (int i = -1; i <= 1; i++)
                for (int j = -1; j <= 1; j++) {
                    int v = px(in, y + i, x + j);
                    sx += gx[i + 1][j + 1] * v;
                    sy += gy[i + 1][j + 1] * v;
                }
            int mag = clamp255(sqrt((double)sx * sx + (double)sy * sy) / 4);
            out[y][x] = (unsigned char)mag;
            if (mag > 60) (*strong)++;
        }
}

static void histogram(Img im, long *hist) {
    memset(hist, 0, 256 * sizeof(long));
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) hist[im[y][x]]++;
}

static void equalize(Img in, Img out) {
    long hist[256], cdf = 0, cdf_min = -1;
    int map[256];
    histogram(in, hist);
    long total = (long)W * H;
    for (int v = 0; v < 256; v++) {
        cdf += hist[v];
        if (cdf_min < 0 && cdf > 0) cdf_min = cdf;
        map[v] = (int)((double)(cdf - cdf_min) / (total - cdf_min) * 255 + 0.5);
        if (map[v] < 0) map[v] = 0;
    }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) out[y][x] = (unsigned char)map[in[y][x]];
}

/* threshold maximising between-class variance */
static int otsu(Img im) {
    long hist[256];
    histogram(im, hist);
    double total = (double)W * H, sum_all = 0;
    for (int v = 0; v < 256; v++) sum_all += v * (double)hist[v];
    double w0 = 0, sum0 = 0, best = -1;
    int best_t = 0;
    for (int t = 0; t < 256; t++) {
        w0 += hist[t];
        if (w0 == 0 || w0 == total) continue;
        sum0 += t * (double)hist[t];
        double m0 = sum0 / w0, m1 = (sum_all - sum0) / (total - w0);
        double between = w0 * (total - w0) * (m0 - m1) * (m0 - m1);
        if (between > best) {
            best = between;
            best_t = t;
        }
    }
    return best_t;
}

static void morph(Img in, Img out, int dilate) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int v = dilate ? 0 : 255;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    int p = px(in, y + dy, x + dx);
                    v = dilate ? (p > v ? p : v) : (p < v ? p : v);
                }
            out[y][x] = (unsigned char)v;
        }
}

static double psnr(Img a, Img b) {
    double mse = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) mse += (a[y][x] - b[y][x]) * (double)(a[y][x] - b[y][x]);
    mse /= W * H;
    return mse == 0 ? 99.0 : 10 * log10(255.0 * 255.0 / mse);
}

static long count_on(Img im) {
    long n = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) n += im[y][x] > 127;
    return n;
}

int main(void) {
    printf("Image filters [%s]\n", NEPTUN);
    static Img clean, noisy, out, tmp;
    synthesize(clean);
    render("original", clean);
    memcpy(noisy, clean, sizeof(Img));
    salt_pepper(noisy, 10);
    render("10% salt-and-pepper noise", noisy);
    printf("PSNR noisy vs clean: %.2f dB\n", psnr(noisy, clean));
    box_blur(noisy, out, 1);
    printf("PSNR after 3x3 box blur:     %.2f dB\n", psnr(out, clean));
    gaussian_blur(noisy, out, 1.0);
    printf("PSNR after Gaussian s=1.0:   %.2f dB\n", psnr(out, clean));
    median3(noisy, out);
    printf("PSNR after 3x3 median:       %.2f dB\n", psnr(out, clean));
    render("median filtered", out);
    int strong;
    sobel(clean, tmp, &strong);
    render("Sobel edge magnitude of the original", tmp);
    printf("strong edge pixels (>60): %d\n", strong);
    equalize(clean, tmp);
    long h1[256], h2[256];
    histogram(clean, h1);
    histogram(tmp, h2);
    int used1 = 0, used2 = 0, min2 = 255, max2 = 0;
    for (int v = 0; v < 256; v++) {
        used1 += h1[v] > 0;
        used2 += h2[v] > 0;
        if (h2[v] && v < min2) min2 = v;
        if (h2[v] && v > max2) max2 = v;
    }
    printf("equalisation: %d grey levels in, %d out, output range %d..%d\n", used1, used2, min2, max2);
    int t = otsu(clean);
    Img bin;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) bin[y][x] = clean[y][x] > t ? 255 : 0;
    printf("Otsu threshold %d -> %ld foreground pixels\n", t, count_on(bin));
    render("binary mask", bin);
    morph(bin, tmp, 0);
    printf("after erosion: %ld foreground pixels\n", count_on(tmp));
    morph(tmp, out, 1);
    printf("after opening (erode then dilate): %ld foreground pixels\n", count_on(out));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
