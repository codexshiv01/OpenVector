#include "mta.hpp"

MTAProtocol::MTAResult MTAProtocol::executeSender(
    const Scalar& secretA,
    int bitCount,
    SendCallback send,
    RecvCallback recv
) {
    Scalar totalShare{};

    for (int i = 0; i < bitCount; i++) {
        // alpha_i = a * 2^i mod q
        Scalar alpha_i = CryptoUtils::shiftLeft(secretA, i);

        auto result = cotSender_.execute(alpha_i, send, recv);

        totalShare = CryptoUtils::scalarAdd(totalShare, result.senderShare);
    }

    return {totalShare};
}
