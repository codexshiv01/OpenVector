import * as net from 'net';

export class TCPClient {
    private socket: net.Socket;
    private chunks: Buffer[] = [];
    private pendingResolve: ((buf: Buffer) => void) | null = null;
    private closed = false;

    constructor() {
        this.socket = new net.Socket();
        this.socket.on('data', (chunk: Buffer) => {
            this.chunks.push(chunk);
            if (this.pendingResolve) {
                const resolve = this.pendingResolve;
                this.pendingResolve = null;
                resolve(this.drain());
            }
        });
        this.socket.on('close', () => { this.closed = true; });
    }

    async connect(host: string, port: number): Promise<void> {
        return new Promise((resolve, reject) => {
            this.socket.connect(port, host, () => {
                console.log(`[Client] Connected to ${host}:${port}`);
                resolve();
            });
            this.socket.on('error', reject);
        });
    }

    private drain(): Buffer {
        const result = Buffer.concat(this.chunks);
        this.chunks = [];
        return result;
    }

    private buffer: Buffer = Buffer.alloc(0);

    private async readExact(n: number): Promise<Buffer> {
        while (this.buffer.length < n) {
            const incoming = await new Promise<Buffer>((resolve) => {
                if (this.chunks.length > 0) {
                    resolve(this.drain());
                } else {
                    this.pendingResolve = resolve;
                }
            });
            this.buffer = Buffer.concat([this.buffer, incoming]);
        }
        const result = this.buffer.subarray(0, n);
        this.buffer = this.buffer.subarray(n);
        return result;
    }

    async sendRaw(data: Buffer): Promise<void> {
        return new Promise((resolve, reject) => {
            const lenBuf = Buffer.alloc(4);
            lenBuf.writeUInt32BE(data.length, 0);
            const combined = Buffer.concat([lenBuf, data]);
            this.socket.write(combined, (err) => {
                if (err) return reject(err);
                resolve();
            });
        });
    }

    async recvRaw(expectedLen: number): Promise<Buffer> {
        const lenBuf = await this.readExact(4);
        const len = lenBuf.readUInt32BE(0);
        if (len !== expectedLen) {
            throw new Error(`Expected ${expectedLen} bytes, got ${len}`);
        }
        return this.readExact(len);
    }

    async recvLengthPrefixed(): Promise<Buffer> {
        const lenBuf = await this.readExact(4);
        const len = lenBuf.readUInt32BE(0);
        return this.readExact(len);
    }

    close(): void {
        this.socket.destroy();
    }
}
