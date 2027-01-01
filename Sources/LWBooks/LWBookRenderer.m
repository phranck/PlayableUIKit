//
//  LWBookRenderer.m
//  Copyright © 2026 LAYERED. All rights reserved.
//

@import CoreText;

#import "LWBookAssets.h"
#import "LWBookRenderer.h"

NSURL *LWBookAssetURL(book_asset asset) {
    return [SWIFTPM_MODULE_BUNDLE URLForResource:@(book_asset_file(asset)) withExtension:nil subdirectory:@"Assets"];
}

/// No book shows its cover larger than this, so larger ones are reduced before they are copied.
static const size_t kLargestCover = 1200;

@implementation LWBook

- (void)setCover:(CGImageRef)cover {
    CGImageRetain(cover);
    CGImageRelease(_cover);
    _cover = cover;
}

- (void)dealloc {
    CGImageRelease(_cover);
}

- (CGFloat)spineFoot {
    const book_info info = {.id = self.identifier.UTF8String ?: "", .binding = self.binding, .controls = (float)self.controlsHeight};
    return book_spine_foot(&info);
}

- (uint32_t)buttonColorFilled:(BOOL)filled state:(book_button_state)state {
    const book_info info = {.id = self.identifier.UTF8String ?: "", .binding = self.binding, .color = self.groundColor, .ink = self.inkColor,
        .contents = self.hasContents};
    return book_button_color(&info, filled, state);
}

- (id)copyWithZone:(NSZone *)zone {
    LWBook *copy = [[LWBook allocWithZone:zone] init];
    copy.identifier = self.identifier;
    copy.title = self.title;
    copy.text = self.text;
    copy.creator = self.creator;
    copy.groundColor = self.groundColor;
    copy.inkColor = self.inkColor;
    copy.binding = self.binding;
    copy.titleParts = self.titleParts;
    copy.english = self.english;
    copy.wear = self.wear;
    copy.note = self.note;
    copy.shortNote = self.shortNote;
    copy.live = self.live;
    copy.strongNote = self.strongNote;
    copy.controlsHeight = self.controlsHeight;
    copy.titleReserve = self.titleReserve;
    copy.hasContents = self.hasContents;
    copy.compact = self.compact;
    copy.lowButtons = self.lowButtons;
    copy.paperColor = self.paperColor;
    copy.cover = self.cover;
    return copy;
}

@end

@interface LWBookButton ()
@property (nonatomic) CGRect frame;
@property (nonatomic, getter=isFilled) BOOL filled;
@property (nonatomic) NSArray *labels;
@property (nonatomic, copy) NSArray<NSString *> *titles;
@end

@implementation LWBookButton
@end

@interface LWBookFront ()
@property (nonatomic) id image;
@property (nonatomic, nullable) id textImage;
@property (nonatomic) book_layout layout;
@property (nonatomic) NSArray<LWBookButton *> *buttons;
@property (nonatomic) BOOL buttonsFit;
@end

@implementation LWBookFront
@end

/// The pixel order of the library, for bitmaps of the system.
static const CGBitmapInfo kPixelOrder = (CGBitmapInfo)kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little;

/// A bitmap with that pixel order. Without `pixels` it brings its own. `NULL` for colors no bitmap can have.
static CGContextRef LWCreateContext(void *pixels, size_t width, size_t height, CGColorSpaceRef space) CF_RETURNS_RETAINED {
    return CGBitmapContextCreate(pixels, width, height, 8, width * UI_PIXEL_BYTES, space, kPixelOrder);
}

/// Paints into fresh pixels. The arguments are width, height, pixels per point and the pixels.
typedef bool (^LWPaint)(float width, float height, float scale, uint8_t *pixels);

@implementation LWBookRenderer {
    dispatch_queue_t _queue; // The C library works with one book at a time, so only this queue calls it
    BOOL _loaded[BOOK_ASSET_COUNT]; // Whether an asset was handed to the library, even in vain
    book_part _parts[BOOK_PARTS];   // The title of the book that is painted
    CTFontRef _buttonFont, _smallButtonFont;
    CGImageRef _cover;       // The cover the library holds at the moment
    CGColorSpaceRef _painted; // The colors the library paints in
    CGColorSpaceRef _screen; // The colors all pictures are delivered in, or NULL for sRGB
}

+ (LWBookRenderer *)sharedRenderer {
    static LWBookRenderer *renderer;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ renderer = [[LWBookRenderer alloc] initPrivately]; });
    return renderer;
}

