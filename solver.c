/*
 * solver.c - Cache Lab Bonus: reverse-engineer the mystery cache.
 *
 * The cache is only observable through cache_load / cache_store, which
 * answer hit (1) or miss (0). Every probe below is built so that the answer
 * depends on one property of the cache and nothing else.
 *
 * Bit 20 is the "tag knob": b is 3..7 and s is 1..9, so the set index never
 * reaches bit 20. Addresses k << 20 therefore all land in set 0 with
 * different tags, which gives a stock of distinct lines to push into one
 * set.
 *
 * A hit never changes residency under any of the three policies, so the
 * tests below work by filling a set and then reading every line back: if
 * the set overflowed, the first missing line proves it, whether the victim
 * was chosen by LRU, FIFO or at random.
 */
#include "solver.h"

#define TAG 20
#define ALIAS(k) ((uint32_t)(k) << TAG)
#define MAX_E 16
#define TRIALS_POLICY 20

/* find_b - first offset that lands in the next block. */
static int find_b(void)
{
    int b = 0;

    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load((uint32_t)1 << b))
        b++;
    return b;
}

/*
 * overflows - load n distinct lines into set 0 and read them all back.
 * Returns 1 if at least one was pushed out, i.e. n > E.
 */
static int overflows(int n)
{
    int i;

    cache_flush();
    for (i = 0; i < n; i++)
        cache_load(ALIAS(i));
    for (i = 0; i < n; i++)
        if (!cache_load(ALIAS(i)))
            return 1;
    return 0;
}

/* find_e - the first n that does not fit gives E = n - 1. */
static int find_e(void)
{
    int n;

    for (n = 1; n <= MAX_E + 1; n++)
        if (overflows(n))
            return n - 1;
    return MAX_E;
}

/*
 * same_set - is 2^p in the same set as address 0?
 * Fill set 0 with exactly E lines, then load 2^p and read the set back.
 * A line of that set has to give way if 2^p belongs to it; if 2^p belongs
 * somewhere else, nothing in set 0 moves.
 */
static int same_set(int p, int E)
{
    uint32_t x = (uint32_t)1 << p;
    int i;

    cache_flush();
    for (i = 0; i < E; i++)
        cache_load(ALIAS(i));
    cache_load(x);
    for (i = 0; i < E; i++)
        if (!cache_load(ALIAS(i)))
            return 1;
    return 0;
}

/* find_s - index bits are b .. b+s-1; the first tag bit above them ends it. */
static int find_s(int b, int E)
{
    int p;

    for (p = 16; p >= b; p--)
        if (!same_set(p, E))
            return p - b + 1;
    return 16 - b + 1;
}

/* find_wa - a store miss either brings the block in or it does not. */
static int find_wa(void)
{
    cache_flush();
    cache_store(0);
    return cache_load(0);
}

/*
 * find_policy - cycling through E+1 distinct lines misses every time under
 * LRU and under FIFO, but a random victim sometimes survives and hits, so
 * any hit at all means RANDOM.
 */
static int find_policy(int E)
{
    int c, i, hits = 0;

    if (E == 1)
        return POLICY_LRU;

    cache_flush();
    for (c = 0; c <= TRIALS_POLICY; c++)
        for (i = 0; i <= E; i++)
            hits += cache_load(ALIAS(i));
    if (hits > 0)
        return POLICY_RANDOM;

    /*
     * Not random. Fill the set with A, B and the rest, touch A, then insert
     * one more line. LRU drops B (least recently used after the touch),
     * FIFO drops A (inserted first).
     */
    cache_flush();
    cache_load(ALIAS(0));
    cache_load(ALIAS(1));
    for (i = 2; i < E; i++)
        cache_load(ALIAS(i));
    cache_load(ALIAS(0));
    cache_load(ALIAS(E));
    return cache_load(ALIAS(0)) ? POLICY_LRU : POLICY_FIFO;
}

void solve(void)
{
    int b = find_b();
    int E = find_e();
    int s = find_s(b, E);
    int wa = find_wa();
    int policy = find_policy(E);

    report(b, s, E, policy, wa);
}
