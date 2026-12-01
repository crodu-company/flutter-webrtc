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

/// What a processor gives for one frame: the frame to send in its place
/// and, for a frame that may go out only for a while (a picture composed
/// with something that ages), the time by which it must reach the video
/// source. The time is checked as the frame is handed over (handleFrame):
/// past it, the frame is not sent.
@interface CameraProcessedFrame : NSObject

/// [frame], sent whenever it is handed over (no time limit).
- (instancetype)initWithFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame NS_SWIFT_NAME(init(frame:));

/// [frame], sent only if it is handed to the video source by [deliverByNs]:
/// nanoseconds of the host's monotonic clock, CLOCK_UPTIME_RAW (the clock
/// of mach_absolute_time, of DispatchTime.uptimeNanoseconds and of a camera
/// frame's timeStampNs). 0: no limit.
- (instancetype)initWithFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame
                  deliverByNs:(uint64_t)deliverByNs NS_SWIFT_NAME(init(frame:deliverByNs:))
    NS_DESIGNATED_INITIALIZER;

- (instancetype)init NS_UNAVAILABLE;

@property(readonly) RTC_OBJC_TYPE(RTCVideoFrame) *frame;
@property(readonly) uint64_t deliverByNs;

@end

/// The one processor of camera frames of the process (for example a
/// background effect). It sees every frame of every camera capture before
/// the frame reaches WebRTC's video source, the encoder and the local
/// preview; never a frame of a shared screen.
@protocol CameraFrameProcessor <NSObject>

/// [frame] of a capture of [source] (a camera). [capture] is a number that
/// changes whenever a camera capture starts, stops or switches its device,
/// and is never used twice in the process: what is known of one capture
/// number (a mask, a size) never holds for another. Returns the frame to
/// send in its place with the time by which it must reach the video source
/// (CameraProcessedFrame), or nil to send no frame at all. Runs on the
/// capture's queue; an exception raised in it sends no frame.
- (nullable CameraProcessedFrame *)processCameraFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame
                                               source:(FlutterWebRTCFrameSource)source
                                              capture:(uint64_t)capture
    NS_SWIFT_NAME(processCameraFrame(_:source:capture:));

@optional
/// A camera frame was not sent because of what the processor did or gave
/// ([reason]): "exception", it raised (a failure); "expired", the frame it
/// gave was past its time as it was handed over (no failure). Counted by
/// it, never only logged.
- (void)cameraFrameNotSent:(NSString *)reason NS_SWIFT_NAME(cameraFrameNotSent(_:));

@end

/// The capture number of one camera capture. A start or a stop gives a new
/// number at once. A switch of the device on the same capturer gives 0 (no
/// number: nothing known of a capture holds for its frames) from its start
/// for the rest of that capturer's life, whenever a frame of either device
/// comes; a new number comes only with a new capture (a new capturer and
/// adapter). Thread-safe.
@interface CameraCaptureNumber : NSObject

/// The number of a frame that comes now; 0 once the capturer switched.
@property(readonly) uint64_t number;

/// A start or a stop: a new number from now on (still 0 after a switch).
- (void)restart;

/// The capturer switches its device: 0 from now on, for good.
- (void)deviceSwitched;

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
/// one, and the frame it returns goes to [deliver], within the same guard
/// as [performWhileNoFrameInFlight:]. Nil or an exception: nothing is
/// delivered. A frame whose time (deliverByNs) has passed right before
/// [deliver] is not delivered either, and the processor is told
/// ("expired").
+ (void)handleFrame:(RTC_OBJC_TYPE(RTCVideoFrame) *)frame
             source:(FlutterWebRTCFrameSource)source
            capture:(uint64_t)capture
            deliver:(void (NS_NOESCAPE ^)(RTC_OBJC_TYPE(RTCVideoFrame) *))deliver
    NS_SWIFT_NAME(handle(_:source:capture:deliver:));

@end

NS_ASSUME_NONNULL_END
