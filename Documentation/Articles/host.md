A host keeps application state, owns pixels and delivers input. The kit decides what each part looks like. To follow the full lifecycle, start with the [runnable C fader](#fader-c) or its [Objective-C](#fader-objc), [Swift](#fader-swift) and [Rust](#fader-rust) wrappers.

### Load book assets once

Serialize calls to the book module, including asset and cover changes. Read the bundled files named by `book_asset_file` into arrays indexed by asset number. Check every load before painting. The kit copies the bytes, so release your file buffers after this helper returns, including on failure.

```c
#include <books/book.h>
#include <stdlib.h>

bool load_books(const uint8_t *const data[], const size_t size[])
{
    for (int i = 0; i < BOOK_ASSET_COUNT; ++i) {
        if (!data[i] || !book_load((book_asset)i, data[i], size[i])) return false;
    }
    return true;
}

uint8_t *paint_spine(const book_info *book, float scale)
{
    if (!book || !book->id) return NULL;
    const float width = (float)book_width(book->id);
    const float height = 540.0F;
    const int columns = ui_pixels_of(width, scale);
    const int rows = ui_pixels_of(height, scale);
    if (!columns || !rows) return NULL;
    uint8_t *pixels = calloc((size_t)columns * rows, UI_PIXEL_BYTES);
    if (!pixels || !book_paint_spine(book, width, height, scale, pixels)) {
        free(pixels);
        return NULL;
    }
    return pixels;
}
```

Pass a populated [book_info](#c-structbook__info) with a permanent identifier. A valid painting size can differ from the width assigned to that book. Use `book_width(id)` consistently for layout, allocation and painting, between 46 and 58 points. The caller owns a successful result and must call `free` after the last use. Never display a failed result.

### Keep the right pixels

After a successful update, read the parts in order. Skip painting `UI_PICTURE_NONE` but keep its input area. Repaint on a change of picture number, width, height or scale. A 1× image cannot serve a 2× display even with the same picture number. See [When to repaint](#repaint) for a checked allocation and comparison. When only placement changes, move the layer or composite the affected area again.

### Keep callbacks alive

[ui_view_open](#c-view_8h) copies the [ui_letters](#c-structui__letters) table. It borrows the object behind `host`. Hold that object until the last view using it has closed. For a standalone call hold it until the call returns. Callbacks run synchronously on the calling thread. Never reenter that view. Dispatch the outer call to the appropriate thread if the font API requires it.

An Objective-C owner can keep a strong property and pass `(__bridge void *)renderer`. In Swift, keep a strong reference and pass `Unmanaged.passUnretained(renderer).toOpaque()`. In Rust keep the renderer in a stable allocation such as a Box. In each case close the view before dropping the owner. Never keep pointers to the supplied line or coverage buffer.

### Translate list actions

The [list state](#c-structdisplay__list) uses 1 through `count` for `present` and `chosen`. Zero clears either field. Check the action name first. A zero value can mean the first line.

| Action | Meaning of the value | First line |
| --- | --- | --- |
| `DISPLAY_LIST_USED` | Index from 0 to count − 1 | Use or restore lines[0] |
| `DISPLAY_LIST_SELECTED` | Index from 0 to count − 1 | Set chosen to 1 |
| `DISPLAY_LIST_DISCARDED` | Index from 0 to count − 1 | Remove lines[0] |
| `DISPLAY_LIST_MOVED` | Decode with display_list_move_of(value) | First to third gives from = 0 and to = 2 |

Both move indices range from 0 to count − 1. Remove at `from`, then insert at the final index `to`. See [list actions](#c-list_8h).
