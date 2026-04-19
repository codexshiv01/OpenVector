import { CryptoUtils } from './crypto-utils';
import { COTReceiver } from './cot';

export interface MTAResult {
    additiveShare: Buffer;
}

export class MTAProtocol {
    private cotReceiver: COTReceiver;

    constructor() {
        this.cotReceiver = new COTReceiver();
    }

    async executeReceiver(
        secretB: Buffer,
        bitCount: number,
        send: (data: Buffer) => Promise<void>,
        recv: (len: number) => Promise<Buffer>
    ): Promise<MTAResult> {
        let totalShare: Buffer = Buffer.alloc(32) as Buffer;

        for (let i = 0; i < bitCount; i++) {
            const bit = CryptoUtils.getBit(secretB, i);

            const result = await this.cotReceiver.execute(bit, send, recv);

            totalShare = CryptoUtils.scalarAdd(totalShare, result.receiverShare) as Buffer;
        }

        return { additiveShare: totalShare };
    }
}
