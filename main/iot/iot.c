#include "iot.h"

static char *descriptor =
#include "descriptor.txt"
    ;

static char *state =
#include "state.txt"
    ;

char *iot_get_descriptor(void)
{
    return descriptor;
}

char *iot_get_state(void)
{
    return state;
}
