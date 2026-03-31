// core/include/mini_macchanger/store.hpp
#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>





namespace mmac {
class StorageManager {
public:
    [[nodiscard]] static std::filesystem::path root();
    static void bootstrap();

    [[nodiscard]] static std::filesystem::path historyPath();
    [[nodiscard]] static std::filesystem::path originalsPath();
    [[nodiscard]] static std::filesystem::path usedIpsPath();

    [[nodiscard]] static std::unordered_map<std::string, std::string> loadOriginals();
    static void saveOriginalIfMissing(const std::string& iface, const std::string& mac);
    static void recordHistory(const std::string& iface, const std::string& transition);
};
}