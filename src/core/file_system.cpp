#include "rej/core/file_system.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>

namespace rej {

bool FileSystem::exists(const std::string& path)
{
    return std::filesystem::exists(path);
}

bool FileSystem::read_file(
    const std::string& path,
    std::string& content
)
{
    std::ifstream file(path, std::ios::binary);

    if (!file)
    {
        return false;
    }

    content.assign(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    );

    return file.good() || file.eof();
}

bool FileSystem::write_file(
    const std::string& path,
    const std::string& content
)
{
    std::ofstream file(
        path,
        std::ios::binary | std::ios::trunc
    );

    if (!file)
    {
        return false;
    }

    file.write(
        content.data(),
        static_cast<std::streamsize>(content.size())
    );

    return file.good();
}

bool FileSystem::create_directories(
    const std::string& path
)
{
    return std::filesystem::create_directories(path) ||
           std::filesystem::is_directory(path);
}

bool FileSystem::remove_file(
    const std::string& path
)
{
    return std::filesystem::remove(path);
}

std::size_t FileSystem::file_size(
    const std::string& path
)
{
    if (!std::filesystem::is_regular_file(path))
    {
        return 0;
    }

    return static_cast<std::size_t>(
        std::filesystem::file_size(path)
    );
}

std::vector<std::string> FileSystem::list_files(
    const std::string& directory
)
{
    std::vector<std::string> files;

    if (!std::filesystem::is_directory(directory))
    {
        return files;
    }

    for (const auto& entry :
         std::filesystem::directory_iterator(directory))
    {
        if (entry.is_regular_file())
        {
            files.push_back(
                entry.path().filename().string()
            );
        }
    }

    return files;
}

}