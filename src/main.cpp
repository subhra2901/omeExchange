#include <ome/logger.hpp>
#include <iostream>
#include <exception>
#include <string_view>

int main(int argc, char* argv[])
{
    std::string level = "info";
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        if (arg == "--log" && i + 1 < argc) {
            level = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [options]\n"
                      << "Options:\n"
                      << "  --log <level>  Set log level (trace, debug, info, warn, error, off)\n"
                      << "  --help, -h     Show this help message\n";
            return 0;
        }
    }
    
    try
    {
        ome::Logger::init(level, false);  // false = production mode
        OME_INFO << "OmeExchange Engine started successfully.";
        // Initialize and start the engine here.
        OME_INFO << "Engine shutting down cleanly.";

        ome::Logger::shutdown(); 
        return 0;
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Failed to initialize OmeExchange Engine: " << ex.what() << std::endl;
        return EXIT_FAILURE;
    }
}