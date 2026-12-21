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
    bool parseByte(uint8_t c)
    {
        uint8_t result = mavlink_frame_char_buffer(&rxBuffer, &rxStatus, c, &msg, &status);
        if (result == MAVLINK_FRAMING_BAD_CRC || result == MAVLINK_FRAMING_BAD_SIGNATURE)
        {
            // bad frame: drop it and resync, restarting if this byte is a frame start
            rxStatus.msg_received = MAVLINK_FRAMING_INCOMPLETE;
            rxStatus.parse_state = MAVLINK_PARSE_STATE_IDLE;
            if (c == MAVLINK_STX)
            {
                rxStatus.parse_state = MAVLINK_PARSE_STATE_GOT_STX;
                rxBuffer.len = 0;
                mavlink_start_checksum(&rxBuffer);
            }
            return false;
        }
        return result == MAVLINK_FRAMING_OK;
    }

    void handleMessage(const mavlink_message_t &message)
    {
        if (message.msgid == MAVLINK_MSG_ID_GLOBAL_POSITION_INT)
        {
            mavlink_global_position_int_t pos;
            mavlink_msg_global_position_int_decode(&message, &pos);
            // pos.lat, pos.lon, pos.alt, pos.relative_alt, pos.hdg
            //TODO: fill remaining message types
        }
    }

public:
    explicit MavLinkParser(UdpSocket &sock) : socket(sock)
    {}

    // decode raw bytes; returns how many complete, valid messages they finished
    std::size_t feed(const uint8_t *data, std::size_t len)
    {
        std::size_t messages = 0;
        for (std::size_t i = 0; i < len; i++)
        {
            if (parseByte(data[i]))
            {
                handleMessage(msg);
                messages++;
            }
        }
        return messages;
    }

    // receive one datagram from the socket and decode it
    std::size_t parse()
    {
        std::size_t len = socket.receive(buffer, sizeof(buffer));
        return feed(buffer, len);
    }

    // the most recently decoded message
    const mavlink_message_t &lastMessage() const { return msg; }
};
