Imagine dragging the volume to 70% just as a remote control sets it to 40%. What should happen when you lift your finger? The fader gives the hand control until release. The host decides how the resulting level reaches the player.

### Follow one drag

1. Send `UI_PRESS_DOWN` at the contact point. The view remembers which part took the press.
2. Forward each `UI_PRESS_MOVED` in surface coordinates, even outside the track. The view keeps the original target. Use the level returned by the fader so the player follows its rounding.
3. If 40% arrives from the remote, update the state as usual. The cap stays under your finger.
4. Send `UI_PRESS_UP`. The fader reports 70% again. Accept this last value even if you already saw it during the drag. It supersedes the intervening 40%.

### Feed the result back

This example uses the host's local state as the volume control. In a player, also send the requested level to the audio engine inside the same branch.

```c
#include <controls/fader.h>

bool handle_volume(ui_view *view, control_fader *state,
                   const ui_press *press)
{
    const ui_action action = ui_view_press(view, press);
    if (action.name == CONTROL_FADER_MOVED) {
        state->level = action.value;
    }
    return ui_view_update(view, state, press->time);
}
```

Call the helper for every event in time order. Even an event returning `UI_ACTION_NONE` can change how a control looks. If the system interrupts the gesture, send `UI_PRESS_CANCELED` instead of manufacturing a release.

### Change the feel

By default the hand selects hundredths. The five lamps each have three brightness steps. With `snaps` enabled, dragging follows those 15 steps. If snapping turns on halfway through a drag, update the state and send a move at the current location. Otherwise a stationary finger has no new event to trigger rounding.

For a keyboard increment, send `UI_PRESS_RAISED` with `part` set to `CONTROL_FADER_AREA`. The track represents the slider for keyboard and accessibility input. The cap is the image that moves.

See [fader settings](#c-structcontrol__fader), [parts and actions](#c-fader_8h) and [motor timing](#motion).

Run the keyboard example in [C](#fader-c), [Objective-C](#fader-objc), [Swift](#fader-swift) or [Rust](#fader-rust).
