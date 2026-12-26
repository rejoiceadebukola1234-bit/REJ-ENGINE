#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace rej {

class FileSystem {
public:
    static bool exists(const std::string& path);

    static bool read_file(
        const std::string& path,
        std::string& content
    );

    static bool write_file(
        const std::string& path,
        const std::string& content
    );

    static bool create_directories(
        const std::string& path
    );

    static bool remove_file(
        const std::string& path
    );

    static std::size_t file_size(
        const std::string& path
    );

    static std::vector<std::string> list_files(
        const std::string& directory
    );
};

}