- (instancetype)initPrivately {
    if ((self = [super init])) {
        _painted = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        _queue = dispatch_queue_create("work.layered.books",
                                       dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0));
    }
    return self;
}

#pragma mark - Painting

- (void)useColorsOfScreen:(CGColorSpaceRef)space {
    CGColorSpaceRetain(space);
    dispatch_async(_queue, ^{
        CGColorSpaceRelease(self->_screen);
        self->_screen = space;
    });
}

- (void)paintSpineOfBook:(LWBook *)book size:(CGSize)size scale:(CGFloat)scale completion:(void (^)(id, CGFloat))completion {
    LWBook *copy = [book copy];
    dispatch_async(_queue, ^{
        const book_info info = [self prepare:copy];
        const id image = [self imageOfSize:size scale:scale paint:^bool(float width, float height, float density, uint8_t *pixels) {
            return book_paint_spine(&info, width, height, density, pixels);
        }];
        const CGFloat end = image ? book_spine_title_end(&info, (float)size.width, (float)size.height) : 0;
        dispatch_async(dispatch_get_main_queue(), ^{ completion(image, end); });
    });
}

- (void)paintFrontOfBook:(LWBook *)book
                    size:(CGSize)size
                   scale:(CGFloat)scale
            buttonTitles:(NSArray<NSArray<NSString *> *> *)titles
                  filled:(NSUInteger)filled
              completion:(void (^)(LWBookFront *))completion {
    LWBook *copy = [book copy];
    dispatch_async(_queue, ^{
        LWBookFront *front = [self frontOfBook:copy size:size scale:scale buttonTitles:titles filled:filled];
        dispatch_async(dispatch_get_main_queue(), ^{ completion(front); });
    });
}

- (LWBookFront *)frontOfBook:(LWBook *)book
                        size:(CGSize)size
                       scale:(CGFloat)scale
                buttonTitles:(NSArray<NSArray<NSString *> *> *)titles
                      filled:(NSUInteger)filled {
    const book_info info = [self prepare:book];
    LWBookFront *front = [LWBookFront new];
    float actions = 0;
    BOOL fits = YES;
    NSData *places = [self placesOfTitles:titles onFrontOf:&info size:size height:&actions fit:&fits];
    front.buttonsFit = fits;
    __block book_layout layout = {0};
    const float room = actions;
    const id image = [self imageOfSize:size scale:scale paint:^bool(float width, float height, float density, uint8_t *pixels) {
        return book_paint_front(&info, width, height, density, room, &layout, pixels);
    }];
    if (!image) {
        return nil;
    }
    front.image = image;
    front.layout = layout;
    front.textImage = [self imageOfSize:CGSizeMake(layout.text.w, book.hasContents ? layout.text.h : layout.text_height) scale:scale
                                  paint:^bool(float width, float height, float density, uint8_t *pixels) {
        return book_paint_text(&info, width, height, density, pixels);
    }];
    front.buttons = [self buttonsWithTitles:titles places:places filled:filled ofBook:&info font:layout.small > 0 ? _smallButtonFont : _buttonFont scale:scale];
    return front;
}

/// Loads an asset unless it was loaded before.
- (void)load:(book_asset)asset {
    if (_loaded[asset]) {
        return;
    }
    _loaded[asset] = YES;
    NSData *data = [NSData dataWithContentsOfURL:LWBookAssetURL(asset)];
    if (!book_load(asset, data.bytes, data.length)) {
        NSLog(@"The bundled file %@ cannot be read.", @(book_asset_file(asset)));
    }
}

/// Hands over the pieces of a title and loads their fonts.
/// @return Their number, 0 where the binding decides.
- (int)prepareTitle:(LWBook *)book {
    LWTitleParts *parts = LWTitlePartsFrom(book.titleParts, book.title ?: @"");
    int count = 0;
    for (NSArray *part in parts) {
        const int font = [part[LWTitlePartFont] intValue];
        const book_asset asset = book_title_font(font);
        if (asset != BOOK_ASSET_COUNT) {
            [self load:asset];
        }
        // Behind the leading #
        const unsigned long color = strtoul([part[LWTitlePartColor] UTF8String] + 1, NULL, 16);
        _parts[count++] = (book_part){.text = [part[LWTitlePartText] UTF8String], .font = font, .color = (uint32_t)color};
    }
    return count;
}

