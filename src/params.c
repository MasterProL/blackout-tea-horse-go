#include "params.h"

#include <string.h>

static const Params DEFAULT_PARAMS = {
    /* city_bonus */ 3,
    /* A weights */ 10, 3, 2, 15, 100,
    /* B aggression */ 2,
    /* B weights */ 30, 20, 8, 25, 4, 100,
    /* random opening */ 4
};

Params g_params = DEFAULT_PARAMS;

int params_set(const char *name, int value)
{
    static const struct {
        const char *name;
        int *field;
    } map[] = {
        { "city_bonus", &g_params.city_bonus },
        { "a_w_area", &g_params.a_w_area },
        { "a_w_line", &g_params.a_w_line },
        { "a_w_connect", &g_params.a_w_connect },
        { "a_w_capture", &g_params.a_w_capture },
        { "a_pen_self_atari", &g_params.a_pen_self_atari },
        { "b_aggression", &g_params.b_aggression },
        { "b_w_capture", &g_params.b_w_capture },
        { "b_w_atari", &g_params.b_w_atari },
        { "b_w_pressure", &g_params.b_w_pressure },
        { "b_w_rescue", &g_params.b_w_rescue },
        { "b_w_contact", &g_params.b_w_contact },
        { "b_pen_self_atari", &g_params.b_pen_self_atari },
        { "random_opening_plies", &g_params.random_opening_plies }
    };
    size_t i;

    if (name == NULL)
        return 0;
    for (i = 0; i < sizeof map / sizeof map[0]; i++) {
        if (strcmp(name, map[i].name) == 0) {
            *map[i].field = value;
            return 1;
        }
    }
    return 0;
}

void params_reset(void)
{
    g_params = DEFAULT_PARAMS;
}
