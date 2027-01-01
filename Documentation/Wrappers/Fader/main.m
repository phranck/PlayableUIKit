#import "PKFader.h"

int main(void) {
    @autoreleasepool {
        PKFader *volume = [[PKFader alloc] init];
        NSData *before = [volume paint];
        if (!before || ![volume stepUp:YES atTime:0.1]) return 1;
        NSData *after = [volume paint];
        if (!after) return 1;
        fprintf(stderr, "%.0f%%\n", 100 * volume.level);
        NSFileHandle *output = NSFileHandle.fileHandleWithStandardOutput;
        [output writeData:before];
        [output writeData:after];
    }
    return 0;
}
