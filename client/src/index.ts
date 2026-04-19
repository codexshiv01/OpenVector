import * as protobuf from 'protobufjs';
import * as path from 'path';
import { CryptoUtils } from './crypto-utils';
import { MTAProtocol } from './mta';
import { TCPClient } from './tcp-client';

const HOST = '127.0.0.1';
const PORT = 9876;

async function main() {
    const b = CryptoUtils.generateRandomScalar();

    console.log('=== MTA Client ===');
    console.log('Multiplicative share b:', CryptoUtils.scalarToHex(b));
    console.log('');

    const protoRoot = await protobuf.load(path.join(__dirname, '../../proto/mta.proto'));
    const Envelope = protoRoot.lookupType('mta.Envelope');

    const client = new TCPClient();
    await client.connect(HOST, PORT);

    const initData = await client.recvLengthPrefixed();
    const initEnv = Envelope.decode(initData) as any;
    const bitCount = initEnv.mtaInit.bitCount;
    console.log(`[Client] Received MTAInit, bitCount=${bitCount}`);

    const sendCb = async (data: Buffer): Promise<void> => {
        await client.sendRaw(data);
    };
    const recvCb = async (len: number): Promise<Buffer> => {
        return client.recvRaw(len);
    };

    const mta = new MTAProtocol();
    const result = await mta.executeReceiver(b, bitCount, sendCb, recvCb);

    console.log('Client additive share (beta): ', CryptoUtils.scalarToHex(result.additiveShare));

    // Exchange shares for verification
    const serverShare = await client.recvRaw(32);
    await client.sendRaw(result.additiveShare);

    // Send b to server for verification
    await client.sendRaw(b);

    const sum = CryptoUtils.scalarAdd(result.additiveShare, serverShare);

    console.log('Server additive share (alpha):', CryptoUtils.scalarToHex(serverShare));
    console.log('alpha + beta =                ', CryptoUtils.scalarToHex(sum));

    console.log('\n=== Verification ===');
    console.log('b     =', CryptoUtils.scalarToHex(b));
    console.log('alpha + beta =', CryptoUtils.scalarToHex(sum));
    console.log('\nProtocol completed.');

    client.close();
}

main().catch((err) => {
    console.error('Error:', err);
    process.exit(1);
});
