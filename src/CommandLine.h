#ifndef COMMANDLINE_H
#define COMMANDLINE_H

#include <string>
#include <map>

struct Config {
    // Range parameters
    std::string range_start;
    std::string range_end;
    std::string target_pubkey;

    // Fraction algorithm parameters
    int divisor_bits = 6;
    std::string start_position = "0";

    // Kangaroo parameters
    int dp_bits = 0;  // 0 = auto-calculate
    double max_operations_multiplier = 2.0;
    std::string kangaroo_params;

    // Checkpoint parameters
    std::string recovery_file;
    int checkpoint_interval = 180; // seconds

    // Kangaroo executable
    std::string kangaroo_path = "/home/vidura/FractionKangaroo/Kangaroo-256/kangaroo-256";

    bool is_recovery = false;
};

class CommandLine {
public:
    static Config Parse(int argc, char* argv[]);
    static void PrintUsage(const char* program_name);
    static void ValidateConfig(const Config& config);
};

#endif // COMMANDLINE_H
