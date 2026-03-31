// core/src/network.cpp
#include "mini_macchanger/network.hpp"
#include "mini_macchanger/interface.hpp"
#include "mini_macchanger/util.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>





namespace mmac {
bool iface_exists(const std::string& name) {
    return std::filesystem::exists(std::filesystem::path("/sys/class/net") / name);
}


std::vector<std::string> all_interfaces() {
    const std::filesystem::path sysnet("/sys/class/net");
    std::vector<std::string> result;

    if (!std::filesystem::exists(sysnet)) return result;

    for (const auto& entry : std::filesystem::directory_iterator(sysnet)) {
        const std::string name = entry.path().filename().string();
        if (name != "lo") result.push_back(name);
    }

    std::sort(result.begin(), result.end());
    return result;
}


std::string sysfs_read(const std::string& iface, const std::string& attr) {
    std::ifstream f(std::filesystem::path("/sys/class/net") / iface / attr);
    std::string val;
    if (f) std::getline(f, val);
    return val;
}


std::string detect_default_iface() {
    const std::string out = run_cmd_output({"ip", "route", "list", "default"});
    const std::string token = "dev ";
    const auto pos = out.find(token);

    if (pos == std::string::npos) return {};

    const auto start = pos + token.size();
    const auto end = out.find_first_of(" \n\t", start);
    return out.substr(start, end == std::string::npos ? std::string::npos : end - start);
}


std::string get_current_ip(const std::string& iface) {
    const std::string out = run_cmd_output({"ip", "-4", "addr", "show", iface});
    const std::string token = "inet ";
    const auto pos = out.find(token);

    if (pos == std::string::npos) return {};

    const auto start = pos + token.size();
    const auto end = out.find_first_of("/ \n\t", start);
    return out.substr(start, end == std::string::npos ? std::string::npos : end - start);
}


bool nm_is_active() {
    return rtrim(run_cmd_output({"systemctl", "is-active", "NetworkManager"})) == "active";
}


void nm_set_managed(const std::string& iface, bool managed) {
    run_cmd({"nmcli", "device", "set", iface, "managed", managed ? "yes" : "no"});
}


void write_proc_sysctl(const std::string& iface, const std::string& key, const std::string& val) {
    const std::string path = "/proc/sys/net/ipv6/conf/" + iface + "/" + key;
    std::ofstream f(path);
    if (f) f << val << "\n";
}


void suppress_ipv6_eui64(const std::string& iface) {
    write_proc_sysctl(iface, "use_tempaddr",      "2");
    write_proc_sysctl(iface, "temp_prefered_lft", "14400");
    write_proc_sysctl(iface, "temp_valid_lft",    "86400");
    run_cmd({"ip", "-6", "addr", "flush", "dev", iface, "scope", "global"});
    run_cmd({"ip", "-6", "addr", "flush", "dev", iface, "scope", "link"});
}


std::string apply_mac(const std::string& iface, const HardwareAddress& target, bool nm_active) {
    if (nm_active) {
        std::cout << "[**] unmanaging " << iface << " from NetworkManager ...\n";
        nm_set_managed(iface, false);
        jitter_sleep_us(800000, 1600000);
    }

    std::string transition;

    try {
        NetworkInterface net(iface);

        const auto before = net.address();

        jitter_sleep_us(50000, 350000);
        std::cout << "[**] bringing " << iface << " down ...\n";
        net.setDown();

        jitter_sleep_us(100000, 500000);
        std::cout << "[**] applying MAC to " << iface << " ...\n";
        net.apply(target);

        suppress_ipv6_eui64(iface);

        jitter_sleep_us(80000, 400000);
        std::cout << "[**] bringing " << iface << " up ...\n";
        net.setUp();

        const auto after = net.address();
        transition = before.toString() + " -> " + after.toString();
        std::cout << "[OK] " << transition << "\n";

    } catch (const InterfaceError& ex) {
        if (nm_active) nm_set_managed(iface, true);
        std::cerr << "[!!] " << ex.what() << "\n";
        return {};
    }
    return transition;
}
}