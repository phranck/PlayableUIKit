//
//  LWBookLightTests.m
//  Copyright © 2026 LAYERED. All rights reserved.
//

@import LWBooks;
@import XCTest;

static const int kSpineWidth = 58, kFrontWidth = 403, kHeight = 560;
/// A binding with a smooth surface.
static const int kPlain = 13;
/// Points after which the threads of a front repeat.
static const int kThreads = 4;

/// Light falls onto every book from straight above: the left looks like the right, the top is lit and the bottom is in the shade.
@interface LWBookLightTests : XCTestCase
@end

@implementation LWBookLightTests

- (void)setUp {
    // The renderer brings the bundled files; the library is idle again as soon as it delivers
    XCTestExpectation *loaded = [self expectationWithDescription:@"loaded"];
    [LWBookRenderer.sharedRenderer paintSpineOfBook:[LWBook new] size:CGSizeMake(8, 80) scale:1 completion:^(__unused id image, __unused CGFloat titleEnd) {
        [loaded fulfill];
    }];
    [self waitForExpectations:@[loaded] timeout:10];
    book_use_cover(NULL, 0, 0);
}

/// A book without words, so that only its material and the light on it are left.
static book_info Info(int binding) {
    return (book_info){
        .id = "917393e3-1b1e-5cef-ace4-edaa54e1f810", .title = "", .text = "", .color = 0x7B8D53, .ink = 0xFFFFFF, .binding = binding,
    };
}

static NSData *Spine(int binding) {
    const book_info book = Info(binding);
    NSMutableData *pixels = [NSMutableData dataWithLength:(NSUInteger)(kSpineWidth * kHeight * 4)];
    XCTAssertTrue(book_paint_spine(&book, kSpineWidth, kHeight, 1, pixels.mutableBytes));
    return pixels;
}

static NSData *Front(book_info book) {
    NSMutableData *pixels = [NSMutableData dataWithLength:(NSUInteger)(kFrontWidth * kHeight * 4)];
    XCTAssertTrue(book_paint_front(&book, kFrontWidth, kHeight, 1, BOOK_BUTTON_HEIGHT, NULL, pixels.mutableBytes));
    return pixels;
}

/// Mean brightness of an area, from 0 to 255.
static double Brightness(NSData *pixels, int width, int x, int y, int w, int h) {
    const uint8_t *bytes = pixels.bytes;
    double sum = 0;
    for (int row = y; row < y + h; row++) {
        for (int column = x; column < x + w; column++) {
            const uint8_t *pixel = bytes + (row * width + column) * 4;
            sum += (pixel[0] + pixel[1] + pixel[2]) / 3.0;
        }
    }
    return sum / (w * h);
}

- (void)testBothSidesOfASpineAreEquallyLit {
    NSData *spine = Spine(kPlain);
    double largest = 0;
    for (int x = 0; x < kSpineWidth / 2; x++) {
        const double left = Brightness(spine, kSpineWidth, x, 60, 1, 400);
        const double right = Brightness(spine, kSpineWidth, kSpineWidth - 1 - x, 60, 1, 400);
        largest = MAX(largest, fabs(left - right));
    }
    XCTAssertLessThan(largest, 2);
}

- (void)testASpineIsLitAtTheTopAndDarkAtTheBottom {
    NSData *spine = Spine(kPlain);
    const double middle = Brightness(spine, kSpineWidth, 12, 200, 34, 100);
    XCTAssertGreaterThan(Brightness(spine, kSpineWidth, 12, 1, 34, 2), middle + 10);
    XCTAssertLessThan(Brightness(spine, kSpineWidth, 12, kHeight - 3, 34, 2), middle - 10);
}

/// The fold lies on the left, so the surface beside it is what both sides have in common.
- (void)testAFrontIsNotLitFromOneSide {
    NSData *front = Front(Info(kPlain));
    for (int y = 40; y < 500; y += 100) {
        const double left = Brightness(front, kFrontWidth, 40, y, 60, 60);
        const double right = Brightness(front, kFrontWidth, kFrontWidth - 70, y, 60, 60);
        XCTAssertEqualWithAccuracy(left, right, 1, @"row %d", y);
    }
    XCTAssertGreaterThan(Brightness(front, kFrontWidth, 40, 20, 340, 60), Brightness(front, kFrontWidth, 40, 480, 340, 60) + 5);
}

/// The edge of the lid and the fold turn away from the light, so nothing on them shines.
- (void)testNoUprightEdgeOfAFrontShines {
    NSData *front = Front(Info(kPlain));
    const double surface = Brightness(front, kFrontWidth, 60, 200, 280, 100);
    double brightest = 0;
    for (int x = 0; x + kThreads <= kFrontWidth; x++) {
        brightest = MAX(brightest, Brightness(front, kFrontWidth, x, 200, kThreads, 100));
    }
    XCTAssertLessThan(brightest, surface + 4);
}

@end
