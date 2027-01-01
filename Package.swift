// swift-tools-version: 6.0
import PackageDescription

/// Rules for our own C and Objective-C. No multiplication is contracted with an addition, as in `Scripts/kit.sh`.
let strict: [CSetting] = [
    .unsafeFlags([
        "-O2", "-ffp-contract=off", "-Wall", "-Wextra", "-Werror", "-Wshadow", "-Wconversion", "-Wsign-conversion", "-Wdocumentation",
    ]),
    .define("PLUTOVG_BUILD_STATIC"),
]

/// What the modules of the kit share with each other and with no host.
let shared: [CSetting] = strict + [.headerSearchPath("../UIBase/shared")]

let package = Package(
    name: "PlayableUIKit",
    platforms: [.macOS("15.0"), .iOS("17.0")],
    products: [.library(name: "LWBooks", targets: ["LWBooks", "UIDisplays", "UIControls", "UICompounds", "UIAssemblies"])],
    targets: [
        .target(
            name: "PlutoVG",
            cSettings: [
                .define("PLUTOVG_BUILD_STATIC"),
                // With its usual 8 KB of working memory PlutoVG paints fine patterns in dozens of passes
                .define("PVG_FT_MINIMUM_POOL_SIZE", to: "65536"),
                .unsafeFlags(["-O2", "-ffp-contract=off", "-w"]),
            ]
        ),
        .target(name: "UIBase", dependencies: ["PlutoVG"], exclude: ["shared"], cSettings: shared),
        .target(name: "UIBooks", dependencies: ["UIBase"], cSettings: shared),
        .target(name: "UITitles", dependencies: ["UIBase"], cSettings: shared),
        .target(name: "UIDisplays", dependencies: ["UIBase"], cSettings: shared),
        .target(name: "UIControls", dependencies: ["UIBase"], cSettings: shared),
        .target(name: "UICompounds", dependencies: ["UIBase", "UIDisplays", "UIControls"], cSettings: shared),
        .target(name: "UIAssemblies", dependencies: ["UIBase", "UIDisplays", "UIControls", "UICompounds"], cSettings: shared),
        .target(name: "LWBooks", dependencies: ["UIBooks", "UITitles"], resources: [.copy("Assets")], cSettings: strict),
        .testTarget(name: "LWBooksTests", dependencies: ["LWBooks"], cSettings: [.unsafeFlags(["-Wall", "-Wextra", "-Werror"])]),
    ],
    cLanguageStandard: .c17
)
