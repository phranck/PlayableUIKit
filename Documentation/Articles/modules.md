| Folder | Content | Names |
| --- | --- | --- |
| `Sources/UIBase` | What every interface needs: colors, shapes, gradients, shadows, pictures, text, and the exchange with a host | `ui_`, `UI_` |
| `Sources/UIBooks` | The books of the shelf | `book_`, `BOOK_` |
| `Sources/UITitles` | How a title is written on a cover: its fonts, its case and its colors. No web page needs it | `title_`, `TITLE_` |
| `Sources/UIDisplays` | The displays: their dots with everything that lights them, and their glass | `display_`, `DISPLAY_` |
| `Sources/UIControls` | What lies in the metal and can be operated, and the shades of the metal itself | `control_`, `CONTROL_` |
| `Sources/UICompounds` | Finished components that consist of others, such as a key with its lamp, its word and its tile | `compound_`, `COMPOUND_` |
| `Sources/LWBooks` | The books for Objective-C, with fonts and textures as resources, and the reading of covers | `LW` |
| `Sources/PlutoVG` | The library that fills paths, by others and unchanged | |

`Fonts`, `Letterings` and `Textures` hold what the bundled files are made of. `Fonts/Captions` is the font of the words on a player, which the host opens itself. `Web/Kit` runs the kit in a page, and `Web/Renderer` is the C code only a page needs. `Tests/KitTests` tests the C code, `Tests/LWBooksTests` the Objective-C side. `Tests/Sample` shows every component in every state.

### Which headers should I include?

Use the public headers in each module’s `include` directory. For example, include `<ui/view.h>` to manage a view and `<controls/fader.h>` to configure the motor fader. Internal headers can change between releases.

See [adding the kit](#integration) and the examples for [Objective-C](#objective-c), [Swift](#swift) and [Rust](#rust).
