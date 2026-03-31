// core/src/interface.cpp
#include "mini_macchanger/interface.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>

#include <linux/ethtool.h>
#include <linux/sockios.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>





namespace mmac {
NetworkInterface::NetworkInterface(std::string_view name)
    : name_(name), sock_(-1)
{
    sock_ = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock_ < 0) {
        throw InterfaceError("socket(): " + std::string(strerror(errno)));
    }

    struct ifreq probe{};
    strncpy(probe.ifr_name, name_.c_str(), IFNAMSIZ - 1);

    if (ioctl(sock_, SIOCGIFHWADDR, &probe) < 0) {
        close(sock_);
        throw InterfaceError("SIOCGIFHWADDR on '" + name_ + "': " + strerror(errno));
    }
}


NetworkInterface::~NetworkInterface() noexcept {
    if (sock_ >= 0) {
        close(sock_);
    }
}


NetworkInterface::NetworkInterface(NetworkInterface&& other) noexcept
    : name_(std::move(other.name_)), sock_(other.sock_)
{
    other.sock_ = -1;
}


NetworkInterface& NetworkInterface::operator=(NetworkInterface&& other) noexcept {
    if (this != &other) {
        if (sock_ >= 0) close(sock_);
        
        name_ = std::move(other.name_);
        sock_ = other.sock_;
        other.sock_ = -1;
    }
    return *this;
}


HardwareAddress NetworkInterface::address() const {
    struct ifreq req{};
    strncpy(req.ifr_name, name_.c_str(), IFNAMSIZ - 1);

    if (ioctl(sock_, SIOCGIFHWADDR, &req) < 0) {
        throw InterfaceError("SIOCGIFHWADDR: " + std::string(strerror(errno)));
    }

    HardwareAddress::Octets bytes{};
    for (int i = 0; i < 6; ++i) {
        bytes[static_cast<std::size_t>(i)] = static_cast<uint8_t>(req.ifr_hwaddr.sa_data[i] & 0xFF);
    }
    return HardwareAddress{bytes};
}


std::optional<HardwareAddress> NetworkInterface::permanentAddress() const noexcept {
    auto* epa = static_cast<struct ethtool_perm_addr*>(malloc(sizeof(struct ethtool_perm_addr) + IFHWADDRLEN));

    if (!epa) return std::nullopt;

    epa->cmd = ETHTOOL_GPERMADDR;
    epa->size = IFHWADDRLEN;

    struct ifreq req{};
    strncpy(req.ifr_name, name_.c_str(), IFNAMSIZ - 1);
    req.ifr_data = reinterpret_cast<char*>(epa);

    if (ioctl(sock_, SIOCETHTOOL, &req) < 0) {
        free(epa);
        return std::nullopt;
    }

    HardwareAddress::Octets bytes{};
    for (int i = 0; i < 6; ++i) {
        bytes[static_cast<std::size_t>(i)] = static_cast<uint8_t>(epa->data[i]);
    }
    free(epa);
    return HardwareAddress{bytes};
}


void NetworkInterface::apply(const HardwareAddress& addr) {
    struct ifreq req{};
    strncpy(req.ifr_name, name_.c_str(), IFNAMSIZ - 1);

    if (ioctl(sock_, SIOCGIFHWADDR, &req) < 0) {
        throw InterfaceError("SIOCGIFHWADDR: " + std::string(strerror(errno)));
    }

    const auto& bytes = addr.octets();
    for (int i = 0; i < 6; ++i) {
        req.ifr_hwaddr.sa_data[i] = static_cast<char>(bytes[static_cast<std::size_t>(i)]);
    }

    if (ioctl(sock_, SIOCSIFHWADDR, &req) < 0) {
        throw InterfaceError("SIOCSIFHWADDR: " + std::string(strerror(errno)) + " (interface may be up or permissions insufficient)");
    }
}


void NetworkInterface::setUp() {
    struct ifreq req{};
    strncpy(req.ifr_name, name_.c_str(), IFNAMSIZ - 1);

    if (ioctl(sock_, SIOCGIFFLAGS, &req) < 0) {
        throw InterfaceError("SIOCGIFFLAGS: " + std::string(strerror(errno)));
    }

    req.ifr_flags |= IFF_UP;

    if (ioctl(sock_, SIOCSIFFLAGS, &req) < 0) {
        throw InterfaceError("SIOCSIFFLAGS (up): " + std::string(strerror(errno)));
    }
}


void NetworkInterface::setDown() {
    struct ifreq req{};
    strncpy(req.ifr_name, name_.c_str(), IFNAMSIZ - 1);

    if (ioctl(sock_, SIOCGIFFLAGS, &req) < 0) {
        throw InterfaceError("SIOCGIFFLAGS: " + std::string(strerror(errno)));
    }

    req.ifr_flags &= ~IFF_UP;

    if (ioctl(sock_, SIOCSIFFLAGS, &req) < 0) {
        throw InterfaceError("SIOCSIFFLAGS (down): " + std::string(strerror(errno)));
    }
}


const std::string& NetworkInterface::name() const noexcept {
    return name_;
}
}