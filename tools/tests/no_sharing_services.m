// For tests only, loaded with DYLD_INSERT_LIBRARIES: there are no sharing
// services. See launch_test.sh.
#import <AppKit/AppKit.h>
#import <objc/runtime.h>

static NSArray* NoServices(id self, SEL command, NSArray* items) {
  return @[];
}

__attribute__((constructor)) static void Install(void) {
  Method method = class_getClassMethod([NSSharingService class],
                                       @selector(sharingServicesForItems:));
  if (method) {
    method_setImplementation(method, (IMP)NoServices);
  }
}
