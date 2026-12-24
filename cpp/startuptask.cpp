#include "startuptask.h"

#include <Windows.h>
#include <roapi.h>
#include <wrl.h>
#include <wrl/wrappers/corewrappers.h>
#include <windows.foundation.h>
#include <windows.applicationmodel.h>
#include <string>

using ABI::Windows::ApplicationModel::IStartupTask;
using ABI::Windows::ApplicationModel::IStartupTaskStatics;
using ABI::Windows::ApplicationModel::StartupTask;
using ABI::Windows::ApplicationModel::StartupTaskState;
using ABI::Windows::ApplicationModel::StartupTaskState_Disabled;
using ABI::Windows::Foundation::IAsyncOperation;
using ABI::Windows::Foundation::IAsyncOperationCompletedHandler;
using Microsoft::WRL::Callback;
using Microsoft::WRL::ClassicCom;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::FtmBase;
using Microsoft::WRL::Implements;
using Microsoft::WRL::RuntimeClassFlags;
using Microsoft::WRL::Wrappers::HStringReference;

namespace {
    enum class Operation { GetState, RequestEnable, Disable };

    // Handlers that Windows may call on any thread, since they are free-threaded
    typedef Implements<RuntimeClassFlags<ClassicCom>, IAsyncOperationCompletedHandler<StartupTask*>, FtmBase>
        TaskRetrievedHandler;
    typedef Implements<RuntimeClassFlags<ClassicCom>, IAsyncOperationCompletedHandler<StartupTaskState>, FtmBase>
        EnableRequestedHandler;

    // One call from JavaScript.
    //
    // Every call into the startup task API is made on the JavaScript thread. The completion
    // handlers only schedule the next step back onto that thread.
    struct Request {
        Request(Napi::Env env, Operation operation)
            : operation(operation), deferred(Napi::Promise::Deferred::New(env)) {}

        Operation operation;
        Napi::Promise::Deferred deferred;
        Napi::ThreadSafeFunction next_step;
        bool ro_initialized = false;
        ComPtr<IAsyncOperation<StartupTask*>> get_operation;
        ComPtr<IAsyncOperation<StartupTaskState>> enable_operation;
    };

    // Settle the promise with the result and free the request.
    void Finish(Napi::Env env, Request* request, HRESULT task_res, StartupTaskState state) {
        request->get_operation.Reset();
        request->enable_operation.Reset();
        if (request->ro_initialized) {
            RoUninitialize();
        }

        auto obj = Napi::Object::New(env);
        obj.Set(Napi::String::New(env, "output"), Napi::Number::New(env, static_cast<int>(state)));
        obj.Set(Napi::String::New(env, "task_res"), Napi::Number::New(env, task_res));
        request->deferred.Resolve(obj);

        request->next_step.Release();
        delete request;
    }

    // Last step of RequestEnable: the request to enable the task has completed.
    void OnEnableRequested(Napi::Env env, Napi::Function, Request* request) {
        StartupTaskState state = StartupTaskState_Disabled;
        HRESULT task_res = request->enable_operation->GetResults(&state);
        Finish(env, request, task_res, state);
    }

    // Second step of every operation: the lookup of the task has completed.
    void OnTaskRetrieved(Napi::Env env, Napi::Function, Request* request) {
        ComPtr<IStartupTask> task;
        StartupTaskState state = StartupTaskState_Disabled;

        // Fails with the lookup's own error if the lookup failed
        HRESULT task_res = request->get_operation->GetResults(&task);
        if (SUCCEEDED(task_res) && task == nullptr) {
            task_res = HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
        }

        if (SUCCEEDED(task_res) && request->operation == Operation::RequestEnable) {
            task_res = task->RequestEnableAsync(&request->enable_operation);
            if (SUCCEEDED(task_res)) {
                auto handler = Callback<EnableRequestedHandler>(
                    [request](IAsyncOperation<StartupTaskState>*, AsyncStatus) -> HRESULT {
                        request->next_step.NonBlockingCall(request, OnEnableRequested);
                        return S_OK;
                    }
                );
                task_res = handler ? request->enable_operation->put_Completed(handler.Get()) : E_OUTOFMEMORY;
            }
            if (SUCCEEDED(task_res)) {
                // OnEnableRequested finishes the request
                return;
            }
        }

        if (SUCCEEDED(task_res) && request->operation == Operation::Disable) {
            task_res = task->Disable();
        }
        if (SUCCEEDED(task_res)) {
            task_res = task->get_State(&state);
        }
        Finish(env, request, task_res, state);
    }

    // First step of every operation: look up the task with the ID given from JavaScript.
    Napi::Value Start(const Napi::CallbackInfo& info, Operation operation) {
        Napi::Env env = info.Env();
        if (info.Length() < 1 || !info[0].IsString()) {
            Napi::TypeError::New(env, "The task ID must be a string").ThrowAsJavaScriptException();
            return env.Undefined();
        }
        std::u16string task_id_u16 = info[0].As<Napi::String>().Utf16Value();
        std::wstring task_id(task_id_u16.begin(), task_id_u16.end());

        Request* request = new Request(env, operation);
        Napi::Promise promise = request->deferred.Promise();
        request->next_step = Napi::ThreadSafeFunction::New(
            env, Napi::Function::New(env, [](const Napi::CallbackInfo&) {}), "StartupTask", 0, 1
        );

        HRESULT task_res = RoInitialize(RO_INIT_SINGLETHREADED);
        request->ro_initialized = SUCCEEDED(task_res);
        // RPC_E_CHANGED_MODE: the thread is already initialized in another mode, which works too
        if (SUCCEEDED(task_res) || task_res == RPC_E_CHANGED_MODE) {
            ComPtr<IStartupTaskStatics> statics;
            task_res = RoGetActivationFactory(
                HStringReference(RuntimeClass_Windows_ApplicationModel_StartupTask).Get(), IID_PPV_ARGS(&statics)
            );
            if (SUCCEEDED(task_res)) {
                task_res = statics->GetAsync(
                    HStringReference(task_id.c_str(), static_cast<unsigned int>(task_id.length())).Get(),
                    &request->get_operation
                );
            }
            if (SUCCEEDED(task_res)) {
                auto handler = Callback<TaskRetrievedHandler>(
                    [request](IAsyncOperation<StartupTask*>*, AsyncStatus) -> HRESULT {
                        request->next_step.NonBlockingCall(request, OnTaskRetrieved);
                        return S_OK;
                    }
                );
                task_res = handler ? request->get_operation->put_Completed(handler.Get()) : E_OUTOFMEMORY;
            }
        }
        if (FAILED(task_res)) {
            Finish(env, request, task_res, StartupTaskState_Disabled);
        }
        return promise;
    }
}

Napi::Value StartupTaskAPI::GetState(const Napi::CallbackInfo& info) {
    return Start(info, Operation::GetState);
}

Napi::Value StartupTaskAPI::RequestEnable(const Napi::CallbackInfo& info) {
    return Start(info, Operation::RequestEnable);
}

Napi::Value StartupTaskAPI::Disable(const Napi::CallbackInfo& info) {
    return Start(info, Operation::Disable);
}

Napi::Object StartupTaskAPI::Init(Napi::Env env, Napi::Object exports) {
    exports.Set(
        "GetState", Napi::Function::New(env, StartupTaskAPI::GetState)
    );
    exports.Set(
        "RequestEnable", Napi::Function::New(env, StartupTaskAPI::RequestEnable)
    );
    exports.Set(
        "Disable", Napi::Function::New(env, StartupTaskAPI::Disable)
    );

    return exports;
}
