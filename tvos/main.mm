// Apple TV shell: a GLES layer, game controllers, sound and saved games. Everything else is in src/.
#import <UIKit/UIKit.h>
#import <GameController/GameController.h>
#import <AVFoundation/AVFoundation.h>
#import <OpenGLES/ES3/gl.h>
#import <QuartzCore/QuartzCore.h>
#include "../src/game.h"

std::string platformLoad() { NSString *s = [NSUserDefaults.standardUserDefaults stringForKey:@"save"]; return s ? std::string(s.UTF8String) : std::string(); }
static BOOL gMeasure; // started with -measure: plays by itself, shows its speed, and leaves the saved game alone
void platformSave(const std::string &d) { if (!gMeasure) [NSUserDefaults.standardUserDefaults setObject:[NSString stringWithUTF8String:d.c_str()] forKey:@"save"]; }
std::string platformAsset(const char *n) { return std::string(NSBundle.mainBundle.resourcePath.UTF8String) + "/" + n; }

@interface GLView : UIView
@end
@implementation GLView
+ (Class)layerClass { return [CAEAGLLayer class]; }
@end

@interface PlayController : GCEventViewController
@end
@implementation PlayController {
    EAGLContext *_gl; GLuint _fb, _rb; GLint _w, _h; CADisplayLink *_link; AVAudioEngine *_audio; AVAudioSourceNode *_source;
    CFTimeInterval _last; double _work, _cpu; int _frames; BOOL _ready, _active, _half; int _good;
}
- (void)loadView { self.view = [[GLView alloc] initWithFrame:UIScreen.mainScreen.bounds]; }
- (void)viewDidLoad {
    [super viewDidLoad];
    self.controllerUserInteractionEnabled = YES;                 // on the title screen Menu leaves the app, as tvOS expects
    CAEAGLLayer *layer = (CAEAGLLayer *)self.view.layer; layer.opaque = YES;
    self.view.contentScaleFactor = 1920.0 / UIScreen.mainScreen.bounds.size.width;
    layer.drawableProperties = @{kEAGLDrawablePropertyRetainedBacking : @NO, kEAGLDrawablePropertyColorFormat : kEAGLColorFormatRGBA8};
    _gl = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
    if (!_gl || ![EAGLContext setCurrentContext:_gl]) { NSLog(@"Tallwind: no OpenGL ES 3 context"); return; }
    glGenFramebuffers(1, &_fb); glBindFramebuffer(GL_FRAMEBUFFER, _fb);
    glGenRenderbuffers(1, &_rb); glBindRenderbuffer(GL_RENDERBUFFER, _rb);
    [_gl renderbufferStorage:GL_RENDERBUFFER fromDrawable:layer];
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, _rb);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_WIDTH, &_w); glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_HEIGHT, &_h);
    city.build();
    if (!gfx.init(_w, _h, 1280.f / _w)) NSLog(@"Tallwind: framebuffer incomplete");
    gfx.target = _fb; gfx.res = .85f; game.init(); _ready = _active = YES;
    NSLog(@"Tallwind: %dx%d, %s", _w, _h, glGetString(GL_RENDERER));
    [self startAudio];
    _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)]; _link.preferredFramesPerSecond = 60;
    [_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    NSNotificationCenter *n = NSNotificationCenter.defaultCenter;
    [n addObserver:self selector:@selector(pause) name:UIApplicationWillResignActiveNotification object:nil];
    [n addObserver:self selector:@selector(resume) name:UIApplicationDidBecomeActiveNotification object:nil];
    [n addObserver:self selector:@selector(startAudio) name:AVAudioEngineConfigurationChangeNotification object:nil];
}
- (void)startAudio {
    if (!_audio) {
        [AVAudioSession.sharedInstance setCategory:AVAudioSessionCategoryAmbient error:nil]; [AVAudioSession.sharedInstance setActive:YES error:nil];
        _audio = [AVAudioEngine new]; AVAudioFormat *f = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:44100 channels:2];
        _source = [[AVAudioSourceNode alloc] initWithFormat:f renderBlock:^OSStatus(BOOL *, const AudioTimeStamp *, AVAudioFrameCount count, AudioBufferList *out) {
            static float mix[8192]; float *l = (float *)out->mBuffers[0].mData, *r = (float *)out->mBuffers[out->mNumberBuffers > 1 ? 1 : 0].mData;
            for (AVAudioFrameCount at = 0; at < count;) { int n = (int)MIN(count - at, 4096u); audioMix(mix, n); for (int i = 0; i < n; i++) { l[at + i] = mix[i * 2]; r[at + i] = mix[i * 2 + 1]; } at += n; }
            return noErr; }];
        [_audio attachNode:_source]; [_audio connect:_source to:_audio.mainMixerNode format:f];
    }
    NSError *e = nil; if (!_audio.isRunning && ![_audio startAndReturnError:&e]) NSLog(@"Tallwind: no sound: %@", e);
}
- (void)pause { if (!_ready) return; _active = NO; _link.paused = YES; if (game.screen == Screen::Play) { game.screen = Screen::Pause; game.menu = 0; } game.save(); [_audio pause]; glFinish(); }
- (void)resume { if (!_ready) return; _active = YES; _last = 0; _link.paused = NO; [self startAudio]; }
- (Pad)readPad {
    Pad p; GCExtendedGamepad *g = nil; GCMicroGamepad *m = nil;
    for (GCController *c in GCController.controllers) { if (c.extendedGamepad) { if (!g || c == GCController.current) g = c.extendedGamepad; } else if (c.microGamepad) m = c.microGamepad; }
    if (g) {
        p.lx = g.leftThumbstick.xAxis.value; p.ly = g.leftThumbstick.yAxis.value; p.rx = g.rightThumbstick.xAxis.value; p.ry = g.rightThumbstick.yAxis.value;
        p.a = g.buttonA.pressed; p.b = g.buttonB.pressed; p.x = g.buttonX.pressed; p.y = g.buttonY.pressed; p.l1 = g.leftShoulder.pressed; p.r1 = g.rightShoulder.pressed;
        p.l2 = g.leftTrigger.value > .35f; p.r2 = g.rightTrigger.value > .35f; p.up = g.dpad.up.pressed; p.down = g.dpad.down.pressed; p.left = g.dpad.left.pressed; p.right = g.dpad.right.pressed; p.menu = g.buttonMenu.pressed;
    } else if (m) {
        m.reportsAbsoluteDpadValues = NO; p.remote = true; p.lx = m.dpad.xAxis.value; p.ly = m.dpad.yAxis.value; p.a = m.buttonA.pressed; p.x = m.buttonX.pressed; p.menu = m.buttonMenu.pressed;
    }
    return p;
}
- (void)tick:(CADisplayLink *)link {
    if (!_active) return;
    CFTimeInterval now = link.timestamp; float dt = _last > 0 ? (float)(now - _last) : 1 / 60.f; _last = now; dt = clampf(dt, 1 / 120.f, 1 / 15.f);
    [EAGLContext setCurrentContext:_gl];
    Pad pad = gMeasure ? Pad() : [self readPad]; CFTimeInterval began = CACurrentMediaTime();
    if (gMeasure) { static double t = 0; t += dt; bool tap = fmod(t, .8) < .15; if (game.screen != Screen::Play) pad.a = tap; else { game.tut = 99; pad.ly = 1; pad.r2 = t > 6; pad.a = game.p.move == Move::Ground && tap; } }
    game.frame(pad, dt); BOOL title = game.screen == Screen::Title; if (self.controllerUserInteractionEnabled != title) self.controllerUserInteractionEnabled = title;
    game.draw();
    GLenum gone = GL_COLOR_ATTACHMENT0; (void)gone; glBindRenderbuffer(GL_RENDERBUFFER, _rb); [_gl presentRenderbuffer:GL_RENDERBUFFER];
    // Hold the frame rate by changing the internal resolution. If even the smallest size misses 60, run at a steady 30 with a sharper picture.
    _cpu += CACurrentMediaTime() - began; _work += dt; if (++_frames < (_half ? 30 : 45)) return;
    double avg = _work / _frames, want = _half ? 1 / 30.0 : 1 / 60.0, cpu = _cpu / _frames * 1000; _work = _cpu = 0; _frames = 0;
    if (gMeasure) { char s[96]; snprintf(s, 96, "%.1f fps, picture %d%%, code %.1f ms, %d draws", 1 / avg, int(gfx.res * 100 + .5f), cpu, gfx.drawCalls); game.meter = s; }
    if (avg > want * 1.08) { _good = 0; if (gfx.res > .56f) gfx.res = MAX(.55f, gfx.res - .08f); else if (!_half) { _half = YES; gfx.res = .85f; _link.preferredFramesPerSecond = 30; } }
    else if (++_good > 6 && gfx.res < 1) { gfx.res = MIN(1.f, gfx.res + .04f); _good = 0; }
    static int n = 0; if (++n % 12 == 1) NSLog(@"Tallwind: %.1f fps, scale %.2f, %d calls", 1 / avg, gfx.res, gfx.drawCalls);
}
@end

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation AppDelegate
- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)o {
    gMeasure = [NSProcessInfo.processInfo.arguments containsObject:@"-measure"]; app.idleTimerDisabled = YES; self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds]; self.window.rootViewController = [PlayController new]; [self.window makeKeyAndVisible]; return YES;
}
@end
int main(int argc, char *argv[]) { @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(AppDelegate.class)); } }
