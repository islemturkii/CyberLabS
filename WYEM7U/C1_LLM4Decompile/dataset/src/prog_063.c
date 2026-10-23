/* prog_063 - Heat diffusion with finite differences (WYEM7U)
 * 1D rod: explicit FTCS scheme (with its stability limit r <= 1/2
 * demonstrated), implicit backward Euler and Crank-Nicolson solved with
 * the Thomas tridiagonal algorithm, all compared with the exact Fourier
 * solution. 2D plate: explicit scheme with fixed edge temperatures, a
 * steady state from Jacobi and Gauss-Seidel/SOR relaxation (iteration
 * counts), and an ASCII temperature map. */
#include <stdio.h>
#include <math.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";
static const double PI = 3.14159265358979323846;

#define NX 41

/* exact solution for u(x,0) = sin(pi x) + 0.5 sin(3 pi x), u(0)=u(1)=0, alpha = 1 */
static double exact(double x, double t) {
    return exp(-PI * PI * t) * sin(PI * x) + 0.5 * exp(-9 * PI * PI * t) * sin(3 * PI * x);
}

static void initial(double *u, int n) {
    for (int i = 0; i < n; i++) u[i] = exact((double)i / (n - 1), 0);
}

static double max_error(const double *u, int n, double t) {
    double e = 0;
    for (int i = 0; i < n; i++) {
        double d = fabs(u[i] - exact((double)i / (n - 1), t));
        if (d > e) e = d;
    }
    return e;
}

static int ftcs(double *u, int n, double r, int steps) {
    double next[NX];
    for (int s = 0; s < steps; s++) {
        next[0] = next[n - 1] = 0;
        for (int i = 1; i < n - 1; i++) next[i] = u[i] + r * (u[i - 1] - 2 * u[i] + u[i + 1]);
        memcpy(u, next, n * sizeof(double));
        if (fabs(u[n / 2]) > 1e6) return s + 1;   /* blew up */
    }
    return 0;
}

/* solves a tridiagonal system: a = sub, b = diag, c = super, d = rhs (overwritten) */
static void thomas(const double *a, const double *b, const double *c, double *d, double *x, int n) {
    double cp[NX], dp[NX];
    cp[0] = c[0] / b[0];
    dp[0] = d[0] / b[0];
    for (int i = 1; i < n; i++) {
        double m = b[i] - a[i] * cp[i - 1];
        cp[i] = c[i] / m;
        dp[i] = (d[i] - a[i] * dp[i - 1]) / m;
    }
    x[n - 1] = dp[n - 1];
    for (int i = n - 2; i >= 0; i--) x[i] = dp[i] - cp[i] * x[i + 1];
}

/* theta = 1: backward Euler, theta = 0.5: Crank-Nicolson */
static void theta_scheme(double *u, int n, double r, int steps, double theta) {
    int m = n - 2;   /* interior unknowns */
    double a[NX], b[NX], c[NX], d[NX], x[NX];
    for (int s = 0; s < steps; s++) {
        for (int i = 0; i < m; i++) {
            a[i] = -theta * r;
            b[i] = 1 + 2 * theta * r;
            c[i] = -theta * r;
            int k = i + 1;
            d[i] = u[k] + (1 - theta) * r * (u[k - 1] - 2 * u[k] + u[k + 1]);
        }
        a[0] = 0;
        c[m - 1] = 0;
        thomas(a, b, c, d, x, m);
        for (int i = 0; i < m; i++) u[i + 1] = x[i];
    }
}

