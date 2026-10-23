/* prog_071 - Sparse matrices in COO and CSR form (WYEM7U)
 * Builds a sparse matrix from unsorted coordinate triplets (duplicates
 * summed), converts COO -> CSR, transposes CSR -> CSR (counting sort by
 * column), multiplies CSR x vector and CSR x CSR (Gustavson's algorithm),
 * and solves the 2D Poisson equation on a grid with conjugate gradients,
 * comparing memory use and work against a dense representation. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    int row, col;
    double val;
} Triplet;

typedef struct {
    int rows, cols, nnz;
    int *row_ptr;      /* size rows + 1 */
    int *col_idx;      /* size nnz */
    double *val;       /* size nnz */
} Csr;

static int cmp_triplet(const void *a, const void *b) {
    const Triplet *x = a, *y = b;
    if (x->row != y->row) return x->row - y->row;
    return x->col - y->col;
}

static void csr_alloc(Csr *m, int rows, int cols, int nnz) {
    m->rows = rows;
    m->cols = cols;
    m->nnz = nnz;
    m->row_ptr = calloc(rows + 1, sizeof(int));
    m->col_idx = malloc((nnz > 0 ? nnz : 1) * sizeof(int));
    m->val = malloc((nnz > 0 ? nnz : 1) * sizeof(double));
}

static void csr_free(Csr *m) {
    free(m->row_ptr);
    free(m->col_idx);
    free(m->val);
}

/* sorts a copy of the triplets, merges duplicates and drops explicit zeros */
static Csr coo_to_csr(const Triplet *in, int n, int rows, int cols) {
    Triplet *t = malloc(n * sizeof(Triplet));
    memcpy(t, in, n * sizeof(Triplet));
    qsort(t, n, sizeof(Triplet), cmp_triplet);
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (m > 0 && t[m - 1].row == t[i].row && t[m - 1].col == t[i].col) t[m - 1].val += t[i].val;
        else t[m++] = t[i];
    }
    int k = 0;
    for (int i = 0; i < m; i++)
        if (t[i].val != 0.0) t[k++] = t[i];
    Csr c;
    csr_alloc(&c, rows, cols, k);
    for (int i = 0; i < k; i++) {
        c.row_ptr[t[i].row + 1]++;
        c.col_idx[i] = t[i].col;
        c.val[i] = t[i].val;
    }
    for (int r = 0; r < rows; r++) c.row_ptr[r + 1] += c.row_ptr[r];
    free(t);
    return c;
}

static Csr csr_transpose(const Csr *a) {
    Csr t;
    csr_alloc(&t, a->cols, a->rows, a->nnz);
    for (int i = 0; i < a->nnz; i++) t.row_ptr[a->col_idx[i] + 1]++;
    for (int c = 0; c < a->cols; c++) t.row_ptr[c + 1] += t.row_ptr[c];
    int *next = malloc(a->cols * sizeof(int));
    memcpy(next, t.row_ptr, a->cols * sizeof(int));
    for (int r = 0; r < a->rows; r++)
        for (int p = a->row_ptr[r]; p < a->row_ptr[r + 1]; p++) {
            int dst = next[a->col_idx[p]]++;
            t.col_idx[dst] = r;
            t.val[dst] = a->val[p];
        }
    free(next);
    return t;
}

static void csr_matvec(const Csr *a, const double *x, double *y) {
    for (int r = 0; r < a->rows; r++) {
        double s = 0;
        for (int p = a->row_ptr[r]; p < a->row_ptr[r + 1]; p++) s += a->val[p] * x[a->col_idx[p]];
        y[r] = s;
    }
}

/* Gustavson: row r of C accumulates scaled rows of B selected by the entries of row r of A */
static Csr csr_matmul(const Csr *a, const Csr *b) {
    double *acc = calloc(b->cols, sizeof(double));
    int *mark = malloc(b->cols * sizeof(int));
    int *cols = malloc(b->cols * sizeof(int));
    for (int j = 0; j < b->cols; j++) mark[j] = -1;
    int cap = a->nnz + b->nnz + 16, nnz = 0;
    Csr c;
    csr_alloc(&c, a->rows, b->cols, cap);
    for (int r = 0; r < a->rows; r++) {
        int nc = 0;
        for (int p = a->row_ptr[r]; p < a->row_ptr[r + 1]; p++) {
            int k = a->col_idx[p];
            for (int q = b->row_ptr[k]; q < b->row_ptr[k + 1]; q++) {
                int j = b->col_idx[q];
                if (mark[j] != r) {
                    mark[j] = r;
                    cols[nc++] = j;
                    acc[j] = 0;
                }
                acc[j] += a->val[p] * b->val[q];
            }
        }
        /* insertion sort the touched columns so rows stay ordered */
        for (int i = 1; i < nc; i++) {
            int v = cols[i], j = i - 1;
            while (j >= 0 && cols[j] > v) {
                cols[j + 1] = cols[j];
                j--;
            }
            cols[j + 1] = v;
        }
        if (nnz + nc > cap) {
            cap = 2 * (nnz + nc);
            c.col_idx = realloc(c.col_idx, cap * sizeof(int));
            c.val = realloc(c.val, cap * sizeof(double));
        }
        for (int i = 0; i < nc; i++) {
            c.col_idx[nnz] = cols[i];
            c.val[nnz++] = acc[cols[i]];
        }
        c.row_ptr[r + 1] = nnz;
    }
    c.nnz = nnz;
    free(acc);
    free(mark);
    free(cols);
    return c;
}

