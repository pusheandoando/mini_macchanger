// core/include/mini_macchanger/util.hpp
#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>





namespace mmac {
int run_cmd(const std::vector<std::string>& args);
std::string run_cmd_output(const std::vector<std::string>& args);

std::string rtrim(std::string s);
std::string random_hex(std::size_t len);
std::string random_device_hostname();

void jitter_sleep_us(unsigned int min_us, unsigned int max_us);
void secure_remove(const std::filesystem::path& p);
}