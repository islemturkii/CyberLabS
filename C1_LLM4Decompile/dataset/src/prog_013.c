/* prog_013 - Dense matrix algebra workbench (WYEM7U)
 * Matrix multiplication, transpose, Gauss-Jordan inversion with partial
 * pivoting, determinant, rank, linear system solving and power iteration
 * for the dominant eigenvalue, all on small fixed-size double matrices. */
#include <stdio.h>
#include <math.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define DIM 4
#define EPS 1e-9

typedef double Mat[DIM][DIM];

static void mat_print(const char *label, Mat m) {
    printf("%s\n", label);
    for (int i = 0; i < DIM; i++) {
        printf("  [");
        for (int j = 0; j < DIM; j++) printf(" %9.4f", fabs(m[i][j]) < 5e-10 ? 0.0 : m[i][j]);
        printf(" ]\n");
    }
}

static void mat_copy(Mat dst, Mat src) {
    memcpy(dst, src, sizeof(Mat));
}

static void mat_identity(Mat m) {
    for (int i = 0; i < DIM; i++)
        for (int j = 0; j < DIM; j++) m[i][j] = (i == j) ? 1.0 : 0.0;
}

static void mat_mul(Mat a, Mat b, Mat out) {
    Mat tmp;
    for (int i = 0; i < DIM; i++) {
        for (int j = 0; j < DIM; j++) {
            double s = 0.0;
            for (int k = 0; k < DIM; k++) s += a[i][k] * b[k][j];
            tmp[i][j] = s;
        }
    }
    mat_copy(out, tmp);
}

static void mat_transpose(Mat a, Mat out) {
    Mat tmp;
    for (int i = 0; i < DIM; i++)
        for (int j = 0; j < DIM; j++) tmp[j][i] = a[i][j];
    mat_copy(out, tmp);
}

static double mat_trace(Mat a) {
    double t = 0.0;
    for (int i = 0; i < DIM; i++) t += a[i][i];
    return t;
}

static double determinant(Mat a) {
    Mat m;
    mat_copy(m, a);
    double det = 1.0;
    for (int col = 0; col < DIM; col++) {
        int pivot = col;
        for (int r = col + 1; r < DIM; r++)
            if (fabs(m[r][col]) > fabs(m[pivot][col])) pivot = r;
        if (fabs(m[pivot][col]) < EPS) return 0.0;
        if (pivot != col) {
            for (int k = 0; k < DIM; k++) {
                double t = m[col][k];
                m[col][k] = m[pivot][k];
                m[pivot][k] = t;
            }
            det = -det;
        }
        det *= m[col][col];
        for (int r = col + 1; r < DIM; r++) {
            double f = m[r][col] / m[col][col];
            for (int k = col; k < DIM; k++) m[r][k] -= f * m[col][k];
        }
    }
    return det;
}

static int invert(Mat a, Mat inv) {
    double aug[DIM][2 * DIM];
    for (int i = 0; i < DIM; i++) {
        for (int j = 0; j < DIM; j++) {
            aug[i][j] = a[i][j];
            aug[i][j + DIM] = (i == j) ? 1.0 : 0.0;
        }
    }
    for (int col = 0; col < DIM; col++) {
        int pivot = col;
        for (int r = col + 1; r < DIM; r++)
            if (fabs(aug[r][col]) > fabs(aug[pivot][col])) pivot = r;
        if (fabs(aug[pivot][col]) < EPS) return 0;
        for (int k = 0; k < 2 * DIM; k++) {
            double t = aug[col][k];
            aug[col][k] = aug[pivot][k];
            aug[pivot][k] = t;
        }
        double p = aug[col][col];
        for (int k = 0; k < 2 * DIM; k++) aug[col][k] /= p;
        for (int r = 0; r < DIM; r++) {
            if (r == col) continue;
            double f = aug[r][col];
            for (int k = 0; k < 2 * DIM; k++) aug[r][k] -= f * aug[col][k];
        }
    }
    for (int i = 0; i < DIM; i++)
        for (int j = 0; j < DIM; j++) inv[i][j] = aug[i][j + DIM];
    return 1;
}

static int rank_of(Mat a) {
    Mat m;
    mat_copy(m, a);
    int rank = 0;
    int row = 0;
    for (int col = 0; col < DIM && row < DIM; col++) {
        int pivot = row;
        for (int r = row + 1; r < DIM; r++)
            if (fabs(m[r][col]) > fabs(m[pivot][col])) pivot = r;
        if (fabs(m[pivot][col]) < EPS) continue;
        for (int k = 0; k < DIM; k++) {
            double t = m[row][k];
            m[row][k] = m[pivot][k];
            m[pivot][k] = t;
        }
        for (int r = row + 1; r < DIM; r++) {
            double f = m[r][col] / m[row][col];
            for (int k = col; k < DIM; k++) m[r][k] -= f * m[row][k];
        }
        row++;
        rank++;
    }
    return rank;
}

