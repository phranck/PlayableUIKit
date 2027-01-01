For a control that takes input and paints its own frames, see [the fader example](#fader-swift). This smaller example uses a 41 × 540 point rectangle for arithmetic only. For a real book use [the width assigned to its identifier](#host).

A view knows its size in points and the display scale. Give both to `Canvas` and it returns a zero-filled image buffer. Your view never imports a C header or calculates how many bytes to allocate.

### In your app · main.swift

```swift
{{main.swift}}
```

A 41 × 540 point canvas at 2× needs 82 × 1080 pixels. Each row has 328 bytes, so the example prints `354240 bytes`. A scale of zero returns `nil` before allocating any memory.

### Inside the wrapper · Canvas.swift

```swift
{{Canvas.swift}}
```

Only the initializer deals with [the kit’s rounding rules](#c-geometry_8h). It converts the result to Swift integers before multiplying. The caller gets a value with dimensions, row stride and storage that travel together. The buffer starts blank. See [drawing the first frame](#first-frame) for the next step.

### Add it to a project

[Link the kit](#integration), add `Sources/UIBase/include` to Header Search Paths and include `<ui/geometry.h>` in the wrapper target’s bridging header. The app only needs the Swift interface. Run the checked-in examples from the repository root on macOS with Xcode command line tools and Rust installed.

```bash
bash Documentation/Wrappers/run.sh
```
