#include <ome/logger.hpp>
#include <iostream>
#include <exception>

int main()
{
    try
    {
        ome::Logger::init();
        OME_INFO("OmeExchange Engine started successfully.");
        // Initialize and start the engine here.
        OME_INFO("Engine shutting down cleanly.");

        spdlog::shutdown(); 
        return 0;
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Failed to initialize OmeExchange Engine: " << ex.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}