#import "PKCanvas.h"

int main(void) {
    @autoreleasepool {
        PKCanvas *spine = [[PKCanvas alloc] initWithWidth:41 height:540 scale:2];
        if (!spine) return 1;
        printf("%zu bytes\n", (size_t)spine.pixels.length);
    }
    return 0;
}
