#include <napi.h>

namespace StoreReviewAPI {
    Napi::Value RequestRateAndReview(const Napi::CallbackInfo& info);

    Napi::Object Init(Napi::Env env, Napi::Object exports);
}
