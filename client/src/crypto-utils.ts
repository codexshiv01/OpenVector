import * as crypto from 'crypto';

const SECP256K1_ORDER = BigInt('0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141');
const FIELD_P = BigInt('0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F');

export class CryptoUtils {
    static generateRandomScalar(): Buffer {
        let scalar: Buffer;
        do {
            scalar = crypto.randomBytes(32);
        } while (this.bufferToBigInt(scalar) >= SECP256K1_ORDER || this.bufferToBigInt(scalar) === 0n);
        return scalar;
    }

    static bufferToBigInt(buf: Buffer): bigint {
        return BigInt('0x' + buf.toString('hex'));
    }

    static bigIntToBuffer(n: bigint): Buffer {
        let val = ((n % SECP256K1_ORDER) + SECP256K1_ORDER) % SECP256K1_ORDER;
        let hex = val.toString(16).padStart(64, '0');
        return Buffer.from(hex, 'hex');
    }

    static scalarAdd(a: Buffer, b: Buffer): Buffer {
        return this.bigIntToBuffer((this.bufferToBigInt(a) + this.bufferToBigInt(b)) % SECP256K1_ORDER);
    }

    static scalarSub(a: Buffer, b: Buffer): Buffer {
        return this.bigIntToBuffer((this.bufferToBigInt(a) - this.bufferToBigInt(b) + SECP256K1_ORDER) % SECP256K1_ORDER);
    }

    static scalarMul(a: Buffer, b: Buffer): Buffer {
        return this.bigIntToBuffer((this.bufferToBigInt(a) * this.bufferToBigInt(b)) % SECP256K1_ORDER);
    }

    static scalarNeg(a: Buffer): Buffer {
        return this.bigIntToBuffer((SECP256K1_ORDER - this.bufferToBigInt(a)) % SECP256K1_ORDER);
    }

    static scalarMultiplyBasePoint(scalar: Buffer): Buffer {
        const ecdh = crypto.createECDH('secp256k1');
        ecdh.setPrivateKey(scalar);
        return Buffer.from(ecdh.getPublicKey());
    }

    static ecPointMultiply(point: Buffer, scalar: Buffer): Buffer {
        const px = this.bufferToBigInt(point.subarray(1, 33));
        const py = this.bufferToBigInt(point.subarray(33, 65));
        const k = this.bufferToBigInt(scalar);

        const [rx, ry] = this.ecScalarMul(px, py, k);

        const result = Buffer.alloc(65);
        result[0] = 0x04;
        Buffer.from(rx.toString(16).padStart(64, '0'), 'hex').copy(result, 1);
        Buffer.from(ry.toString(16).padStart(64, '0'), 'hex').copy(result, 33);
        return result;
    }

    static pointAdd(p: Buffer, q: Buffer): Buffer {
        const px = this.bufferToBigInt(p.subarray(1, 33));
        const py = this.bufferToBigInt(p.subarray(33, 65));
        const qx = this.bufferToBigInt(q.subarray(1, 33));
        const qy = this.bufferToBigInt(q.subarray(33, 65));

        const [rx, ry] = this.ecAdd(px, py, qx, qy);

        const result = Buffer.alloc(65);
        result[0] = 0x04;
        Buffer.from(rx.toString(16).padStart(64, '0'), 'hex').copy(result, 1);
        Buffer.from(ry.toString(16).padStart(64, '0'), 'hex').copy(result, 33);
        return result;
    }

    static pointSub(p: Buffer, q: Buffer): Buffer {
        const qy = this.bufferToBigInt(q.subarray(33, 65));
        const negQ = Buffer.alloc(65);
        negQ[0] = 0x04;
        q.copy(negQ, 1, 1, 33);
        const negY = (FIELD_P - qy) % FIELD_P;
        Buffer.from(negY.toString(16).padStart(64, '0'), 'hex').copy(negQ, 33);
        return this.pointAdd(p, negQ);
    }

    static hashPoint(point: Buffer): Buffer {
        return crypto.createHash('sha256').update(point).digest();
    }

    static xorBuffers(a: Buffer, b: Buffer): Buffer {
        const result = Buffer.alloc(32);
        for (let i = 0; i < 32; i++) {
            result[i] = a[i] ^ b[i];
        }
        return result;
    }

    static getBit(scalar: Buffer, bitIndex: number): number {
        const byteIdx = 31 - Math.floor(bitIndex / 8);
        const bitIdx = bitIndex % 8;
        return (scalar[byteIdx] >> bitIdx) & 1;
    }

    static scalarToHex(s: Buffer): string {
        return '0x' + s.toString('hex');
    }

    private static modInverse(a: bigint, m: bigint): bigint {
        a = ((a % m) + m) % m;
        let [old_r, r] = [a, m];
        let [old_s, s] = [1n, 0n];
        while (r !== 0n) {
            const q = old_r / r;
            [old_r, r] = [r, old_r - q * r];
            [old_s, s] = [s, old_s - q * s];
        }
        return ((old_s % m) + m) % m;
    }

    private static ecAdd(x1: bigint, y1: bigint, x2: bigint, y2: bigint): [bigint, bigint] {
        if (x1 === x2 && y1 === y2) {
            return this.ecDouble(x1, y1);
        }
        const s = ((y2 - y1 + FIELD_P) * this.modInverse((x2 - x1 + FIELD_P) % FIELD_P, FIELD_P)) % FIELD_P;
        const rx = (((s * s - x1 - x2) % FIELD_P) + FIELD_P) % FIELD_P;
        const ry = (((s * (x1 - rx) - y1) % FIELD_P) + FIELD_P) % FIELD_P;
        return [rx, ry];
    }

    private static ecDouble(x: bigint, y: bigint): [bigint, bigint] {
        const s = ((3n * x * x) * this.modInverse(2n * y, FIELD_P)) % FIELD_P;
        const rx = (((s * s - 2n * x) % FIELD_P) + FIELD_P) % FIELD_P;
        const ry = (((s * (x - rx) - y) % FIELD_P) + FIELD_P) % FIELD_P;
        return [rx, ry];
    }

    private static ecScalarMul(px: bigint, py: bigint, k: bigint): [bigint, bigint] {
        let rx: bigint | null = null;
        let ry: bigint | null = null;
        let tx = px;
        let ty = py;

        while (k > 0n) {
            if (k & 1n) {
                if (rx === null || ry === null) {
                    rx = tx;
                    ry = ty;
                } else {
                    [rx, ry] = this.ecAdd(rx, ry, tx, ty);
                }
            }
            [tx, ty] = this.ecDouble(tx, ty);
            k >>= 1n;
        }

        return [rx!, ry!];
    }
}
