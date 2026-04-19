#pragma once

#include <cstdint>
#include <array>
#include <vector>
#include <string>

extern "C" {
#include "ecdsa.h"
#include "secp256k1.h"
#include "rand.h"
#include "bignum.h"
#include "hmac.h"
#include "sha2.h"
}

using Scalar = std::array<uint8_t, 32>;
using CompressedPoint = std::array<uint8_t, 33>;
using UncompressedPoint = std::array<uint8_t, 65>;

class CryptoUtils {
public:
    static const bignum256* curveOrder();

    static Scalar generateRandomScalar();

    static Scalar scalarAdd(const Scalar& a, const Scalar& b);
    static Scalar scalarSub(const Scalar& a, const Scalar& b);
    static Scalar scalarMul(const Scalar& a, const Scalar& b);
    static Scalar scalarNeg(const Scalar& a);

    static UncompressedPoint scalarMultiplyBasePoint(const Scalar& scalar);
    static UncompressedPoint pointMultiply(const UncompressedPoint& point, const Scalar& scalar);
    static UncompressedPoint pointAdd(const UncompressedPoint& p, const UncompressedPoint& q);
    static UncompressedPoint pointSub(const UncompressedPoint& p, const UncompressedPoint& q);

    static Scalar hashPoint(const UncompressedPoint& point);
    static Scalar xorScalars(const Scalar& a, const Scalar& b);

    static bool getBit(const Scalar& scalar, int bitIndex);
    static Scalar shiftLeft(const Scalar& scalar, int bits);

    static std::string scalarToHex(const Scalar& s);

private:
    static void scalarToBignum(const Scalar& s, bignum256* bn);
    static Scalar bignumToScalar(const bignum256* bn);
};
