#include "CommandLine.h"
#include "Utils.h"
#include <iostream>
#include <stdexcept>
#include <cstring>

Config CommandLine::Parse(int argc, char* argv[]) {
    Config config;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "-pk" && i + 1 < argc) {
            config.range_start = Utils::TrimHex(argv[++i]);
        }
        else if (arg == "-pke" && i + 1 < argc) {
            config.range_end = Utils::TrimHex(argv[++i]);
        }
        else if (arg == "-pb" && i + 1 < argc) {
            config.target_pubkey = Utils::TrimHex(argv[++i]);
        }
        else if (arg == "-dbit" && i + 1 < argc) {
            config.divisor_bits = std::stoi(argv[++i]);
        }
        else if (arg == "-pos" && i + 1 < argc) {
            config.start_position = Utils::TrimHex(argv[++i]);
        }
        else if (arg == "-dp" && i + 1 < argc) {
            config.dp_bits = std::stoi(argv[++i]);
        }
        else if (arg == "-maxm" && i + 1 < argc) {
            config.max_operations_multiplier = std::stod(argv[++i]);
        }
        else if (arg == "-wl" && i + 1 < argc) {
            config.recovery_file = argv[++i];
            config.is_recovery = true;
        }
        else if (arg == "-wt" && i + 1 < argc) {
            config.checkpoint_interval = std::stoi(argv[++i]);
            if (config.checkpoint_interval < 30) {
                config.checkpoint_interval = 30;
            }
        }
        else if (arg == "-t" && i + 1 < argc) {
            config.kangaroo_params += "-t " + std::string(argv[++i]) + " ";
        }
        else if (arg == "-g" && i + 1 < argc) {
            config.kangaroo_params += "-g " + std::string(argv[++i]) + " ";
        }
        else if (arg == "-gpuid" && i + 1 < argc) {
            config.kangaroo_params += "-gpuId " + std::string(argv[++i]) + " ";
        }
        else if (arg == "-gpu") {
            config.kangaroo_params += "-gpu ";
        }
        else if (arg == "-h" || arg == "--help") {
            PrintUsage(argv[0]);
            exit(0);
        }
        else {
            std::cerr << "Unknown parameter: " << arg << std::endl;
            PrintUsage(argv[0]);
            exit(1);
        }
    }

    return config;
}

void CommandLine::PrintUsage(const char* program_name) {
    std::cout << "FractionKangaroo Linux v1.0" << std::endl;
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << std::endl;
    std::cout << "Required parameters:" << std::endl;
    std::cout << "  -pk <hex>       Range start (hex)" << std::endl;
    std::cout << "  -pke <hex>      Range end (hex)" << std::endl;
    std::cout << "  -pb <hex>       Target public key (compressed or uncompressed)" << std::endl;
    std::cout << std::endl;
    std::cout << "Fraction algorithm parameters:" << std::endl;
    std::cout << "  -dbit <n>       Divisor bits (divisor = 2^n, default: 6)" << std::endl;
    std::cout << "  -pos <hex>      Starting position for recovery/distributed mode (default: 0)" << std::endl;
    std::cout << std::endl;
    std::cout << "Checkpoint parameters:" << std::endl;
    std::cout << "  -wl <file>      Load checkpoint/recovery file" << std::endl;
    std::cout << "  -wt <seconds>   Checkpoint save interval (default: 180, minimum: 30)" << std::endl;
    std::cout << std::endl;
    std::cout << "Kangaroo parameters:" << std::endl;
    std::cout << "  -dp <n>         Distinguished point bits (default: auto-calculated)" << std::endl;
    std::cout << "  -maxm <float>   Max operations multiplier (default: 2.0)" << std::endl;
    std::cout << "  -t <n>          CPU threads" << std::endl;
    std::cout << "  -gpu            Enable GPU" << std::endl;
    std::cout << "  -gpuid <n>      GPU device ID" << std::endl;
    std::cout << "  -g <x,y>        Grid size" << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << program_name << " -gpu -gpuid 0 -g 88,128 -dp 16 -maxm 2 -dbit 6 \\" << std::endl;
    std::cout << "    -pk 80000000000000000000 \\" << std::endl;
    std::cout << "    -pke ffffffffffffffffffff \\" << std::endl;
    std::cout << "    -pb 037e1238f7b1ce757df94faa9a2eb261bf0aeb9f84dbf81212104e78931c2a19dc" << std::endl;
}

void CommandLine::ValidateConfig(const Config& config) {
    if (config.range_start.empty()) {
        throw std::invalid_argument("Range start (-pk) is required");
    }

    if (config.range_end.empty()) {
        throw std::invalid_argument("Range end (-pke) is required");
    }

    if (config.target_pubkey.empty()) {
        throw std::invalid_argument("Target public key (-pb) is required");
    }

    if (config.divisor_bits < 1 || config.divisor_bits > 192) {
        throw std::invalid_argument("Divisor bits must be in range [1, 192]");
    }

    if (config.max_operations_multiplier <= 0) {
        throw std::invalid_argument("Max operations multiplier must be positive");
    }
}