/// Loads the assets once and hands the cover over. The strings stay valid as long as the book does.
- (book_info)prepare:(LWBook *)book {
    if (!_loaded[0]) {
        for (int asset = 0; asset < BOOK_ASSET_COUNT; asset++) {
            if (asset < BOOK_ASSET_ITALIC || asset >= BOOK_ASSET_EDGE_TOP) {
                [self load:(book_asset)asset];
            }
        }
        CTFontDescriptorRef descriptor =
            CTFontManagerCreateFontDescriptorFromData((__bridge CFDataRef)[NSData dataWithContentsOfURL:LWBookAssetURL(BOOK_BUTTON_FONT)]);
        if (descriptor) {
            _buttonFont = CTFontCreateWithFontDescriptor(descriptor, BOOK_BUTTON_TEXT, NULL);
            _smallButtonFont = CTFontCreateWithFontDescriptor(descriptor, BOOK_SMALL_BUTTON_TEXT, NULL);
            CFRelease(descriptor);
        }
    }
    [self useCover:book.cover];
    return (book_info){
        .id = book.identifier.UTF8String ?: "",
        .title = book.title.UTF8String ?: "",
        .text = book.text.UTF8String ?: "",
        .creator = book.creator.UTF8String,
        .color = book.groundColor,
        .ink = book.inkColor,
        .binding = book.binding,
        .parts = _parts,
        .part_count = [self prepareTitle:book],
        .wear = (float)book.wear,
        .english = book.isEnglish,
        .note = book.note.UTF8String,
        .short_note = book.isShortNote,
        .live = book.isLive,
        .strong_note = book.isStrongNote,
        .controls = (float)book.controlsHeight,
        .reserve = (float)book.titleReserve,
        .contents = book.hasContents,
        .compact = book.isCompact,
        .low_buttons = book.lowButtons,
        .paper = book.paperColor,
    };
}

- (void)useCover:(CGImageRef)cover {
    if (cover && cover == _cover) {
        return;
    }
    CGImageRetain(cover);
    CGImageRelease(_cover);
    _cover = cover;
    const size_t width = cover ? CGImageGetWidth(cover) : 0, height = cover ? CGImageGetHeight(cover) : 0;
    if (width == 0 || height == 0) {
        book_use_cover(NULL, 0, 0);
        return;
    }
    const double factor = fmin(1, (double)kLargestCover / (double)MAX(width, height));
    const size_t columns = MAX(1, (size_t)lround((double)width * factor)), rows = MAX(1, (size_t)lround((double)height * factor));
    NSMutableData *pixels = [NSMutableData dataWithLength:columns * rows * UI_PIXEL_BYTES];
    CGContextRef context = LWCreateContext(pixels.mutableBytes, columns, rows, _painted);
    CGContextSetInterpolationQuality(context, kCGInterpolationHigh);
    CGContextDrawImage(context, CGRectMake(0, 0, (CGFloat)columns, (CGFloat)rows), cover);
    CGContextRelease(context);
    book_use_cover(pixels.bytes, (int)columns, (int)rows);
}

#pragma mark - Buttons

/// One `book_button` for each button, or `nil` when the book cannot be painted. `fit` tells whether they have enough room, and
/// `height` how much of the front `book_paint_front()` keeps free for them.
- (NSData *)placesOfTitles:(NSArray<NSArray<NSString *> *> *)titles onFrontOf:(const book_info *)book size:(CGSize)size height:(float *)height fit:(BOOL *)fit {
    const size_t count = _buttonFont ? titles.count : 0;
    NSMutableData *labels = [NSMutableData dataWithLength:count * 2 * sizeof(char *)];
    NSMutableData *places = [NSMutableData dataWithLength:count * sizeof(book_button)];
    const char **label = labels.mutableBytes;
    for (size_t index = 0; index < count; index++) {
        label[index * 2] = titles[index].firstObject.UTF8String;
        label[index * 2 + 1] = titles[index].lastObject.UTF8String;
    }
    const book_row row = book_fit_buttons(book, (float)size.width, (float)size.height, label, (int)count, height, places.mutableBytes);
    *fit = row != BOOK_ROW_TOO_LARGE;
    return row == BOOK_ROW_FAILED ? nil : places;
}

