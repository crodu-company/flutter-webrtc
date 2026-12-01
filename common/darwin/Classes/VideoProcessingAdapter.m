#import "VideoProcessingAdapter.h"
#import <os/lock.h>
#import <stdatomic.h>

@implementation VideoProcessingAdapter {
  RTCVideoSource* _videoSource;
  CGSize _frameSize;
  NSArray<id<ExternalVideoProcessingDelegate>>* _processors;
  os_unfair_lock _lock;
  FlutterWebRTCFrameSource _kind;
  CameraCaptureNumber* _number;
}

- (instancetype)initWithRTCVideoSource:(RTCVideoSource*)source {
  return [self initWithRTCVideoSource:source kind:FlutterWebRTCFrameSourceCamera];
}

- (instancetype)initWithRTCVideoSource:(RTCVideoSource*)source kind:(FlutterWebRTCFrameSource)kind {
  self = [super init];
  if (self) {
    _lock = OS_UNFAIR_LOCK_INIT;
    _videoSource = source;
    _processors = [NSArray<id<ExternalVideoProcessingDelegate>> new];
    _kind = kind;
    _number = [CameraCaptureNumber new];
  }
  return self;
}

- (uint64_t)capture {
  return [_number numberAt:[CameraCaptureNumber now]];
}

- (void)beginCapture {
  [_number restart];
}

+ (VideoProcessingAdapter*)adapterOf:(RTCVideoCapturer*)capturer {
  id delegate = capturer.delegate;
  return [delegate isKindOfClass:[VideoProcessingAdapter class]] ? (VideoProcessingAdapter*)delegate : nil;
}

+ (void)beginSwitchOfCapturer:(RTCVideoCapturer*)capturer {
  VideoProcessingAdapter* adapter = [self adapterOf:capturer];
  if (adapter != nil) [adapter->_number beginSwitch];
}

+ (void)endSwitchOfCapturer:(RTCVideoCapturer*)capturer {
  VideoProcessingAdapter* adapter = [self adapterOf:capturer];
  if (adapter != nil) [adapter->_number endSwitchAt:[CameraCaptureNumber now]];
}

+ (void)beginCaptureOfCapturer:(RTCVideoCapturer*)capturer {
  [[self adapterOf:capturer] beginCapture];
}

- (RTCVideoSource* _Nonnull) source {
    return _videoSource;
}

- (void)addProcessing:(id<ExternalVideoProcessingDelegate>)processor {
  os_unfair_lock_lock(&_lock);
  _processors = [_processors arrayByAddingObject:processor];
  os_unfair_lock_unlock(&_lock);
}

- (void)removeProcessing:(id<ExternalVideoProcessingDelegate>)processor {
  os_unfair_lock_lock(&_lock);
  _processors = [_processors
      filteredArrayUsingPredicate:[NSPredicate predicateWithBlock:^BOOL(id evaluatedObject,
                                                                        NSDictionary* bindings) {
        return evaluatedObject != processor;
      }]];
  os_unfair_lock_unlock(&_lock);
}

- (void)setSize:(CGSize)size {
  _frameSize = size;
}

- (void)capturer:(RTC_OBJC_TYPE(RTCVideoCapturer) *)capturer
    didCaptureVideoFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame {
  os_unfair_lock_lock(&_lock);
  for (id<ExternalVideoProcessingDelegate> processor in _processors) {
    frame = [processor onFrame:frame];
  }
  RTCVideoSource* source = _videoSource;
  [CameraFrameProcessing handleFrame:frame
                              source:_kind
                             capture:[_number numberAt:[CameraCaptureNumber now]]
                             deliver:^(RTC_OBJC_TYPE(RTCVideoFrame) * out) {
                               [source capturer:capturer didCaptureVideoFrame:out];
                             }];
  os_unfair_lock_unlock(&_lock);
}

@end
