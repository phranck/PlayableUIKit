//
//  LWBookFrontTests.m
//  The six ways in which a front carries its cover.
//
//  Copyright © 2026 LAYERED. All rights reserved.
//

@import LWBooks;
@import XCTest;

/// Where the hinge ends.
static const int kFold = 34;
/// The least contrast of lettering.
static const double kContrast = 4.5;
/// Edge of the squares whose mean counts as the ground of a letter. Threads and grain are finer than any stroke.
static const int kTile = 6;

/// Colors of a dark, a medium and a light book.
static const uint32_t kColors[][2] = {{0x1D2A44, 0xFFFFFF}, {0x8A5A2C, 0xFFFFFF}, {0xF3ECDA, 0x1A1712}};

/// Size of a front, whether it has a sheet, and whether its head is compact.
typedef struct {
    int width, height;
    bool isWide, isCompact;
} LWFrontSize;

/// Fronts with a sheet in the lowest, a usual and a high window, then those without one, and last the compact ones.
static const LWFrontSize kSizes[] = {{580, 460, true, false},  {580, 700, true, false},  {580, 892, true, false}, {403, 560, false, false}, {240, 340, false, false},
                                     {180, 250, false, false}, {458, 428, true, true}, {580, 428, true, true},   {458, 892, true, true}};
static const size_t kSizeCount = sizeof kSizes / sizeof *kSizes;

@interface LWBookFrontTests : XCTestCase
@end

@implementation LWBookFrontTests

- (void)setUp {
    XCTestExpectation *loaded = [self expectationWithDescription:@"loaded"];
    [LWBookRenderer.sharedRenderer paintSpineOfBook:[LWBook new] size:CGSizeMake(8, 80) scale:1 completion:^(__unused id image, __unused CGFloat titleEnd) {
        [loaded fulfill];
    }];
    [self waitForExpectations:@[loaded] timeout:10];
    UseCover(0xFFFFFF, 0x000000);
}

/// A cover made of squares in two colors.
static void UseCover(uint32_t one, uint32_t other) {
    enum { EDGE = 300, SQUARE = 25 };
    static uint32_t pixels[EDGE * EDGE];
    for (int i = 0; i < EDGE * EDGE; i++) {
        pixels[i] = 0xFF000000 | ((i % EDGE / SQUARE + i / EDGE / SQUARE) % 2 ? one : other);
    }
    book_use_cover((const uint8_t *)pixels, EDGE, EDGE);
}

static book_info Info(const char *identifier) {
    return (book_info){.id = identifier, .title = "Kunst der Unvernunft", .creator = "Hans und Petra",
        .text = "Hier steht, worum es in diesem Podcast geht. Jede Woche erscheint eine neue Folge mit vielen Gästen aus aller Welt.",
        .color = kColors[0][0], .ink = kColors[0][1], .paper = 0xFFFFFF};
}

/// Identifiers like those of real podcasts, the same in every run.
static NSString *Identifier(int number) {
    char identifier[BOOK_ID_BYTES];
    book_permanent_id([NSString stringWithFormat:@"podcast.example/%d/feed", number].UTF8String, identifier);
    return @(identifier);
}

/// The first identifier with a front.
static NSString *IdentifierWithFront(book_front front) {
    int number = 0;
    while (book_front_of(Identifier(number).UTF8String) != front) number++;
    return Identifier(number);
}

static NSData *Front(book_info book, LWFrontSize size, book_layout *layout) {
    book.contents = size.isWide;
    book.compact = size.isCompact;
    NSMutableData *pixels = [NSMutableData dataWithLength:(NSUInteger)(size.width * size.height) * 4];
    return book_paint_front(&book, size.width, size.height, 1, size.isCompact ? BOOK_SMALL_BUTTON_HEIGHT : BOOK_BUTTON_HEIGHT, layout, pixels.mutableBytes) ? pixels : nil;
}

