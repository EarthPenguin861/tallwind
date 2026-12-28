// Apple TV shell: a Metal layer, game controllers, sound and saved games. Everything else is in src/.
#import <UIKit/UIKit.h>
#import <GameController/GameController.h>
#import <AVFoundation/AVFoundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#include <atomic>
#include <functional>
#include <map>
#include <queue>
#include <string>
#include <vector>
#define private public // the self-test looks inside the game, like the playtester on the Pi
#include "../src/game.h"
#include "../src/playtest.h"
#include "../src/pace.h"
#undef private

static BOOL gPlain; // no saved game is read or written while testing
static NSString *testDir() { NSString *d = [NSSearchPathForDirectoriesInDomains(NSCachesDirectory, NSUserDomainMask, YES).firstObject stringByAppendingPathComponent:@"selftest"]; [NSFileManager.defaultManager createDirectoryAtPath:d withIntermediateDirectories:YES attributes:nil error:nil]; return d; }
static void testSay(const std::string &s) { NSLog(@"Tallwind test: %s", s.c_str()); if (FILE *f = fopen([testDir() stringByAppendingPathComponent:@"report.txt"].UTF8String, "a")) { fprintf(f, "%s\n", s.c_str()); fclose(f); } }
std::string platformLoad() { if (gPlain) return std::string(); NSString *s = [NSUserDefaults.standardUserDefaults stringForKey:@"save"]; return s ? std::string(s.UTF8String) : std::string(); }
static BOOL gTest; static std::atomic<bool> gBusy{false}; static float gLoud; // started with -selftest: plays the shared playtest, then photographs fixed views, then measures speed
static BOOL gAway; // started with -away as well: nobody is at the TV, so the test is silent, closes itself, and gives the TV back at the first touch
static void leaveNote(BOOL busy) { [(busy ? @"busy" : @"free") writeToFile:[testDir() stringByAppendingPathComponent:@"left.txt"] atomically:YES encoding:NSUTF8StringEncoding error:nil]; } // tells the Pi whether a half-played chapter would be lost
static BOOL gMeasure; // started with -measure: plays by itself, shows its speed, and leaves the saved game alone
void platformSave(const std::string &d) { if (!gMeasure) [NSUserDefaults.standardUserDefaults setObject:[NSString stringWithUTF8String:d.c_str()] forKey:@"save"]; }
std::string platformAsset(const char *n) { return std::string(NSBundle.mainBundle.resourcePath.UTF8String) + "/" + n; }

@interface GameView : UIView
@end
@implementation GameView
+ (Class)layerClass { return [CAMetalLayer class]; }
@end

