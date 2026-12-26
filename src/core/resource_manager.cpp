#include "rej/core/resource_manager.hpp"

namespace rej {

bool ResourceManager::contains(const std::string& name) const
{
    return resources_.find(name) != resources_.end();
}

void ResourceManager::remove(const std::string& name)
{
    resources_.erase(name);
}

void ResourceManager::clear()
{
    resources_.clear();
}

std::size_t ResourceManager::size() const
{
    return resources_.size();
}

}