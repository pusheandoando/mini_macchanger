// core/include/mini_macchanger/interface.hpp
#pragma once

#include "address.hpp"

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>





namespace mmac {
class InterfaceError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

class NetworkInterface {
public:
    explicit NetworkInterface(std::string_view name);
    ~NetworkInterface() noexcept;

    NetworkInterface(const NetworkInterface&) = delete;
    NetworkInterface& operator=(const NetworkInterface&) = delete;
    NetworkInterface(NetworkInterface&&) noexcept;
    NetworkInterface& operator=(NetworkInterface&&) noexcept;

    [[nodiscard]] HardwareAddress address() const;
    [[nodiscard]] std::optional<HardwareAddress> permanentAddress() const noexcept;
    void apply(const HardwareAddress& addr);
    void setUp();
    void setDown();

    [[nodiscard]] const std::string& name() const noexcept;

private:
    std::string name_;
    int sock_;
};
}