static void rod_study(void) {
    double dx = 1.0 / (NX - 1);
    double t_end = 0.05;
    printf("1D rod, %d nodes, compare at t = %.2f\n", NX, t_end);
    printf("  %-16s %8s %8s %12s\n", "scheme", "r", "steps", "max error");
    double rs[] = {0.25, 0.5, 0.6};
    for (int k = 0; k < 3; k++) {
        double u[NX];
        initial(u, NX);
        double dt = rs[k] * dx * dx;
        int steps = (int)(t_end / dt + 0.5);
        int blew = ftcs(u, NX, rs[k], steps);
        if (blew) printf("  %-16s %8.2f %8d   unstable: blew up after %d steps\n", "explicit FTCS", rs[k], steps, blew);
        else if (max_error(u, NX, steps * dt) > 1.0)
            printf("  %-16s %8.2f %8d   unstable: error %.3e\n", "explicit FTCS", rs[k], steps,
                   max_error(u, NX, steps * dt));
        else printf("  %-16s %8.2f %8d %12.3e\n", "explicit FTCS", rs[k], steps, max_error(u, NX, steps * dt));
    }
    double big[] = {0.5, 2.0, 10.0};
    for (int k = 0; k < 3; k++) {
        double dt = big[k] * dx * dx;
        int steps = (int)(t_end / dt + 0.5);
        double u[NX];
        initial(u, NX);
        theta_scheme(u, NX, big[k], steps, 1.0);
        printf("  %-16s %8.2f %8d %12.3e\n", "backward Euler", big[k], steps, max_error(u, NX, steps * dt));
        initial(u, NX);
        theta_scheme(u, NX, big[k], steps, 0.5);
        printf("  %-16s %8.2f %8d %12.3e\n", "Crank-Nicolson", big[k], steps, max_error(u, NX, steps * dt));
    }
    double u[NX];
    initial(u, NX);
    theta_scheme(u, NX, 2.0, (int)(0.05 / (2.0 * dx * dx) + 0.5), 0.5);
    printf("  profile at t=0.05 (Crank-Nicolson vs exact):\n");
    for (int i = 0; i < NX; i += 8)
        printf("    x=%.2f  %.6f  %.6f\n", i * dx, u[i], exact(i * dx, 0.05));
}

#define PN 21

static void plate_boundary(double p[PN][PN]) {
    for (int i = 0; i < PN; i++) {
        p[0][i] = 100;        /* hot top edge */
        p[PN - 1][i] = 0;     /* cold bottom */
        p[i][0] = 25;         /* left */
        p[i][PN - 1] = 50;    /* right */
    }
}

static int relax(double p[PN][PN], double omega, int gauss_seidel, double tol) {
    double old[PN][PN];
    for (int it = 1; it < 100000; it++) {
        double change = 0;
        if (!gauss_seidel) memcpy(old, p, sizeof(old));
        for (int i = 1; i < PN - 1; i++)
            for (int j = 1; j < PN - 1; j++) {
                double nb = gauss_seidel ? p[i - 1][j] + p[i + 1][j] + p[i][j - 1] + p[i][j + 1]
                                         : old[i - 1][j] + old[i + 1][j] + old[i][j - 1] + old[i][j + 1];
                double target = 0.25 * nb;
                double nv = p[i][j] + omega * (target - p[i][j]);
                change = fmax(change, fabs(nv - p[i][j]));
                p[i][j] = nv;
            }
        if (change < tol) return it;
    }
    return -1;
}

static void plate_study(void) {
    double p[PN][PN];
    printf("2D plate %dx%d, edges: top 100, bottom 0, left 25, right 50\n", PN, PN);
    struct {
        const char *name;
        double omega;
        int gs;
    } methods[] = {{"jacobi", 1.0, 0}, {"gauss-seidel", 1.0, 1}, {"SOR w=1.5", 1.5, 1}, {"SOR w=1.74", 1.74, 1},
                   {"SOR w=1.95", 1.95, 1}};
    double centre = 0;
    for (int m = 0; m < 5; m++) {
        memset(p, 0, sizeof(p));
        plate_boundary(p);
        int its = relax(p, methods[m].omega, methods[m].gs, 1e-8);
        centre = p[PN / 2][PN / 2];
        printf("  %-13s iterations %5d  centre %.6f\n", methods[m].name, its, centre);
    }
    printf("  superposition check: centre of a square with edges 100,0,25,50 = mean of edges = %.6f\n",
           (100 + 0 + 25 + 50) / 4.0);
    const char *shade = " .:-=+*#%@";
    printf("  steady-state map (0..100):\n");
    for (int i = 0; i < PN; i += 2) {
        printf("    ");
        for (int j = 0; j < PN; j++) putchar(shade[(int)(p[i][j] / 100.0 * 9 + 0.5)]);
        printf("\n");
    }
    /* transient: explicit scheme from a cold plate, time to reach 90% of the steady centre */
    double q[PN][PN], nq[PN][PN];
    memset(q, 0, sizeof(q));
    plate_boundary(q);
    double r = 0.24;
    int step = 0;
    while (q[PN / 2][PN / 2] < 0.9 * centre && step < 100000) {
        memcpy(nq, q, sizeof(q));
        for (int i = 1; i < PN - 1; i++)
            for (int j = 1; j < PN - 1; j++)
                nq[i][j] = q[i][j] + r * (q[i - 1][j] + q[i + 1][j] + q[i][j - 1] + q[i][j + 1] - 4 * q[i][j]);
        memcpy(q, nq, sizeof(q));
        step++;
    }
    printf("  explicit transient (r=%.2f): centre reaches 90%% of steady value after %d steps (t = %.4f)\n", r,
           step, step * r / ((PN - 1.0) * (PN - 1.0)));
}


