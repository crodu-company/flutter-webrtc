#import "CameraFrameProcessing.h"

#import <os/lock.h>
#import <pthread.h>
#import <stdatomic.h>
#import <time.h>

static pthread_rwlock_t gInFlight = PTHREAD_RWLOCK_INITIALIZER;
static id<CameraFrameProcessor> gProcessor = nil;
static _Atomic uint64_t gLastCapture = 0;

/// Tells [processor] that a frame was not sent ([reason]); an exception of
/// its own there is only logged.
static void TellNotSent(id<CameraFrameProcessor> processor, NSString *reason) {
  if (![processor respondsToSelector:@selector(cameraFrameNotSent:)]) return;
  @try {
    [processor cameraFrameNotSent:reason];
  } @catch (NSException *again) {
    NSLog(@"CameraFrameProcessing: the processor raised again, %@", again.name);
  }
}

@implementation CameraProcessedFrame

- (instancetype)initWithFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame {
  return [self initWithFrame:frame deliverByNs:0];
}

- (instancetype)initWithFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame deliverByNs:(uint64_t)deliverByNs {
  self = [super init];
  if (self) {
    _frame = frame;
    _deliverByNs = deliverByNs;
  }
  return self;
}

@end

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
    CameraProcessedFrame *out = nil;
    @try {
      out = [processor processCameraFrame:frame source:source capture:capture];
    } @catch (NSException *exception) {
      NSLog(@"CameraFrameProcessing: the processor raised %@, frame not sent", exception.name);
      TellNotSent(processor, @"exception");
      return;
    }
    if (out == nil) return;
    // Right before the video source, under the same guard: a frame past its
    // time (the capture's thread stopped after the processor) is not sent.
    if (out.deliverByNs != 0 && clock_gettime_nsec_np(CLOCK_UPTIME_RAW) > out.deliverByNs) {
      TellNotSent(processor, @"expired");
      return;
    }
    deliver(out.frame);
  } @finally {
    pthread_rwlock_unlock(&gInFlight);
  }
}

@end

@implementation CameraCaptureNumber {
  os_unfair_lock _lock;
  uint64_t _number;
  BOOL _switched;
}

- (instancetype)init {
  self = [super init];
  if (self) {
    _lock = OS_UNFAIR_LOCK_INIT;
    _number = [CameraFrameProcessing nextCapture];
    _switched = NO;
  }
  return self;
}

- (uint64_t)number {
  os_unfair_lock_lock(&_lock);
  uint64_t number = _number;
  os_unfair_lock_unlock(&_lock);
  return number;
}

- (void)restart {
  os_unfair_lock_lock(&_lock);
  _number = _switched ? 0 : [CameraFrameProcessing nextCapture];
  os_unfair_lock_unlock(&_lock);
}

- (void)deviceSwitched {
  os_unfair_lock_lock(&_lock);
  _switched = YES;
  _number = 0;
  os_unfair_lock_unlock(&_lock);
}

@end
