#import <Foundation/Foundation.h>
#import <WebRTC/WebRTC.h>

NS_ASSUME_NONNULL_BEGIN

/// What a capture films. Every VideoProcessingAdapter has one; an adapter
/// that does not say is a camera, so a capture nobody marked is never sent
/// past a camera processor.
typedef NS_ENUM(NSInteger, FlutterWebRTCFrameSource) {
  FlutterWebRTCFrameSourceCamera = 0,
  FlutterWebRTCFrameSourceScreen = 1,
};

/// The one processor of camera frames of the process (for example a
/// background effect). It sees every frame of every camera capture before
/// the frame reaches WebRTC's video source, the encoder and the local
/// preview; never a frame of a shared screen.
@protocol CameraFrameProcessor <NSObject>

/// [frame] of a capture of [source] (a camera). [capture] is a number that
/// changes whenever a camera capture starts, stops or switches its device,
/// and is never used twice in the process: what is known of one capture
/// number (a mask, a size) never holds for another. Returns the frame to
/// send in its place, or nil to send no frame at all. Runs on the capture's
/// queue; an exception raised in it sends no frame.
- (nullable RTC_OBJC_TYPE(RTCVideoFrame) *)processCameraFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame
                                                        source:(FlutterWebRTCFrameSource)source
                                                       capture:(uint64_t)capture
    NS_SWIFT_NAME(processCameraFrame(_:source:capture:));

@optional
/// A camera frame was not sent because of the processor itself ([reason]:
/// "exception"): counted and told by it, never only logged.
- (void)cameraFrameNotSent:(NSString *)reason NS_SWIFT_NAME(cameraFrameNotSent(_:));

@end

/// The capture number of one camera capture. A start or a stop gives a new
/// number at once. A switch of the device on the same capturer gives 0 (no
/// number: nothing known of a capture holds for its frames) from its start
/// until [settle] seconds after the new device films, so a late frame of
/// the old device and an early one of the new never share a number with
/// anything. Thread-safe.
@interface CameraCaptureNumber : NSObject

/// The number of a frame that comes at [now] (seconds, [CameraCaptureNumber now]).
- (uint64_t)numberAt:(CFTimeInterval)now NS_SWIFT_NAME(number(at:));

/// A start or a stop: a new number from now on.
- (void)restart;

/// A switch of the device begins: 0 until it has settled.
- (void)beginSwitch;

/// The new device films since [now]: a new number from [now] + [settle].
- (void)endSwitchAt:(CFTimeInterval)now NS_SWIFT_NAME(endSwitch(at:));

/// How long after a switch frames still have no number: the longest age of
/// what a processor may keep of a capture (a mask), 0.3 s.
@property(class, readonly) CFTimeInterval settle;

/// A monotonic clock in seconds.
+ (CFTimeInterval)now NS_SWIFT_NAME(now());

@end

@interface CameraFrameProcessing : NSObject

/// Puts [processor] in front of every camera capture of the process, or
/// takes it away (nil): without one, frames go on as they always did.
+ (void)setProcessor:(nullable id<CameraFrameProcessor>)processor NS_SWIFT_NAME(setProcessor(_:));

+ (nullable id<CameraFrameProcessor>)processor NS_SWIFT_NAME(currentProcessor());

/// Runs [change] while no camera frame is between its processing and its
/// delivery to the video source: once it returns, every frame delivered
/// afterwards was processed after it. For a change of what the processor
/// does (an effect chosen, taken back).
+ (void)performWhileNoFrameInFlight:(void (NS_NOESCAPE ^)(void))change
    NS_SWIFT_NAME(performWhileNoFrameInFlight(_:));

/// A new capture number: never 0, never one given before.
+ (uint64_t)nextCapture NS_SWIFT_NAME(nextCapture());

/// The way of one frame (VideoProcessingAdapter): a screen's frame goes to
/// [deliver] as it is; a camera's goes through the processor, if there is
/// one, and what it returns goes to [deliver], within the same guard as
/// [performWhileNoFrameInFlight:]. Nil or an exception: nothing is
/// delivered.
+ (void)handleFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame
             source:(FlutterWebRTCFrameSource)source
            capture:(uint64_t)capture
            deliver:(void (NS_NOESCAPE ^)(RTC_OBJC_TYPE(RTCVideoFrame) *))deliver
    NS_SWIFT_NAME(handle(_:source:capture:deliver:));

@end

NS_ASSUME_NONNULL_END
