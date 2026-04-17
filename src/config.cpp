#include "ome/config.hpp"
#include "ome/logger.hpp"
#include <toml++/toml.h>
#include <iostream>

namespace ome{
    AppConfig ConfigLoader::load(const std::string& filepath)
    {
        AppConfig config;
        try
        {
            auto tbl = toml::parse_file(filepath);
            // Extract values with safe defaults
            config.log_level = tbl["logging"]["level"].value_or("info");
            config.fix_port = tbl["network"]["fix_port"].value_or(5000);
            config.rest_port = tbl["network"]["rest_port"].value_or(8080);
        }
        catch (const toml::parse_error& err) {
            // If the file is missing or broken, we log it but return safe defaults
            std::cerr << "Config Error: " << err.description() << " at line " << err.source().begin.line << "\n";
            std::cerr << "Falling back to default configuration.\n";
        }
        return config;
    }
}