static void csr_print_dense(const char *name, const Csr *a) {
    printf("%s (%dx%d, nnz %d)\n", name, a->rows, a->cols, a->nnz);
    for (int r = 0; r < a->rows; r++) {
        printf("   ");
        int p = a->row_ptr[r];
        for (int c = 0; c < a->cols; c++) {
            if (p < a->row_ptr[r + 1] && a->col_idx[p] == c) printf(" %6.1f", a->val[p++]);
            else printf("      .");
        }
        printf("\n");
    }
}

/* 5-point Laplacian on an n x n interior grid (Dirichlet boundary) */
static Csr poisson_matrix(int n) {
    int N = n * n, k = 0;
    Triplet *t = malloc(5 * N * sizeof(Triplet));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            int r = i * n + j;
            t[k++] = (Triplet){r, r, 4.0};
            if (i > 0) t[k++] = (Triplet){r, r - n, -1.0};
            if (i < n - 1) t[k++] = (Triplet){r, r + n, -1.0};
            if (j > 0) t[k++] = (Triplet){r, r - 1, -1.0};
            if (j < n - 1) t[k++] = (Triplet){r, r + 1, -1.0};
        }
    Csr a = coo_to_csr(t, k, N, N);
    free(t);
    return a;
}

static double dot(const double *a, const double *b, int n) {
    double s = 0;
    for (int i = 0; i < n; i++) s += a[i] * b[i];
    return s;
}

static int conjugate_gradient(const Csr *a, const double *b, double *x, double tol, double *res) {
    int n = a->rows;
    double *r = malloc(n * sizeof(double)), *p = malloc(n * sizeof(double)), *ap = malloc(n * sizeof(double));
    memset(x, 0, n * sizeof(double));
    memcpy(r, b, n * sizeof(double));
    memcpy(p, r, n * sizeof(double));
    double rr = dot(r, r, n), bnorm = sqrt(dot(b, b, n));
    int it = 0;
    while (sqrt(rr) > tol * bnorm && it < 10 * n) {
        csr_matvec(a, p, ap);
        double alpha = rr / dot(p, ap, n);
        for (int i = 0; i < n; i++) {
            x[i] += alpha * p[i];
            r[i] -= alpha * ap[i];
        }
        double rr_new = dot(r, r, n);
        for (int i = 0; i < n; i++) p[i] = r[i] + rr_new / rr * p[i];
        rr = rr_new;
        it++;
    }
    *res = sqrt(rr) / bnorm;
    free(r);
    free(p);
    free(ap);
    return it;
}

int main(void) {
    printf("Sparse matrices [%s]\n", NEPTUN);
    Triplet t[] = {{0, 0, 2}, {2, 3, 1}, {1, 1, 3}, {0, 4, 5}, {3, 0, -1}, {2, 3, 4}, {4, 4, 7},
                   {1, 2, -2}, {3, 3, 6}, {4, 1, 1}, {0, 0, 1}, {2, 2, 0}, {3, 0, 1}, {1, 4, 2}};
    Csr a = coo_to_csr(t, 14, 5, 5);
    csr_print_dense("A from 14 triplets (duplicates summed, zeros and cancellations dropped)", &a);
    printf("  row_ptr:");
    for (int r = 0; r <= a.rows; r++) printf(" %d", a.row_ptr[r]);
    printf("\n");
    Csr at = csr_transpose(&a);
    csr_print_dense("A^T", &at);
    double x[5] = {1, 2, 3, 4, 5}, y[5];
    csr_matvec(&a, x, y);
    printf("A * [1 2 3 4 5] =");
    for (int i = 0; i < 5; i++) printf(" %.1f", y[i]);
    printf("\n");
    Csr ata = csr_matmul(&at, &a);
    csr_print_dense("A^T A (symmetric)", &ata);
    Csr atat = csr_transpose(&ata);
    int sym = atat.nnz == ata.nnz;
    for (int i = 0; sym && i < ata.nnz; i++)
        if (atat.col_idx[i] != ata.col_idx[i] || fabs(atat.val[i] - ata.val[i]) > 1e-12) sym = 0;
    printf("  symmetry check: %s\n", sym ? "passed" : "FAILED");

    int sizes[] = {8, 16, 32, 48};
    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        Csr L = poisson_matrix(n);
        int N = n * n;
        double *b = malloc(N * sizeof(double)), *u = malloc(N * sizeof(double));
        for (int i = 0; i < N; i++) b[i] = 1.0 / ((n + 1.0) * (n + 1.0));   /* f = 1, h^2 scaling */
        double res;
        int it = conjugate_gradient(&L, b, u, 1e-10, &res);
        double centre = u[(n / 2) * n + n / 2];
        long csr_bytes = (long)(N + 1) * 4 + (long)L.nnz * 12;
        long dense_bytes = (long)N * N * 8;
        printf("Poisson %2dx%-2d: N=%4d nnz=%5d  CG iterations %3d residual %.1e  u(centre)=%.6f  memory CSR %ld B "
               "vs dense %ld B\n", n, n, N, L.nnz, it, res, centre, csr_bytes, dense_bytes);
        free(b);
        free(u);
        csr_free(&L);
    }
    printf("  (u(centre) tends to 0.07367, the continuum value for -lap u = 1 on the unit square)\n");
    csr_free(&a);
    csr_free(&at);
    csr_free(&ata);
    csr_free(&atat);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
