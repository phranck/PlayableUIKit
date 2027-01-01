//
//  LWBookPixelTests.m
//  Copyright © 2026 LAYERED. All rights reserved.
//

@import LWBooks;
@import XCTest;

#import "../../Sources/LWBooks/LWBookAssets.h"
#import "../../Sources/UIBooks/buttons.h"
#import "../Sample/sample.h"

/// Bytes behind a picture that nobody may touch.
static const size_t kGuard = 64;
@interface LWBookPixelTests : XCTestCase
@end

/// Works on the C interface, without the picture handling of the system. The recorded pixels are compared in `KitTests/test-pixels.c`.
@implementation LWBookPixelTests

- (void)setUp {
    // The renderer brings the bundled files; the library is idle again as soon as it delivers
    XCTestExpectation *loaded = [self expectationWithDescription:@"loaded"];
    [LWBookRenderer.sharedRenderer paintSpineOfBook:[LWBook new] size:CGSizeMake(8, 80) scale:1 completion:^(__unused id image, __unused CGFloat titleEnd) {
        [loaded fulfill];
    }];
    [self waitForExpectations:@[loaded] timeout:10];
    // It brings the fonts of titles only when a title needs them
    for (int asset = BOOK_ASSET_ITALIC; asset < BOOK_ASSET_EDGE_TOP; asset++) {
        NSData *data = [NSData dataWithContentsOfURL:LWBookAssetURL((book_asset)asset)];
        XCTAssertTrue(book_load((book_asset)asset, data.bytes, data.length), @"%s", book_asset_file((book_asset)asset));
    }
    sample_use_cover(300, 300);
}

/// Paints into guarded memory and returns the pixels, or nil when the library refuses.
- (NSData *)pixelsOfWidth:(float)width height:(float)height scale:(float)scale paint:(bool (^)(uint8_t *pixels))paint {
    const size_t size = (size_t)ui_pixels_of(width, scale) * (size_t)ui_pixels_of(height, scale) * UI_PIXEL_BYTES;
    NSMutableData *pixels = [NSMutableData dataWithLength:size + kGuard];
    uint8_t *bytes = pixels.mutableBytes;
    memset(bytes + size, 0xA5, kGuard);
    const bool painted = paint(bytes);
    for (size_t i = 0; i < kGuard; i++) {
        XCTAssertEqual(bytes[size + i], 0xA5, @"painted behind the picture");
    }
    pixels.length = size;
    return painted ? pixels : nil;
}

- (NSData *)spineOf:(book_info)book width:(float)width height:(float)height scale:(float)scale {
    return [self pixelsOfWidth:width height:height scale:scale paint:^(uint8_t *pixels) {
        return book_paint_spine(&book, width, height, scale, pixels);
    }];
}

- (NSData *)frontOf:(book_info)book width:(float)width height:(float)height scale:(float)scale layout:(book_layout *)layout {
    return [self pixelsOfWidth:width height:height scale:scale paint:^(uint8_t *pixels) {
        return book_paint_front(&book, width, height, scale, BOOK_BUTTON_HEIGHT, layout, pixels);
    }];
}

/// Numbers travel in shared shelves, so they never change.
- (void)testTheNumbersOfTheTitleFontsStayAsTheyAre {
    XCTAssertEqual(book_title_font(1), BOOK_ASSET_SOURCE_SERIF);
    XCTAssertEqual(book_title_font(18), BOOK_ASSET_COURIER_PRIME);
    XCTAssertEqual(book_title_font(19), BOOK_ASSET_ITALIC);
    XCTAssertEqual(book_title_font(32), BOOK_ASSET_CHUNKY);
    // Behind them a file says more than a number
    NSDictionary<NSNumber *, NSString *> *files = @{@33: @"asap-bold.ttf", @54: @"machine-mono.ttf", @80: @"worn-typewriter.ttf", @91: @"brush-script.ttf"};
    for (NSNumber *number in files) {
        XCTAssertEqualObjects(@(book_asset_file(book_title_font(number.intValue))), files[number]);
    }
    for (int number = 1; number <= BOOK_TITLE_FONTS; number++) {
        XCTAssertLessThan(book_title_font(number), BOOK_ASSET_EDGE_TOP);
    }
    for (NSNumber *number in @[@0, @-1, @(BOOK_TITLE_FONTS + 1), @INT_MAX, @INT_MIN]) {
        XCTAssertEqual(book_title_font(number.intValue), BOOK_ASSET_COUNT);
        book_info book = sample_book(8);
        book.title_font = number.intValue;
        XCTAssertEqualObjects([self spineOf:book width:58 height:560 scale:1], [self spineOf:sample_book(8) width:58 height:560 scale:1]);
    }
}

