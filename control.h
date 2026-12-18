/* control.h - hardware independent line-following logic.
 * Compiles for ATmega32 (avr-gcc) AND for the PC (gcc), so the exact
 * same code is tested on the host and run in Proteus. */
#ifndef CONTROL_H
#define CONTROL_H
#include <stdint.h>

#define NUM_SENSORS 5

/* Tunable values (can be overridden with -DNAME=value when compiling) */
#ifndef BASE_SPEED
#define BASE_SPEED  140     /* PWM duty (0..255) on a straight line            */
#endif
#ifndef KP
#define KP          8       /* proportional gain                               */
#endif
#ifndef KD
#define KD          10      /* derivative gain                                 */
#endif
#ifndef SLOW_K
#define SLOW_K      3       /* speed reduction per unit of |error|             */
#endif
#ifndef MIN_SPEED
#define MIN_SPEED   70      /* never slow below this duty                      */
#endif
#ifndef GAP_TICKS
#define GAP_TICKS   40      /* gap: drive straight for up to this many ticks   */
#endif
#ifndef CORNER_ERR
#define CORNER_ERR  10      /* line lost while |error| >= this = a corner      */
#endif

typedef struct {
    int16_t last_err;       /* previous error, for the D term                  */
    int8_t  last_side;      /* +1 line last seen on the right, -1 on the left  */
    int8_t  seen_err;       /* last error measured while the line was visible  */
    uint8_t lost_ticks;     /* how long the line has been missing              */
} ctrl_t;

/* sensors: bit0 = leftmost ... bit4 = rightmost, 1 = line seen.
 * returns -20..+20 (positive = line is to the RIGHT); *found = 0 if no sensor sees the line */
int8_t line_error(uint8_t sensors, uint8_t *found);

void ctrl_init(ctrl_t *c);

/* one control step: outputs left/right PWM duty 0..255 */
void ctrl_step(ctrl_t *c, uint8_t sensors, int16_t *left, int16_t *right);

#endif
