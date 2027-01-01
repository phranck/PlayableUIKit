The application uses a safe Rust object. A mutable borrow serializes changes. The wrapper owns one [C handle](#fader-c), stores the entire frame in a vector and closes the view in Drop.

### In your app · main.rs

```rust
{{Fader/main.rs}}
```

### Implementation · fader.rs

```rust
{{Fader/fader.rs}}
```

### Cargo.toml

```toml
{{Fader/Cargo.toml}}
```

### Link the archive · build.rs

```rust
{{Fader/build.rs}}
```

For a new project keep these four files together. Set `FADER_LIB` to the absolute directory containing libdemo.a built for the Cargo target. Map the up and down keys to `step(true, seconds)` and `step(false, seconds)`. After a successful update present the vector from `paint()`. The raw buffer is borrowed only until the C call returns.