static int solve(Mat a, const double *b, double *x) {
    Mat inv;
    if (!invert(a, inv)) return 0;
    for (int i = 0; i < DIM; i++) {
        x[i] = 0.0;
        for (int j = 0; j < DIM; j++) x[i] += inv[i][j] * b[j];
    }
    return 1;
}

static double residual(Mat a, const double *x, const double *b) {
    double worst = 0.0;
    for (int i = 0; i < DIM; i++) {
        double s = 0.0;
        for (int j = 0; j < DIM; j++) s += a[i][j] * x[j];
        if (fabs(s - b[i]) > worst) worst = fabs(s - b[i]);
    }
    return worst;
}

static double power_iteration(Mat a, double *vec, int iters) {
    double lambda = 0.0;
    for (int i = 0; i < DIM; i++) vec[i] = 1.0;
    for (int it = 0; it < iters; it++) {
        double next[DIM];
        for (int i = 0; i < DIM; i++) {
            next[i] = 0.0;
            for (int j = 0; j < DIM; j++) next[i] += a[i][j] * vec[j];
        }
        double norm = 0.0;
        for (int i = 0; i < DIM; i++) norm += next[i] * next[i];
        norm = sqrt(norm);
        for (int i = 0; i < DIM; i++) vec[i] = next[i] / norm;
        lambda = 0.0;
        for (int i = 0; i < DIM; i++) {
            double s = 0.0;
            for (int j = 0; j < DIM; j++) s += a[i][j] * vec[j];
            lambda += vec[i] * s;
        }
    }
    return lambda;
}

static int is_symmetric(Mat a) {
    for (int i = 0; i < DIM; i++)
        for (int j = i + 1; j < DIM; j++)
            if (fabs(a[i][j] - a[j][i]) > EPS) return 0;
    return 1;
}

static void mat_power(Mat a, int e, Mat out) {
    Mat result, base;
    mat_identity(result);
    mat_copy(base, a);
    while (e > 0) {
        if (e & 1) mat_mul(result, base, result);
        mat_mul(base, base, base);
        e >>= 1;
    }
    mat_copy(out, result);
}

int main(void) {
    printf("Matrix algebra workbench [%s]\n", NEPTUN);
    Mat A = {{4, 1, 2, 0}, {1, 5, 1, 1}, {2, 1, 6, 2}, {0, 1, 2, 7}};
    Mat B = {{1, 2, 0, 1}, {0, 1, 3, 0}, {2, 0, 1, 1}, {1, 1, 0, 2}};
    Mat S = {{1, 2, 3, 4}, {2, 4, 6, 8}, {1, 0, 1, 0}, {0, 1, 0, 1}};
    Mat C, T, I, P;

    mat_print("A =", A);
    mat_print("B =", B);
    mat_mul(A, B, C);
    mat_print("A x B =", C);
    mat_transpose(B, T);
    mat_print("transpose(B) =", T);
    printf("trace(A)=%.4f trace(AxB)=%.4f symmetric(A)=%d symmetric(B)=%d\n",
           mat_trace(A), mat_trace(C), is_symmetric(A), is_symmetric(B));

    printf("det(A)=%.6f det(B)=%.6f det(AxB)=%.6f\n", determinant(A), determinant(B), determinant(C));
    printf("det(A)*det(B)=%.6f\n", determinant(A) * determinant(B));
    printf("rank(A)=%d rank(S)=%d det(S)=%.6f\n", rank_of(A), rank_of(S), determinant(S));

    if (invert(A, I)) {
        mat_print("inverse(A) =", I);
        Mat check;
        mat_mul(A, I, check);
        mat_print("A x inverse(A) =", check);
    }
    printf("invert(S) succeeded: %d\n", invert(S, I));

    double b[DIM] = {7, -8, 6, 9};
    double x[DIM];
    if (solve(A, b, x)) {
        printf("solution of A x = b:");
        for (int i = 0; i < DIM; i++) printf(" %.6f", x[i]);
        printf("\nmax residual = %.2e\n", residual(A, x, b));
    }

    double v[DIM];
    double lam = power_iteration(A, v, 60);
    printf("dominant eigenvalue of A ~ %.6f, eigenvector:", lam);
    for (int i = 0; i < DIM; i++) printf(" %.4f", v[i]);
    printf("\n");

    mat_power(B, 5, P);
    mat_print("B^5 =", P);
    printf("trace(B^5)=%.1f\n", mat_trace(P));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
