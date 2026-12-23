#include "display.h"
#include "signals.h"

/* Board-specific display driver is intentionally isolated behind this API. */
void display_init(void) {}

void display_render(void)
{
    /* A renderer can query normalized signals and their presentation labels. */
    (void)signal_display_label(SIGNAL_VOLTAGE); /* “Volts” */
}
