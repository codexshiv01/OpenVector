#include <cstdio>
#include "crypto_utils.hpp"
#include <iostream>

int main() {
    // Generate a and r
    Scalar a = CryptoUtils::generateRandomScalar();
    Scalar r = CryptoUtils::generateRandomScalar();

    // A = a * G
    UncompressedPoint A = CryptoUtils::scalarMultiplyBasePoint(a);
    // rG = r * G
    UncompressedPoint rG = CryptoUtils::scalarMultiplyBasePoint(r);

    // B = A + rG
    UncompressedPoint B = CryptoUtils::pointAdd(A, rG);

    // B - A
    UncompressedPoint B_minus_A = CryptoUtils::pointSub(B, A);

    // Are B - A and rG equal?
    bool match1 = (B_minus_A == rG);
    std::cout << "B - A == rG ? " << (match1 ? "YES" : "NO") << "\n";

    // Server computes: a * (B - A)
    UncompressedPoint server_val = CryptoUtils::pointMultiply(B_minus_A, a);

    // Client computes: r * A
    UncompressedPoint client_val = CryptoUtils::pointMultiply(A, r);

    bool match2 = (server_val == client_val);
    std::cout << "a * (B - A) == r * A ? " << (match2 ? "YES" : "NO") << "\n";

    if (!match2) {
        std::cout << "Server: " << CryptoUtils::scalarToHex(CryptoUtils::hashPoint(server_val)) << "\n";
        std::cout << "Client: " << CryptoUtils::scalarToHex(CryptoUtils::hashPoint(client_val)) << "\n";
    }

    return 0;
}
