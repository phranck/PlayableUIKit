#import "PKCanvas.h"
#import <ui/geometry.h>

@implementation PKCanvas

- (nullable instancetype)initWithWidth:(CGFloat)width
                                height:(CGFloat)height
                                 scale:(CGFloat)scale {
    self = [super init];
    if (!self) return nil;

    int columns = ui_pixels_of(width, scale);
    int rows = ui_pixels_of(height, scale);
    if (columns <= 0 || rows <= 0) return nil;

    _pixelWidth = columns;
    _pixelHeight = rows;
    _bytesPerRow = _pixelWidth * UI_PIXEL_BYTES;
    _pixels = [NSMutableData dataWithLength:_bytesPerRow * _pixelHeight];
    return _pixels ? self : nil;
}

@end
