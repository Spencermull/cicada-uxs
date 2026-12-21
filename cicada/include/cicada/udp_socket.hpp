#pragma once
#include <netinet/in.h> // POSIX networking (Linux / WSL2)

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

class UdpSocket // UDP socket opener class
{
private:
    int sock = -1; // POSIX file descriptor (Winsock used a SOCKET handle)
    sockaddr_in localAddr{};

    // close the socket and throw, keeping the errno from the call that failed
    [[noreturn]] void fail(const char *what);

public:
    static constexpr std::uint16_t kSitlPort = 14550;                  // sim_vehicle.py --mcast port
    static constexpr const char *kSitlMulticastGroup = "239.255.145.50"; // sim_vehicle.py --mcast group

    // port: local UDP port to bind
    // multicastGroup: group to join, or "" for plain unicast
    explicit UdpSocket(std::uint16_t port = kSitlPort,
                       const std::string &multicastGroup = kSitlMulticastGroup);

    // one socket owns one file descriptor: copying would close it twice
    UdpSocket(const UdpSocket &) = delete;
    UdpSocket &operator=(const UdpSocket &) = delete;

    UdpSocket(UdpSocket &&other) noexcept;
    UdpSocket &operator=(UdpSocket &&other) noexcept;

    // make receive() give up after `timeout` instead of blocking forever (0 = block forever)
    void setReceiveTimeout(std::chrono::milliseconds timeout);

    // the port actually bound (useful when constructed with port 0)
    std::uint16_t localPort() const;

    // recieves raw bytes; returns 0 if the receive timeout expired
    std::size_t receive(std::uint8_t *buffer, std::size_t bufferSize);

    // destruct socket
    ~UdpSocket();
};
