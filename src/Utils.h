#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <chrono>

namespace Utils {
    // String utilities
    std::string ToLower(const std::string& str);
    std::string TrimHex(const std::string& hex);

    // Time utilities
    std::string FormatDuration(std::chrono::seconds duration);
    std::string GetTimestamp();

    // File utilities
    bool FileExists(const std::string& filename);
    bool DeleteFile(const std::string& filename);

    // Process execution
    int ExecuteCommand(const std::string& command, std::string& output);
}

#endif // UTILS_H
