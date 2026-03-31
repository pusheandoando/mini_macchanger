// core/include/mini_macchanger/rotator.hpp
#pragma once

#include <string>





namespace mmac {
std::string rotateMac(const std::string& iface, bool nm_active);
std::string rotateMacAndDhcp(const std::string& iface, bool nm_active);
}