/// The front, whose words were arranged for the font of the binding, stays as it is.
- (void)testATitleFontLeavesTheFrontAlone {
    book_info book = sample_book(8);
    book.title_font = 22;
    XCTAssertEqualObjects([self frontOf:book width:403 height:560 scale:1 layout:NULL],
                          [self frontOf:sample_book(8) width:403 height:560 scale:1 layout:NULL]);
}

- (void)testLettersATitleFontLacksComeFromTheFontOfTheBinding {
    for (NSString *title in @[@"Подкаст", @"科学の時間", @"안녕하세요"]) {
        book_info usual = sample_book(8);
        usual.title = title.UTF8String;
        usual.color = 0x10222E;
        const float end = book_spine_title_end(&usual, 58, 560);
        book_info book = usual;
        book.title_font = 21; // Capitals of the same height, so the title is about as long
        XCTAssertEqualWithAccuracy(book_spine_title_end(&book, 58, 560), end, 0.12F * end, @"%@", title);
        XCTAssertGreaterThan(book_spine_title_end(&book, 58, 560), 60);
    }
}

- (void)testATitleThatWouldBeCutKeepsTheFontOfTheBinding {
    const int wide = 54; // Its narrow letters are as wide as all others, so in these titles a smaller size does not help either
    for (NSString *title in @[@"Till will, Lilli will still: ill ill till Tilli will it", @"Till will, Lilli will still: ill ill till Tilli will it, till Willi will it still"]) {
        book_info usual = sample_book(8);
        usual.title = title.UTF8String;
        usual.color = 0x10222E;
        book_info book = usual;
        book.title_font = wide;
        XCTAssertEqualObjects([self spineOf:book width:58 height:560 scale:1], [self spineOf:usual width:58 height:560 scale:1], @"%@", title);
    }
    book_info brief = sample_book(8);
    brief.title = "Insert Moin";
    book_info book = brief;
    book.title_font = wide;
    XCTAssertNotEqualObjects([self spineOf:book width:58 height:560 scale:1], [self spineOf:brief width:58 height:560 scale:1]);
}

- (void)testABindingChangesWithThePodcast {
    book_info other = sample_book(0);
    other.id = "9b024349-ccf0-5f69-a609-6b82873eab3c";
    for (int binding = 21; binding <= BOOK_BINDINGS; binding++) if (book_is_binding(binding)) {
        book_info book = sample_book(binding);
        other.binding = binding;
        XCTAssertNotEqualObjects([self spineOf:book width:58 height:560 scale:1], [self spineOf:other width:58 height:560 scale:1],
                                 @"binding %d", binding);
    }
}

- (void)testAnyTextFitsOnEveryBinding {
    NSString *longWord = [@"" stringByPaddingToLength:20000 withString:@"Donaudampfschiff" startingAtIndex:0];
    NSString *manyWords = [@"" stringByPaddingToLength:100000 withString:@"viele Wörter " startingAtIndex:0];
    const char *texts[] = {
        "", " \n\t ", longWord.UTF8String, manyWords.UTF8String,
        "\xFF\xFE\xC3", "abc\xE2\x82", "\xF0\x9F\x8E\x99\xEF\xB8\x8F \xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x92\xBB", "\xED\xA0\x80\xF7\xBF\xBF\xBF",
        "مرحبا بالعالم", "e\u0301\u0302\u0303\u0304", "\x01\x02\x7F",
    };
    for (int binding = 1; binding <= BOOK_BINDINGS; binding++) if (book_is_binding(binding)) {
        for (size_t i = 0; i < sizeof texts / sizeof *texts; i++) {
            book_info book = sample_book(binding);
            book.title = texts[i];
            book.text = texts[i];
            book.id = i % 2 ? texts[i] : book.id;
            book_layout layout = {0};
            XCTAssertNotNil([self spineOf:book width:30 height:300 scale:1], @"binding %d, text %zu", binding, i);
            XCTAssertNotNil([self frontOf:book width:403 height:560 scale:1 layout:&layout], @"binding %d, text %zu", binding, i);
            XCTAssertTrue(layout.actions.x >= 34 && layout.actions.x + layout.actions.w <= 403, @"binding %d, text %zu", binding, i);
            XCTAssertTrue(layout.actions.y >= 0 && layout.actions.y + layout.actions.h <= 560, @"binding %d, text %zu", binding, i);
            XCTAssertTrue(isfinite(layout.text_height) && layout.text_height >= 0, @"binding %d, text %zu", binding, i);
        }
    }
}

