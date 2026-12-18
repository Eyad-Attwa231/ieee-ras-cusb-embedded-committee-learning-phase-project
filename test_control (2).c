/* test_control.c - starter unit tests for control.c / control.h
 *
 * Build and run from the repository root (PowerShell):
 *   gcc -O2 -Wall -I. test_control.c control.c -o test_control.exe -lm
 *   .\test_control.exe
 *
 * These tests check behaviour that EVERY correct line follower must have,
 * so they do not depend on your gains. Keep them, then add your own tests
 * in the "YOUR TESTS" section. Exit code 0 = all passed, 1 = a test failed.
 */
#include <stdio.h>
#include <stdint.h>
#include "control.h"

#if NUM_SENSORS != 5
#error "These tests assume 5 sensors"
#endif

static int checks = 0, failures = 0;

#define CHECK(cond, msg) do { checks++; if (!(cond)) { failures++; \
    printf("    FAIL (line %d): %s\n", __LINE__, msg); } } while (0)

/* Sensor patterns, written PA4..PA0 (right ... left), 1 = line seen */
#define P_CENTER  0x04u   /* 00100 */
#define P_RIGHT1  0x08u   /* 01000 */
#define P_RIGHT2  0x10u   /* 10000 */
#define P_LEFT1   0x02u   /* 00010 */
#define P_LEFT2   0x01u   /* 00001 */
#define P_NONE    0x00u   /* 00000: no sensor sees the line */

/* Swap left and right: 00001 <-> 10000, 01100 <-> 00110, ... */
static uint8_t mirror(uint8_t p)
{
    uint8_t m = 0, i;
    for (i = 0; i < 5; i++)
        if (p & (1u << i)) m |= (uint8_t)(1u << (4 - i));
    return m;
}

/* Run n control steps with the same sensor pattern; return the last outputs */
static void run(ctrl_t *c, uint8_t sensors, int n, int16_t *l, int16_t *r)
{
    int i;
    for (i = 0; i < n; i++) ctrl_step(c, sensors, l, r);
}

static int in_range(int16_t v) { return v >= 0 && v <= 255; }

/* ------------------------------------------------------------------ */
static void test_line_error(void)
{
    uint8_t found = 0, p;
    int ok_found = 1, ok_mirror = 1;

    CHECK(line_error(P_CENTER, &found) == 0, "centered line must give error 0");
    CHECK(found == 1, "centered line must be reported as found");

    CHECK(line_error(P_LEFT2, &found) < 0, "far-left line: error must be negative");
    CHECK(line_error(P_RIGHT2, &found) > 0, "far-right line: error must be positive");

    /* the further to the right the line is, the bigger the error */
    CHECK(line_error(P_LEFT2, &found) < line_error(P_LEFT1, &found),
          "error must grow from left to center");
    CHECK(line_error(P_LEFT1, &found) < line_error(P_CENTER, &found),
          "error must grow from left to center");
    CHECK(line_error(P_CENTER, &found) < line_error(P_RIGHT1, &found),
          "error must grow from center to right");
    CHECK(line_error(P_RIGHT1, &found) < line_error(P_RIGHT2, &found),
          "error must grow from center to right");

    line_error(P_NONE, &found);
    CHECK(found == 0, "found must be 0 when no sensor sees the line");

    /* every other pattern: found = 1, and its mirror gives the opposite error */
    for (p = 1; p < 32; p++) {
        uint8_t fa = 0, fb = 0;
        int8_t a = line_error(p, &fa);
        int8_t b = line_error(mirror(p), &fb);
        if (fa != 1 || fb != 1) ok_found = 0;
        if (a != (int8_t)(-b)) ok_mirror = 0;
    }
    CHECK(ok_found, "found must be 1 whenever a sensor sees the line");
    CHECK(ok_mirror, "mirrored patterns must give opposite errors");
}

/* ------------------------------------------------------------------ */
static void test_steering(void)
{
    ctrl_t c;
    int16_t l = 0, r = 0, l1, r1, l2, r2;
    uint8_t p;
    int ok = 1;

    ctrl_init(&c); run(&c, P_CENTER, 5, &l, &r);
    CHECK(l == r, "centered line: both wheels get the same duty");
    CHECK(l > 0, "centered line: the car must drive forward");

    ctrl_init(&c); run(&c, P_RIGHT1, 5, &l, &r);
    CHECK(l > r, "line right: the left wheel must be faster");
    ctrl_init(&c); run(&c, P_RIGHT2, 5, &l, &r);
    CHECK(l > r, "line far right: the left wheel must be faster");
    ctrl_init(&c); run(&c, P_LEFT1, 5, &l, &r);
    CHECK(r > l, "line left: the right wheel must be faster");
    ctrl_init(&c); run(&c, P_LEFT2, 5, &l, &r);
    CHECK(r > l, "line far left: the right wheel must be faster");

    /* the further away the line, the stronger the turn */
    ctrl_init(&c); run(&c, P_RIGHT1, 5, &l1, &r1);
    ctrl_init(&c); run(&c, P_RIGHT2, 5, &l2, &r2);
    CHECK((l2 - r2) >= (l1 - r1), "a farther line must turn at least as hard");

    /* mirrored sensors give mirrored wheels */
    for (p = 1; p < 32; p++) {
        ctrl_init(&c); run(&c, p, 5, &l1, &r1);
        ctrl_init(&c); run(&c, mirror(p), 5, &l2, &r2);
        if (l1 != r2 || r1 != l2) ok = 0;
    }
    CHECK(ok, "mirrored sensor patterns must give mirrored wheel duties");
}

