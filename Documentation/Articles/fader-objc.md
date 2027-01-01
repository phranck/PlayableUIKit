Use `PKFader` from an Objective-C controller. It owns a [fader handle](#fader-c) and returns an independent snapshot on every successful paint. Keep calls on one thread. A nil image or NO result means the caller should discard the frame.

### In your app · main.m

```objective-c
{{Fader/main.m}}
```

### Public interface · PKFader.h

```objective-c
{{Fader/PKFader.h}}
```

### Implementation · PKFader.m

```objective-c
{{Fader/PKFader.m}}
```

For [Xcode](#integration), add both PKFader files alongside the bridge and use ARC. Import only PKFader.h in the controller. Hook the arrow keys to `stepUp:atTime:` and present the next image from `paint`. The mutable bytes are borrowed only during painting. ARC releases the host, whose dealloc closes the view.
