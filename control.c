#include "control.h"

static const int8_t W[NUM_SENSORS] = {-20, -10, 0, 10, 20};

int8_t line_error(uint8_t sensors, uint8_t *found)
{
    int16_t sum = 0;
    uint8_t n = 0, i;
    for (i = 0; i < NUM_SENSORS; i++) {
        if (sensors & (1 << i)) { sum += W[i]; n++; }
    }
    if (n == 0) { *found = 0; return 0; }
    *found = 1;
    return (int8_t)(sum / n);
}

void ctrl_init(ctrl_t *c)
{
    c->last_err = 0;
    c->last_side = 1;
    c->seen_err = 0;
    c->lost_ticks = 0;
}

void ctrl_step(ctrl_t *c, uint8_t sensors, int16_t *left, int16_t *right)
{
    uint8_t found;
    int16_t e = line_error(sensors, &found);
    int16_t corr, base, ae, l, r;

    if (found) {
        c->lost_ticks = 0;
        c->seen_err = (int8_t)e;
        if (e > 0) c->last_side = 1;
        else if (e < 0) c->last_side = -1;

        corr = KP * e + KD * (e - c->last_err);
        c->last_err = e;

        ae = (e < 0) ? -e : e;                 /* slow down in corners */
        base = BASE_SPEED - SLOW_K * ae;
        if (base < MIN_SPEED) base = MIN_SPEED;

        l = base + corr;                       /* line on the right -> left wheel faster */
        r = base - corr;
    } else {
        if (c->lost_ticks < 255) c->lost_ticks++;
        c->last_err = 0;
        ae = (c->seen_err < 0) ? -c->seen_err : c->seen_err;
        if (ae < CORNER_ERR && c->lost_ticks <= GAP_TICKS) {
            /* line vanished while centered: a gap, keep going straight */
            l = BASE_SPEED;
            r = BASE_SPEED;
        } else if (c->last_side > 0) {         /* corner or really lost: pivot toward the last seen side */
            l = 255; r = 0;
        } else {
            l = 0;   r = 255;
        }
    }

    if (l < 0)   l = 0;
    if (l > 255) l = 255;
    if (r < 0)   r = 0;
    if (r > 255) r = 255;
    *left = l;
    *right = r;
}
