//
//  LWBookFrontTests.m
//  The front an identifier chooses, and covers with impossible colors.
//
//  Copyright © 2026 LAYERED. All rights reserved.
//

@import LWBooks;
@import XCTest;

/// Size of a front in points, painted with one pixel per point.
enum { WIDTH = 403, HEIGHT = 560 };

@interface LWBookFrontTests : XCTestCase
@end

@implementation LWBookFrontTests

- (void)setUp {
    XCTestExpectation *loaded = [self expectationWithDescription:@"loaded"];
    [LWBookRenderer.sharedRenderer paintSpineOfBook:[LWBook new] size:CGSizeMake(8, 80) scale:1 completion:^(__unused id image, __unused CGFloat titleEnd) {
        [loaded fulfill];
    }];
    [self waitForExpectations:@[loaded] timeout:10];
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

/// The pixels of a front, or nil when it is refused.
static NSData *Front(NSString *identifier) {
    const book_info book = {.id = identifier.UTF8String, .title = "Kunst der Unvernunft", .creator = "Hans und Petra",
        .text = "Hier steht, worum es in diesem Podcast geht.", .color = 0x1D2A44, .ink = 0xFFFFFF, .paper = 0xFFFFFF};
    NSMutableData *pixels = [NSMutableData dataWithLength:WIDTH * HEIGHT * UI_PIXEL_BYTES];
    return book_paint_front(&book, WIDTH, HEIGHT, 1, BOOK_BUTTON_HEIGHT, NULL, pixels.mutableBytes) ? pixels : nil;
}

- (void)testAPodcastAlwaysHasTheSameFront {
    // Books already on a shelf would change with these numbers
    NSMutableString *found = [NSMutableString new];
    for (int number = 0; number < 24; number++) [found appendFormat:@"%d", book_front_of(Identifier(number).UTF8String)];
    XCTAssertEqualObjects(found, @"031420112332101020544510");
    XCTAssertEqual(book_front_of(NULL), BOOK_FRONT_EDGE);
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
        fronts[k] = Front(identifier);
    }
    XCTAssertNotNil(fronts[0]);
    XCTAssertEqualObjects(fronts[0], fronts[1]);
}

@end