/// The area in which two fronts differ by more than the rounding of a color.
static CGRect Difference(NSData *one, NSData *other, LWFrontSize size) {
    const uint8_t *a = one.bytes, *b = other.bytes;
    CGRect area = CGRectNull;
    for (int i = 0; i < size.width * size.height * 4; i++) {
        if (abs(a[i] - b[i]) > 2) area = CGRectUnion(area, CGRectMake(i / 4 % size.width, i / 4 / size.width, 1, 1));
    }
    return area;
}

static CGRect Area(ui_rect r) { return CGRectMake(r.x, r.y, r.w, r.h); }

static double Luminance(const double channels[3]) {
    double sum = 0;
    const double shares[] = {0.0722, 0.7152, 0.2126};
    for (int i = 0; i < 3; i++) {
        const double c = channels[i] / 255;
        sum += shares[i] * (c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4));
    }
    return sum;
}

/// Color of the description at its strongest, premultiplied.
static void ReadTextColor(book_info book, float width, double color[4]) {
    book.contents = false;
    NSMutableData *pixels = [NSMutableData dataWithLength:(NSUInteger)width * 80 * 4];
    book_paint_text(&book, floorf(width), 80, 1, pixels.mutableBytes);
    const uint8_t *bytes = pixels.bytes;
    NSUInteger strongest = 3;
    for (NSUInteger i = 3; i < pixels.length; i += 4) if (bytes[i] > bytes[strongest]) strongest = i;
    for (int k = 0; k < 4; k++) color[k] = bytes[strongest - 3 + (NSUInteger)k];
}

/// The least contrast between a premultiplied color and any square of a picture inside an area.
static double Contrast(NSData *front, LWFrontSize size, ui_rect area, const double color[4]) {
    const uint8_t *bytes = front.bytes;
    double least = INFINITY;
    for (int y = (int)ceilf(area.y); y + kTile <= area.y + area.h; y += kTile) {
        for (int x = (int)ceilf(area.x); x + kTile <= area.x + area.w; x += kTile) {
            double sums[3] = {0, 0, 0}, letters[3];
            for (int i = 0; i < kTile * kTile; i++) {
                const uint8_t *pixel = &bytes[((y + i / kTile) * size.width + x + i % kTile) * 4];
                for (int k = 0; k < 3; k++) sums[k] += pixel[k] / (double)(kTile * kTile);
            }
            for (int k = 0; k < 3; k++) letters[k] = color[k] + sums[k] * (1 - color[3] / 255);
            const double ground = Luminance(sums) + 0.05, letter = Luminance(letters) + 0.05;
            least = fmin(least, fmax(ground, letter) / fmin(ground, letter));
        }
    }
    return least;
}

/// Calls a block for every front in every size.
- (void)forEveryFront:(void (^)(book_info book, book_front front, LWFrontSize size, NSString *what))block {
    for (int front = 0; front < BOOK_FRONTS; front++) {
        NSString *identifier = IdentifierWithFront((book_front)front);
        for (size_t i = 0; i < kSizeCount; i++) {
            block(Info(identifier.UTF8String), (book_front)front, kSizes[i],
                  [NSString stringWithFormat:@"front %d, %d by %d", front, kSizes[i].width, kSizes[i].height]);
        }
    }
}

- (void)testAPodcastAlwaysHasTheSameFront {
    // Recorded, because books already on a shelf would change with these numbers
    NSMutableString *found = [NSMutableString new];
    for (int number = 0; number < 24; number++) [found appendFormat:@"%d", book_front_of(Identifier(number).UTF8String)];
    XCTAssertEqualObjects(found, @"031420112332101020544510");
    XCTAssertEqual(book_front_of(NULL), BOOK_FRONT_EDGE);
}

- (void)testEveryFrontOccursAboutEquallyOften {
    int counts[BOOK_FRONTS] = {0};
    for (int number = 0; number < 6000; number++) counts[book_front_of(Identifier(number).UTF8String)]++;
    for (int front = 0; front < BOOK_FRONTS; front++) XCTAssertEqualWithAccuracy(counts[front], 1000, 120, @"front %d", front);
}

