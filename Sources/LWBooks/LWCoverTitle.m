//
//  LWCoverTitle.m
//  Copyright © 2026 LAYERED. All rights reserved.
//

@import Vision;

#import "LWBookAssets.h"
#import "LWCoverTitle.h"
#import <titles/titles.h>

/// The longer edge of the cover the words are cut out of, in pixels.
static const size_t kPictureEdge = 1200;
/// Lettering lower than this share of the cover is small print.
static const float kLowestWord = 0.03F;
/// The part of the letters of a title that ends the reading when it was found.
static const float kEnoughLetters = 0.8F;
/// Bytes of a character in UTF-32.
enum { kCharacterBytes = sizeof(uint32_t) };

/// One color channel, or one measure, of a cover. The system reads lettering in it that hardly differs from its ground otherwise.
typedef NS_ENUM(int, LWCoverLayer) {
    LWCoverLayerAll,        ///< The cover as it is.
    LWCoverLayerRed,        ///< Red alone.
    LWCoverLayerGreen,      ///< Green alone.
    LWCoverLayerBlue,       ///< Blue alone.
    LWCoverLayerValue,      ///< The strongest channel of each pixel.
    LWCoverLayerSaturation, ///< How colorful each pixel is.
};

/// One way to look at a cover.
typedef struct {
    /// The longer edge in pixels.
    size_t edge;
    /// What is seen of it.
    LWCoverLayer layer;
    /// The part of the cover, in shares from its upper left corner.
    CGRect part;
} LWCoverSight;

/// The whole cover.
#define WHOLE {{0, 0}, {1, 1}}

/// The ways to look at a cover, the most useful ones first. Most titles are found in the first two.
static const LWCoverSight kSights[] = {
    {1200, LWCoverLayerAll, WHOLE},
    {2000, LWCoverLayerAll, WHOLE},
    {700, LWCoverLayerAll, WHOLE},
    {1200, LWCoverLayerSaturation, WHOLE},
    {1200, LWCoverLayerValue, WHOLE},
    {1200, LWCoverLayerRed, WHOLE},
    {1200, LWCoverLayerGreen, WHOLE},
    {1200, LWCoverLayerBlue, WHOLE},
    {1200, LWCoverLayerAll, {{0, 0}, {0.6, 0.6}}},
    {1200, LWCoverLayerAll, {{0.4, 0}, {0.6, 0.6}}},
    {1200, LWCoverLayerAll, {{0, 0.4}, {0.6, 0.6}}},
    {1200, LWCoverLayerAll, {{0.4, 0.4}, {0.6, 0.6}}},
    {1200, LWCoverLayerAll, {{0.2, 0.2}, {0.6, 0.6}}},
};
/// All covers are read in this many ways, because the second one finds small and thin words the first one misses.
enum { kUsualSights = 2 };

#pragma mark - Pieces

