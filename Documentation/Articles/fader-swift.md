Use a main-actor object to serialize the fader’s input and painting. Its initializer can fail. The caller gets a Data snapshot and never manages the opaque [C handle](#fader-c).

### In your app · main.swift

```swift
{{Fader/main.swift}}
```

### Implementation · Fader.swift

```swift
{{Fader/Fader.swift}}
```

In [Xcode](#integration), add Fader.swift and import "bridge.h" in the target’s Objective-C bridging header. Use a Swift toolchain supporting isolated deinitializers. Keep the instance in the controller and pass true for the up key or false for the down key to `step(up:at:)`. Only present a successful paint. The buffer pointer never escapes the closure. Releasing the last reference closes the view.
