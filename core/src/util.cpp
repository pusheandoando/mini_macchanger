// core/src/util.cpp
#include "mini_macchanger/util.hpp"

#include <array>
#include <fstream>
#include <string_view>
#include <vector>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>





namespace mmac {
int run_cmd(const std::vector<std::string>& args) {
    if (args.empty()) return -1;

    std::vector<char*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);

    const pid_t pid = fork();
    if (pid < 0) return -1;

    if (pid == 0) {
        execvp(argv[0], argv.data());
        _exit(127);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}


std::string run_cmd_output(const std::vector<std::string>& args) {
    if (args.empty()) return {};

    int pfd[2];
    if (pipe(pfd) < 0) return {};

    std::vector<char*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);

    const pid_t pid = fork();
    if (pid < 0) { close(pfd[0]); close(pfd[1]); return {}; }

    if (pid == 0) {
        close(pfd[0]);
        dup2(pfd[1], STDOUT_FILENO);
        dup2(pfd[1], STDERR_FILENO);
        close(pfd[1]);
        execvp(argv[0], argv.data());
        _exit(127);
    }

    close(pfd[1]);

    std::string out;
    char buf[256];
    ssize_t n;

    while ((n = read(pfd[0], buf, sizeof(buf))) > 0)
        out.append(buf, static_cast<std::size_t>(n));

    close(pfd[0]);
    waitpid(pid, nullptr, 0);
    return out;
}


std::string rtrim(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' '))
        s.pop_back();
    return s;
}


std::string random_hex(std::size_t len) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(len);
    
    for (std::size_t i = 0; i < len; ++i)
        out += kHex[static_cast<std::size_t>(::random()) % 16];
    return out;
}


std::string random_device_hostname() {
    static constexpr std::array<std::string_view, 8> kPrefixes = {{
        "android", "Galaxy", "Pixel", "OnePlus", "Redmi", "POCO", "realme", "moto"
    }};
    const std::string_view pfx = kPrefixes[static_cast<std::size_t>(::random()) % kPrefixes.size()];
    return std::string(pfx) + "-" + random_hex(6);
}


void jitter_sleep_us(unsigned int min_us, unsigned int max_us) {
    if (max_us <= min_us) { usleep(min_us); return; }
    
    const unsigned int delay = min_us + static_cast<unsigned int>(
        static_cast<unsigned int>(::random()) % (max_us - min_us + 1));
    usleep(delay);
}


void secure_remove(const std::filesystem::path& p) {
    if (!std::filesystem::exists(p)) return;

    {
        const std::uintmax_t sz = std::filesystem::file_size(p);
        
        if (sz > 0) {
            std::ofstream f(p, std::ios::binary | std::ios::in | std::ios::out);
            
            if (f) {
                const std::vector<char> zeros(static_cast<std::size_t>(sz), '\0');
                f.write(zeros.data(), static_cast<std::streamsize>(sz));
            }
        }
    }
    std::filesystem::remove(p);
}
}