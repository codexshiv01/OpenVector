#pragma once

#include <boost/asio.hpp>
#include <functional>
#include <cstdint>
#include <vector>
#include <iostream>

extern "C" {
#include "pb_encode.h"
#include "pb_decode.h"
#include "mta.pb.h"
}

using boost::asio::ip::tcp;

class TCPServer {
public:
    TCPServer(boost::asio::io_context& io, uint16_t port);

    void waitForClient();

    void sendRaw(const uint8_t* data, size_t len);
    void recvRaw(uint8_t* data, size_t len);

    void sendEnvelope(const mta_Envelope& env);
    mta_Envelope recvEnvelope();

    tcp::socket& socket() { return socket_; }

private:
    tcp::acceptor acceptor_;
    tcp::socket socket_;

    void sendLengthPrefixed(const uint8_t* data, size_t len);
    std::vector<uint8_t> recvLengthPrefixed();
};
