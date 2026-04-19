#include "cot.hpp"

COTSender::COTResult COTSender::execute(
    const Scalar& alpha,
    SendCallback send,
    RecvCallback recv
) {
    Scalar a = CryptoUtils::generateRandomScalar();

    UncompressedPoint A = CryptoUtils::scalarMultiplyBasePoint(a);
    send(A.data(), A.size());

    UncompressedPoint B{};
    recv(B.data(), B.size());

    // k0 = H(a * B)
    UncompressedPoint aB = CryptoUtils::pointMultiply(B, a);
    Scalar k0 = CryptoUtils::hashPoint(aB);

    // k1 = H(a * (B - A))
    UncompressedPoint B_minus_A = CryptoUtils::pointSub(B, A);
    UncompressedPoint aB_minus_A = CryptoUtils::pointMultiply(B_minus_A, a);
    Scalar k1 = CryptoUtils::hashPoint(aB_minus_A);

    Scalar t_s = CryptoUtils::generateRandomScalar();

    // m0 = -t_s mod q  (so that t_s + m0 = 0)
    Scalar m0 = CryptoUtils::scalarNeg(t_s);
    // m1 = alpha - t_s mod q  (so that t_s + m1 = alpha)
    Scalar m1 = CryptoUtils::scalarSub(alpha, t_s);

    Scalar c0 = CryptoUtils::xorScalars(m0, k0);
    Scalar c1 = CryptoUtils::xorScalars(m1, k1);

    send(c0.data(), c0.size());
    send(c1.data(), c1.size());

    return {t_s};
}