@interface PlayController : GCEventViewController
@end
@implementation PlayController {
    id<MTLDevice> _gpu; CAMetalLayer *_layer; id<CAMetalDrawable> _drawable; id<MTLTexture> _still; int _w, _h; CADisplayLink *_link; AVAudioEngine *_audio; AVAudioSourceNode *_source;
    CFTimeInterval _last; double _work, _cpu; int _frames; BOOL _ready, _active; Pace _pace; double _chip; float _live[7];
}
- (void)loadView { self.view = [[GameView alloc] initWithFrame:UIScreen.mainScreen.bounds]; }
- (void)viewDidLoad {
    [super viewDidLoad];
    self.controllerUserInteractionEnabled = YES;                 // on the title screen Menu leaves the app, as tvOS expects
    _gpu = MTLCreateSystemDefaultDevice(); _layer = (CAMetalLayer *)self.view.layer; _w = 1920; _h = 1080;
    self.view.contentScaleFactor = _w / UIScreen.mainScreen.bounds.size.width; _layer.device = _gpu; _layer.pixelFormat = MTLPixelFormatBGRA8Unorm; _layer.opaque = YES; _layer.drawableSize = CGSizeMake(_w, _h);
    if (!_gpu || !metalInit(_gpu, [_gpu newDefaultLibrary], _layer.pixelFormat)) { NSLog(@"Tallwind: no Metal"); return; }
    __weak PlayController *me = self; GLuint screen = metalScreen(^id<MTLTexture> { PlayController *c = me; if (!c) return nil; if (c->_still) return c->_still; c->_drawable = [c->_layer nextDrawable]; return c->_drawable.texture; });
    buildWorld();
    if (!gfx.init(_w, _h, 1280.f / _w)) NSLog(@"Tallwind: framebuffer incomplete");
    gfx.gather = [NSProcessInfo.processInfo.arguments containsObject:@"-gather"]; if (gfx.gather) _pace.least = .42f; gfx.target = screen; gfx.res = _pace.res; game.init(); _ready = _active = YES;
    NSLog(@"Tallwind: %dx%d, %s", _w, _h, glGetString(GL_RENDERER));
    if (gTest) { if (gAway) [self watchForPeople]; [self selfTest]; } else { leaveNote(NO); [self startAudio]; }
    _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)]; _link.preferredFramesPerSecond = 60;
    [_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    NSNotificationCenter *n = NSNotificationCenter.defaultCenter;
    [n addObserver:self selector:@selector(pause) name:UIApplicationWillResignActiveNotification object:nil];
    [n addObserver:self selector:@selector(resume) name:UIApplicationDidBecomeActiveNotification object:nil];
    [n addObserver:self selector:@selector(startAudio) name:AVAudioEngineConfigurationChangeNotification object:nil];
}
- (void)watchForPeople {
    // Runs on the main thread while the test works in the background. The test usually sits behind the screensaver:
    // when that goes away, somebody has picked up a remote. If the game is in front, any button or stick counts.
    static int front = 0, behind = 0, age = 0; static BOOL listening = NO;
    [NSTimer scheduledTimerWithTimeInterval:.05 repeats:YES block:^(NSTimer *) {
        if (++age > 20 * 240) { testSay("gave up: four minutes"); _exit(0); }
        if (UIApplication.sharedApplication.applicationState != UIApplicationStateActive) { front = 0; behind++; return; }
        if (behind >= 30) { testSay("handed back: somebody woke the TV"); _exit(0); }
        behind = 0; if (++front < 30) return;
        listening = YES; Pad p = [self readPad];
        if (p.a || p.b || p.x || p.y || p.l1 || p.r1 || p.l2 || p.r2 || p.up || p.down || p.left || p.right || p.menu || p.l3 || p.r3 || hypotf(p.lx, p.ly) > .45f || hypotf(p.rx, p.ry) > .45f) { testSay("handed back: a controller was touched"); _exit(0); }
    }];
    [NSNotificationCenter.defaultCenter addObserverForName:UIApplicationDidEnterBackgroundNotification object:nil queue:nil usingBlock:^(NSNotification *) { if (listening) { testSay("handed back: somebody left the game"); _exit(0); } }];
}
- (void)tuneFrom:(int)n {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC / 4), dispatch_get_main_queue(), ^{ if (playtest::tune(testSay, [] { return CACurrentMediaTime(); }, n)) [self tuneFrom:n + 1]; else { testSay("finished"); _exit(0); } });
}
- (void)selfTest {
    float voice = gVoiceVol, sfxs = gSfxVol, tune = gMusicVol; gVoiceVol = gSfxVol = gMusicVol = 0; remove([testDir() stringByAppendingPathComponent:@"report.txt"].UTF8String); testSay(playtest::fmt("start %dx%d %s", _w, _h, (const char *)glGetString(GL_RENDERER)));
    if ([NSProcessInfo.processInfo.arguments containsObject:@"-tune"]) { gBusy = true; [self tuneFrom:0]; return; } // in steps: the system closes an app that blocks its start
    float res = gfx.res; gfx.res = 1; // these are drawn at full size, sharper than the game usually manages; compare them with the Pi's
    for (int i = 0; i < playtest::PICS; i++) { std::string n = playtest::picture(i); [self photograph:n]; }
    _still = nil; gfx.res = res; gBusy = true; NSTimeInterval began = NSDate.timeIntervalSinceReferenceDate;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ // the rules of the game, as fast as they will go, with nothing drawn
        roomCheck(testSay); playtest::feel(testSay); playtest::turns(testSay); playtest::threads(testSay); playtest::aims(testSay); playtest::launches(testSay); playtest::scenery(testSay); playtest::lines(testSay); playtest::sets(testSay); playtest::suits(testSay); playtest::powers(testSay); int done = playtest::story(testSay, 0, int(CHAPTERS.size())); testSay(playtest::fmt("story %d of %d chapters", done, int(CHAPTERS.size()))); testSay(playtest::fmt("time logic took %.0f s", NSDate.timeIntervalSinceReferenceDate - began));
        dispatch_async(dispatch_get_main_queue(), ^{ gVoiceVol = voice; gSfxVol = sfxs; gMusicVol = tune; gBusy = false; self->_last = 0; if (gAway && !self->_active) { testSay("finished behind the screensaver, speed and sound not measured"); _exit(0); } [self startAudio]; testSay(playtest::fmt("sound engine %s", self->_audio.isRunning ? "running" : "NOT RUNNING")); }); });
}
- (void)photograph:(const std::string &)n { // draws once without the screen and saves the picture
    if (!_still) { MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:_layer.pixelFormat width:_w height:_h mipmapped:NO]; d.usage = MTLTextureUsageRenderTarget; d.storageMode = MTLStorageModePrivate; _still = [_gpu newTextureWithDescriptor:d]; }
    std::vector<uint8_t> px(size_t(_w) * _h * 4), row(size_t(_w) * 3); game.draw(); glReadPixels(0, 0, _w, _h, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); GLenum e = glGetError();
    if (FILE *f = fopen([testDir() stringByAppendingPathComponent:[NSString stringWithFormat:@"%s.ppm", n.c_str()]].UTF8String, "wb")) { fprintf(f, "P6\n%d %d\n255\n", _w, _h); for (int y = _h - 1; y >= 0; y--) { for (int x = 0; x < _w; x++) memcpy(&row[x * 3], &px[(size_t(y) * _w + x) * 4], 3); fwrite(row.data(), 1, row.size(), f); } fclose(f); }
    testSay(playtest::fmt("picture %s, Metal errors %x", n.c_str(), e));
}
- (void)photographLive { // the outdoor views again, at the size the game settled on there: this is what the player sees. Saved as live-*.ppm
    static const struct { int spot, view; } at[] = {{0, 0}, {1, 2}, {6, 1}, {5, 7}}; const float res = gfx.res; if (game.cur >= 0) game.finishAct(false, ""); // roof and night borrow the size of the two missions outdoors
    for (auto &a : at) { gfx.res = _live[a.spot] > 0 ? _live[a.spot] : .57f; const std::string n = playtest::picture(a.view); [self photograph:"live-" + n]; testSay(playtest::fmt("live picture live-%s was drawn at %d%%, %dx%d", n.c_str(), int(gfx.res * 100 + .5f), int(gfx.w * gfx.res) & ~7, int(gfx.h * gfx.res) & ~3)); }
    gfx.res = res; _still = nil;
}
- (void)startAudio {
    if (!_audio) {
        [AVAudioSession.sharedInstance setCategory:AVAudioSessionCategoryAmbient error:nil]; [AVAudioSession.sharedInstance setActive:YES error:nil];
        _audio = [AVAudioEngine new]; AVAudioFormat *f = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:44100 channels:2];
        _source = [[AVAudioSourceNode alloc] initWithFormat:f renderBlock:^OSStatus(BOOL *, const AudioTimeStamp *, AVAudioFrameCount count, AudioBufferList *out) {
            static float mix[8192]; float *l = (float *)out->mBuffers[0].mData, *r = (float *)out->mBuffers[out->mNumberBuffers > 1 ? 1 : 0].mData;
            for (AVAudioFrameCount at = 0; at < count;) { int n = (int)MIN(count - at, 4096u); audioMix(mix, n); if (gTest) for (int i = 0; i < n * 2; i++) gLoud = MAX(gLoud, fabsf(mix[i])); for (int i = 0; i < n; i++) { l[at + i] = mix[i * 2]; r[at + i] = mix[i * 2 + 1]; } at += n; }
            return noErr; }];
        [_audio attachNode:_source]; [_audio connect:_source to:_audio.mainMixerNode format:f]; if (gAway) _audio.mainMixerNode.outputVolume = 0;
    }
    NSError *e = nil; if (!_audio.isRunning && ![_audio startAndReturnError:&e]) NSLog(@"Tallwind: no sound: %@", e);
}
- (void)pause { if (!_ready) return; _active = NO; _link.paused = YES; if (gBusy) { testSay("note: something is in front of the game"); return; } if (game.screen == Screen::Play) { game.screen = Screen::Pause; game.menu = 0; } game.save(); if (!gMeasure) leaveNote(game.cur >= 0); [_audio pause]; glFinish(); }
- (void)resume { if (!_ready) return; _active = YES; _last = 0; _link.paused = NO; if (!gBusy) [self startAudio]; }
- (Pad)readPad {
    Pad p; GCExtendedGamepad *g = nil; GCMicroGamepad *m = nil;
    for (GCController *c in GCController.controllers) { if (c.extendedGamepad) { if (!g || c == GCController.current) g = c.extendedGamepad; } else if (c.microGamepad) m = c.microGamepad; }
    if (g) {
        p.lx = g.leftThumbstick.xAxis.value; p.ly = g.leftThumbstick.yAxis.value; p.rx = g.rightThumbstick.xAxis.value; p.ry = g.rightThumbstick.yAxis.value;
        p.a = g.buttonA.pressed; p.b = g.buttonB.pressed; p.x = g.buttonX.pressed; p.y = g.buttonY.pressed; p.l1 = g.leftShoulder.pressed; p.r1 = g.rightShoulder.pressed;
        p.l2 = g.leftTrigger.value > .35f; p.r2 = g.rightTrigger.value > .35f; p.up = g.dpad.up.pressed; p.down = g.dpad.down.pressed; p.left = g.dpad.left.pressed; p.right = g.dpad.right.pressed; p.menu = g.buttonMenu.pressed; p.l3 = g.leftThumbstickButton.pressed; p.r3 = g.rightThumbstickButton.pressed;
    } else if (m) {
        m.reportsAbsoluteDpadValues = NO; p.remote = true; p.lx = m.dpad.xAxis.value; p.ly = m.dpad.yAxis.value; p.a = m.buttonA.pressed; p.x = m.buttonX.pressed; p.menu = m.buttonMenu.pressed;
    }
    return p;
}
- (void)tick:(CADisplayLink *)link {
    if (!_active || gBusy) return;
    CFTimeInterval now = link.timestamp; float dt = _last > 0 ? (float)(now - _last) : 1 / 60.f; _last = now; dt = clampf(dt, 1 / 120.f, 1 / 15.f);
    static const int spots[] = {0, 2, 3, 5, 6}; static double shown = 0; static int spot = -1; if (gTest) { shown += dt; int at = MIN(int(shown / 12), 7); if (at != spot) { spot = at; if (at == 5 || at == 6) { playtest::jumpTo(at == 5 ? ST_HUNT : ST_RESCUE); game.hurry = false; } else if (at < 5) { playtest::picture(spots[at]); game.screen = Screen::Play; } else { [self photographLive]; testSay("finished"); gTest = NO; if (gAway) _exit(0); } } }
    static playtest::Pilot pilot; static int steps = 0; Pad pad = gTest && spot >= 5 ? pilot.step(steps++) : gMeasure ? Pad() : [self readPad]; CFTimeInterval began = CACurrentMediaTime();
    if (gMeasure) { static double t = 0; t += dt; bool tap = fmod(t, .8) < .15; if (game.screen != Screen::Play) pad.a = tap; else { game.tut = 99; pad.ly = 1; pad.r2 = t > 6 && !(game.p.move != Move::Swing && !game.p.released); pad.a = game.p.move == Move::Ground && tap; } }
    // At 30 pictures a second the game still moves in steps of a 60th, so every jump and swing is the same. A press counts in the first step only.
    if (_pace.slow) game.frame(pad, dt / 2);
    game.frame(pad, _pace.slow ? dt / 2 : dt); BOOL title = game.screen == Screen::Title; if (self.controllerUserInteractionEnabled != title) self.controllerUserInteractionEnabled = title;
    game.draw();
    metalPresent(_drawable); _drawable = nil;
    // The picture is as large as the chip can manage in time, see src/pace.h. (Code time is no guide: once pictures queue up it reads 16 ms, just waiting for the screen.)
    const float chip = float(metalBusy()); const BOOL slow = _pace.slow; _pace.step(chip, dt, game.inRoom >= 0, game.sharper); gfx.res = _pace.res; if (slow != _pace.slow) _link.preferredFramesPerSecond = _pace.slow ? 30 : 60;
    if (gTest && spot >= 0 && spot < 7) _live[spot] = _live[spot] > 0 ? _live[spot] * .95f + gfx.res * .05f : gfx.res;
    _cpu += CACurrentMediaTime() - began; _work += dt; _chip += chip; if (++_frames < (_pace.slow ? 30 : 45)) return;
    double avg = _work / _frames, cpu = _cpu / _frames * 1000, busy = _chip / _frames; _work = _cpu = _chip = 0; _frames = 0; const int W = int(gfx.w * gfx.res) & ~7, H = int(gfx.h * gfx.res) & ~3;
    if (gMeasure) { char s[96]; snprintf(s, 96, "%.1f fps, picture %d%%, chip %.1f ms, code %.1f ms, %d draws", 1 / avg, int(gfx.res * 100 + .5f), busy, cpu, gfx.drawCalls); game.meter = s; }
    if (gTest) { testSay(playtest::fmt("speed place %d: %.1f fps, picture %d%%, code %.1f ms, %d draws, loudest sound %.2f, chip %.1f ms, %dx%d", spot, 1 / avg, int(gfx.res * 100 + .5f), cpu, gfx.drawCalls, gLoud, busy, W, H)); gLoud = 0; }
    static int n = 0; if (++n % 12 == 1) NSLog(@"Tallwind: %.1f fps, %dx%d, chip %.1f ms, %d calls", 1 / avg, W, H, busy, gfx.drawCalls);
}
@end

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation AppDelegate
- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)o {
    gTest = [NSProcessInfo.processInfo.arguments containsObject:@"-selftest"]; gMeasure = gTest || [NSProcessInfo.processInfo.arguments containsObject:@"-measure"]; gPlain = gMeasure; gAway = gTest && [NSProcessInfo.processInfo.arguments containsObject:@"-away"]; app.idleTimerDisabled = YES; self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds]; self.window.rootViewController = [PlayController new]; [self.window makeKeyAndVisible]; return YES;
}
@end
int main(int argc, char *argv[]) { @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(AppDelegate.class)); } }
