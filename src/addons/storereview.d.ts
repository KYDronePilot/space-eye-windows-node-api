export interface StoreReviewReturnObject {
    status: number
    was_updated: boolean
    extended_error: number
    review_res: number
}

export function RequestRateAndReview(windowHandle: Buffer): Promise<StoreReviewReturnObject>
