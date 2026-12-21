#pragma once
#include <ardupilotmega/mavlink.h>

#include <cstddef>
#include <cstdint>

#include "cicada/udp_socket.hpp" // POSIX UDP socket (moved out of this header)

class MavLinkParser
{
    mavlink_message_t msg{};
    mavlink_status_t status{};

    // this parser's own framing state, so parsers never share the library's
    // global per-channel buffers (one parser per vehicle or per test)
    mavlink_message_t rxBuffer{};
    mavlink_status_t rxStatus{};

    uint8_t buffer[2048]; // update to fit mavsdk frame output
    UdpSocket &socket;

    // same as mavlink_parse_char(), but using rxBuffer/rxStatus instead of a global channel
    bool parseByte(uint8_t c);

    void handleMessage(const mavlink_message_t &message);

public:
    explicit MavLinkParser(UdpSocket &sock);

    // decode raw bytes; returns how many complete, valid messages they finished
    std::size_t feed(const uint8_t *data, std::size_t len);

    // receive one datagram from the socket and decode it
    std::size_t parse();

    // the most recently decoded message
    const mavlink_message_t &lastMessage() const { return msg; }
};
