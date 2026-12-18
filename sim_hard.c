/* sim_hard.c - closed-loop test on a DIFFICULT track.
 * Track: sharp 90-degree corners, a chicane (S-bend), a gap in the line, a hairpin.
 * Build:  gcc -O2 -Wall -I. sim_hard.c control.c -o sim_hard.exe -lm
 * Run:    sim_hard.exe     -> prints a report, writes track.csv and path_hard.csv */
#include <stdio.h>
#include <math.h>
#include "control.h"

#define PI      3.14159265358979
#define DT      0.01          /* 10 ms loop, same as the firmware      */
#define VMAX    0.60          /* m/s at duty 255                       */
#define TRACK_W 0.15          /* wheel base (m)                        */
#define AHEAD   0.08          /* sensor bar distance in front (m)      */
#define PITCH   0.02          /* sensor spacing (m)                    */
#define HALF_LN 0.012         /* half line width (m)                   */
#ifndef START_Y
#define START_Y  0.02
#endif
#ifndef START_TH
#define START_TH 0.0
#endif
#define MAXPTS  4000
#define MAX_STEPS 6000        /* 60 s                                  */
#define DERAIL_STEPS 120      /* line lost this long (1.2 s) = derailed */
#define ON_TRACK 0.05         /* farther than 5 cm from the line = off track */

/* ---------------- track builder (turtle style) ---------------- */
static double tx[MAXPTS], ty[MAXPTS]; static char tgap[MAXPTS]; static int nt = 0;
static double hx = 0, hy = 0, hth = 0;

static void add(int gap) { tx[nt] = hx; ty[nt] = hy; tgap[nt] = (char)gap; nt++; }
static void fwd(double d, int gap)               /* straight piece */
{
    int i, n = (int)ceil(d / 0.005);
    for (i = 0; i < n; i++) { hx += cos(hth) * d / n; hy += sin(hth) * d / n; add(gap); }
}
static void arc(double deg, double r)            /* + = left, - = right */
{
    double a = deg * PI / 180.0;
    int i, n = (int)ceil(fabs(r * a) / 0.005);
    for (i = 0; i < n; i++) {
        double ds = fabs(r * a) / n;
        hx += cos(hth) * ds; hy += sin(hth) * ds; hth += a / n; add(0);
    }
}
static void corner(double deg) { hth += deg * PI / 180.0; }   /* sharp turn on the spot */

static void build_track(void)
{
    add(0);
    fwd(0.50, 0);
    arc(90, 0.12);              /* tight left bend          */
    fwd(0.40, 0);
    corner(-90);                /* SHARP right-angle corner */
    fwd(0.40, 0);
    arc(-60, 0.25);             /* chicane: right, left, right */
    arc(120, 0.25);
    arc(-60, 0.25);
    fwd(0.20, 0);
    fwd(0.10, 1);               /* 10 cm GAP: no line here  */
    fwd(0.15, 0);
    arc(180, 0.15);             /* hairpin                  */
    fwd(0.90, 0);
    corner(-90);                /* second SHARP corner      */
    fwd(0.30, 0);
}

static double dist_to_track(double px, double py, int *idx)
{
    double best = 1e9; int i;
    for (i = 0; i < nt; i++) {
        double dx, dy, d;
        if (tgap[i]) continue;                    /* gap: line is missing */
        dx = px - tx[i]; dy = py - ty[i]; d = dx * dx + dy * dy;
        if (d < best) { best = d; if (idx) *idx = i; }
    }
    return sqrt(best);
}

/* ---------------- simulation ---------------- */
int main(void)
{
    double x, y, th, max_dev = 0; int step, lost_run = 0, max_lost_run = 0, lost_total = 0;
    int progress = 0, finished = 0, derailed = 0, off_steps = 0, i;
    ctrl_t c; FILE *fp;

    build_track();
    fp = fopen("track.csv", "w");
    fprintf(fp, "x,y,gap\n");
    for (i = 0; i < nt; i++) fprintf(fp, "%.4f,%.4f,%d\n", tx[i], ty[i], tgap[i]);
    fclose(fp);

    x = 0; y = START_Y; th = START_TH;                      /* start 2 cm off the line */
    ctrl_init(&c);
    fp = fopen("path_hard.csv", "w");
    fprintf(fp, "t,x,y,sensors,left,right\n");

    for (step = 0; step < MAX_STEPS; step++) {
        uint8_t s = 0; int16_t l, r; double vl, vr, d; int idx = 0;

        for (i = 0; i < NUM_SENSORS; i++) {
            double off = (i - 2) * PITCH;
            double sx = x + AHEAD * cos(th) + off * sin(th);
            double sy = y + AHEAD * sin(th) - off * cos(th);
            if (dist_to_track(sx, sy, NULL) < HALF_LN) s |= (1 << i);
        }
        if (!s) { lost_run++; lost_total++; if (lost_run > max_lost_run) max_lost_run = lost_run; }
        else lost_run = 0;
        if (lost_run > DERAIL_STEPS) { derailed = 1; break; }

        ctrl_step(&c, s, &l, &r);
        vl = l / 255.0 * VMAX; vr = r / 255.0 * VMAX;
        x  += (vl + vr) / 2 * cos(th) * DT;
        y  += (vl + vr) / 2 * sin(th) * DT;
        th += (vr - vl) / TRACK_W * DT;

        d = dist_to_track(x, y, &idx);
        if (d > max_dev && d < 1e8) max_dev = d;
        if (d > ON_TRACK) off_steps++;
        else if (idx > progress && idx < progress + 30) progress = idx;   /* only continuous progress counts */
        fprintf(fp, "%.2f,%.4f,%.4f,%d,%d,%d\n", step * DT, x, y, s, l, r);

        if (progress > nt - 8) { finished = 1; break; }
    }
    fclose(fp);

    printf("track length       : %.2f m (%d points)\n", nt * 0.005, nt);
    printf("progress           : %.0f %%\n", 100.0 * progress / (nt - 1));
    printf("time               : %.2f s\n", step * DT);
    printf("max dist to line   : %.1f cm\n", max_dev * 100);
    printf("steps off track    : %d (farther than 5 cm)\n", off_steps);
    printf("longest line loss  : %d steps (%.2f s)\n", max_lost_run, max_lost_run * DT);
    printf("total steps lost   : %d\n", lost_total);
    printf("result             : %s\n", finished ? "FINISHED" : derailed ? "DERAILED" : "TIMEOUT / STUCK");
    return finished ? 0 : 1;
}
