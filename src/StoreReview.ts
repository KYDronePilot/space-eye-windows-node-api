import { StoreReview as StoreReviewRaw } from './addons'
import { HResultError } from './IDesktopWallpaper'

export { HResultError }

/**
 * How a request to rate and review the app ended.
 *
 * Same values as the `Windows.Services.Store.StoreRateAndReviewStatus` enum.
 */
export enum StoreRateAndReviewStatus {
    /**
     * The customer submitted a rating or review.
     */
    succeeded = 0,

    /**
     * The customer closed the dialog without submitting anything.
     */
    canceledByUser = 1,

    /**
     * The request failed because of a network problem.
     */
    networkError = 2,

    /**
     * The request failed for another reason.
     */
    error = 3,
}

/**
 * Result of a request to rate and review the app.
 *
 * Same values as the `Windows.Services.Store.StoreRateAndReviewResult` class.
 */
export interface StoreRateAndReviewResult {
    /**
     * How the request ended.
     */
    status: StoreRateAndReviewStatus

    /**
     * Whether the request ended with the rating or review being updated.
     */
    wasUpdated: boolean

    /**
     * The error code of the request (an `HRESULT`), which is 0 if nothing went wrong.
     */
    extendedError: number
}

/**
 * Get the error to throw for a native call that failed.
 * @param hresult - The `HRESULT` of the call
 */
function getError(hresult: number): HResultError {
    const error = new HResultError(hresult)
    // The code in the form Windows documents it in, rather than as a negative number
    const code = (hresult >>> 0).toString(16).toUpperCase().padStart(8, '0')
    error.message = `The rate and review request failed with HRESULT 0x${code}`
    return error
}

/**
 * Show the Microsoft Store's dialog for rating and reviewing the app, resolving once the customer
 * has closed it.
 *
 * Only works in an app installed from the Microsoft Store, on Windows 10 version 1809 or later.
 * Rejects with an `HResultError` otherwise, and with a `TypeError` if the window handle isn't a
 * `Buffer` long enough to hold one. Must be called on the app's UI thread, which is where the main
 * process of an Electron app runs its JavaScript.
 * @param windowHandle - Handle (`HWND`) of the window that owns the dialog, as returned by
 * `getNativeWindowHandle` of an Electron `BrowserWindow`
 */
export async function RequestRateAndReview(
    windowHandle: Buffer
): Promise<StoreRateAndReviewResult> {
    const result = await StoreReviewRaw.RequestRateAndReview(windowHandle)
    if (result.review_res < 0) throw getError(result.review_res)
    return {
        status: result.status,
        wasUpdated: result.was_updated,
        extendedError: result.extended_error,
    }
}
