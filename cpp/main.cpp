#include <napi.h>
#include "./idesktopwallpaper.h"
#include "./startuptask.h"

Napi::Object InitAll(Napi::Env env, Napi::Object exports) {
    IDesktopWallpaperAPI::Init(env, exports);
    exports.Set("StartupTask", StartupTaskAPI::Init(env, Napi::Object::New(env)));
    return exports;
}

NODE_API_MODULE(idesktopwallpaper, InitAll)