LWTitleParts *LWTitlePartsFrom(id value, NSString *title) {
    if (![value isKindOfClass:NSArray.class] || [(NSArray *)value count] > BOOK_PARTS) {
        return nil;
    }
    if (![(NSArray *)value count]) {
        return value;
    }
    NSMutableString *spelled = [NSMutableString new];
    for (id part in (NSArray *)value) {
        if (![part isKindOfClass:NSArray.class] || [(NSArray *)part count] != LWTitlePartLength) {
            return nil;
        }
        const id text = part[LWTitlePartText], font = part[LWTitlePartFont], color = part[LWTitlePartColor];
        if (![text isKindOfClass:NSString.class] || ![(NSString *)text length] || ![font isKindOfClass:NSNumber.class] ||
            ![font isEqual:@([font intValue])] || [font intValue] < 0 || [font intValue] > BOOK_TITLE_FONTS || ![color isKindOfClass:NSString.class] ||
            ![color rangeOfString:@"^#[0-9a-f]{6}\\z" options:NSRegularExpressionSearch].length) {
            return nil;
        }
        [spelled appendString:text];
    }
    // A shared shelf cleans the names it sends, so the same title can have other blanks there
    NSString *(^plain)(NSString *) = ^(NSString *text) {
        NSString *small = text.precomposedStringWithCanonicalMapping.lowercaseString;
        NSArray<NSString *> *words = [small componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        return [[words filteredArrayUsingPredicate:[NSPredicate predicateWithFormat:@"length > 0"]] componentsJoinedByString:@" "];
    };
    return [plain(spelled) isEqualToString:plain(title)] ? value : nil;
}

/// Joins letters of the same look to pieces.
/// @return No pieces where nothing is known about the title. A title in more than `BOOK_PARTS` looks ends in that of the last one there is room for.
static LWTitleParts *PartsOfLetters(const title_letter *letters, int count) {
    NSMutableArray<NSArray *> *parts = [NSMutableArray new];
    NSMutableData *text = [NSMutableData new];
    title_letter look = letters[0];
    for (int index = 0; index <= count; index++) {
        const BOOL isOver = index == count;
        if (!isOver && !letters[index].colored) {
            return @[];
        }
        const BOOL isOther = !isOver && (letters[index].font != look.font || letters[index].color != look.color);
        if (isOver || (isOther && parts.count + 1 < BOOK_PARTS)) {
            [parts addObject:@[[[NSString alloc] initWithData:text encoding:NSUTF32LittleEndianStringEncoding] ?: @"", @(look.font),
                               [NSString stringWithFormat:@"#%06x", look.color]]];
            text.length = 0;
        }
        if (!isOver) {
            look = isOther && !text.length ? letters[index] : look;
            [text appendBytes:&letters[index].character length:kCharacterBytes];
        }
    }
    return parts;
}

#pragma mark - Letters

/// The characters of a text in UTF-32, in the byte order of this device.
static NSData *CharactersOf(NSString *text) {
    return [text dataUsingEncoding:NSUTF32LittleEndianStringEncoding] ?: [NSData new];
}

/// The letters and digits of a character alone, small and without accents. Most have one, signs none and ß two.
static NSData *PlainCharactersOf(NSString *character) {
    NSString *folded = [character stringByFoldingWithOptions:NSDiacriticInsensitiveSearch | NSCaseInsensitiveSearch | NSWidthInsensitiveSearch locale:nil];
    return CharactersOf([[folded componentsSeparatedByCharactersInSet:NSCharacterSet.alphanumericCharacterSet.invertedSet] componentsJoinedByString:@""]);
}

/// A title as the library reads it.
@interface LWTitleLetters : NSObject
/// The characters, and each one as a capital and as a small letter, in UTF-32.
@property (nonatomic) NSData *written, *upper, *lower;
/// The letters and digits alone, and the place of each one as an `int`.
@property (nonatomic) NSMutableData *plain, *places;
/// All of it for the library, valid as long as this object.
@property (nonatomic, readonly) title_text text;
- (instancetype)init NS_UNAVAILABLE;
/// @param title Any title.
- (instancetype)initWithTitle:(NSString *)title NS_DESIGNATED_INITIALIZER;
@end

@implementation LWTitleLetters

- (instancetype)initWithTitle:(NSString *)title {
    if ((self = [super init])) {
        _written = CharactersOf(title.precomposedStringWithCanonicalMapping);
        _plain = [NSMutableData new];
        _places = [NSMutableData new];
        NSMutableData *upper = [NSMutableData new], *lower = [NSMutableData new];
        for (int place = 0; place < (int)(_written.length / kCharacterBytes); place++) {
            NSData *data = [_written subdataWithRange:NSMakeRange((NSUInteger)place * kCharacterBytes, kCharacterBytes)];
            NSString *character = [[NSString alloc] initWithData:data encoding:NSUTF32LittleEndianStringEncoding] ?: @"";
            NSData *capital = CharactersOf(character.uppercaseString), *small = CharactersOf(character.lowercaseString);
            [upper appendData:capital.length == kCharacterBytes ? capital : data];
            [lower appendData:small.length == kCharacterBytes ? small : data];
            NSData *plain = PlainCharactersOf(character);
            [_plain appendData:plain];
            for (NSUInteger index = 0; index < plain.length / kCharacterBytes; index++) {
                [_places appendBytes:&place length:sizeof place];
            }
        }
        _upper = upper;
        _lower = lower;
    }
    return self;
}

- (title_text)text {
    return (title_text){
        .written = self.written.bytes,
        .upper = self.upper.bytes,
        .lower = self.lower.bytes,
        .length = (int)(self.written.length / kCharacterBytes),
        .plain = self.plain.bytes,
        .places = self.places.bytes,
        .plain_length = (int)(self.plain.length / kCharacterBytes),
    };
}

@end

#pragma mark - Fonts

/// The title fonts for the comparison.
@interface LWTitleFonts : NSObject
/// The fonts, valid as long as this object.
@property (nonatomic, readonly) title_fonts *fonts;
@end

@implementation LWTitleFonts

- (instancetype)init {
    if ((self = [super init])) {
        _fonts = title_fonts_open();
        for (int number = 1; _fonts && number <= BOOK_TITLE_FONTS; number++) {
            NSData *data = [NSData dataWithContentsOfURL:LWBookAssetURL(book_title_font(number)) options:NSDataReadingMappedIfSafe error:NULL];
            title_fonts_add(_fonts, number, data.bytes, data.length, book_title_is_script(number) ? TITLE_KIND_SCRIPT : TITLE_KIND_USUAL, book_title_is_guide(number));
        }
    }
    return self;
}

- (void)dealloc {
    title_fonts_close(_fonts);
}

/// The fonts of this process. They stay for the next cover until the system needs their memory.
+ (LWTitleFonts *)sharedFonts {
    static NSCache<NSString *, LWTitleFonts *> *cache;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ cache = [NSCache new]; });
    NSString *const key = @"fonts";
    LWTitleFonts *fonts = [cache objectForKey:key];
    if (!fonts) {
        fonts = [LWTitleFonts new];
        [cache setObject:fonts forKey:key];
    }
    return fonts;
}

