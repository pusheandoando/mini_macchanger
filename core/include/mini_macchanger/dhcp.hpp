// core/include/mini_macchanger/dhcp.hpp
#pragma once

#include <string>





namespace mmac {
void renew_dhcp_direct(const std::string& iface, const std::string& hostname, const std::string& client_id);
void purge_dhcp_leases();
}