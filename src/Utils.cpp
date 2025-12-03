#include "Utils.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <memory>
#include <array>

namespace Utils {

std::string ToLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

std::string TrimHex(const std::string& hex) {
    std::string result = hex;

    // Remove whitespace
    result.erase(std::remove_if(result.begin(), result.end(), ::isspace), result.end());

    // Remove 0x prefix
    if (result.substr(0, 2) == "0x" || result.substr(0, 2) == "0X") {
        result = result.substr(2);
    }

    // Convert to lowercase
    result = ToLower(result);

    return result;
}

std::string FormatDuration(std::chrono::seconds duration) {
    auto hours = std::chrono::duration_cast<std::chrono::hours>(duration);
    duration -= hours;
    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(duration);
    duration -= minutes;
    auto seconds = duration;

    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(2) << hours.count() << ":"
        << std::setw(2) << minutes.count() << ":"
        << std::setw(2) << seconds.count();
    return oss.str();
}

std::string GetTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

bool FileExists(const std::string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}

bool DeleteFile(const std::string& filename) {
    return (unlink(filename.c_str()) == 0);
}

int ExecuteCommand(const std::string& command, std::string& output) {
    std::array<char, 128> buffer;
    std::string result;

    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return -1;
    }

    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        result += buffer.data();
    }

    int exit_code = pclose(pipe);
    output = result;

    return exit_code;
}

} // namespace Utils
