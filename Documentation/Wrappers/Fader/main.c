#include "bridge.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    demo_fader *fader = demo_open();
    uint8_t *pixels = malloc(demo_bytes());
    bool ok = fader && pixels && demo_paint(fader, pixels, demo_bytes());
    if (ok) ok = fwrite(pixels, 1, demo_bytes(), stdout) == demo_bytes();
    if (ok) ok = demo_step(fader, true, 0.1) && demo_paint(fader, pixels, demo_bytes());
    if (ok) {
        fprintf(stderr, "%.0f%%\n", 100 * demo_level(fader));
        ok = fwrite(pixels, 1, demo_bytes(), stdout) == demo_bytes();
    }
    free(pixels);
    demo_close(fader);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
