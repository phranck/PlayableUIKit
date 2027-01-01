One keyboard increment moves the volume from 25% to 30%. The program opens a real fader, paints it, sends a key event, feeds the requested value back into the state and paints again. It closes the view on every exit path.

### Host · main.c

```c
{{Fader/main.c}}
```

### Interface · bridge.h

These `demo_` functions belong to the example. All four hosts share them. Each successful open returns one owned handle. Only pass a live handle to `demo_level` and close it once. Serialize calls and use monotonic seconds.

```c
{{Fader/bridge.h}}
```

### Implementation · bridge.c

The 180 × 24 point fader has 12 points of padding on every edge. At 2× it occupies 408 × 96 pixels. The example disables motor animation and paints complete frames for clarity. It uses aligned temporary storage for each part and combines premultiplied BGRA layers from back to front. On failure discard the incomplete frame. A production host can [cache parts](#repaint) and [animate the cap](#motion).

```c
{{Fader/bridge.c}}
```

Connect an up or down key to `demo_step` with true or false. For pointer input see [Dragging a motor fader](#fader). Present each frame with 1632 bytes per row and a top-left origin.
