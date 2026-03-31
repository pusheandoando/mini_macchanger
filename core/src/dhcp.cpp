// core/src/dhcp.cpp
#include "mini_macchanger/dhcp.hpp"
#include "mini_macchanger/util.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>





namespace mmac {
static constexpr std::string_view kAndroidVendorClass = "android-dhcp-13";

static constexpr std::string_view kAndroidPRL_dhclient =
    "subnet-mask, routers, domain-name-servers, domain-name, "
    "interface-mtu, broadcast-address, dhcp-lease-time, "
    "dhcp-renewal-time, dhcp-rebinding-time, vendor-encapsulated-options";


static std::string make_dhclient_conf(const std::string& hostname, const std::string& client_id) {
    const std::string path = "/tmp/.mmac_" + random_hex(12) + ".conf";
    std::ofstream f(path);
    if (!f) return {};

    f << "send host-name \"" << hostname << "\";\n";
    f << "send dhcp-client-identifier \"" << client_id << "\";\n";
    f << "send vendor-class-identifier \"" << kAndroidVendorClass << "\";\n";
    f << "request " << kAndroidPRL_dhclient << ";\n";
    f << "do-forward-updates false;\n";
    return path;
}


void renew_dhcp_direct(const std::string& iface, const std::string& hostname, const std::string& client_id) {
    const bool has_dhclient = !rtrim(run_cmd_output({"which", "dhclient"})).empty();
    const bool has_dhcpcd = !rtrim(run_cmd_output({"which", "dhcpcd"})).empty();

    if (has_dhclient) {
        const std::string conf = make_dhclient_conf(hostname, client_id);
        
        if (conf.empty()) {
            std::cerr << "[!!] failed to write temporary dhclient.conf\n";
            return;
        }

        run_cmd({"dhclient", "-r", iface});
        jitter_sleep_us(150000, 600000);
        run_cmd({"dhclient", "-cf", conf, iface});

        std::filesystem::remove(conf);
        return;
    }

    if (has_dhcpcd) {
        run_cmd({"dhcpcd", "-k", iface});
        jitter_sleep_us(150000, 600000);
        run_cmd({"dhcpcd",
                 "--hostname", hostname,
                 "--clientid", client_id,
                 "--vendorclassid", std::string(kAndroidVendorClass),
                 iface});
        return;
    }
    std::cerr << "[!!] no DHCP client found (dhclient or dhcpcd)\n";
}


void purge_dhcp_leases() {
    static const std::vector<std::filesystem::path> kLeasePaths = {
        "/var/lib/dhcp/dhclient.leases",
        "/var/lib/dhcp/dhclient6.leases",
        "/var/lib/dhcpcd/dhcpcd.leases",
    };

    for (const auto& p : kLeasePaths) secure_remove(p);

    for (const std::filesystem::path& dir : {
        std::filesystem::path("/var/lib/dhcp"),
        std::filesystem::path("/var/lib/dhcpcd")
    }) {
        if (!std::filesystem::exists(dir)) continue;
        
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            const std::string fn = entry.path().filename().string();
            
            if (fn.find("dhclient") != std::string::npos ||
                fn.find("dhcpcd") != std::string::npos ||
                entry.path().extension() == ".leases" ||
                entry.path().extension() == ".lease") {
                secure_remove(entry.path());
            }
        }
    }
}
}