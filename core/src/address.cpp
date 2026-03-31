// core/src/address.cpp
#include "mini_macchanger/address.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/time.h>
#include <unistd.h>





namespace mmac {
namespace {
    void seed_rng_impl() {
    static bool seeded = false;
    if (seeded) return;

    unsigned int seed = 0;
    const int fd = open("/dev/urandom", O_RDONLY);

    if (fd >= 0) {
        read(fd, &seed, sizeof(seed));
        close(fd);
    } else {
        struct timeval tv{};
        gettimeofday(&tv, nullptr);
        seed = static_cast<unsigned int>(getpid() << 16)
             ^ static_cast<unsigned int>(tv.tv_sec)
             ^ static_cast<unsigned int>(tv.tv_usec);
    }
    srandom(seed);
    seeded = true;
}

uint8_t rand_byte() noexcept {
    return static_cast<uint8_t>(::random() & 0xFF);
}

static constexpr std::array<std::array<uint8_t, 3>, 36> kOuiTable = {{
    {0x8C, 0xEC, 0x4B},
    {0xA4, 0xC3, 0xF0},
    {0x00, 0x1B, 0x21},
    {0x00, 0x21, 0x6B},
    {0x00, 0x24, 0xD7},
    {0x8C, 0x8D, 0x28},
    {0xF8, 0x63, 0x3F},
    {0x00, 0x1E, 0x65},
    {0x3C, 0x07, 0x54},
    {0x78, 0x4F, 0x43},
    {0xAC, 0xBC, 0x32},
    {0xF8, 0x1E, 0xDF},
    {0x00, 0x1A, 0xA0},
    {0x18, 0x03, 0x73},
    {0xF8, 0xDB, 0x88},
    {0xB0, 0x83, 0xFE},
    {0x00, 0xE0, 0x4C},
    {0x52, 0x55, 0x00},
    {0xD4, 0x81, 0xD7},
    {0x90, 0x4C, 0xE5},
    {0x10, 0xBF, 0x48},
    {0x74, 0xD0, 0x2B},
    {0x28, 0x80, 0x23},
    {0x00, 0x26, 0x5A},
    {0x68, 0x1C, 0xA2},
    {0xF4, 0x8E, 0x38},
    {0x00, 0x26, 0xB9},
    {0xF0, 0x92, 0x1C},
    {0xFC, 0x15, 0xB4},
    {0x00, 0x10, 0x18},
    {0x1C, 0xC1, 0xDE},
    {0xD0, 0x37, 0x45},
    {0x50, 0xFA, 0x84},
    {0xC8, 0xD3, 0xFF},
    {0x1C, 0x7E, 0xE5},
    {0xA0, 0xAB, 0x1B},
}};
}


HardwareAddress::HardwareAddress(const Octets& octets) noexcept
    : octets_(octets) {}


void HardwareAddress::seedRng() noexcept {
    seed_rng_impl();
}


std::optional<HardwareAddress> HardwareAddress::fromString(std::string_view s) noexcept {
    if (s.size() != 17) return std::nullopt;

    for (int i = 2; i < 16; i += 3) {
        if (s[static_cast<std::size_t>(i)] != ':') return std::nullopt;
    }

    Octets result{};
    for (int i = 0; i < 6; ++i) {
        const std::string part(s.substr(static_cast<std::size_t>(i * 3), 2));
        char* end = nullptr;
        const unsigned long val = strtoul(part.c_str(), &end, 16);
        
        if (end != part.c_str() + 2) return std::nullopt;
        
        result[static_cast<std::size_t>(i)] = static_cast<uint8_t>(val & 0xFF);
    }
    return HardwareAddress{result};
}


HardwareAddress HardwareAddress::random(bool bia) noexcept {
    seed_rng_impl();

    Octets bytes{};
    bytes[0] = static_cast<uint8_t>(rand_byte() & 0xFE);
    bytes[1] = rand_byte();
    bytes[2] = rand_byte();
    bytes[3] = rand_byte();
    bytes[4] = rand_byte();
    bytes[5] = rand_byte();

    if (bia) {
        bytes[0] &= ~uint8_t{0x02};
    } else {
        bytes[0] |= uint8_t{0x02};
    }

    return HardwareAddress{bytes};
}


HardwareAddress HardwareAddress::randomRealistic() noexcept {
    seed_rng_impl();

    const std::size_t idx = static_cast<std::size_t>(::random()) % kOuiTable.size();
    const auto& oui = kOuiTable[idx];

    Octets bytes{};
    bytes[0] = oui[0];
    bytes[1] = oui[1];
    bytes[2] = oui[2];
    bytes[3] = rand_byte();
    bytes[4] = rand_byte();
    bytes[5] = rand_byte();

    return HardwareAddress{bytes};
}


HardwareAddress HardwareAddress::randomEndpoint() noexcept {
    seed_rng_impl();

    Octets bytes{};
    bytes[0] = 0;
    bytes[1] = 0;
    bytes[2] = 0;
    bytes[3] = rand_byte();
    bytes[4] = rand_byte();
    bytes[5] = rand_byte();

    return HardwareAddress{bytes};
}


std::string HardwareAddress::toString() const {
    char buf[18];
    snprintf(buf, sizeof(buf),
        "%02x:%02x:%02x:%02x:%02x:%02x",
        octets_[0], octets_[1], octets_[2],
        octets_[3], octets_[4], octets_[5]);
    return {buf};
}


const HardwareAddress::Octets& HardwareAddress::octets() const noexcept {
    return octets_;
}


bool HardwareAddress::isMulticast() const noexcept {
    return (octets_[0] & 0x01) != 0;
}


bool HardwareAddress::isLocallyAdministered() const noexcept {
    return (octets_[0] & 0x02) != 0;
}


bool HardwareAddress::operator==(const HardwareAddress& other) const noexcept {
    return octets_ == other.octets_;
}


bool HardwareAddress::operator!=(const HardwareAddress& other) const noexcept {
    return !(*this == other);
}
}