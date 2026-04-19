#include <iostream>
#include "crypto_utils.hpp"
#include "mta.hpp"
#include "tcp_server.hpp"

static constexpr uint16_t PORT = 9876;
static constexpr int BIT_COUNT = 256;

int main() {
    try {
        Scalar a = CryptoUtils::generateRandomScalar();

        std::cout << "=== MTA Server ===\n";
        std::cout << "Multiplicative share a: " << CryptoUtils::scalarToHex(a) << "\n\n";

        boost::asio::io_context io;
        TCPServer server(io, PORT);
        server.waitForClient();

        mta_Envelope initEnv = mta_Envelope_init_zero;
        initEnv.which_payload = mta_Envelope_mta_init_tag;
        initEnv.payload.mta_init.bit_count = BIT_COUNT;
        server.sendEnvelope(initEnv);

        auto sendCb = [&](const uint8_t* data, size_t len) {
            server.sendRaw(data, len);
        };
        auto recvCb = [&](uint8_t* data, size_t len) {
            server.recvRaw(data, len);
        };

        MTAProtocol mta;
        auto result = mta.executeSender(a, BIT_COUNT, sendCb, recvCb);

        std::cout << "Server additive share (alpha): " << CryptoUtils::scalarToHex(result.additiveShare) << "\n";

        // Exchange shares for verification
        server.sendRaw(result.additiveShare.data(), 32);

        Scalar clientShare{};
        server.recvRaw(clientShare.data(), 32);

        Scalar sum = CryptoUtils::scalarAdd(result.additiveShare, clientShare);

        std::cout << "Client additive share (beta):  " << CryptoUtils::scalarToHex(clientShare) << "\n";
        std::cout << "alpha + beta = " << CryptoUtils::scalarToHex(sum) << "\n";

        // Receive client's b and expected product for verification
        Scalar clientB{};
        server.recvRaw(clientB.data(), 32);
        Scalar expectedProduct = CryptoUtils::scalarMul(a, clientB);

        std::cout << "\n=== Verification ===\n";
        std::cout << "a     = " << CryptoUtils::scalarToHex(a) << "\n";
        std::cout << "b     = " << CryptoUtils::scalarToHex(clientB) << "\n";
        std::cout << "a * b = " << CryptoUtils::scalarToHex(expectedProduct) << "\n";
        std::cout << "alpha + beta = " << CryptoUtils::scalarToHex(sum) << "\n";

        if (sum == expectedProduct) {
            std::cout << "\n[SUCCESS] Verification passed: alpha + beta == a * b (mod q)\n";
        } else {
            std::cout << "\n[FAILURE] Verification failed!\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
