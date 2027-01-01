# Maintaining PlayableUIKit

## Releases

Versions follow Semantic Versioning. Before 1.0, bump the minor version for incompatible changes and the patch version otherwise. Never move a published tag.

1. Set `UI_VERSION` in `Sources/UIBase/include/ui/version.h`. Run `Scripts/build-web.sh` and include the generated files and badges in the pull request.
2. After main passes its checks, tag the verified commit with `v` followed by the version and push the tag.
3. From a clean checkout of that tag, run `Scripts/publish-documentation.sh --release /path/to/notes.md` with release notes outside the checkout. This creates a GitHub release. The Documentation workflow builds and publishes the reference from that tag for each stable public release.

Choose GitHub Actions as the Pages source once and allow release tags in the `github-pages` environment. Verify the domain with GitHub, then set the custom domain to `uikit.playable.at` in the public repository’s Pages settings. Point the `uikit` CNAME to `phranck.github.io` and enable HTTPS once the certificate is ready. The reference lives at the domain root.

To rebuild an existing version, run `gh workflow run documentation.yml --ref vX.Y.Z` with its tag. Only the generated site in `Pages/doc` is published.

## Local reference

Use Doxygen 1.18.0, Python 3 and Node 22 with npm. Run `Scripts/build-documentation.sh` to invoke the pinned periwinkle 0.5.0 via npx. For local generator development, override `PERIWINKLE_BIN` with an absolute CLI path. Serve `Pages/doc` at the root and open `/`. Set `DOCS_BASE_PATH=/doc/` when previewing under that path instead. The build checks every public header, declaration and internal fragment.

Run `bash Documentation/Wrappers/run.sh` on macOS with Xcode command line tools and Rust 2024 to compile and run the Objective-C, Swift and Rust snippets used in the guides.

Follow [the integration guide](Articles/integration.md) to compare the four fader programs. Update the test environment in the guides only after running the corresponding examples.

## Rules for the code

- C17 without extensions of a compiler, apart from the vectors in `kit/pixel.h`. CERT C applies, and every warning is an error.
- Every build computes the same values, so no operations are contracted, and functions of the system that differ between platforms have a replacement in `kit/exact.h`.
- Nothing exists twice. What two files need moves into a shared header, and what a page or a script needs is written from the C code by `Web/Renderer/values.c`.
- Every function, type, field, constant and variable has a description with `@brief`, every parameter a `@param` and every result a `@return`. A function that a header declares is described there and only there.
- No name has a single letter, apart from coordinates, the channels of a color and the variables of a published algorithm.
- Numbers have a name. The coordinates of a drawing stand in the drawing.
- A change of `UIBooks/rules.c` or of a random value would make books on existing shelves look different. The recorded pixels in the tests find it.

## Tests and documentation

```bash
Scripts/test.sh            # tests of the C code, plain and with sanitizers
Scripts/check.sh           # layout, descriptions and clang-tidy
Scripts/check.sh Pages     # the same, and the documentation as web pages
```

The last command writes two editions. `Pages/public` describes what a host calls, `Pages/complete` everything.

## Every component in every state

`Tests/Sample/examples.h` holds an example of each component in each of its states, up to a page of settings below an alert. The tests compare their pixels, places and values with `RECORDED_EXAMPLES` in `Tests/KitTests/recording.h`, on all three metals. A test of `Web/Tests` does the same with the build for a page.

A component that is new, or has a new state, gets its example there. A test that finds a difference prints the new line for the recording.

`Web/Examples` shows the same examples for trying out, with pointer, keys and aids:

```bash
Scripts/build-web.sh
python3 -m http.server 8231 --bind 127.0.0.1
```

The page is then at `http://127.0.0.1:8231/Web/Examples/index.html`.
