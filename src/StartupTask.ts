import { StartupTask as StartupTaskRaw } from './addons'
import { StartupTaskReturnObject } from './addons/startuptask'
import { HResultError } from './IDesktopWallpaper'

export { HResultError }

/**
 * State of a startup task.
 *
 * Same values as the `Windows.ApplicationModel.StartupTaskState` enum.
 */
export enum StartupTaskState {
    disabled = 0,
    disabledByUser = 1,
    enabled = 2,
    disabledByPolicy = 3,
    enabledByPolicy = 4,
}

/**
 * Get the state from a native result, throwing if the native call failed.
 * @param result - The native result to check
 */
function getStateOrThrowError(result: StartupTaskReturnObject): StartupTaskState {
    if (result.task_res < 0) throw new HResultError(result.task_res)
    return result.output
}

/**
 * Get the state of one of the app's startup tasks.
 *
 * Only works in an app running with package identity (e.g. a Windows Store build), which declares
 * the task in its manifest. Rejects with an `HResultError` otherwise.
 * @param taskId - ID of the task, as declared in the app's manifest
 */
export async function GetState(taskId: string): Promise<StartupTaskState> {
    return getStateOrThrowError(await StartupTaskRaw.GetState(taskId))
}

/**
 * Request that one of the app's startup tasks be enabled.
 *
 * Windows doesn't enable a task that the user or a policy has disabled, so check the state that
 * this resolves with.
 * @param taskId - ID of the task, as declared in the app's manifest
 */
export async function RequestEnable(taskId: string): Promise<StartupTaskState> {
    return getStateOrThrowError(await StartupTaskRaw.RequestEnable(taskId))
}

/**
 * Disable one of the app's startup tasks, resolving with its state afterwards.
 * @param taskId - ID of the task, as declared in the app's manifest
 */
export async function Disable(taskId: string): Promise<StartupTaskState> {
    return getStateOrThrowError(await StartupTaskRaw.Disable(taskId))
}
