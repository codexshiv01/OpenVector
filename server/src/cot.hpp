#pragma once

#include "crypto_utils.hpp"
#include <functional>

using SendCallback = std::function<void(const uint8_t*, size_t)>;
using RecvCallback = std::function<void(uint8_t*, size_t)>;

class COTSender {
public:
    struct COTResult {
        Scalar senderShare;
    };

    COTResult execute(
        const Scalar& alpha,
        SendCallback send,
        RecvCallback recv
    );
};
