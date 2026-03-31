// core/src/store.cpp
#include "mini_macchanger/store.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>





namespace mmac {
std::filesystem::path StorageManager::root() {
    const char* home = std::getenv("HOME");

    if (!home) {
        throw std::runtime_error("$HOME is not set");
    }

    return std::filesystem::path(home) / ".mini_macchanger";
}


void StorageManager::bootstrap() {
    const auto dir = root();

    if (!std::filesystem::exists(dir)) {
        std::filesystem::create_directories(dir);
    }
}


std::filesystem::path StorageManager::historyPath() {
    return root() / "history.log";
}


std::filesystem::path StorageManager::originalsPath() {
    return root() / "originals.log";
}


std::filesystem::path StorageManager::usedIpsPath() {
    return root() / "used_ips.log";
}


std::unordered_map<std::string, std::string> StorageManager::loadOriginals() {
    std::unordered_map<std::string, std::string> result;
    std::ifstream f(originalsPath());
    std::string line;

    while (std::getline(f, line)) {
        std::istringstream ss(line);
        std::string iface, mac;
        if (ss >> iface >> mac) result[iface] = mac;
    }
    return result;
}


void StorageManager::saveOriginalIfMissing(const std::string& iface, const std::string& mac) {
    const auto originals = loadOriginals();
    if (originals.count(iface) || mac.empty()) return;

    std::ofstream f(originalsPath(), std::ios::app);
    f << iface << " " << mac << "\n";
}


void StorageManager::recordHistory(const std::string& iface, const std::string& transition) {
    std::ofstream f(historyPath(), std::ios::app);
    f << iface << "  " << transition << "\n";
}
}