/* insulated ends (zero flux, ghost-node reflection): total heat must be conserved */
static void insulated_rod(void) {
    const int n = 21;
    double u[21], next[21];
    for (int i = 0; i < n; i++) u[i] = i < 7 ? 90.0 : 10.0;      /* hot left third */
    double r = 0.4;
    printf("insulated rod (zero-flux ends), hot left third, r = %.1f\n", r);
    printf("  step  left end  middle  right end  total heat (trapezoid)\n");
    for (int s = 0; s <= 2000; s++) {
        if (s % 400 == 0) {
            double total = 0.5 * (u[0] + u[n - 1]);
            for (int i = 1; i < n - 1; i++) total += u[i];
            printf("  %4d  %8.4f  %6.3f  %9.4f  %.10f\n", s, u[0], u[n / 2], u[n - 1], total / (n - 1));
        }
        for (int i = 0; i < n; i++) {
            double left = i > 0 ? u[i - 1] : u[1];          /* mirror image across the wall */
            double right = i < n - 1 ? u[i + 1] : u[n - 2];
            next[i] = u[i] + r * (left - 2 * u[i] + right);
        }
        memcpy(u, next, sizeof(u));
    }
    printf("  equilibrium is the average temperature %.4f\n", (6.5 * 90 + 13.5 * 10) / 20.0);
}

/* Crank-Nicolson is second order in space and time: halving dx (with r fixed) quarters the error */
static void convergence_order(void) {
    printf("Crank-Nicolson grid refinement at t = 0.05, r = 0.5:\n");
    int sizes[] = {6, 11, 21, 41};
    const double rr = 0.5;
    double prev = 0;
    for (int k = 0; k < 4; k++) {
        int n = sizes[k];
        double dx = 1.0 / (n - 1);
        double u[NX];
        for (int i = 0; i < n; i++) u[i] = exact(i * dx, 0);
        int steps = (int)(0.05 / (rr * dx * dx) + 0.5);
        theta_scheme(u, n, rr, steps, 0.5);
        double err = max_error(u, n, steps * rr * dx * dx);
        if (k == 0) printf("  nodes %2d  error %.4e\n", n, err);
        else printf("  nodes %2d  error %.4e  ratio %.2f\n", n, err, prev / err);
        prev = err;
    }
}

int main(void) {
    printf("Heat diffusion [%s]\n", NEPTUN);
    rod_study();
    /* von Neumann analysis: mode k is multiplied by 1 - 4 r sin^2(k dx / 2) per FTCS step */
    printf("FTCS amplification of the highest grid mode, |1 - 4r|:");
    double rvals[] = {0.25, 0.4, 0.5, 0.55, 0.6};
    for (int i = 0; i < 5; i++) {
        double g = fabs(1 - 4 * rvals[i]);
        printf(" r=%.2f:%.2f%s", rvals[i], g, g > 1 ? "(grows)" : "");
    }
    printf("\n");
    convergence_order();
    insulated_rod();
    plate_study();
    printf("done [%s]\n", NEPTUN);
    return 0;
}
