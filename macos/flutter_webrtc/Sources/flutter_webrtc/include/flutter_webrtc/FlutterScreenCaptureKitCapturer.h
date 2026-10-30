#import <Foundation/Foundation.h>
#import <WebRTC/WebRTC.h>

NS_ASSUME_NONNULL_BEGIN

@interface FlutterScreenCaptureKitCapturer : NSObject

- (instancetype)initWithDelegate:(id<RTCVideoCapturerDelegate>)delegate;

// Called once when the system stops the stream on its own (the "Stop
// sharing" item in the macOS menu bar, a display unplugged), from
// SCStreamDelegate stream:didStopWithError:. Not called after
// stopCaptureWithCompletion:.
@property(nonatomic, copy, nullable) void (^onStopped)(NSError* _Nullable error);

- (void)startCaptureWithFPS:(NSInteger)fps
                   sourceId:(NSString* _Nullable)sourceId
                  onStarted:(void (^ _Nonnull)(NSError * _Nullable error))onStarted;

- (void)stopCaptureWithCompletion:(void (^ _Nonnull)(void))completion;

@end

NS_ASSUME_NONNULL_END
