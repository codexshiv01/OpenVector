#include "crypto_utils.hpp"
#include <cstring>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <windows.h>
#include <bcrypt.h>

extern "C" {
#include "sha2.h"

void random_buffer(uint8_t *buf, size_t len) {
    BCryptGenRandom(NULL, buf, (ULONG)len, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
}

uint32_t random32(void) {
    uint32_t val;
    BCryptGenRandom(NULL, (uint8_t*)&val, sizeof(val), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    return val;
}
}

const bignum256* CryptoUtils::curveOrder() {
    return &secp256k1.order;
}

void CryptoUtils::scalarToBignum(const Scalar& s, bignum256* bn) {
    bn_read_be(s.data(), bn);
}

Scalar CryptoUtils::bignumToScalar(const bignum256* bn) {
    Scalar result{};
    bn_write_be(bn, result.data());
    return result;
}

Scalar CryptoUtils::generateRandomScalar() {
    Scalar s;
    bignum256 bn;
    do {
        random_buffer(s.data(), 32);
        bn_read_be(s.data(), &bn);
    } while (bn_is_zero(&bn) || !bn_is_less(&bn, &secp256k1.order));
    return s;
}

Scalar CryptoUtils::scalarAdd(const Scalar& a, const Scalar& b) {
    bignum256 ba, bb;
    scalarToBignum(a, &ba);
    scalarToBignum(b, &bb);
    bn_addmod(&ba, &bb, &secp256k1.order);
    return bignumToScalar(&ba);
}

Scalar CryptoUtils::scalarSub(const Scalar& a, const Scalar& b) {
    bignum256 ba, bb;
    scalarToBignum(a, &ba);
    scalarToBignum(b, &bb);
    
    // Explicitly handle ba < bb by adding modulus
    if (bn_is_less(&ba, &bb)) {
        bignum256 order = secp256k1.order;
        bn_add(&ba, &order); // ba += order
    }
    bn_subtract(&ba, &bb, &ba); // ba = ba - bb
    
    return bignumToScalar(&ba);
}

Scalar CryptoUtils::scalarMul(const Scalar& a, const Scalar& b) {
    bignum256 ba, bb;
    scalarToBignum(a, &ba);
    scalarToBignum(b, &bb);
    bn_multiply(&bb, &ba, &secp256k1.order);
    return bignumToScalar(&ba);
}

Scalar CryptoUtils::scalarNeg(const Scalar& a) {
    Scalar zero{};
    return scalarSub(zero, a);
}

UncompressedPoint CryptoUtils::scalarMultiplyBasePoint(const Scalar& scalar) {
    UncompressedPoint result{};
    curve_point cp;
    bignum256 bn;
    scalarToBignum(scalar, &bn);
    scalar_multiply(&secp256k1, &bn, &cp);
    result[0] = 0x04;
    bn_write_be(&cp.x, result.data() + 1);
    bn_write_be(&cp.y, result.data() + 33);
    return result;
}

UncompressedPoint CryptoUtils::pointMultiply(const UncompressedPoint& point, const Scalar& scalar) {
    UncompressedPoint result{};
    curve_point cp;
    bignum256 x, y, bn;
    bn_read_be(point.data() + 1, &x);
    bn_read_be(point.data() + 33, &y);
    cp.x = x;
    cp.y = y;
    scalarToBignum(scalar, &bn);
    point_multiply(&secp256k1, &bn, &cp, &cp);
    result[0] = 0x04;
    bn_write_be(&cp.x, result.data() + 1);
    bn_write_be(&cp.y, result.data() + 33);
    return result;
}

UncompressedPoint CryptoUtils::pointAdd(const UncompressedPoint& p, const UncompressedPoint& q) {
    curve_point cp1, cp2;
    bignum256 tmp;

    bn_read_be(p.data() + 1, &tmp); cp1.x = tmp;
    bn_read_be(p.data() + 33, &tmp); cp1.y = tmp;
    bn_read_be(q.data() + 1, &tmp); cp2.x = tmp;
    bn_read_be(q.data() + 33, &tmp); cp2.y = tmp;

    point_add(&secp256k1, &cp2, &cp1);

    UncompressedPoint result{};
    result[0] = 0x04;
    bn_write_be(&cp1.x, result.data() + 1);
    bn_write_be(&cp1.y, result.data() + 33);
    return result;
}

UncompressedPoint CryptoUtils::pointSub(const UncompressedPoint& p, const UncompressedPoint& q) {
    Scalar one{};
    one[31] = 1;
    Scalar minus_one = CryptoUtils::scalarNeg(one);
    UncompressedPoint neg_q = CryptoUtils::pointMultiply(q, minus_one);
    return pointAdd(p, neg_q);
}

Scalar CryptoUtils::hashPoint(const UncompressedPoint& point) {
    Scalar result{};
    SHA256_CTX ctx;
    sha256_Init(&ctx);
    sha256_Update(&ctx, point.data(), point.size());
    sha256_Final(&ctx, result.data());
    return result;
}

Scalar CryptoUtils::xorScalars(const Scalar& a, const Scalar& b) {
    Scalar result{};
    for (int i = 0; i < 32; i++) {
        result[i] = a[i] ^ b[i];
    }
    return result;
}

bool CryptoUtils::getBit(const Scalar& scalar, int bitIndex) {
    int byteIdx = 31 - (bitIndex / 8);
    int bitIdx = bitIndex % 8;
    return (scalar[byteIdx] >> bitIdx) & 1;
}

Scalar CryptoUtils::shiftLeft(const Scalar& scalar, int bits) {
    Scalar result = scalar;
    for (int i = 0; i < bits; i++) {
        result = scalarAdd(result, result);
    }
    return result;
}

std::string CryptoUtils::scalarToHex(const Scalar& s) {
    std::ostringstream oss;
    oss << "0x";
    for (auto b : s) {
        oss << std::hex << std::setfill('0') << std::setw(2) << (int)b;
    }
    return oss.str();
}
