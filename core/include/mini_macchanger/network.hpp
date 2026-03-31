// core/include/mini_macchanger/network.hpp
#pragma once

#include "address.hpp"

#include <string>
#include <vector>





namespace mmac {
bool iface_exists(const std::string& name);
std::vector<std::string> all_interfaces();
std::string sysfs_read(const std::string& iface, const std::string& attr);

std::string detect_default_iface();
std::string get_current_ip(const std::string& iface);

bool nm_is_active();
void nm_set_managed(const std::string& iface, bool managed);

void write_proc_sysctl(const std::string& iface, const std::string& key, const std::string& val);
void suppress_ipv6_eui64(const std::string& iface);

std::string apply_mac(const std::string& iface, const HardwareAddress& target, bool nm_active);
}