//
//  LWBookCoverTitleTests.m
//  Copyright © 2026 LAYERED. All rights reserved.
//

@import CoreText;
@import LWBooks;
@import XCTest;

#import "../../Sources/LWBooks/LWBookAssets.h"

/// Covers of real podcasts belong to their makers and are not in the repository, so each test paints its own.
@interface LWBookCoverTitleTests : XCTestCase
@end

@implementation LWBookCoverTitleTests

/// The bundled font behind a number.
static CTFontRef CreateFont(int number, CGFloat size) CF_RETURNS_RETAINED {
    NSArray *found = CFBridgingRelease(CTFontManagerCreateFontDescriptorsFromURL((__bridge CFURLRef)LWBookAssetURL(book_title_font(number))));
    return CTFontCreateWithFontDescriptor((__bridge CTFontDescriptorRef)found.firstObject, size, NULL);
}

/// Lettering in a font and a color as `0xRRGGBB`.
static NSAttributedString *Words(NSString *text, CTFontRef font, uint32_t color) {
    const id ink = CFBridgingRelease(CGColorCreateSRGB((color >> 16) / 255.0, (color >> 8 & 255) / 255.0, (color & 255) / 255.0, 1));
    return [[NSAttributedString alloc] initWithString:text attributes:@{(id)kCTFontAttributeName: (__bridge id)font, (id)kCTForegroundColorAttributeName: ink}];
}

/// A cover with lines of lettering, as wide as the cover allows, on a ground that runs from one color to another.
static id CoverOfLines(NSArray<NSAttributedString *> *lines, BOOL isLight, size_t edge) {
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef context = CGBitmapContextCreate(NULL, edge, edge, 8, 0, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    const CGFloat dark[] = {0.1, 0.2, 0.4, 1, 0.3, 0.1, 0.3, 1}, light[] = {1, 0.9, 0.7, 1, 0.8, 0.95, 1, 1};
    CGGradientRef ground = CGGradientCreateWithColorComponents(space, isLight ? light : dark, NULL, 2);
    CGContextDrawLinearGradient(context, ground, CGPointZero, CGPointMake(edge, edge), 0);
    CGGradientRelease(ground);
    CGColorSpaceRelease(space);
    CGFloat top = 0.8 * edge;
    for (NSAttributedString *text in lines) {
        CTLineRef line = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)text);
        const CGFloat scale = MIN(1, 0.86 * edge / CTLineGetTypographicBounds(line, NULL, NULL, NULL));
        CGContextSaveGState(context);
        CGContextTranslateCTM(context, 0.07 * edge, top);
        CGContextScaleCTM(context, scale, scale);
        CGContextSetTextPosition(context, 0, 0);
        CTLineDraw(line, context);
        CGContextRestoreGState(context);
        CFRelease(line);
        top -= 0.28 * edge;
    }
    const id image = CFBridgingRelease(CGBitmapContextCreateImage(context));
    CGContextRelease(context);
    return image;
}

/// A cover whose lines all have the same font, dark on light or light on dark.
static id Cover(NSArray<NSString *> *lines, CTFontRef font, BOOL isLight, size_t edge) {
    NSMutableArray<NSAttributedString *> *words = [NSMutableArray new];
    for (NSString *text in lines) [words addObject:Words(text, font, isLight ? 0x1A1A1A : 0xFFFFFF)];
    return CoverOfLines(words, isLight, edge);
}

/// The title of a cover, which has to be readable.
static LWTitleParts *Found(id cover, NSString *title) {
    LWTitleParts *parts = LWTitlePartsOfCover((__bridge CGImageRef)cover, title);
    XCTAssertNotNil(LWTitlePartsFrom(parts, title), @"%@: %@", title, parts);
    return parts;
}

/// The number of the font of a title in one piece, 0 without any, and -1 for several.
static int FontOf(LWTitleParts *parts) {
    NSMutableSet<NSNumber *> *numbers = [NSMutableSet new];
    for (NSArray *part in parts) [numbers addObject:part[LWTitlePartFont]];
    return numbers.count > 1 ? -1 : numbers.anyObject.intValue;
}

/// The letters of a title as they are written.
static NSString *Spelled(LWTitleParts *parts) {
    NSMutableString *text = [NSMutableString new];
    for (NSArray *part in parts) [text appendString:part[LWTitlePartText]];
    return text;
}

/// All of them are read by the system from a picture, so this covers the whole way. The library alone finds every font.
- (void)testTheFontsAreFoundAgain {
    for (NSNumber *number in @[@1, @7, @16, @18, @19, @20, @22, @27, @28, @33, @54, @57, @80, @82, @87, @90]) {
        const id font = CFBridgingRelease(CreateFont(number.intValue, 110));
        const id cover = Cover(@[@"Kunst", @"Unvernunft"], (__bridge CTFontRef)font, number.intValue % 2, 600);
        XCTAssertEqual(FontOf(Found(cover, @"Kunst der Unvernunft")), number.intValue);
    }
}

