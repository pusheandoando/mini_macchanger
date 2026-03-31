// core/include/mini_macchanger/address.hpp
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>





namespace mmac {
class HardwareAddress {
public:
    using Octets = std::array<uint8_t, 6>;

    explicit HardwareAddress(const Octets& octets) noexcept;

    [[nodiscard]] static std::optional<HardwareAddress> fromString(std::string_view s) noexcept;
    [[nodiscard]] static HardwareAddress random(bool bia = false) noexcept;
    [[nodiscard]] static HardwareAddress randomRealistic() noexcept;
    [[nodiscard]] static HardwareAddress randomEndpoint() noexcept;
    static void seedRng() noexcept;

    [[nodiscard]] std::string toString() const;
    [[nodiscard]] const Octets& octets() const noexcept;
    [[nodiscard]] bool isMulticast() const noexcept;
    [[nodiscard]] bool isLocallyAdministered() const noexcept;

    bool operator==(const HardwareAddress& other) const noexcept;
    bool operator!=(const HardwareAddress& other) const noexcept;

private:
    Octets octets_;
};
}