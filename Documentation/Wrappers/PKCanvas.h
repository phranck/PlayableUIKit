#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface PKCanvas : NSObject
@property(nonatomic, readonly) NSUInteger pixelWidth;
@property(nonatomic, readonly) NSUInteger pixelHeight;
@property(nonatomic, readonly) NSUInteger bytesPerRow;
@property(nonatomic, readonly) NSMutableData *pixels;

- (nullable instancetype)initWithWidth:(CGFloat)width
                                height:(CGFloat)height
                                 scale:(CGFloat)scale NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;
@end

NS_ASSUME_NONNULL_END
