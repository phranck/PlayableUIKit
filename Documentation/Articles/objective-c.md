For a control that takes input and paints its own frames, see [the fader example](#fader-objc). This smaller example uses a 41 × 540 point rectangle for arithmetic only. For a real book use [the width assigned to its identifier](#host).

Give `PKCanvas` a size in points and a display scale. The object owns its pixel storage. The calling code imports a single Objective-C header and can use the result like any other Foundation object.

### In your app · main.m

```objective-c
{{main.m}}
```

The canvas takes 82 × 1080 pixels at 2×. Its 1080 rows of 328 bytes account for the `354240 bytes` printed here. An unsupported scale produces `nil`.

### Public interface · PKCanvas.h

```objective-c
{{PKCanvas.h}}
```

### Implementation · PKCanvas.m

```objective-c
{{PKCanvas.m}}
```

The initializer asks [the kit](#c-geometry_8h) how to round both dimensions. It creates storage only after both calls succeed. Keep the data at its original length when filling the image so the row stride stays valid.

### Add it to a project

[Link the kit](#integration) and add `Sources/UIBase/include` to Header Search Paths for the target compiling `PKCanvas.m`. Leave the C import in that file. To run just this example from the repository root on macOS, use the Xcode command line tools.

```bash
work=$(mktemp -d)
base=Sources/UIBase
src=Documentation/Wrappers
clang -std=c17 -ffp-contract=off -I"$base/include" \
  -c "$base/geometry.c" -o "$work/geometry.o"
clang -fobjc-arc -framework Foundation -I"$base/include" \
  "$src/PKCanvas.m" "$src/main.m" "$work/geometry.o" -o "$work/spine"
"$work/spine"
```
