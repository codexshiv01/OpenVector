import { CryptoUtils } from './crypto-utils';

export interface COTReceiverResult {
    receiverShare: Buffer;
}

export class COTReceiver {
    async execute(
        choiceBit: number,
        send: (data: Buffer) => Promise<void>,
        recv: (len: number) => Promise<Buffer>
    ): Promise<COTReceiverResult> {
        const A = await recv(65);

        const r = CryptoUtils.generateRandomScalar();
        const rG = CryptoUtils.scalarMultiplyBasePoint(r);

        let B: Buffer;
        if (choiceBit === 0) {
            B = rG;
        } else {
            B = CryptoUtils.pointAdd(A, rG);
        }

        await send(B);

        // k_choice = H(r * A)  — full uncompressed point
        const rA = CryptoUtils.ecPointMultiply(A, r);
        const kChoice = CryptoUtils.hashPoint(rA);

        const c0 = await recv(32);
        const c1 = await recv(32);

        let t_r: Buffer;
        if (choiceBit === 0) {
            t_r = CryptoUtils.xorBuffers(c0, kChoice);
        } else {
            t_r = CryptoUtils.xorBuffers(c1, kChoice);
        }

        return { receiverShare: t_r };
    }
}