- (void)testTheCoverLiesWhereItsFrontPutsIt {
    // The softened front colors its whole area and is left out
    static const CGRect wide[BOOK_FRONTS] = {{{0, 0}, {232, 232}}, {{290, 0}, {290, 290}}, {{16, 0}, {232, 232}}, {{0, 0}, {0, 0}}, {{50, 40}, {156, 156}}, {{55, 39}, {158, 158}}};
    static const CGRect compact[BOOK_FRONTS] = {{{34, 0}, {132, 132}}, {{0, 0}, {170, 170}}, {{34, 0}, {132, 132}}, {{0, 0}, {0, 0}}, {{54, 22}, {92, 92}}, {{59, 25}, {88, 88}}};
    [self forEveryFront:^(book_info book, book_front front, LWFrontSize size, NSString *what) {
        if (front == BOOK_FRONT_SOFTENED) return;
        UseCover(0, 0);
        NSData *black = Front(book, size, NULL);
        UseCover(0xFFFFFF, 0xFFFFFF);
        const CGRect found = Difference(black, Front(book, size, NULL), size);
        XCTAssertGreaterThan(CGRectGetHeight(found), size.isCompact ? 80 : size.height * 0.15, @"%@", what);
        if (size.isCompact) {
            const CGRect place = CGRectOffset(compact[front], front == BOOK_FRONT_RUNNING ? size.width - 170 : 0, 0);
            XCTAssertTrue(CGRectContainsRect(CGRectInset(place, -1, -1), found), @"%@: %@", what, NSStringFromRect(NSRectFromCGRect(found)));
            XCTAssertGreaterThan(CGRectGetHeight(found), CGRectGetHeight(place) * 0.8, @"%@: %@", what, NSStringFromRect(NSRectFromCGRect(found)));
        } else if (size.isWide) {
            XCTAssertTrue(CGRectContainsRect(CGRectInset(wide[front], -1, -1), found), @"%@: %@", what, NSStringFromRect(NSRectFromCGRect(found)));
            // What runs out ends before the edge of its place, and the worn edge of the book takes some points as well
            XCTAssertGreaterThan(CGRectGetHeight(found), CGRectGetHeight(wide[front]) * 0.8, @"%@: %@", what, NSStringFromRect(NSRectFromCGRect(found)));
        } else if (front == BOOK_FRONT_EDGE || front == BOOK_FRONT_RUNNING) {
            XCTAssertLessThanOrEqual(CGRectGetMinX(found), 2, @"%@", what);
            XCTAssertGreaterThanOrEqual(CGRectGetMaxX(found), size.width - 2, @"%@", what);
        } else if (front != BOOK_FRONT_MELTING) {
            XCTAssertGreaterThanOrEqual(CGRectGetMinX(found), kFold, @"%@", what);
        }
    }];
}

- (void)testTitleDescriptionAndButtonsStandClearOfTheCoverAndOfEachOther {
    [self forEveryFront:^(book_info book, book_front front, LWFrontSize size, NSString *what) {
        for (int isLong = 0; isLong < 2; isLong++) {
            if (isLong) book.title = "Auf Distanz - Podcast über Astronomie und Raumfahrt für alle, die nach oben sehen";
            book_layout layout;
            UseCover(0, 0);
            NSData *black = Front(book, size, &layout);
            UseCover(0xFFFFFF, 0xFFFFFF);
            NSData *white = Front(book, size, NULL);
            const CGRect text = Area(layout.text), actions = Area(layout.actions);
            XCTAssertGreaterThanOrEqual(CGRectGetMinX(actions), kFold, @"%@", what);
            XCTAssertLessThanOrEqual(CGRectGetMaxX(actions), size.width, @"%@", what);
            XCTAssertLessThanOrEqual(CGRectGetMaxY(actions), size.height, @"%@", what);
            XCTAssertLessThanOrEqual(CGRectGetMaxY(text), CGRectGetMinY(actions), @"%@", what);
            XCTAssertFalse(CGRectIntersectsRect(text, Area(layout.close)), @"%@", what);
            if (size.isWide) {
                XCTAssertGreaterThan(CGRectGetHeight(text), 0, @"%@", what);
                XCTAssertGreaterThanOrEqual(CGRectGetMinY(Area(layout.sheet)), CGRectGetMaxY(actions) + (size.isCompact ? 12 : 14), @"%@", what);
                XCTAssertGreaterThan(CGRectGetHeight(Area(layout.sheet)), 150, @"%@", what);
            }
            // The running cover is hardly there where the words end, the softened one lies under everything. Their contrast is tested.
            if (front == BOOK_FRONT_SOFTENED || (front == BOOK_FRONT_RUNNING && size.isWide)) continue;
            const CGRect cover = Difference(black, white, size);
            XCTAssertFalse(CGRectIntersectsRect(cover, text), @"%@", what);
            XCTAssertFalse(CGRectIntersectsRect(cover, actions), @"%@", what);
        }
    }];
}