- (void)testTheSizeOfTheCoverMakesNoDifference {
    for (NSNumber *edge in @[@300, @1000, @2400]) {
        const id font = CFBridgingRelease(CreateFont(20, 0.18 * edge.doubleValue));
        XCTAssertEqual(FontOf(Found(Cover(@[@"Kunst", @"Unvernunft"], (__bridge CTFontRef)font, YES, edge.unsignedLongValue), @"Kunst der Unvernunft")), 20, @"%@", edge);
    }
}

- (void)testCapitalsAndSmallLettersFollowTheCover {
    const id font = CFBridgingRelease(CreateFont(22, 90));
    XCTAssertEqualObjects(Spelled(Found(Cover(@[@"RAUMZEIT"], (__bridge CTFontRef)font, YES, 600), @"Raumzeit")), @"RAUMZEIT");
    XCTAssertEqualObjects(Spelled(Found(Cover(@[@"raumzeit"], (__bridge CTFontRef)font, YES, 600), @"RaumZeit")), @"raumzeit");
    XCTAssertEqualObjects(Spelled(Found(Cover(@[@"RAUMZEIT"], (__bridge CTFontRef)font, YES, 600), @"Raumzeit - Talk")), @"RAUMZEIT - TALK",
                          @"most of a title in capitals makes it one in capitals");
    XCTAssertEqualObjects(Spelled(Found(Cover(@[@"RAUMZEIT"], (__bridge CTFontRef)font, YES, 600), @"Raumzeit - Der Podcast")), @"RAUMZEIT - Der Podcast",
                          @"less than that says nothing about the rest");
}

- (void)testWordsKeepTheirOwnFontsAndColors {
    const id typewriter = CFBridgingRelease(CreateFont(18, 100)), heavy = CFBridgingRelease(CreateFont(22, 80));
    const id cover = CoverOfLines(@[Words(@"LOGBUCH:", (__bridge CTFontRef)typewriter, 0xFFCC00), Words(@"NETZPOLITIK", (__bridge CTFontRef)heavy, 0x40D0FF)], NO, 600);
    LWTitleParts *parts = Found(cover, @"Logbuch:Netzpolitik");
    XCTAssertEqual(parts.count, 2, @"%@", parts);
    XCTAssertEqualObjects(parts.firstObject[LWTitlePartFont], @18);
    XCTAssertEqualObjects(parts.lastObject[LWTitlePartFont], @22);
    XCTAssertEqualObjects(Spelled(parts), @"LOGBUCH:NETZPOLITIK");
    XCTAssertTrue([parts.firstObject[LWTitlePartColor] hasPrefix:@"#f"] && [parts.lastObject[LWTitlePartColor] hasSuffix:@"f"], @"%@", parts);
}

- (void)testACoverThatDoesNotShowTheTitleHasNoLook {
    const id font = CFBridgingRelease(CreateFont(20, 110)), small = CFBridgingRelease(CreateFont(20, 14));
    XCTAssertEqualObjects(Found(Cover(@[], (__bridge CTFontRef)font, YES, 600), @"Kunst der Unvernunft"), @[], @"no lettering");
    XCTAssertEqualObjects(Found(Cover(@[@"Radio", @"Berlin"], (__bridge CTFontRef)font, YES, 600), @"Kunst der Unvernunft"), @[], @"other words");
    XCTAssertEqualObjects(Found(Cover(@[@"Kunst"], (__bridge CTFontRef)small, YES, 600), @"Kunst der Unvernunft"), @[], @"small print");
    XCTAssertEqualObjects(Found(Cover(@[@"Kunst"], (__bridge CTFontRef)font, YES, 600), @""), @[], @"no title");
    XCTAssertEqualObjects(Found(Cover(@[@"Kunst"], (__bridge CTFontRef)font, YES, 600), [@"" stringByPaddingToLength:300 withString:@"Kunst " startingAtIndex:0]), @[], @"an endless title");
}

/// No title font has these letters, so the whole title keeps one look.
- (void)testATitleWithHanOrHangulKeepsItsFont {
    const id font = CFBridgingRelease(CreateFont(20, 110));
    const id cover = Cover(@[@"Kunst"], (__bridge CTFontRef)font, YES, 600);
    XCTAssertEqual(FontOf(Found(cover, @"Kunst")), 20);
    for (NSString *title in @[@"Kunst 科学", @"Kunst の", @"Kunst 안녕"]) {
        XCTAssertEqualObjects(Found(cover, title), @[], @"%@", title);
    }
}

- (void)testATitleWithAnyLettersIsSpelledAsBefore {
    const id font = CFBridgingRelease(CreateFont(22, 100));
    const id cover = Cover(@[@"KUNST"], (__bridge CTFontRef)font, YES, 600);
    for (NSString *title in @[@"Kunst straße", @"Kunst İstanbul", @"Kunst \U0001F399\uFE0F", @"Kunst e\u0301te\u0301", @"  Kunst  &  Co. ", @"Kunst ΟΔΟΣ"]) {
        XCTAssertGreaterThan(Found(cover, title).count, 0, @"%@", title);
    }
}

@end