- (void)testASheetLiesBelowACompactHeadOnEveryBinding {
    for (int binding = 1; binding <= BOOK_BINDINGS; binding++) if (book_is_binding(binding)) {
        book_info book = sample_book(binding);
        book.contents = true;
        book.paper = 0xF4EFE6;
        for (NSString *text in @[@"", @"Kurz.", [@"" stringByPaddingToLength:900 withString:@"Eine lange Beschreibung. " startingAtIndex:0]]) {
            book.text = text.UTF8String;
            book_layout layout = {0};
            NSData *pixels = [self frontOf:book width:580 height:892 scale:1 layout:&layout];
            const ui_rect sheet = layout.sheet;
            XCTAssertEqual(sheet.x, 42, @"binding %d", binding);
            XCTAssertEqual(sheet.x + sheet.w, 558, @"binding %d", binding);
            XCTAssertEqual(sheet.y + sheet.h, 868, @"binding %d", binding);
            XCTAssertGreaterThanOrEqual(sheet.y, layout.actions.y + layout.actions.h + 20, @"binding %d", binding);
            XCTAssertLessThanOrEqual(layout.text.y + layout.text.h, layout.actions.y, @"binding %d", binding);
            XCTAssertGreaterThanOrEqual(layout.text.x, 34, @"binding %d", binding);
            XCTAssertLessThanOrEqual(layout.text.x + layout.text.w, layout.close.x + 1, @"binding %d", binding);
            const uint32_t *pixel = pixels.bytes;
            // Between its round corners
            for (int y = (int)sheet.y + 13; y < 855; y += 40) {
                XCTAssertEqual(pixel[y * 580 + 44], 0xFFF4EFE6, @"binding %d", binding);
                XCTAssertEqual(pixel[y * 580 + 556], 0xFFF4EFE6, @"binding %d", binding);
            }
        }
    }
}

- (void)testAFrontWithoutContentsHasNoSheet {
    book_layout layout = {0};
    [self frontOf:sample_book(4) width:580 height:892 scale:1 layout:&layout];
    XCTAssertEqual(layout.sheet.w, 0);
    XCTAssertEqual(layout.sheet.h, 0);
}

- (void)testABookWithoutItsStringsIsRefused {
    book_info books[] = {sample_book(1), sample_book(1), sample_book(1)};
    books[0].id = NULL;
    books[1].title = NULL;
    books[2].text = NULL;
    for (int i = 0; i < 3; i++) {
        XCTAssertNil([self spineOf:books[i] width:30 height:300 scale:1]);
        XCTAssertNil([self frontOf:books[i] width:403 height:560 scale:1 layout:NULL]);
    }
}

- (void)testEverySizeIsPaintedOrRefused {
    const float sizes[][2] = {{1, BOOK_BUTTON_HEIGHT}, {1, 900}, {900, BOOK_BUTTON_HEIGHT}, {35, BOOK_BUTTON_HEIGHT + 2}, {58, 892}, {134.3F, 892}, {580, 892}, {60, 84}, {2000, 60}};
    for (int binding = 1; binding <= BOOK_BINDINGS; binding++) if (book_is_binding(binding)) {
        for (size_t i = 0; i < sizeof sizes / sizeof *sizes; i++) {
            const float w = sizes[i][0], h = sizes[i][1];
            book_layout layout = {0};
            XCTAssertNotNil([self spineOf:sample_book(binding) width:w height:h scale:1], @"binding %d, %g x %g", binding, w, h);
            XCTAssertNotNil([self frontOf:sample_book(binding) width:w height:h scale:1 layout:&layout], @"binding %d, %g x %g", binding, w, h);
        }
    }
    XCTAssertNotNil([self spineOf:sample_book(1) width:1 height:1 scale:1]);
    XCTAssertNil([self frontOf:sample_book(1) width:403 height:BOOK_BUTTON_HEIGHT - 1 scale:1 layout:NULL], @"the buttons do not fit");
    const float impossible[][3] = {{0, 10, 1}, {-5, 10, 1}, {10, 5000, 1}, {10, 10, 0}, {10, 10, 5}, {NAN, 10, 1}, {10, INFINITY, 1}};
    for (size_t i = 0; i < sizeof impossible / sizeof *impossible; i++) {
        const book_info book = sample_book(1);
        uint8_t pixels[4] = {1, 2, 3, 4};
        XCTAssertFalse(book_paint_spine(&book, impossible[i][0], impossible[i][1], impossible[i][2], pixels));
        XCTAssertFalse(book_paint_front(&book, impossible[i][0], impossible[i][1], impossible[i][2], BOOK_BUTTON_HEIGHT, NULL, pixels));
        XCTAssertEqual(pixels[0], 1);
    }
}

