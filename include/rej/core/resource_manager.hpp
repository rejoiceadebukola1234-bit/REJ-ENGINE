#pragma once

#include <cstddef>
#include <utility>
#include <memory>
#include <string>
#include <unordered_map>

namespace rej {

class ResourceManager {
public:
    ResourceManager() = default;
    ~ResourceManager() = default;

    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    template <typename T>
    void add(
        const std::string& name,
        std::shared_ptr<T> resource
    )
    {
        resources_[name] = std::move(resource);
    }

    template <typename T>
    std::shared_ptr<T> get(const std::string& name) const
    {
        auto it = resources_.find(name);

        if (it == resources_.end())
        {
            return nullptr;
        }

        return std::static_pointer_cast<T>(it->second);
    }

    bool contains(const std::string& name) const;

    void remove(const std::string& name);

    void clear();

    std::size_t size() const;

private:
    std::unordered_map<std::string, std::shared_ptr<void>> resources_;
};

}