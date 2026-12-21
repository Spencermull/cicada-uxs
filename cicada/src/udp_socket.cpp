#include "cicada/udp_socket.hpp"

#include <arpa/inet.h> // POSIX networking (Linux / WSL2)
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cerrno>
#include <system_error>

// close the socket and throw, keeping the errno from the call that failed
void UdpSocket::fail(const char *what)
{
    int err = errno;
    if (sock >= 0)
    {
        ::close(sock);
        sock = -1;
    }
    throw std::system_error(err, std::generic_category(), what);
}

UdpSocket::UdpSocket(std::uint16_t port, const std::string &multicastGroup)
{
    sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); // define the socket for udp (IPv4)
    if (sock < 0)
    {
        fail("socket failed");
    }

    // lets several listeners (cicada + the pymavlink scripts) share the SITL port
    int reuse = 1;
    if (::setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
    {
        fail("setsockopt(SO_REUSEADDR) failed");
    }

    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(port);
    localAddr.sin_addr.s_addr = htonl(INADDR_ANY); // allows packets from any network interface on this ip
    if (::bind(sock, reinterpret_cast<sockaddr *>(&localAddr), sizeof(localAddr)) < 0)
    {
        fail("bind failed");
    }

    // SITL started with --mcast sends to a multicast group; we only receive it after joining
    if (!multicastGroup.empty())
    {
        ip_mreq mreq{};
        if (::inet_pton(AF_INET, multicastGroup.c_str(), &mreq.imr_multiaddr) != 1)
        {
            errno = EINVAL;
            fail("invalid multicast group address");
        }
        mreq.imr_interface.s_addr = htonl(INADDR_ANY);
        if (::setsockopt(sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0)
        {
            fail("setsockopt(IP_ADD_MEMBERSHIP) failed");
        }
    }
}

UdpSocket::UdpSocket(UdpSocket &&other) noexcept : sock(other.sock), localAddr(other.localAddr)
{
    other.sock = -1;
}

UdpSocket &UdpSocket::operator=(UdpSocket &&other) noexcept
{
    if (this != &other)
    {
        if (sock >= 0)
        {
            ::close(sock);
        }
        sock = other.sock;
        localAddr = other.localAddr;
        other.sock = -1;
    }
    return *this;
}

// make receive() give up after `timeout` instead of blocking forever (0 = block forever)
void UdpSocket::setReceiveTimeout(std::chrono::milliseconds timeout)
{
    timeval tv{};
    tv.tv_sec = static_cast<time_t>(timeout.count() / 1000);
    tv.tv_usec = static_cast<suseconds_t>((timeout.count() % 1000) * 1000);
    if (::setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
    {
        throw std::system_error(errno, std::generic_category(), "setsockopt(SO_RCVTIMEO) failed");
    }
}

// the port actually bound (useful when constructed with port 0)
std::uint16_t UdpSocket::localPort() const
{
    sockaddr_in addr{};
    socklen_t len = sizeof(addr);
    if (::getsockname(sock, reinterpret_cast<sockaddr *>(&addr), &len) < 0)
    {
        throw std::system_error(errno, std::generic_category(), "getsockname failed");
    }
    return ntohs(addr.sin_port);
}

// recieves raw bytes; returns 0 if the receive timeout expired
std::size_t UdpSocket::receive(std::uint8_t *buffer, std::size_t bufferSize)
{
    while (true)
    {
        ssize_t bytes = ::recvfrom(sock, buffer, bufferSize, 0, nullptr, nullptr); // uses nullptr as we assume all packets come from the SITL
        if (bytes >= 0)
        {
            return static_cast<std::size_t>(bytes); // returns raw bytes from SITL traffic
        }
        if (errno == EINTR)
        {
            continue; // interrupted by a signal: try again
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK)
        {
            return 0; // timed out
        }
        throw std::system_error(errno, std::generic_category(), "recvfrom failed");
    }
}

// destruct socket
UdpSocket::~UdpSocket()
{
    if (sock >= 0)
    {
        ::close(sock);
    }
}
