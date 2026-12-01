#import <Foundation/Foundation.h>
#import <WebRTC/WebRTC.h>
#import "CameraFrameProcessing.h"

@protocol ExternalVideoProcessingDelegate
- (RTC_OBJC_TYPE(RTCVideoFrame) * _Nonnull)onFrame:(RTC_OBJC_TYPE(RTCVideoFrame) * _Nonnull)frame;
@end

@interface VideoProcessingAdapter : NSObject <RTCVideoCapturerDelegate>

/// A camera's adapter (see initWithRTCVideoSource:kind:).
- (_Nonnull instancetype)initWithRTCVideoSource:(RTCVideoSource* _Nonnull)source;

/// [kind]: what the capture films; a camera's frames go through the
/// CameraFrameProcessor of the process, a screen's do not.
- (_Nonnull instancetype)initWithRTCVideoSource:(RTCVideoSource* _Nonnull)source
                                           kind:(FlutterWebRTCFrameSource)kind;

/// The capture number of this adapter's frames now (CameraFrameProcessor).
- (uint64_t)capture;

/// A new capture number from now on: called when a camera capture starts
/// or stops, before the first frame of the new state.
- (void)beginCapture;

/// beginCapture of [capturer]'s adapter, if its delegate is one.
+ (void)beginCaptureOfCapturer:(RTCVideoCapturer* _Nullable)capturer;

/// [capturer] switches its device: its frames have no number (0) until the
/// new device films and has settled (CameraCaptureNumber).
+ (void)beginSwitchOfCapturer:(RTCVideoCapturer* _Nullable)capturer;

/// The new device of [capturer] films.
+ (void)endSwitchOfCapturer:(RTCVideoCapturer* _Nullable)capturer;

- (void)addProcessing:(_Nonnull id<ExternalVideoProcessingDelegate>)processor;

- (void)removeProcessing:(_Nonnull id<ExternalVideoProcessingDelegate>)processor;

- (RTCVideoSource* _Nonnull) source;

@end
