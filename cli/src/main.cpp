// cli/src/main.cpp
#include "mini_macchanger/address.hpp"
#include "mini_macchanger/dhcp.hpp"
#include "mini_macchanger/network.hpp"
#include "mini_macchanger/rotator.hpp"
#include "mini_macchanger/store.hpp"
#include "mini_macchanger/util.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <unistd.h>





static constexpr std::string_view kVersion = "1.0.0";


static void require_root() {
    if (geteuid() != 0) {
        std::cerr << "[!!] this command requires root privileges. Run with sudo.\n";
        std::exit(EXIT_FAILURE);
    }
}


static void cmd_list() {
    const auto ifaces = mmac::all_interfaces();

    if (ifaces.empty()) {
        std::cout << "[!!] no interfaces found.\n";
        return;
    }

    std::cout << std::left
              << std::setw(16) << "Interface"
              << std::setw(19) << "MAC Address"
              << "State\n";
    std::cout << std::string(16, '-') << " "
              << std::string(19, '-') << " "
              << std::string(10, '-') << "\n";

    for (const auto& iface : ifaces) {
        const std::string mac = mmac::sysfs_read(iface, "address");
        const std::string state = mmac::sysfs_read(iface, "operstate");
        std::cout << std::left
                  << std::setw(16) << iface
                  << std::setw(19) << (mac.empty() ? "unknown" : mac)
                  << (state.empty() ? "unknown" : state) << "\n";
    }
}


static void cmd_new_mac(const std::string& iface_arg) {
    require_root();
    mmac::StorageManager::bootstrap();
    const bool nm_active = mmac::nm_is_active();

    if (iface_arg == "*") {
        const auto ifaces = mmac::all_interfaces();
        
        if (ifaces.empty()) {
            std::cerr << "[!!] no network interfaces found.\n";
            std::exit(EXIT_FAILURE);
        }
        
        for (const auto& iface : ifaces) {
            std::cout << "\n[**] interface: " << iface << "\n";
            mmac::rotateMac(iface, nm_active);
        }
        std::cout << "\n[OK] done\n";
    } else {
        if (!mmac::iface_exists(iface_arg)) {
            std::cerr << "[!!] '" << iface_arg << "' is not a network interface.\n";
            std::cerr << "[!!] to target all interfaces quote the wildcard: sudo mini_macchanger -n mac '*'\n";
            std::exit(EXIT_FAILURE);
        }
        std::cout << "[**] interface: " << iface_arg << "\n";
        mmac::rotateMac(iface_arg, nm_active);
        std::cout << "[OK] done\n";
    }
}


static void cmd_new_ip(const std::string& iface_arg) {
    require_root();
    mmac::StorageManager::bootstrap();
    const bool nm_active = mmac::nm_is_active();

    static constexpr int kMaxRetries = 10;
    static constexpr unsigned int kDhcpWait = 5;

    std::set<std::string> used_ips;
    {
        std::ifstream f(mmac::StorageManager::usedIpsPath());
        std::string ip;
        while (std::getline(f, ip)) if (!ip.empty()) used_ips.insert(ip);
    }

    const auto rotate_ip_on = [&](const std::string& iface) {
        for (int attempt = 1; attempt <= kMaxRetries; ++attempt) {
            std::cout << "\n[..] attempt " << attempt << "/" << kMaxRetries << "\n";

            if (mmac::rotateMacAndDhcp(iface, nm_active).empty()) continue;
            sleep(kDhcpWait);

            const std::string ip = mmac::get_current_ip(iface);
            if (ip.empty()) {
                std::cout << "[!!] no IP obtained, retrying ...\n";
                continue;
            }

            std::cout << "[**] IP obtained: " << ip << "\n";

            if (used_ips.count(ip)) {
                std::cout << "[!!] IP already seen before, retrying ...\n";
                continue;
            }

            {
                std::ofstream f(mmac::StorageManager::usedIpsPath(), std::ios::app);
                f << ip << "\n";
            }
            used_ips.insert(ip);
            std::cout << "[OK] new IP confirmed: " << ip << "\n";
            return;
        }
        std::cout << "[!!] could not obtain a fresh IP for " << iface << " after " << kMaxRetries << " attempts, skipping\n";
    };

    if (iface_arg == "*") {
        const auto ifaces = mmac::all_interfaces();
        
        if (ifaces.empty()) {
            std::cerr << "[!!] no network interfaces found.\n";
            std::exit(EXIT_FAILURE);
        }
        
        for (const auto& iface : ifaces) {
            std::cout << "\n[**] interface: " << iface << "\n";
            rotate_ip_on(iface);
        }
        std::cout << "\n[OK] done\n";
    } else {
        if (!mmac::iface_exists(iface_arg)) {
            std::cerr << "[!!] '" << iface_arg << "' is not a network interface.\n";
            std::cerr << "[!!] to target all interfaces quote the wildcard: sudo mini_macchanger -n ip '*'\n";
            std::exit(EXIT_FAILURE);
        }
        
        std::cout << "[**] interface: " << iface_arg << "\n";
        rotate_ip_on(iface_arg);
        std::cout << "[OK] done\n";
    }
}


