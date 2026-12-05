#import <Foundation/Foundation.h>
#include <stdint.h>

extern int64_t ec_c_callback(int64_t a, int64_t b);

@interface ECInteropBox : NSObject
@property (nonatomic, copy) NSString *label;
@property (nonatomic, assign) int64_t value;
- (instancetype)initWithLabel:(NSString *)label value:(int64_t)value;
- (int64_t)computeWithDelta:(int64_t)delta;
@end

@implementation ECInteropBox
- (instancetype)initWithLabel:(NSString *)label value:(int64_t)value {
    self = [super init];
    if (self) {
        _label = [label copy];
        _value = value;
    }
    return self;
}

- (int64_t)computeWithDelta:(int64_t)delta {
    return ec_c_callback(self.value, delta) + (int64_t)[self.label length];
}
@end

int64_t objc_roundtrip(const char *tag, int64_t base, int64_t delta, char *out_buf, int out_cap) {
    @autoreleasepool {
        NSString *nsTag = [NSString stringWithUTF8String:tag];
        ECInteropBox *box = [[ECInteropBox alloc] initWithLabel:nsTag value:base];
        int64_t res = [box computeWithDelta:delta];

        NSArray<NSString *> *parts = @[box.label, [NSString stringWithFormat:@"%lld", (long long)res]];
        NSString *joined = [parts componentsJoinedByString:@":"];
        const char *utf8 = [joined UTF8String];
        int i = 0;
        while (utf8[i] != '\0' && i + 1 < out_cap) {
            out_buf[i] = utf8[i];
            i++;
        }
        out_buf[i] = '\0';
        return res;
    }
}
