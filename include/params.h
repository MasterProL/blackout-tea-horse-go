#ifndef PARAMS_H
#define PARAMS_H

typedef struct {
    int city_bonus;                         /* default 3 (x10 in scoring) */
    int a_w_area, a_w_line, a_w_connect, a_w_capture, a_pen_self_atari;
    int b_aggression;                       /* multiplier, default 2, sweep {0,1,2,4} */
    int b_w_capture, b_w_atari, b_w_pressure, b_w_rescue, b_w_contact, b_pen_self_atari;
    int random_opening_plies;               /* default 4 */
} Params;

extern Params g_params;

/* Set one parameter by name ("b_aggression", ...).
 * Returns 1 if the name was recognized, 0 otherwise. */
int params_set(const char *name, int value);

/* Restore the default parameter values (used between sweep configs). */
void params_reset(void);

#endif