static void cmd_reset(const std::string& iface_arg) {
    require_root();
    mmac::StorageManager::bootstrap();
    const auto originals = mmac::StorageManager::loadOriginals();
    const bool nm_active = mmac::nm_is_active();

    std::vector<std::string> ifaces;
    if (iface_arg == "*") {
        if (originals.empty()) {
            std::cerr << "[!!] no original MACs recorded. Use -n mac first.\n";
            std::exit(EXIT_FAILURE);
        }
        
        for (const auto& [k, v] : originals) ifaces.push_back(k);
    } else {
        ifaces.push_back(iface_arg);
    }

    for (const auto& iface : ifaces) {
        const auto it = originals.find(iface);
        
        if (it == originals.end()) {
            std::cout << "[!!] no original MAC recorded for " << iface << ", skipping\n";
            continue;
        }

        const auto target = mmac::HardwareAddress::fromString(it->second);
        if (!target) {
            std::cerr << "[!!] malformed stored MAC for " << iface << ": " << it->second << "\n";
            continue;
        }

        std::cout << "\n[**] restoring " << iface << " ...\n";
        std::cout << "[**] applying original MAC " << it->second << " ...\n";

        const std::string transition = mmac::apply_mac(iface, *target, nm_active);
        if (transition.empty()) continue;

        const std::string fake_hostname = mmac::random_device_hostname();
        const std::string client_id = mmac::random_hex(12);

        std::cout << "[**] requesting DHCP lease ...\n";
        mmac::renew_dhcp_direct(iface, fake_hostname, client_id);
        sleep(5);

        if (nm_active) {
            std::cout << "[..] re-managing " << iface << " via NetworkManager ...\n";
            mmac::nm_set_managed(iface, true);
        }

        mmac::StorageManager::recordHistory(iface, transition + "  [reset]");
        std::cout << "[OK] " << iface << " restored\n";
    }
    std::cout << "\n[OK] done\n";
}


static void cmd_purge() {
    require_root();

    const auto history  = mmac::StorageManager::historyPath();
    const auto used_ips = mmac::StorageManager::usedIpsPath();

    if (std::filesystem::exists(history)) {
        mmac::secure_remove(history);
        std::cout << "[OK] removed " << history.string() << "\n";
    }

    if (std::filesystem::exists(used_ips)) {
        mmac::secure_remove(used_ips);
        std::cout << "[OK] removed " << used_ips.string() << "\n";
    }

    mmac::purge_dhcp_leases();
    std::cout << "[OK] dhcp lease files cleared\n";
    std::cout << "[OK] purge complete  (originals.log preserved | run --reset before --purge-all if you want full wipe)\n";
}


static void cmd_purge_all() {
    require_root();
    cmd_purge();

    const auto originals = mmac::StorageManager::originalsPath();
    if (std::filesystem::exists(originals)) {
        mmac::secure_remove(originals);
        std::cout << "[OK] removed " << originals.string() << "\n";
    }

    const auto dir = mmac::StorageManager::root();
    if (std::filesystem::exists(dir) && std::filesystem::is_empty(dir))
        std::filesystem::remove(dir);

    std::cout << "[OK] full purge complete\n";
}


