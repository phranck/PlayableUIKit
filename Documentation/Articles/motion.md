A remote changes the volume while nobody is touching the fader. The motor carries the cap to its new position. The host can show the entire trip with one image of the cap.

### Read the course on the host clock

Look at the cap's [course](#c-structui__course) after the update. A null course leaves the cap at its resting rectangle. A course describes a sequence of [moments](#c-structui__moment) relative to a start time. Use the same monotonic clock for updates, input and display.

Suppose a course starts at 12.000 seconds. Its first moment places the cap 30 points left of its destination. Its next moment at 0.150 seconds places it at the destination. If the first display frame arrives at 12.050, the cap has already covered one third of the distance. Draw it 20 points left of the destination. Starting from the first moment on that frame would put the picture behind the clock.

### Draw between moments

Subtract `start` from the display time. Before the start use the first moment. For a repeating course wrap elapsed time by the final moment's offset. Otherwise hold the last moment once you reach it.

Find the two moments around the elapsed time. Interpolate each field linearly. Scale about the center of the resting rectangle, rotate clockwise about that center, then translate in points. Apply the interpolated opacity when compositing. Copy the moments if your animation system needs them beyond the next update.

### Schedule the next update separately

The display clock advances a course. Meanwhile `ui_view_next` tells you when the kit needs to recalculate the view. Its result is an absolute time. Infinity lets you wait for input or state changes while the display continues any active course.

For a pointer arriving mid-flight, pass its timestamp to `ui_view_part_at`. A moving target can be far from its resting rectangle. For users who prefer less motion, set the fader's `still` flag. For direct changes without motor travel, set `by_hand`.

See [when to repaint](#repaint) and the [view API](#c-view_8h).