- (NSArray<LWBookButton *> *)buttonsWithTitles:(NSArray<NSArray<NSString *> *> *)titles
                                        places:(NSData *)places
                                        filled:(NSUInteger)filled
                                        ofBook:(const book_info *)book
                                          font:(CTFontRef)font
                                         scale:(CGFloat)scale {
    const book_button *place = places.bytes;
    NSMutableArray<LWBookButton *> *buttons = [NSMutableArray array];
    for (NSUInteger index = 0; index < places.length / sizeof(book_button); index++, place++) {
        LWBookButton *button = [LWBookButton new];
        button.frame = CGRectMake(place->box.x, place->box.y, place->box.w, place->box.h);
        button.filled = index == filled;
        button.titles = @[titles[index].firstObject, titles[index].lastObject];
        NSMutableArray *labels = [NSMutableArray array];
        for (NSString *title in button.titles) {
            [labels addObject:[self label:title on:place font:font color:button.isFilled ? book->color : book->ink scale:scale]];
        }
        button.labels = labels;
        [buttons addObject:button];
    }
    return buttons;
}

/// The lettering stands in the middle by its own width, because a sign the font lacks comes from another one here. A button wider
/// than a picture can be shows only the beginning of it.
- (id)label:(NSString *)title on:(const book_button *)place font:(CTFontRef)font color:(uint32_t)color scale:(CGFloat)scale {
    CGContextRef context = LWCreateContext(NULL, (size_t)ui_pixels_of(fminf(place->box.w, UI_LONGEST), (float)scale),
                                           (size_t)ui_pixels_of(place->box.h, (float)scale), _painted);
    CGContextScaleCTM(context, scale, scale);
    CGContextSetShouldSmoothFonts(context, false);
    CGColorRef ink = CGColorCreateSRGB(((color >> 16) & 255) / 255., ((color >> 8) & 255) / 255., (color & 255) / 255., 1);
    NSAttributedString *text = [[NSAttributedString alloc] initWithString:title attributes:@{
        (id)kCTFontAttributeName : (__bridge id)font,
        (id)kCTForegroundColorAttributeName : (__bridge id)ink,
    }];
    CTLineRef line = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)text);
    const double width = CTLineGetTypographicBounds(line, NULL, NULL, NULL);
    CGContextSetTextPosition(context, round(place->box.w - width) / 2, place->box.h - place->baseline);
    CTLineDraw(line, context);
    CGImageRef image = CGBitmapContextCreateImage(context);
    CFRelease(line);
    CGColorRelease(ink);
    CGContextRelease(context);
    return [self pictureForScreen:image];
}

#pragma mark - Pixels

/// Takes a picture over and returns it in the colors of the screen, or as it is where there is nothing to convert.
- (id)pictureForScreen:(CGImageRef CF_CONSUMED)image {
    if (!image || !_screen || CFEqual(CGImageGetColorSpace(image), _screen)) {
        return CFBridgingRelease(image);
    }
    const size_t width = CGImageGetWidth(image), height = CGImageGetHeight(image);
    CGContextRef context = LWCreateContext(NULL, width, height, _screen);
    // A screen whose colors no bitmap can have leaves the conversion to Core Animation.
    if (!context) {
        return CFBridgingRelease(image);
    }
    CGContextSetBlendMode(context, kCGBlendModeCopy);
    CGContextDrawImage(context, CGRectMake(0, 0, (CGFloat)width, (CGFloat)height), image);
    CGImageRef converted = CGBitmapContextCreateImage(context);
    CGContextRelease(context);
    if (!converted) {
        return CFBridgingRelease(image);
    }
    CGImageRelease(image);
    return CFBridgingRelease(converted);
}

/// Wraps painted pixels, and converts them only for a screen with other colors.
- (id)imageOfSize:(CGSize)size scale:(CGFloat)scale paint:(LWPaint)paint {
    const size_t width = (size_t)ui_pixels_of((float)size.width, (float)scale);
    const size_t height = (size_t)ui_pixels_of((float)size.height, (float)scale);
    NSMutableData *pixels = [NSMutableData dataWithLength:width * height * UI_PIXEL_BYTES];
    if (width == 0 || height == 0 || !paint((float)size.width, (float)size.height, (float)scale, pixels.mutableBytes)) {
        return nil;
    }
    CGDataProviderRef provider = CGDataProviderCreateWithCFData((__bridge CFDataRef)pixels);
    CGImageRef image = CGImageCreate(width, height, 8, 8 * UI_PIXEL_BYTES, width * UI_PIXEL_BYTES, _painted, kPixelOrder, provider, NULL,
                                     false, kCGRenderingIntentDefault);
    CGDataProviderRelease(provider);
    return [self pictureForScreen:image];
}

@end