static void print_help(const char* prog) {
    std::cout
        << "mini_macchanger (by Christian (@pusheandoando)) - " << kVersion << "\n"
        << "\n"
        << "Usage:\n"
        << "  " << prog << " -n mac <interface>    Rotate MAC on interface\n"
        << "  " << prog << " -n mac '*'            Rotate MAC on ALL interfaces\n"
        << "  " << prog << " -n ip [interface]     Rotate MAC + DHCP (anonymized hostname, client-id, vendor class)\n"
        << "  " << prog << " -n ip '*'             Rotate MAC + DHCP on ALL interfaces\n"
        << "  " << prog << " --reset [interface]   Restore original MAC and renew IP\n"
        << "  " << prog << " --reset '*'           Restore ALL original MACs\n"
        << "  " << prog << " --purge               Erase history and DHCP lease files (keeps originals for --reset)\n"
        << "  " << prog << " --purge-all           Erase everything including originals (run --reset first)\n"
        << "  " << prog << " -l                    List all network interfaces\n"
        << "  " << prog << " --credits             Show author information\n"
        << "  " << prog << " --version             Show version\n"
        << "  " << prog << " -h / --help           Show this help\n"
        << "\n"
        << "Note: quote the wildcard to prevent shell expansion: sudo mini_macchanger -n mac '*'\n"
        << "      MAC and IP changes require root (sudo).\n"
        << "      Interface is auto-detected when omitted from -n ip / --reset.\n"
        << "\n"
        << "Aliases: -n and --new are interchangeable\n";
}


static void print_credits() {
    std::cout
        << "\n  mini_macchanger " << kVersion << "\n"
        << "\n"
        << "  Author: Christian (@pusheandoando)\n"
        << "  Source: https://github.com/pusheandoando/mini_macchanger\n"
        << "\n";
}


int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_help(argv[0]);
        return EXIT_SUCCESS;
    }

    const std::string_view arg1(argv[1]);

    if (arg1 == "-h" || arg1 == "--help") {
        print_help(argv[0]);
        return EXIT_SUCCESS;
    }

    if (arg1 == "--version") {
        std::cout << "mini_macchanger " << kVersion << "\n";
        return EXIT_SUCCESS;
    }

    if (arg1 == "--credits") {
        print_credits();
        return EXIT_SUCCESS;
    }

    if (arg1 == "-l" || arg1 == "--list") {
        cmd_list();
        return EXIT_SUCCESS;
    }

    if (arg1 == "--purge") {
        cmd_purge();
        return EXIT_SUCCESS;
    }

    if (arg1 == "--purge-all") {
        cmd_purge_all();
        return EXIT_SUCCESS;
    }

    if (arg1 == "--reset") {
        std::string iface;
        if (argc > 2) {
            iface = argv[2];
        } else {
            iface = mmac::detect_default_iface();
            if (iface.empty()) {
                std::cerr << "[!!] could not detect default interface. Pass it explicitly.\n";
                return EXIT_FAILURE;
            }
        }
        cmd_reset(iface);
        return EXIT_SUCCESS;
    }

    if (arg1 == "-n" || arg1 == "--new") {
        if (argc < 3) {
            std::cerr << "[!!] usage: mini_macchanger --new mac <interface|'*'>  |  --new ip [interface|'*']\n";
            return EXIT_FAILURE;
        }

        const std::string_view mode(argv[2]);

        if (mode == "mac") {
            if (argc < 4) {
                std::cerr << "[!!] usage: mini_macchanger --new mac <interface|'*'>\n";
                return EXIT_FAILURE;
            }
            cmd_new_mac(argv[3]);
            return EXIT_SUCCESS;
        }

        if (mode == "ip") {
            std::string iface;
            
            if (argc > 3) {
                iface = argv[3];
            } else {
                iface = mmac::detect_default_iface();
                if (iface.empty()) {
                    std::cerr << "[!!] could not detect default interface. Pass it explicitly.\n";
                    return EXIT_FAILURE;
                }
            }
            cmd_new_ip(iface);
            return EXIT_SUCCESS;
        }
        std::cerr << "[!!] unknown mode '" << mode << "'. Expected: mac | ip\n";
        return EXIT_FAILURE;
    }
    std::cerr << "[!!] unknown argument '" << arg1 << "'. Run mini_macchanger --help\n";
    return EXIT_FAILURE;
}