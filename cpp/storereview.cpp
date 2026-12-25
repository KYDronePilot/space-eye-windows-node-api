#include "storereview.h"

#include <Windows.h>
#include <roapi.h>
#include <ShObjIdl.h>
#include <wrl.h>
#include <wrl/wrappers/corewrappers.h>
#include <windows.foundation.h>
#include <windows.services.store.h>
#include <cstring>

using ABI::Windows::Foundation::IAsyncOperation;
using ABI::Windows::Foundation::IAsyncOperationCompletedHandler;
using ABI::Windows::Services::Store::IStoreContext;
using ABI::Windows::Services::Store::IStoreContext4;
using ABI::Windows::Services::Store::IStoreContextStatics;
using ABI::Windows::Services::Store::IStoreRateAndReviewResult;
using ABI::Windows::Services::Store::StoreRateAndReviewResult;
using ABI::Windows::Services::Store::StoreRateAndReviewStatus;
using ABI::Windows::Services::Store::StoreRateAndReviewStatus_Error;
using Microsoft::WRL::Callback;
using Microsoft::WRL::ClassicCom;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::FtmBase;
using Microsoft::WRL::Implements;
using Microsoft::WRL::RuntimeClassFlags;
using Microsoft::WRL::Wrappers::HStringReference;

namespace {
    // Handler that Windows may call on any thread, since it is free-threaded
    typedef Implements<
        RuntimeClassFlags<ClassicCom>, IAsyncOperationCompletedHandler<StoreRateAndReviewResult*>, FtmBase
    > ReviewCompletedHandler;

    // One call from JavaScript.
    //
    // Every call into the Store API is made on the JavaScript thread, which has to be the app's UI
    // thread for the dialog to be shown. The completion handler only schedules the last step back
    // onto that thread.
    struct Request {
        explicit Request(Napi::Env env) : deferred(Napi::Promise::Deferred::New(env)) {}

        Napi::Promise::Deferred deferred;
        Napi::ThreadSafeFunction next_step;
        bool ro_initialized = false;
        // Kept until the request is finished, so the dialog doesn't outlive the context it is for
        ComPtr<IStoreContext> context;
        ComPtr<IAsyncOperation<StoreRateAndReviewResult*>> review_operation;
    };

    // Settle the promise with the result and free the request.
    void Finish(
        Napi::Env env, Request* request, HRESULT review_res, StoreRateAndReviewStatus status, bool was_updated,
        HRESULT extended_error
    ) {
        request->review_operation.Reset();
        request->context.Reset();
        if (request->ro_initialized) {
            RoUninitialize();
        }

        auto obj = Napi::Object::New(env);
        obj.Set(Napi::String::New(env, "status"), Napi::Number::New(env, static_cast<int>(status)));
        obj.Set(Napi::String::New(env, "was_updated"), Napi::Boolean::New(env, was_updated));
        obj.Set(Napi::String::New(env, "extended_error"), Napi::Number::New(env, extended_error));
        obj.Set(Napi::String::New(env, "review_res"), Napi::Number::New(env, review_res));
        request->deferred.Resolve(obj);

        request->next_step.Release();
        delete request;
    }

    // Last step: the dialog has been closed, or it couldn't be shown.
    void OnReviewCompleted(Napi::Env env, Napi::Function, Request* request) {
        ComPtr<IStoreRateAndReviewResult> result;
        StoreRateAndReviewStatus status = StoreRateAndReviewStatus_Error;
        boolean was_updated = false;
        HRESULT extended_error = S_OK;

        // Fails with the request's own error if the request failed
        HRESULT review_res = request->review_operation->GetResults(&result);
        if (SUCCEEDED(review_res) && result == nullptr) {
            review_res = E_UNEXPECTED;
        }
        if (SUCCEEDED(review_res)) {
            review_res = result->get_Status(&status);
        }
        if (SUCCEEDED(review_res)) {
            review_res = result->get_WasUpdated(&was_updated);
        }
        if (SUCCEEDED(review_res)) {
            review_res = result->get_ExtendedError(&extended_error);
        }
        Finish(env, request, review_res, status, was_updated != 0, extended_error);
    }
}

// Ask the Store to show its rate and review dialog, owned by the window whose handle is given.
Napi::Value StoreReviewAPI::RequestRateAndReview(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsBuffer()) {
        Napi::TypeError::New(env, "The window handle must be a Buffer").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    Napi::Buffer<uint8_t> handle = info[0].As<Napi::Buffer<uint8_t>>();
    if (handle.Length() < sizeof(HWND)) {
        Napi::TypeError::New(env, "The window handle Buffer is too short to hold a window handle")
            .ThrowAsJavaScriptException();
        return env.Undefined();
    }
    // The Buffer holds the handle itself, the way Electron's `getNativeWindowHandle` returns it
    HWND hwnd = nullptr;
    std::memcpy(&hwnd, handle.Data(), sizeof(HWND));

    Request* request = new Request(env);
    Napi::Promise promise = request->deferred.Promise();
    request->next_step = Napi::ThreadSafeFunction::New(
        env, Napi::Function::New(env, [](const Napi::CallbackInfo&) {}), "StoreReview", 0, 1
    );

    HRESULT review_res = RoInitialize(RO_INIT_SINGLETHREADED);
    request->ro_initialized = SUCCEEDED(review_res);
    // RPC_E_CHANGED_MODE: the thread is already initialized in another mode, which works too
    if (SUCCEEDED(review_res) || review_res == RPC_E_CHANGED_MODE) {
        ComPtr<IStoreContextStatics> statics;
        ComPtr<IInitializeWithWindow> initialize_with_window;
        ComPtr<IStoreContext4> context4;

        review_res = RoGetActivationFactory(
            HStringReference(RuntimeClass_Windows_Services_Store_StoreContext).Get(), IID_PPV_ARGS(&statics)
        );
        if (SUCCEEDED(review_res)) {
            review_res = statics->GetDefault(&request->context);
        }
        // A desktop app has to say which window owns the dialog, or the request fails
        if (SUCCEEDED(review_res)) {
            review_res = request->context.As(&initialize_with_window);
        }
        if (SUCCEEDED(review_res)) {
            review_res = initialize_with_window->Initialize(hwnd);
        }
        // Fails with E_NOINTERFACE before Windows 10 version 1809, which has no such dialog
        if (SUCCEEDED(review_res)) {
            review_res = request->context.As(&context4);
        }
        if (SUCCEEDED(review_res)) {
            review_res = context4->RequestRateAndReviewAppAsync(&request->review_operation);
        }
        if (SUCCEEDED(review_res)) {
            auto handler = Callback<ReviewCompletedHandler>(
                [request](IAsyncOperation<StoreRateAndReviewResult*>*, AsyncStatus) -> HRESULT {
                    request->next_step.NonBlockingCall(request, OnReviewCompleted);
                    return S_OK;
                }
            );
            review_res = handler ? request->review_operation->put_Completed(handler.Get()) : E_OUTOFMEMORY;
        }
    }
    if (FAILED(review_res)) {
        Finish(env, request, review_res, StoreRateAndReviewStatus_Error, false, S_OK);
    }
    return promise;
}

Napi::Object StoreReviewAPI::Init(Napi::Env env, Napi::Object exports) {
    exports.Set(
        "RequestRateAndReview", Napi::Function::New(env, StoreReviewAPI::RequestRateAndReview)
    );

    return exports;
}
