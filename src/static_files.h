#pragma once

#include <filesystem>

namespace static_files
{

class StaticFiles
{
    using path = std::filesystem::path;
    public:
    explicit StaticFiles(const path& path) : dir_{std::filesystem::weakly_canonical(path)}
    {
        if (!std::filesystem::exists(dir_))
        {
            throw std::invalid_argument("Dir not exist!");
        }
        if (!std::filesystem::is_directory(dir_))
        {
            throw std::runtime_error("Is not directory!");
        }
    }

    // Возвращает true, если каталог p содержится внутри base_path.
    bool IsSubPath(path path);

    path GetDir(void) const
    {
        return dir_;
    }

    std::string GetIndexFile() const
    {
        return std::string(INDEX_HTML_FILE);
    }

    bool FileExist(path path) const
    {
        return std::filesystem::exists(path) && !std::filesystem::is_directory(path);
    }
private:
    constexpr static std::string_view INDEX_HTML_FILE = "index.html";
    const path dir_;
};

} // static_files
