#include "cicada/udp_socket.hpp"

#include <gtest/gtest.h>

#include <arpa/inet.h> // the test's own sender socket
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <chrono>
#include <cstring>
#include <string>
#include <system_error>
#include <utility>

using namespace std::chrono_literals;

namespace
{

// minimal sender for the tests: sends one datagram to addr:port
bool sendDatagram(const std::string &addr, std::uint16_t port, const std::string &payload)
{
    int fd = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd < 0)
    {
        return false;
    }
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(port);
    ::inet_pton(AF_INET, addr.c_str(), &dest.sin_addr);
    ssize_t sent = ::sendto(fd, payload.data(), payload.size(), 0,
                            reinterpret_cast<sockaddr *>(&dest), sizeof(dest));
    ::close(fd);
    return sent == static_cast<ssize_t>(payload.size());
}

std::string receiveString(UdpSocket &sock)
{
    std::array<std::uint8_t, 2048> buf{};
    std::size_t n = sock.receive(buf.data(), buf.size());
    return std::string(reinterpret_cast<const char *>(buf.data()), n);
}

} // namespace

TEST(UdpSocket, ReceivesUnicastDatagram)
{
    UdpSocket sock(0, ""); // port 0: let the OS pick a free port
    sock.setReceiveTimeout(1000ms);

    ASSERT_TRUE(sendDatagram("127.0.0.1", sock.localPort(), "hello cicada"));
    EXPECT_EQ(receiveString(sock), "hello cicada");
}

TEST(UdpSocket, ReceiveTimesOutWithZeroBytes)
{
    UdpSocket sock(0, "");
    sock.setReceiveTimeout(50ms);

    std::array<std::uint8_t, 64> buf{};
    EXPECT_EQ(sock.receive(buf.data(), buf.size()), 0u);
}

TEST(UdpSocket, TwoListenersCanShareAPort)
{
    // SO_REUSEADDR: cicada and the pymavlink scripts both listen on the SITL port
    UdpSocket first(0, UdpSocket::kSitlMulticastGroup);
    EXPECT_NO_THROW(UdpSocket second(first.localPort(), UdpSocket::kSitlMulticastGroup));
}

TEST(UdpSocket, ReceivesFromSitlMulticastGroup)
{
    UdpSocket sock(0, UdpSocket::kSitlMulticastGroup);
    sock.setReceiveTimeout(1000ms);

    if (!sendDatagram(UdpSocket::kSitlMulticastGroup, sock.localPort(), "multicast"))
    {
        GTEST_SKIP() << "no multicast route on this machine";
    }
    EXPECT_EQ(receiveString(sock), "multicast");
}

TEST(UdpSocket, RejectsInvalidMulticastAddress)
{
    EXPECT_THROW(UdpSocket(0, "not-an-address"), std::system_error);
}

TEST(UdpSocket, MoveTransfersOwnership)
{
    UdpSocket original(0, "");
    std::uint16_t port = original.localPort();

    UdpSocket moved(std::move(original));
    moved.setReceiveTimeout(1000ms);

    ASSERT_TRUE(sendDatagram("127.0.0.1", port, "moved"));
    EXPECT_EQ(receiveString(moved), "moved");
}
