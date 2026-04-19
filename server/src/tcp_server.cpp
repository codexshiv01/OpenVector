#include "tcp_server.hpp"
#include <stdexcept>

TCPServer::TCPServer(boost::asio::io_context& io, uint16_t port)
    : acceptor_(io, tcp::endpoint(tcp::v4(), port))
    , socket_(io)
{
}

void TCPServer::waitForClient() {
    std::cout << "[Server] Waiting for client on port "
              << acceptor_.local_endpoint().port() << "...\n";
    acceptor_.accept(socket_);
    std::cout << "[Server] Client connected.\n";
}

void TCPServer::sendLengthPrefixed(const uint8_t* data, size_t len) {
    uint32_t netLen = htonl(static_cast<uint32_t>(len));
    boost::asio::write(socket_, boost::asio::buffer(&netLen, 4));
    boost::asio::write(socket_, boost::asio::buffer(data, len));
}

std::vector<uint8_t> TCPServer::recvLengthPrefixed() {
    uint32_t netLen = 0;
    boost::asio::read(socket_, boost::asio::buffer(&netLen, 4));
    uint32_t len = ntohl(netLen);
    std::vector<uint8_t> buf(len);
    boost::asio::read(socket_, boost::asio::buffer(buf.data(), len));
    return buf;
}

void TCPServer::sendRaw(const uint8_t* data, size_t len) {
    sendLengthPrefixed(data, len);
}

void TCPServer::recvRaw(uint8_t* data, size_t len) {
    auto buf = recvLengthPrefixed();
    if (buf.size() != len) {
        throw std::runtime_error("Unexpected data length received");
    }
    std::memcpy(data, buf.data(), len);
}

void TCPServer::sendEnvelope(const mta_Envelope& env) {
    uint8_t buffer[512];
    pb_ostream_t stream = pb_ostream_from_buffer(buffer, sizeof(buffer));
    if (!pb_encode(&stream, mta_Envelope_fields, &env)) {
        throw std::runtime_error(std::string("Failed to encode: ") + PB_GET_ERROR(&stream));
    }
    sendLengthPrefixed(buffer, stream.bytes_written);
}

mta_Envelope TCPServer::recvEnvelope() {
    auto data = recvLengthPrefixed();
    mta_Envelope env = mta_Envelope_init_zero;
    pb_istream_t stream = pb_istream_from_buffer(data.data(), data.size());
    if (!pb_decode(&stream, mta_Envelope_fields, &env)) {
        throw std::runtime_error(std::string("Failed to decode: ") + PB_GET_ERROR(&stream));
    }
    return env;
}