@end

#pragma mark - Cover

/// Keeps only one layer of a picture, as gray.
static void KeepLayer(uint8_t *pixels, size_t count, LWCoverLayer layer) {
    for (size_t index = 0; index < count; index++) {
        uint8_t *pixel = &pixels[index * TITLE_PIXEL_BYTES];
        const uint8_t most = MAX(pixel[0], MAX(pixel[1], pixel[2])), least = MIN(pixel[0], MIN(pixel[1], pixel[2]));
        uint8_t kept = most;
        if (layer == LWCoverLayerSaturation) {
            kept = most ? (uint8_t)((most - least) * UINT8_MAX / most) : 0;
        } else if (layer != LWCoverLayerValue) {
            kept = pixel[layer - LWCoverLayerRed];
        }
        pixel[0] = pixel[1] = pixel[2] = kept;
    }
}

/// Draws a cover or a part of it as red, green, blue and an unused byte in sRGB. The caller releases the context, which is `NULL` without memory.
static CGContextRef CreateSight(CGImageRef cover, const LWCoverSight *sight) CF_RETURNS_RETAINED {
    const CGFloat width = (CGFloat)CGImageGetWidth(cover) * sight->part.size.width, height = (CGFloat)CGImageGetHeight(cover) * sight->part.size.height;
    const CGFloat scale = (CGFloat)sight->edge / MAX(width, height);
    const size_t across = (size_t)MAX(1, round(width * scale)), down = (size_t)MAX(1, round(height * scale));
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef context = CGBitmapContextCreate(NULL, across, down, 8, across * TITLE_PIXEL_BYTES, space, (CGBitmapInfo)kCGImageAlphaNoneSkipLast);
    CGColorSpaceRelease(space);
    if (!context) {
        return NULL;
    }
    const CGFloat wide = (CGFloat)across / sight->part.size.width, high = (CGFloat)down / sight->part.size.height;
    CGContextSetInterpolationQuality(context, kCGInterpolationHigh);
    CGContextDrawImage(context, CGRectMake(-sight->part.origin.x * wide, -(1 - CGRectGetMaxY(sight->part)) * high, wide, high), cover);
    if (sight->layer != LWCoverLayerAll) {
        KeepLayer(CGBitmapContextGetData(context), across * down, sight->layer);
    }
    return context;
}

/// Passes on a word the system has read.
/// @param word Its letters.
/// @param place Its corners in the part of the cover that was read.
/// @param sight That part.
/// @param shape Height of the whole cover by its width.
static void AddWord(title_search *search, NSString *word, VNRectangleObservation *place, float confidence, const LWCoverSight *sight, float shape) {
    NSData *text = CharactersOf(word.precomposedStringWithCanonicalMapping), *plain = PlainCharactersOf(word);
    title_word found = {
        .text = text.bytes,
        .length = (int)(text.length / kCharacterBytes),
        .plain = plain.bytes,
        .plain_length = (int)(plain.length / kCharacterBytes),
        .confidence = confidence,
    };
    const CGPoint corners[] = {place.topLeft, place.topRight, place.bottomRight, place.bottomLeft};
    for (int corner = 0; corner < TITLE_CORNERS / 2; corner++) {
        found.corners[2 * corner] = (float)(sight->part.origin.x + corners[corner].x * sight->part.size.width);
        found.corners[2 * corner + 1] = (float)(sight->part.origin.y + (1 - corners[corner].y) * sight->part.size.height);
    }
    const float across = found.corners[6] - found.corners[0], down = (found.corners[7] - found.corners[1]) * shape;
    if (hypotf(across, down) >= kLowestWord * MAX(1, shape)) {
        title_search_add(search, &found);
    }
}

