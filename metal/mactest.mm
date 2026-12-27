// Draws the playtest's fixed views with Metal on a Mac and writes them as pictures: mactest ASSETS LIBRARY OUTDIR
#import <Foundation/Foundation.h>
#include <atomic>
#include <functional>
#include <map>
#include <queue>
#include <string>
#include <vector>
#define private public
#include "../src/game.h"
#include "../src/playtest.h"
#undef private
static std::string assets; std::string platformLoad() { return ""; } void platformSave(const std::string&) {} std::string platformAsset(const char* n) { return assets + "/" + n; }
int main(int argc, char** argv) { @autoreleasepool {
    if (argc < 4) return 2; assets = argv[1]; const std::string dir = argv[3]; const int W = 1280, H = 720; id<MTLDevice> d = MTLCreateSystemDefaultDevice(); if (!d) { printf("no Metal here\n"); return 1; }
    NSError* e = nil; id<MTLLibrary> lib = [d newLibraryWithURL:[NSURL fileURLWithPath:@(argv[2])] error:&e]; if (!metalInit(d, lib, MTLPixelFormatBGRA8Unorm)) { NSLog(@"no library: %@", e); return 1; }
    MTLTextureDescriptor* t = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:W height:H mipmapped:NO]; t.usage = MTLTextureUsageRenderTarget; t.storageMode = MTLStorageModePrivate; id<MTLTexture> pic = [d newTextureWithDescriptor:t];
    buildWorld(); if (!gfx.init(W, H, 1)) printf("no framebuffer\n"); gfx.target = metalScreen(^id<MTLTexture> { return pic; }); gAudioInline = true; game.init(); printf("%s\n", (const char*)glGetString(GL_RENDERER));
    std::vector<uint8_t> px(size_t(W) * H * 4); int bad = 0;
    for (int i = 0; i < playtest::PICS + playtest::MORE; i++) @autoreleasepool {
        const std::string n = i < playtest::PICS ? playtest::picture(i) : playtest::more(i - playtest::PICS); game.draw(); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); const int err = int(glGetError()); bad += err; printf("picture %s, %d draws, %d errors\n", n.c_str(), gfx.drawCalls, err);
        if (FILE* f = fopen((dir + "/pt-" + n + ".ppm").c_str(), "wb")) { fprintf(f, "P6\n%d %d\n255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[size_t(y * W + x) * 4], 1, 3, f); fclose(f); }
    }
    printf("%s\n", bad ? "FAIL" : "all drawn"); return bad != 0; } }