- (void)testWornEdgesAcceptAnyOffset {
    const float offsets[] = {NAN, INFINITY, -INFINITY, FLT_MAX, -FLT_MAX};
    book_info even = sample_book(1);
    even.wear = 0;
    for (size_t i = 0; i < sizeof offsets / sizeof *offsets; i++) {
        book_info book = sample_book(1);
        book.wear = offsets[i];
        NSData *spine = [self spineOf:book width:58 height:560 scale:2];
        NSData *front = [self frontOf:book width:403 height:560 scale:2 layout:NULL];
        XCTAssertNotNil(spine);
        XCTAssertNotNil(front);
        if (!isfinite(offsets[i])) {
            XCTAssertEqualObjects(spine, [self spineOf:even width:58 height:560 scale:2], @"%g counts as 0", offsets[i]);
            XCTAssertEqualObjects(front, [self frontOf:even width:403 height:560 scale:2 layout:NULL], @"%g counts as 0", offsets[i]);
        }
    }
}

- (void)testSizesThatAreNoNumbersAreRefused {
    const float strange[] = {NAN, INFINITY, -INFINITY};
    const book_info book = sample_book(1);
    uint8_t pixels[4] = {1, 2, 3, 4};
    for (int i = 0; i < 3; i++) {
        const float s = strange[i];
        for (int place = 0; place < 3; place++) {
            const float w = place == 0 ? s : 10, h = place == 1 ? s : 60, scale = place == 2 ? s : 1;
            XCTAssertFalse(book_paint_spine(&book, w, h, scale, pixels));
            XCTAssertFalse(book_paint_front(&book, w, h, scale, BOOK_BUTTON_HEIGHT, NULL, pixels));
            XCTAssertFalse(book_paint_text(&book, w, h, scale, pixels));
        }
        XCTAssertFalse(book_paint_front(&book, 10, 60, 1, s, NULL, pixels));
    }
    XCTAssertEqual(pixels[0], 1);
}

- (void)testAMotionBetweenImpossiblePlacesIsRefused {
    const ui_rect shelf = {40, 20, 58, 560}, open = {300, 60, 403, 560};
    book_frame frames[BOOK_FRAMES] = {{.x = 7}};
    const float strange[] = {NAN, INFINITY, 0, -5};
    for (int i = 0; i < 4; i++) {
        ui_rect flat = open, low = shelf;
        flat.w = strange[i];
        low.h = strange[i];
        XCTAssertFalse(book_motion(&shelf, &flat, 1, frames));
        XCTAssertFalse(book_motion(&low, &open, 1, frames));
    }
    XCTAssertFalse(book_motion(&shelf, &open, NAN, frames));
    XCTAssertFalse(book_motion(&(ui_rect){INFINITY, 0, 58, 560}, &open, 1, frames));
    XCTAssertEqual(frames[0].x, 7, @"a refused motion leaves the frames alone");
    XCTAssertTrue(book_motion(&shelf, &open, 1, frames));
}

/// First row in which two pictures of the same width differ.
static NSUInteger FirstDifference(NSData *a, NSData *b, NSUInteger width) {
    NSUInteger at = 0;
    while (at < a.length && ((const uint8_t *)a.bytes)[at] == ((const uint8_t *)b.bytes)[at]) {
        at++;
    }
    return at / (width * 4);
}

- (void)testThePictureAlsoFillsTheAccentOfAnInitial {
    const char *titles[] = {"Übermedien", "Äquator", "Ölfilm", "École", "Ångström"};
    for (size_t i = 0; i < sizeof titles / sizeof *titles; i++) {
        book_info book = sample_book(13);
        book.title = titles[i];
        sample_use_cover(300, 300);
        NSData *covered = [self frontOf:book width:403 height:560 scale:1 layout:NULL];
        book_use_cover(NULL, 0, 0);
        NSData *bare = [self frontOf:book width:403 height:560 scale:1 layout:NULL];
        book.title = "";
        NSData *plain = [self frontOf:book width:403 height:560 scale:1 layout:NULL];
        XCTAssertLessThan(FirstDifference(covered, bare, 403), FirstDifference(covered, plain, 403) + 6, @"%s", titles[i]);
    }
}

