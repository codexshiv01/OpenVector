#pragma once

#include "cot.hpp"

class MTAProtocol {
public:
    struct MTAResult {
        Scalar additiveShare;
    };

    MTAResult executeSender(
        const Scalar& secretA,
        int bitCount,
        SendCallback send,
        RecvCallback recv
    );

private:
    COTSender cotSender_;
};
