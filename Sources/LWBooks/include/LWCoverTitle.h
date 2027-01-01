//
//  LWCoverTitle.h
//  Copyright © 2026 LAYERED. All rights reserved.
//

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// A title in the look of its cover, as pieces from left to right. Each one is `[text, font, color]`: its letters, the number of its
/// font for `book_title_font`, 0 where the binding decides, and its color as `"#rrggbb"`. It can be written as JSON as it is.
typedef NSArray<NSArray *> LWTitleParts;

/// Places in a piece of a title, and how many there are.
enum { LWTitlePartText, LWTitlePartFont, LWTitlePartColor, LWTitlePartLength };

/**
 Checks pieces that come from a file or another device.

 @param value Anything.
 @param title The title of the podcast.
 @return The pieces, or `nil` unless there are at most `BOOK_PARTS` of them, each has a known font and a color, and together they
         spell the title, apart from the case of its letters and the length of its blanks. No pieces at all are right for every title.
 */
FOUNDATION_EXPORT LWTitleParts *_Nullable LWTitlePartsFrom(id _Nullable value, NSString *title);

/**
 Finds out how a cover writes a title: the font, the case and the color of each letter.

 The lettering is read on this device, and each word of the title found in it is compared with the same word in every title
 font. This takes a second or more, so it never belongs on the main thread. One cover is compared at a time.

 @param cover The cover, best with 300 pixels or more at its longer edge.
 @param title The title of the podcast.
 @return The title for `LWBook.titleParts`. It is empty when the cover does not show the title, or the title has Chinese, Japanese or
         Korean letters, which no title font has. `nil` when the text recognition of the system failed, which can work at the next
         launch.
 */
FOUNDATION_EXPORT LWTitleParts *_Nullable LWTitlePartsOfCover(CGImageRef cover, NSString *title);

NS_ASSUME_NONNULL_END
