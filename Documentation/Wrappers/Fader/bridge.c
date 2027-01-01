#include "bridge.h"
#include <controls/fader.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { WIDTH = 408, HEIGHT = 96, SCALE = 2 };

struct demo_fader {
    ui_view *view;
    control_fader state;
    double time;
};

void demo_close(demo_fader *fader) {
    if (fader) {
        ui_view_close(fader->view);
        free(fader);
    }
}

demo_fader *demo_open(void) {
    demo_fader *fader = calloc(1, sizeof(*fader));
    if (!fader) return NULL;
    fader->state = (control_fader){ .width = 180, .level = 0.25f, .still = true };
    fader->view = ui_view_open(control_fader_kind(), NULL);
    if (!fader->view || !ui_view_update(fader->view, &fader->state, 0)) {
        demo_close(fader);
        return NULL;
    }
    return fader;
}

float demo_level(const demo_fader *fader) {
    return fader->state.level;
}

bool demo_step(demo_fader *fader, bool raise, double seconds) {
    if (!fader || !isfinite(seconds) || seconds < fader->time) return false;
    ui_press press = { .step = raise ? UI_PRESS_RAISED : UI_PRESS_LOWERED,
                       .part = CONTROL_FADER_AREA, .time = seconds };
    ui_action action = ui_view_press(fader->view, &press);
    control_fader next = fader->state;
    if (action.name == CONTROL_FADER_MOVED) next.level = action.value;
    fader->time = seconds;
    if (!ui_view_update(fader->view, &next, seconds)) return false;
    fader->state = next;
    return true;
}

size_t demo_bytes(void) {
    return WIDTH * HEIGHT * UI_PIXEL_BYTES;
}

// Source-over for premultiplied BGRA, including the alpha channel.
static void overlay(uint8_t *frame, const uint8_t *part, int x, int y, int w, int h) {
    for (int row = 0; row < h; ++row) {
        for (int col = 0; col < w; ++col) {
            if (x + col < 0 || x + col >= WIDTH || y + row < 0 || y + row >= HEIGHT) continue;
            const uint8_t *src = part + (row * w + col) * UI_PIXEL_BYTES;
            uint8_t *dst = frame + ((y + row) * WIDTH + x + col) * UI_PIXEL_BYTES;
            for (int c = 0; c < 4; ++c) {
                dst[c] = (uint8_t)(src[c] + (dst[c] * (255 - src[3]) + 127) / 255);
            }
        }
    }
}

bool demo_paint(const demo_fader *fader, uint8_t *pixels, size_t capacity) {
    if (!fader || !pixels || capacity < demo_bytes()) return false;
    int count = 0;
    const ui_part *parts = ui_view_parts(fader->view, &count);
    if (!parts || count == 0) return false;
    memset(pixels, 0, demo_bytes());
    for (int i = 0; i < count; ++i) {
        if (parts[i].picture == UI_PICTURE_NONE) continue;
        ui_rect rect = parts[i].place;
        int w = ui_pixels_of(rect.w, SCALE);
        int h = ui_pixels_of(rect.h, SCALE);
        if (!w || !h) return false;
        uint8_t *part = calloc((size_t)w * h, UI_PIXEL_BYTES);
        if (!part || !ui_view_paint(fader->view, parts[i].name, SCALE, part)) {
            free(part);
            return false;
        }
        overlay(pixels, part, (int)lroundf(rect.x * SCALE), (int)lroundf(rect.y * SCALE), w, h);
        free(part);
    }
    return true;
}
