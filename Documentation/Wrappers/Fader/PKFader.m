#import "PKFader.h"
#import "bridge.h"

@implementation PKFader {
    demo_fader *_handle;
}

- (nullable instancetype)init {
    self = [super init];
    if (!self) return nil;
    _handle = demo_open();
    return _handle ? self : nil;
}

- (void)dealloc {
    demo_close(_handle);
}

- (float)level {
    return demo_level(_handle);
}

- (BOOL)stepUp:(BOOL)up atTime:(NSTimeInterval)seconds {
    return demo_step(_handle, up, seconds);
}

- (nullable NSData *)paint {
    NSMutableData *frame = [NSMutableData dataWithLength:demo_bytes()];
    if (!frame || !demo_paint(_handle, frame.mutableBytes, frame.length)) return nil;
    return frame;
}
@end
