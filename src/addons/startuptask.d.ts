export interface StartupTaskReturnObject {
    output: number
    task_res: number
}

export function GetState(taskId: string): Promise<StartupTaskReturnObject>
export function RequestEnable(taskId: string): Promise<StartupTaskReturnObject>
export function Disable(taskId: string): Promise<StartupTaskReturnObject>
