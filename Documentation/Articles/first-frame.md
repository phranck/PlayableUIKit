How does a volume level of 25% become a fader on screen? The host owns the volume and the screen. The kit decides where the cap belongs, which lamps light up and how each piece looks. One update turns the volume into a list of parts.

### Give the fader a lifetime

Open one view per control and keep it for as long as that control exists. Opening a fresh view for each frame would forget a drag in progress. This helper returns a live view ready to draw. The caller closes it with `ui_view_close` when the control leaves the screen.

```c
#include <controls/fader.h>

ui_view *open_volume(control_fader *state, double now)
{
    *state = (control_fader){ .width = 180.0F, .level = 0.25F };
    ui_view *view = ui_view_open(control_fader_kind(), NULL);
    if (!ui_view_update(view, state, now)) {
        ui_view_close(view);
        return NULL;
    }
    return view;
}
```

Pass a writable state and a time in seconds from a monotonic clock. The view reads the state during the call. Keep your copy for the next change. A null result means the host has no view to display.

### Leave room around the track

The track and lamps occupy 180 by 24 points. Add `CONTROL_FADER_ROOM` on all four sides for the shadow, glow and focus ring. The resulting surface measures 204 by 48 points. At two pixels per point that is 408 by 96 pixels. Pointer coordinates still use points relative to the surface.

### Assemble the picture

Call `ui_view_parts` and walk the array from the first entry to the last. Each [part](#c-structui__part) gives you its own rectangle. Skip painting entries with `UI_PICTURE_NONE`, but keep their input information. For the others, paint by name and place each image over the preceding ones. This order lets light fall across the metal.

The array belongs to the view. Before the next update, copy the identifiers and rectangles you plan to reuse. If an update fails, the previous pictures remain available.

Continue with [dragging the fader](#fader) or go to the [view API](#c-view_8h).
