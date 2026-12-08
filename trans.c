/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * trans_64 - 64x64 case.
 *
 * A and B rows are 256 bytes apart, so rows 4 apart collide in the same
 * set: a plain 8x8 block thrashes between A and B rows. Work on 8x8
 * blocks in four steps: move the top-left quadrant normally, park the
 * top-right quadrant of A inside the (still empty) bottom-left of B,
 * then swap in the bottom-left of A and finally move the last quadrant.
 * Each A line is read once and each B line written once, so the block
 * costs about one miss per line instead of one per element.
 */
static void trans_64(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k;
    int v0, v1, v2, v3, v4, v5, v6, v7;

    for (i = 0; i < 64; i += 8)
        for (j = 0; j < 64; j += 8) {
            /* Four rows of A: left half lands in B, right half is parked
               in B's bottom-left quadrant until the swap below. */
            for (k = 0; k < 4; k++) {
                v0 = A[i + k][j + 0];
                v1 = A[i + k][j + 1];
                v2 = A[i + k][j + 2];
                v3 = A[i + k][j + 3];
                v4 = A[i + k][j + 4];
                v5 = A[i + k][j + 5];
                v6 = A[i + k][j + 6];
                v7 = A[i + k][j + 7];
                B[j + 0][i + k] = v0;
                B[j + 1][i + k] = v1;
                B[j + 2][i + k] = v2;
                B[j + 3][i + k] = v3;
                B[j + 0][i + k + 4] = v4;
                B[j + 1][i + k + 4] = v5;
                B[j + 2][i + k + 4] = v6;
                B[j + 3][i + k + 4] = v7;
            }
            /* Read the parked values back, put the bottom-left quadrant
               of A in their place, and move the parked values home. */
            for (k = 0; k < 4; k++) {
                v0 = B[j + k][i + 4];
                v1 = B[j + k][i + 5];
                v2 = B[j + k][i + 6];
                v3 = B[j + k][i + 7];
                v4 = A[i + 4][j + k];
                v5 = A[i + 5][j + k];
                v6 = A[i + 6][j + k];
                v7 = A[i + 7][j + k];
                B[j + k][i + 4] = v4;
                B[j + k][i + 5] = v5;
                B[j + k][i + 6] = v6;
                B[j + k][i + 7] = v7;
                B[j + k + 4][i + 0] = v0;
                B[j + k + 4][i + 1] = v1;
                B[j + k + 4][i + 2] = v2;
                B[j + k + 4][i + 3] = v3;
            }
            /* Bottom-right quadrant. */
            for (k = 4; k < 8; k++) {
                v4 = A[i + k][j + 4];
                v5 = A[i + k][j + 5];
                v6 = A[i + k][j + 6];
                v7 = A[i + k][j + 7];
                B[j + 4][i + k] = v4;
                B[j + 5][i + k] = v5;
                B[j + 6][i + k] = v6;
                B[j + 7][i + k] = v7;
            }
        }
}

/*
 * trans_general - everything except 64x64.
 *
 * 8x8 blocks, but four rows of A are buffered in locals before any store
 * goes out. Writing straight down a column of B would evict the A row
 * that the next iteration still needs; reading the whole row first turns
 * that into one miss per A line.
 */
static void trans_general(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, i0, j0, c;

    for (i0 = 0; i0 < N; i0 += 8)
        for (j0 = 0; j0 < M; j0 += 8)
            for (i = i0; i < i0 + 8 && i < N; i += 4) {
                int v[4][8];
                int imax = N - i > 4 ? 4 : N - i;
                int jmax = M - j0 > 8 ? 8 : M - j0;

                for (c = 0; c < imax; c++)
                    for (j = 0; j < jmax; j++)
                        v[c][j] = A[i + c][j0 + j];
                for (j = 0; j < jmax; j++)
                    for (c = 0; c < imax; c++)
                        B[j0 + j][i + c] = v[c][j];
            }
}

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    if (M == 64 && N == 64)
        trans_64(M, N, A, B);
    else
        trans_general(M, N, A, B);
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
