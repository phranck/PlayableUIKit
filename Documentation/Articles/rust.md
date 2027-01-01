For a control that takes input and paints its own frames, see [the fader example](#fader-rust). This smaller example uses a 41 × 540 point rectangle for arithmetic only. For a real book use [the width assigned to its identifier](#host).

The app uses a safe constructor and borrows pixels from the resulting canvas. The foreign declaration and the unsafe calls stay private to one module.

### In your app · main.rs

```rust
{{main.rs}}
```

The canvas has 82 pixels per row at 2×. That gives 328 bytes per row and 354240 bytes for the whole image. The canvas owns the allocation and releases it when it goes out of scope.

### Inside the wrapper · canvas.rs

```rust
{{canvas.rs}}
```

[The kit](#c-geometry_8h) validates and rounds both dimensions. The constructor returns `None` if a dimension is invalid or storage cannot be reserved. Each four-byte pixel occupies one aligned word. Borrowing a slice keeps callers from resizing the buffer independently of its width.

### Link the implementation

Keep both files in the same directory. With Rust 2024 and the Xcode command line tools, run these commands from the repository root. For a Cargo project, link the native library from the package build script.

```bash
work=$(mktemp -d)
base=Sources/UIBase
clang -std=c17 -ffp-contract=off -I"$base/include" \
  -c "$base/geometry.c" -o "$work/geometry.o"
rustc --edition 2024 Documentation/Wrappers/main.rs \
  -C link-arg="$work/geometry.o" -o "$work/spine"
"$work/spine"
```
