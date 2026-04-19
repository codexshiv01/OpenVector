import { CryptoUtils } from './crypto-utils';

// Test: multiply a known scalar by G and print the full point
const testScalar = Buffer.from('0000000000000000000000000000000000000000000000000000000000000001', 'hex');
const point = CryptoUtils.scalarMultiplyBasePoint(testScalar);
console.log('G point (getPublicKey):', point.toString('hex'));
console.log('Length:', point.length);

// Now do ecPointMultiply of G by scalar 2
const two = Buffer.from('0000000000000000000000000000000000000000000000000000000000000002', 'hex');
const twoG_direct = CryptoUtils.scalarMultiplyBasePoint(two);
console.log('2G (direct):', twoG_direct.toString('hex'));

const twoG_mul = CryptoUtils.ecPointMultiply(point, two);
console.log('2G (ecMul):', twoG_mul.toString('hex'));
console.log('Match:', twoG_direct.toString('hex') === twoG_mul.toString('hex'));

// Test hash
const h1 = CryptoUtils.hashPoint(twoG_direct);
const h2 = CryptoUtils.hashPoint(twoG_mul);
console.log('Hash direct:', h1.toString('hex'));
console.log('Hash ecMul:', h2.toString('hex'));
console.log('Hash match:', h1.toString('hex') === h2.toString('hex'));