- (void)testWordsButtonsAndTheCrossStayLegibleOnAnyCover {
    const uint32_t covers[][2] = {{0xFFFFFF, 0xFFFFFF}, {0, 0}, {0xFFFFFF, 0}, {0xFFE000, 0x0030FF}};
    for (size_t k = 0; k < sizeof covers / sizeof *covers; k++) {
        UseCover(covers[k][0], covers[k][1]);
        for (size_t c = 0; c < sizeof kColors / sizeof *kColors; c++) {
            [self forEveryFront:^(book_info book, __unused book_front front, LWFrontSize size, NSString *what) {
                book.color = kColors[c][0];
                book.ink = kColors[c][1];
                const double ink[] = {book.ink & 255, book.ink >> 8 & 255, book.ink >> 16 & 255, 255};
                // Without lettering the ground of the title is seen as well
                book.title = "";
                book_layout layout;
                NSData *painted = Front(book, size, &layout);
                double text[4];
                ReadTextColor(book, layout.text.w, text);
                NSString *where = [what stringByAppendingFormat:@", cover %zu, color %zu", k, c];
                if (layout.text.h > 0) XCTAssertGreaterThanOrEqual(Contrast(painted, size, layout.text, text), kContrast, @"text, %@", where);
                XCTAssertGreaterThanOrEqual(Contrast(painted, size, layout.actions, ink), kContrast, @"buttons, %@", where);
                const ui_rect cross = {layout.close.x + layout.close.w / 2 - 7, layout.close.y + layout.close.h / 2 - 7, 14, 14};
                XCTAssertGreaterThanOrEqual(Contrast(painted, size, cross, ink), kContrast, @"cross, %@", where);
                if (size.isWide) {
                    const ui_rect title = {layout.text.x, size.isCompact ? 14 : 36, layout.text.w, layout.text.y - (size.isCompact ? 14 : 36)};
                    XCTAssertGreaterThanOrEqual(Contrast(painted, size, title, ink), kContrast, @"title, %@", where);
                }
            }];
        }
    }
}

/// The measures of the mockup for the smallest window.
- (void)testACompactHeadLeavesRoomForFourEpisodes {
    UseCover(0xFFFFFF, 0);
    book_info book = Info(IdentifierWithFront(BOOK_FRONT_EDGE).UTF8String);
    book_layout layout;
    XCTAssertNotNil(Front(book, kSizes[6], &layout));
    XCTAssertTrue(CGRectEqualToRect(Area(layout.sheet), CGRectMake(46, 142, 400, 274)), @"%@", NSStringFromRect(NSRectFromCGRect(Area(layout.sheet))));
    XCTAssertEqual(layout.text.x, 184);
    XCTAssertEqual(layout.actions.y, 94);
    XCTAssertEqualWithAccuracy(layout.text.h, 3 * 16.9, 0.1, @"The creator and two lines of the description");

    book.title = "Auf Distanz - Podcast über Astronomie und Raumfahrt für alle, die nach oben sehen";
    XCTAssertNotNil(Front(book, kSizes[6], &layout));
    XCTAssertGreaterThanOrEqual(layout.text.h, 16);
    XCTAssertEqual(layout.sheet.y, 142, @"A long title takes no room from the list");
}