- (void)testARowOfButtonsWithoutEnoughRoomIsReported {
    const char *labels[] = {"Anhören", "Pause", "Abonnieren", "Abonniert"};
    for (int binding = 1; binding <= BOOK_BINDINGS; binding++) if (book_is_binding(binding)) {
        for (int small = 0; small < 2; small++) {
            const float w = small ? 180 : 403;
            book_layout layout = {0};
            book_button buttons[2];
            XCTAssertNotNil([self frontOf:sample_book(binding) width:w height:small ? 250 : 560 scale:1 layout:&layout]);
            const book_row row = book_place_buttons(&layout, false, labels, 2, buttons);
            const float end = buttons[1].box.y + buttons[1].box.h;
            XCTAssertEqual(row, small ? BOOK_ROW_TOO_LARGE : BOOK_ROW_FITS, @"binding %d, width %g", binding, w);
            XCTAssertEqual(end > layout.actions.y + layout.actions.h + 0.5F, small, @"binding %d, width %g", binding, w);
            XCTAssertGreaterThanOrEqual(buttons[0].box.x, 34, @"binding %d: a row never covers the fold", binding);
        }
    }
    const book_layout low = {.actions = {40, 200, 300, BOOK_BUTTON_HEIGHT - 1}};
    book_button button;
    XCTAssertEqual(book_place_buttons(&low, false, labels, 1, &button), BOOK_ROW_TOO_LARGE);
}

- (void)testAnyCoverIsAccepted {
    const int sizes[][2] = {{1, 1}, {3000, 1}, {1, 3000}, {5000, 5000}, {17, 400}};
    for (size_t i = 0; i < sizeof sizes / sizeof *sizes; i++) {
        XCTAssertTrue(sample_use_cover(sizes[i][0], sizes[i][1]));
        for (int binding = 1; binding <= BOOK_BINDINGS; binding++) if (book_is_binding(binding)) {
            XCTAssertNotNil([self frontOf:sample_book(binding) width:180 height:250 scale:2 layout:NULL], @"binding %d, cover %zu", binding, i);
            XCTAssertNotNil([self spineOf:sample_book(binding) width:30 height:300 scale:1], @"binding %d, cover %zu", binding, i);
        }
    }
}

- (void)testUnreadableDataIsRefused {
    const uint8_t noise[] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A, 0, 0, 0, 13, 'I', 'H', 'D', 'R', 0x7F, 0xFF, 0xFF, 0xFF};
    XCTAssertFalse(book_use_cover(NULL, 10, 10));
    XCTAssertFalse(book_use_cover(noise, 0, -4));
    XCTAssertFalse(book_load(BOOK_ASSET_COUNT, noise, sizeof noise));
    XCTAssertNotNil([self frontOf:sample_book(3) width:180 height:250 scale:1 layout:NULL]);
}

/// Processor time of this thread, so that other programs do not count. The best of several runs shows what the code needs.
static double Milliseconds(void (^work)(void)) {
    double best = INFINITY;
    for (int run = 0; run < 6; run++) {
        const uint64_t start = clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID);
        work();
        best = fmin(best, (double)(clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID) - start) / 1e6);
    }
    return best;
}

- (void)testEveryBindingIsPaintedInTime {
#if __has_feature(address_sanitizer) || __has_feature(undefined_behavior_sanitizer)
    XCTSkip(@"A sanitizer checks every access, so its time says nothing.");
#endif
    // The limits hold for the development Mac. A slower one names its factor.
    const char *factor = getenv("TIME_FACTOR");
    const double slower = factor ? atof(factor) : 1;
    NSMutableData *pixels = [NSMutableData dataWithLength:806 * 1120 * 4];
    for (int binding = 1; binding <= BOOK_BINDINGS; binding++) if (book_is_binding(binding)) {
        const book_info book = sample_book(binding);
        const double spine = Milliseconds(^{ book_paint_spine(&book, 58, 560, 2, pixels.mutableBytes); });
        const double front = Milliseconds(^{ book_paint_front(&book, 403, 560, 2, BOOK_BUTTON_HEIGHT, NULL, pixels.mutableBytes); });
        XCTAssertLessThan(spine, 5 * slower, @"spine of binding %d", binding);
        XCTAssertLessThan(front, 40 * slower, @"front of binding %d", binding);
    }
}

@end