/// Reads a cover in one way.
/// @return `NO` when the text recognition of the system failed.
static BOOL ReadSight(CGImageRef cover, const LWCoverSight *sight, title_search *search) {
    CGContextRef context = CreateSight(cover, sight);
    const id image = context ? CFBridgingRelease(CGBitmapContextCreateImage(context)) : nil;
    CGContextRelease(context);
    VNRecognizeTextRequest *request = [VNRecognizeTextRequest new];
    request.recognitionLevel = VNRequestTextRecognitionLevelAccurate;
    request.recognitionLanguages = @[@"de-DE", @"en-US"];
    request.usesLanguageCorrection = NO;
    if (!image || ![[[VNImageRequestHandler alloc] initWithCGImage:(__bridge CGImageRef)image options:@{}] performRequests:@[request] error:NULL]) {
        return NO;
    }

    const float shape = (float)CGImageGetHeight(cover) / (float)CGImageGetWidth(cover);
    NSRegularExpression *words = [NSRegularExpression regularExpressionWithPattern:@"\\S+" options:0 error:NULL];
    for (VNRecognizedTextObservation *observation in request.results) {
        VNRecognizedText *line = [observation topCandidates:1].firstObject;
        NSString *text = line.string ?: @"";
        for (NSTextCheckingResult *match in [words matchesInString:text options:0 range:NSMakeRange(0, text.length)]) {
            VNRectangleObservation *place = [line boundingBoxForRange:match.range error:NULL];
            if (place) {
                AddWord(search, [text substringWithRange:match.range], place, line.confidence, sight, shape);
            }
        }
    }
    return YES;
}

/// Reads a cover until enough of the title was found.
/// @return `NO` when the text recognition of the system failed before anything was read.
static BOOL ReadCover(CGImageRef cover, title_search *search, int letters) {
    BOOL isRead = NO;
    for (size_t index = 0; index < sizeof kSights / sizeof *kSights; index++) {
        @autoreleasepool {
            // An empty word finds nothing, and the answer is what was found so far
            const title_word none = {.plain_length = 0};
            if (index >= kUsualSights && (float)title_search_add(search, &none) >= kEnoughLetters * (float)letters) {
                return YES;
            }
            isRead = ReadSight(cover, &kSights[index], search) || isRead;
        }
        if (!isRead) {
            return NO;
        }
    }
    return YES;
}

/// Does the work of `LWTitlePartsOfCover` for a title that can be on a cover.
static LWTitleParts *PartsOnCover(CGImageRef cover, LWTitleLetters *letters) {
    const title_text text = letters.text;
    const LWCoverSight whole = {kPictureEdge, LWCoverLayerAll, WHOLE};
    CGContextRef context = CreateSight(cover, &whole);
    if (!context) {
        return nil;
    }
    const title_picture picture = {CGBitmapContextGetData(context), (int)CGBitmapContextGetWidth(context), (int)CGBitmapContextGetHeight(context)};
    title_search *search = title_search_open(&text, &picture);
    NSMutableData *looks = [NSMutableData dataWithLength:(NSUInteger)text.length * sizeof(title_letter)];
    LWTitleFonts *fonts = LWTitleFonts.sharedFonts;
    const BOOL isDone = search && fonts.fonts && ReadCover(cover, search, text.plain_length) &&
        title_search_finish(search, fonts.fonts, looks.mutableBytes);
    title_search_close(search);
    CGContextRelease(context);
    return isDone ? PartsOfLetters(looks.bytes, text.length) : nil;
}

LWTitleParts *LWTitlePartsOfCover(CGImageRef cover, NSString *title) {
    LWTitleLetters *letters = [[LWTitleLetters alloc] initWithTitle:title];
    const title_text text = letters.text;
    if (text.length > TITLE_LETTERS || text.plain_length < 1 ||
        [title rangeOfString:@"[\\p{Han}\\p{Hiragana}\\p{Katakana}\\p{Hangul}]" options:NSRegularExpressionSearch].length) {
        return @[];
    }
    @autoreleasepool {
        @synchronized (LWTitleFonts.class) {
            return PartsOnCover(cover, letters);
        }
    }
}
