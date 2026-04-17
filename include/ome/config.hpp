#pragma once
#include <string>
#include <cstdint>

namespace ome {
    struct AppConfig {
        std::string log_level{"info"};
        uint16_t fix_port{5000};
        uint16_t rest_port{8080};
    };

    class ConfigLoader {
    public:
        // Loads settings from a TOML file
        static AppConfig load(const std::string& filepath);
    };
}