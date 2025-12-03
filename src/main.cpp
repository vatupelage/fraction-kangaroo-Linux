#include "FractionKangaroo.h"
#include "CommandLine.h"
#include <iostream>
#include <exception>

int main(int argc, char* argv[]) {
    try {
        // Parse command line
        Config config = CommandLine::Parse(argc, argv);

        // Validate configuration
        CommandLine::ValidateConfig(config);

        // Create and run FractionKangaroo
        FractionKangaroo fk(config);
        fk.Run();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
