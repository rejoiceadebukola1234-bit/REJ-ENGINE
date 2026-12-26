#pragma once

#include "rej/core/engine_config.hpp"

namespace rej {

class ConfigManager
{
public:
    ConfigManager();

    const EngineConfig& get_config() const;

    void set_config(const EngineConfig& config);

    void reset();

private:
    EngineConfig config_;
};

}