- (void)testTheSheetHasRoundCorners {
    const LWFrontSize size = kSizes[1];
    book_layout layout;
    const book_info book = Info(IdentifierWithFront(BOOK_FRONT_EDGE).UTF8String);
    const uint32_t *pixels = Front(book, size, &layout).bytes;
    const int left = (int)layout.sheet.x, top = (int)layout.sheet.y;
    const int right = (int)(layout.sheet.x + layout.sheet.w) - 1, bottom = (int)(layout.sheet.y + layout.sheet.h) - 1;
    // On the diagonal a circle of 12 points starts 3.5 points inside the corner
    for (int inset = 0; inset < 6; inset++) {
        if (inset == 3) continue;
        const int x[] = {left + inset, right - inset}, y[] = {top + inset, bottom - inset};
        for (int i = 0; i < 4; i++) {
            XCTAssertEqual(pixels[y[i / 2] * size.width + x[i % 2]] == 0xFFFFFFFF, inset > 3, @"corner %d, %d points inside", i, inset);
        }
    }
}

- (void)testABookWithoutACoverIsFinished {
    [self forEveryFront:^(book_info book, __unused book_front front, LWFrontSize size, NSString *what) {
        book_layout with, without;
        UseCover(0, 0xFFFFFF);
        Front(book, size, &with);
        book_use_cover(NULL, 0, 0);
        NSData *bare = Front(book, size, &without);
        XCTAssertNotNil(bare, @"%@", what);
        XCTAssertEqual(without.actions.y, with.actions.y, @"%@", what);
        if (size.isWide) {
            XCTAssertEqual(without.text.x, size.isCompact ? 46 : 42, @"%@", what);
            XCTAssertGreaterThanOrEqual(without.text.w, with.text.w, @"%@", what);
            XCTAssertGreaterThanOrEqual(without.text.h, size.isCompact ? 16 : 18, @"%@", what);
        }
    }];
}

/// Pixels are premultiplied, but another host may hand over a color above its alpha. It counts as white, like bare paper.
- (void)testAColorAboveItsAlphaCountsAsWhite {
    enum { EDGE = 64 };
    static uint32_t pixels[EDGE * EDGE];
    NSString *identifier = IdentifierWithFront(BOOK_FRONT_SOFTENED);
    NSData *fronts[2];
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < EDGE * EDGE; i++) pixels[i] = k ? 0x00FFFFFF : 0xFFFFFFFF;
        XCTAssertTrue(book_use_cover((const uint8_t *)pixels, EDGE, EDGE));
        fronts[k] = Front(Info(identifier.UTF8String), kSizes[3], NULL);
    }
    XCTAssertNotNil(fronts[0]);
    XCTAssertEqualObjects(fronts[0], fronts[1]);
}

- (void)testEveryFrontIsPaintedInTime {
#if __has_feature(address_sanitizer) || __has_feature(undefined_behavior_sanitizer)
    XCTSkip(@"A sanitizer checks every access, so its time says nothing.");
#endif
    // The limit holds for the development Mac. A slower one names its factor.
    const char *factor = getenv("TIME_FACTOR");
    const double slower = factor ? atof(factor) : 1;
    [self forEveryFront:^(book_info book, __unused book_front front, LWFrontSize size, NSString *what) {
        book.contents = size.isWide;
        book.compact = size.isCompact;
        NSMutableData *pixels = [NSMutableData dataWithLength:(NSUInteger)(size.width * size.height) * 16];
        double best = INFINITY;
        for (int run = 0; run < 5; run++) {
            const uint64_t start = clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID);
            book_paint_front(&book, size.width, size.height, 2, BOOK_BUTTON_HEIGHT, NULL, pixels.mutableBytes);
            best = fmin(best, (double)(clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID) - start) / 1e6);
        }
        XCTAssertLessThan(best, 40 * slower, @"%@", what);
    }];
}

@end
