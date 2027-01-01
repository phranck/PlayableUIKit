#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN
@interface PKFader : NSObject
- (nullable instancetype)init;
@property(nonatomic, readonly) float level;
- (BOOL)stepUp:(BOOL)up atTime:(NSTimeInterval)seconds;
- (nullable NSData *)paint;
@end
NS_ASSUME_NONNULL_END
