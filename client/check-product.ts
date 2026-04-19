const a = 0x8cf2935505417b308fd989d7fa2ad7ccadcf5872f026887ba23e6720cd28173bn;
const b = 0xe32f3d29f71229175ada8fc41563d81aad34e86568a709d62cc0015b990dba9an;
const q = 0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141n;

const prod = (a * b) % q;
console.log("a * b mod q: 0x" + prod.toString(16).padStart(64, '0'));
