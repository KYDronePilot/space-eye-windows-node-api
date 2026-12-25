# SpaceEye Windows Node API

Native Windows API for [SpaceEye app](https://github.com/KYDronePilot/SpaceEye),
to set multi-monitor wallpaper images, control its Windows Store startup task
and request Store reviews.

## Info

This package utilizes the
[`node-addon-api`](https://github.com/nodejs/node-addon-api) to interface NodeJS
directly with the `win32`
[`IDesktopWallpaper`](https://docs.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-idesktopwallpaper)
API in C++, to set the wallpaper on Windows computers. This package is designed
specifically for use with the [SpaceEye
app](https://github.com/KYDronePilot/SpaceEye).

## Startup task

`StartupTask` wraps the WinRT
[`StartupTask`](https://learn.microsoft.com/en-us/uwp/api/windows.applicationmodel.startuptask)
class, which starts a packaged app (such as a Windows Store build) when the user
logs in. The task must be declared in the app's manifest, and the calls only
work in a process running with the package's identity. Otherwise they reject
with an `HResultError`.

```ts
import { StartupTask } from 'space-eye-windows-node-api'

const state = await StartupTask.GetState('MyStartupTask')
if (state === StartupTask.StartupTaskState.disabled) {
    // Resolves with the new state. Windows doesn't enable a task that the user
    // or a policy has disabled.
    await StartupTask.RequestEnable('MyStartupTask')
} else if (state === StartupTask.StartupTaskState.enabled) {
    await StartupTask.Disable('MyStartupTask')
}
```

## Store review

`StoreReview.RequestRateAndReview` shows the Microsoft Store's dialog for rating
and reviewing the app, with the WinRT
[`StoreContext.RequestRateAndReviewAppAsync`](https://learn.microsoft.com/en-us/uwp/api/windows.services.store.storecontext.requestrateandreviewappasync)
method. It takes the handle of the window that owns the dialog, which is what
`getNativeWindowHandle` of an Electron `BrowserWindow` returns, and resolves
once the customer has closed the dialog.

```ts
import { StoreReview } from 'space-eye-windows-node-api'

const result = await StoreReview.RequestRateAndReview(window.getNativeWindowHandle())
if (result.status === StoreReview.StoreRateAndReviewStatus.succeeded) {
    // The customer submitted a rating or review
}
```

The result has the same values as the WinRT
[`StoreRateAndReviewResult`](https://learn.microsoft.com/en-us/uwp/api/windows.services.store.storerateandreviewresult)
class:

- `status`: `succeeded` (0), `canceledByUser` (1), `networkError` (2) or
  `error` (3).
- `wasUpdated`: whether the request ended with the rating or review being
  updated.
- `extendedError`: the error code of the request (an `HRESULT`), which is 0 if
  nothing went wrong.

The dialog only works in an app installed from the Microsoft Store, on Windows
10 version 1809 or later. Otherwise the call rejects with an `HResultError`. It
rejects with a `TypeError` if the window handle isn't a `Buffer` long enough to
hold one. Call it on the app's UI thread, which is where the main process of an
Electron app runs its JavaScript.

The package ships a prebuilt x64 binary, so nothing is compiled on install.

## Related

- [SpaceEye](https://github.com/KYDronePilot/SpaceEye) - The main SpaceEye app
- [space-eye-icons](https://github.com/KYDronePilot/space-eye-icons) - Icons for
  SpaceEye app
- [SpaceEyeSatelliteConfig](https://github.com/KYDronePilot/SpaceEyeSatelliteConfig) -
  Config of available satellite views for SpaceEye app
- [space-eye-mac-node-api](https://github.com/KYDronePilot/space-eye-mac-node-api) -
  Native Mac API for SpaceEye app, to set multi-monitor wallpaper images
