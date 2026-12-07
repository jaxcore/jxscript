// Unicode's "j" template asks Foundation for the user's preferred hour field.
#import <Foundation/Foundation.h>

const char *jx_mac_hour_cycle(void) {
    @autoreleasepool {
        NSString *pattern = [NSDateFormatter dateFormatFromTemplate:@"j" options:0
                                                             locale:NSLocale.autoupdatingCurrentLocale];
        BOOL quoted = NO;
        for (NSUInteger i = 0; i < pattern.length; i++) {
            unichar c = [pattern characterAtIndex:i];
            if (c == '\'') quoted = !quoted;
            if (!quoted) {
                switch (c) {
                    case 'K': return "h11";
                    case 'h': return "h12";
                    case 'H': return "h23";
                    case 'k': return "h24";
                }
            }
        }
        return NULL;
    }
}
