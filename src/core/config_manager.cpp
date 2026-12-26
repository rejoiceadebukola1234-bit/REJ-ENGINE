#include "rej/core/config_manager.hpp"

namespace rej {

ConfigManager::ConfigManager()
    : config_()
{
}

const EngineConfig& ConfigManager::get_config() const
{
    return config_;
}

void ConfigManager::set_config(const EngineConfig& config)
{
    config_ = config;
}

void ConfigManager::reset()
{
    config_ = EngineConfig();
}

}