#import "CheckersEnginePlugin.h"
#import "ffi.h"

@implementation CheckersEnginePlugin
+ (void)registerWithRegistrar:(NSObject<FlutterPluginRegistrar>*)registrar {
  if (registrar == NULL) {
    checkers_engine_create();
    checkers_engine_dispose(0);
  }
}
@end
