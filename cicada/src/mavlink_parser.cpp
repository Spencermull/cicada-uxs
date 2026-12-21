#include "cicada/mavlink_parser.hpp"

MavLinkParser::MavLinkParser(UdpSocket &sock) : socket(sock)
{}

// same as mavlink_parse_char(), but using rxBuffer/rxStatus instead of a global channel
bool MavLinkParser::parseByte(uint8_t c)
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

void MavLinkParser::handleMessage(const mavlink_message_t &message)
{
    if (message.msgid == MAVLINK_MSG_ID_GLOBAL_POSITION_INT)
    {
        mavlink_global_position_int_t pos;
        mavlink_msg_global_position_int_decode(&message, &pos);
        // pos.lat, pos.lon, pos.alt, pos.relative_alt, pos.hdg
        //TODO: fill remaining message types
    }
}

// decode raw bytes; returns how many complete, valid messages they finished
std::size_t MavLinkParser::feed(const uint8_t *data, std::size_t len)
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
std::size_t MavLinkParser::parse()
{
    std::size_t len = socket.receive(buffer, sizeof(buffer));
    return feed(buffer, len);
}
