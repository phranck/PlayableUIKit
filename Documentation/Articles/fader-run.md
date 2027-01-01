### Build and run

Start at the kit root with the Xcode command line tools installed. The [build script](#integration) compiles the shared C code. The runner builds just this host using the toolchain listed below. Reuse an existing output directory and skip the build step when comparing another host without changing the C sources.

```bash
out=$(mktemp -d)
src=Documentation/Wrappers/Fader
bash "$src/build.sh" "$out"
bash "$src/run.sh" "$out" {{host}}
```

The runner prints `30%` and writes `{{host}}.bgra` in the output directory. It contains two consecutive 408 × 96 premultiplied BGRA frames of 156672 bytes each. The first shows 25%. In the second the cap has moved right to 30%. To inspect both with ImageMagick, run the following in the same shell.

```bash
magick -size 408x96 -depth 8 "bgra:$out/{{host}}.bgra" -background '#555' -alpha remove -append "$out/{{host}}.png"
```

### Verified locally

Tested with the 0.1.1 development sources on Apple M4 Pro (arm64), macOS 27.4 build 26D5036l, using {{tools}}. C, Objective-C, Swift and Rust produced byte-for-byte identical output. The two positions differed at 2072 pixels. This check covers the offscreen renderer and keyboard input. Window creation and native event delivery belong to your application.
