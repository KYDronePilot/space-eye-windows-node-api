#include <napi.h>

namespace StartupTaskAPI {
    Napi::Value GetState(const Napi::CallbackInfo& info);
    Napi::Value RequestEnable(const Napi::CallbackInfo& info);
    Napi::Value Disable(const Napi::CallbackInfo& info);

    Napi::Object Init(Napi::Env env, Napi::Object exports);
}
