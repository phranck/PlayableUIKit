//
//  LWBookAssets.h
//  Copyright © 2026 LAYERED. All rights reserved.
//

#import <Foundation/Foundation.h>
#import <books/book.h>

NS_ASSUME_NONNULL_BEGIN

/**
 Where a font or texture of the books lies.

 @param asset Any but `BOOK_ASSET_COUNT`.
 @return The bundled file.
 */
FOUNDATION_EXPORT NSURL *LWBookAssetURL(book_asset asset);

NS_ASSUME_NONNULL_END
