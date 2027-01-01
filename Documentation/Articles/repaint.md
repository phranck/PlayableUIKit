A moving cap and a changing clock both change the screen. The cap can travel with the same image. The clock stays in place but needs new digits. Distinguishing those cases saves work on every frame.

### Decide which image to keep

Use the view and part name as the cache key. The array index can change when a focus ring appears. Store the picture number, dimensions and display scale alongside the image.

- **Same picture, new position.** Move the existing layer. On a shared canvas, redraw both the old and new bounds so the cap leaves no trail.
- **New picture, same size.** Paint into a second buffer. A clock advancing from 12:34 to 12:35 might change only its last digit.
- **New size or scale.** Allocate a matching buffer and paint at the new resolution. Discard the old pixel comparison.
- **Part disappeared.** Remove its layer or restore what lay behind its previous bounds.

### Paint one part safely

The caller supplies a part from the current update and frees the returned buffer after use. Each side can measure up to 4096 points. At four pixels per point that becomes 16384 pixels, so check the allocation even for valid dimensions.

```c
#include <stdlib.h>
#include <ui/view.h>

uint8_t *paint_part(const ui_view *view, const ui_part *part, float scale)
{
    if (part->picture == UI_PICTURE_NONE) return NULL;
    const int columns = ui_pixels_of(part->place.w, scale);
    const int rows = ui_pixels_of(part->place.h, scale);
    if (!columns || !rows) return NULL;

    uint8_t *pixels = calloc((size_t)columns * rows, UI_PIXEL_BYTES);
    if (!pixels || !ui_view_paint(view, part->name, scale, pixels)) {
        free(pixels);
        return NULL;
    }
    return pixels;
}
```

### Copy only what changed

The result is premultiplied BGRA with tightly packed rows. With two equally sized buffers, call `ui_pixels_changed` to find the smallest rectangle covering the differences. An empty rectangle means you can skip the upload. A null previous buffer selects the entire image.

The comparison costs a second buffer and happens after painting. It pays off when copying pixels is expensive. On a shared canvas translate the changed rectangle from image pixels into surface coordinates, restore the background and composite every overlapping part from back to front. Otherwise translucent edges accumulate over the old image.

See [pixel dimensions](#c-geometry_8h) and [painting and comparison](#c-view_8h).
