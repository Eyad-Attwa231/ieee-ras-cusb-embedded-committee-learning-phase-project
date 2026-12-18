/* control.c - line position and motor speeds for the line follower.
 *
 * This is the part of the firmware that does not touch the hardware: it
 * turns the five sensor bits into a line position, and the position into
 * two PWM duties. Everything that touches AVR registers stays in main.c,
 * so the same file builds for the ATmega32 with avr-gcc and for the PC
 * with gcc, and the unit tests and the track simulator can run it.
 *
 * The interface is the one fixed in the brief (section 2.6).
 */
#include "control.h"

/* Weight of each sensor, bit 0 = leftmost ... bit 4 = rightmost.
 * The middle sensor is on the line when the car is centred, so it weighs
 * 0, and the weights grow outwards in steps of 10. */
static const int8_t W[NUM_SENSORS] = {-20, -10, 0, 10, 20};

/* Average weight of the sensors that see the line: 0 when the line is
 * under the middle sensor, negative when it is to the left of the car,
 * positive when it is to the right. */
int8_t line_error(uint8_t sensors, uint8_t *found)
{
    int16_t sum = 0;
    uint8_t n = 0, i;

    for (i = 0; i < NUM_SENSORS; i++) {
        if (sensors & (1 << i)) {
            sum += W[i];
            n++;
        }
    }

    if (n == 0) {
        *found = 0;
        return 0;
    }

    *found = 1;
    return (int8_t)(sum / n);
}

void ctrl_init(ctrl_t *c)
{
    c->seen_err = 0;
    c->lost_ticks = 0;
}

/* One control step. It is called every 10 ms, after the sensors are read. */
void ctrl_step(ctrl_t *c, uint8_t sensors, int16_t *left, int16_t *right)
{
    uint8_t found;
    int16_t e = line_error(sensors, &found);
    int16_t corr, base, ae, l, r;

    if (found) {
        c->lost_ticks = 0;
        c->seen_err = (int8_t)e;

        /* PD. The P part pulls the car back toward the line, and the D part
         * damps the swing by looking at how much the error changed since
         * the previous step. */
        corr = KP * e + KD * (e - c->last_err);
        c->last_err = e;

        /* The further the line is from the centre, the more the car slows
         * down, so that it still has time to turn. */
        ae = (e < 0) ? -e : e;
        base = BASE_SPEED - SLOW_K * ae;
        if (base < MIN_SPEED) base = MIN_SPEED;

        /* e > 0 means the line is to the right of the car. */
        l = base - corr;
        r = base + corr;
    } else {
        /* No sensor sees the line: a gap in the line, a sharp corner, or the
         * car has left the track. */
        if (c->lost_ticks < 255) c->lost_ticks++;

        c->last_err = 0;
        ae = (c->seen_err < 0) ? -c->seen_err : c->seen_err;
        if (ae < CORNER_ERR && c->lost_ticks <= GAP_TICKS) {
            /* it vanished while we were centred, so it is a gap: coast over it */
            l = BASE_SPEED;
            r = BASE_SPEED;
        } else {
            /* a corner: turn hard to pick the line up again */
            l = 255;
            r = 0;
        }
    }

    *left = l;
    *right = r;
}
