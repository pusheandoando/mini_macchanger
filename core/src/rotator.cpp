// core/src/rotator.cpp
#include "mini_macchanger/rotator.hpp"
#include "mini_macchanger/address.hpp"
#include "mini_macchanger/dhcp.hpp"
#include "mini_macchanger/network.hpp"
#include "mini_macchanger/store.hpp"
#include "mini_macchanger/util.hpp"

#include <iostream>
#include <string>





namespace mmac {
std::string rotateMac(const std::string& iface, bool nm_active) {
    StorageManager::saveOriginalIfMissing(iface, sysfs_read(iface, "address"));
    HardwareAddress::seedRng();

    const auto target = HardwareAddress::randomRealistic();
    const std::string transition = apply_mac(iface, target, nm_active);

    if (transition.empty()) return {};

    if (nm_active) {
        std::cout << "[**] re-managing " << iface << " via NetworkManager ...\n";
        nm_set_managed(iface, true);
        jitter_sleep_us(1500000, 3000000);
    }

    StorageManager::recordHistory(iface, transition);
    return transition;
}


std::string rotateMacAndDhcp(const std::string& iface, bool nm_active) {
    StorageManager::saveOriginalIfMissing(iface, sysfs_read(iface, "address"));
    HardwareAddress::seedRng();

    const auto target = HardwareAddress::randomRealistic();
    const std::string transition = apply_mac(iface, target, nm_active);

    if (transition.empty()) return {};

    const std::string fake_hostname = random_device_hostname();
    const std::string client_id = random_hex(12);

    std::cout << "[**] requesting DHCP lease (hostname=" << fake_hostname << ") ...\n";
    renew_dhcp_direct(iface, fake_hostname, client_id);

    if (nm_active) {
        std::cout << "[**] re-managing " << iface << " via NetworkManager ...\n";
        nm_set_managed(iface, true);
    }

    StorageManager::recordHistory(iface, transition);
    return transition;
}
}