/* ------------------------------------------------------------------ */
static void test_output_limits(void)
{
    ctrl_t c;
    int16_t l, r;
    uint32_t seed = 12345u;
    int i, ok = 1;

    ctrl_init(&c);
    for (i = 0; i < 5000; i++) {            /* repeatable random sensors */
        seed = seed * 1664525u + 1013904223u;
        ctrl_step(&c, (uint8_t)((seed >> 16) & 0x1Fu), &l, &r);
        if (!in_range(l) || !in_range(r)) ok = 0;
    }
    CHECK(ok, "left and right duty must always stay inside 0..255");
}

/* ------------------------------------------------------------------ */
static void test_lost_line(void)
{
    ctrl_t c;
    int16_t l = 0, r = 0;
    int16_t right_l = 0, right_r = 0, left_l = 0, left_r = 0;
    int i, ok = 1, diff;

    /* a long time without a line must still give valid duties */
    ctrl_init(&c); run(&c, P_CENTER, 3, &l, &r);
    for (i = 0; i < 300; i++) {
        ctrl_step(&c, P_NONE, &l, &r);
        if (!in_range(l) || !in_range(r)) ok = 0;
    }
    CHECK(ok, "duty must stay inside 0..255 while the line is lost");

    /* What the car does when no sensor sees the line is the team's decision:
     * over a gap it may coast straight, at a sharp corner it may turn hard
     * back toward the line, and both are correct. What is not free is the
     * side. The car must use the side the line was last seen on, so drive it
     * once with the line last seen on the right and once with the line last
     * seen on the left, and require the two lost-line outputs to differ. */
    ctrl_init(&c); run(&c, P_RIGHT2, 3, &l, &r);
    for (i = 0; i < 10; i++) ctrl_step(&c, P_NONE, &right_l, &right_r);

    ctrl_init(&c); run(&c, P_LEFT2, 3, &l, &r);
    for (i = 0; i < 10; i++) ctrl_step(&c, P_NONE, &left_l, &left_r);

    CHECK(right_l != left_l || right_r != left_r,
          "line lost: the car must use the side it was last seen on");

    /* the line comes back in the center: the car goes straight again */
    ctrl_init(&c); run(&c, P_LEFT2, 3, &l, &r);
    run(&c, P_NONE, 20, &l, &r);
    run(&c, P_CENTER, 20, &l, &r);
    diff = l - r; if (diff < 0) diff = -diff;
    CHECK(diff <= 10, "line found again: the car must go straight again");
}

/* ------------------------------------------------------------------ */
static void test_init(void)
{
    ctrl_t a, b;
    int16_t la, ra, lb, rb;

    ctrl_init(&a); run(&a, P_RIGHT2, 10, &la, &ra);    /* dirty the state ...     */
    ctrl_init(&a); ctrl_step(&a, P_RIGHT1, &la, &ra);  /* ... reset it, then step */
    ctrl_init(&b); ctrl_step(&b, P_RIGHT1, &lb, &rb);  /* fresh one, same step    */
    CHECK(la == lb && ra == rb, "ctrl_init must reset the whole state");
}

/* ==================================================================
 *                           YOUR TESTS
 * Add at least three tests of your own, and call them from main().
 * Ideas:
 *   - sharp corner: line far right, then lost -> pivot toward the right
 *   - gap in the line after being centered     -> keep going straight
 *   - your own gains: pattern 01100 turns less than pattern 10000
 *
 * Template:
 *
 * static void test_my_first_test(void)
 * {
 *     ctrl_t c;
 *     int16_t l, r;
 *     ctrl_init(&c);
 *     run(&c, 0x0Cu, 5, &l, &r);            // 01100
 *     CHECK(l > r, "slightly right: the left wheel must be faster");
 * }
 * ================================================================== */

#define RUN(fn) do { int before = failures; fn(); \
    printf("%-22s %s\n", #fn, failures == before ? "ok" : "FAILED"); } while (0)

int main(void)
{
    printf("=== test_control ===\n");
    RUN(test_line_error);
    RUN(test_steering);
    RUN(test_output_limits);
    RUN(test_lost_line);
    RUN(test_init);
    /* RUN(test_my_first_test); */

    printf("\n%d checks, %d failed\n", checks, failures);
    printf("%s\n", failures == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return failures == 0 ? 0 : 1;
}
