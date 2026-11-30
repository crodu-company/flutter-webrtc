#import "CameraFrameProcessing.h"

#import <pthread.h>
#import <stdatomic.h>

static pthread_rwlock_t gInFlight = PTHREAD_RWLOCK_INITIALIZER;
static id<CameraFrameProcessor> gProcessor = nil;
static _Atomic uint64_t gLastCapture = 0;

@implementation CameraFrameProcessing

+ (void)setProcessor:(id<CameraFrameProcessor>)processor {
  pthread_rwlock_wrlock(&gInFlight);
  gProcessor = processor;
  pthread_rwlock_unlock(&gInFlight);
}

+ (id<CameraFrameProcessor>)processor {
  pthread_rwlock_rdlock(&gInFlight);
  id<CameraFrameProcessor> processor = gProcessor;
  pthread_rwlock_unlock(&gInFlight);
  return processor;
}

+ (void)performWhileNoFrameInFlight:(void (NS_NOESCAPE ^)(void))change {
  pthread_rwlock_wrlock(&gInFlight);
  @try {
    change();
  } @finally {
    pthread_rwlock_unlock(&gInFlight);
  }
}

+ (uint64_t)nextCapture {
  return atomic_fetch_add(&gLastCapture, 1) + 1;
}

+ (void)handleFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame
             source:(FlutterWebRTCFrameSource)source
            capture:(uint64_t)capture
            deliver:(void (NS_NOESCAPE ^)(RTC_OBJC_TYPE(RTCVideoFrame) *))deliver {
  if (source == FlutterWebRTCFrameSourceScreen) {
    deliver(frame);
    return;
  }
  pthread_rwlock_rdlock(&gInFlight);
  @try {
    id<CameraFrameProcessor> processor = gProcessor;
    if (processor == nil) {
      deliver(frame);
      return;
    }
    RTC_OBJC_TYPE(RTCVideoFrame) *out = nil;
    @try {
      out = [processor processCameraFrame:frame source:source capture:capture];
    } @catch (NSException *exception) {
      NSLog(@"CameraFrameProcessing: the processor raised %@, frame not sent", exception.name);
      out = nil;
    }
    if (out != nil) deliver(out);
  } @finally {
    pthread_rwlock_unlock(&gInFlight);
  }
}

@end
