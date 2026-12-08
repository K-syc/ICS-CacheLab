/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 *
 * Strategy: one 8-column block of C at a time, accumulated for four rows at
 * once. The four C row-slices (32 ints) stay in locals for the whole k loop,
 * so each C line is fetched and written back exactly once, and one B line
 * serves four rows of A instead of one. A row-slice of B is read once per
 * (i-block, k) and reused across the four rows.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    enum { BS = 8, BR = 4 };
    int i0, j0, k, r, jj;
    int acc[BR][BS];

    for (j0 = 0; j0 < N; j0 += BS) {
        int jmax = N - j0 > BS ? BS : N - j0;

        for (i0 = 0; i0 < N; i0 += BR) {
            int rmax = N - i0 > BR ? BR : N - i0;

            for (r = 0; r < BR; r++)
                for (jj = 0; jj < BS; jj++)
                    acc[r][jj] = 0;

            for (k = 0; k < M; k++) {
                const int *bp = &B[k][j0];

                for (r = 0; r < rmax; r++) {
                    int a = A[i0 + r][k];

                    for (jj = 0; jj < jmax; jj++)
                        acc[r][jj] += a * bp[jj];
                }
            }

            for (r = 0; r < rmax; r++)
                for (jj = 0; jj < jmax; jj++)
                    C[i0 + r][j0 + jj] = acc[r][jj];
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
