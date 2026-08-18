#include "static_files.h"

namespace static_files
{

namespace fs = std::filesystem;

bool static_files::StaticFiles::IsSubPath(std::filesystem::path path)
{
    // Приводим путь к каноничному виду (без . и ..)
    path = fs::weakly_canonical(path);

    // Проверяем, что все компоненты dir_ содержатся внутри path
    for (auto b = dir_.begin(), p = path.begin(); b != dir_.end(); ++b, ++p) {
        if (p == path.end() || *p != *b) {
            return false;
        }
    }
    return true;
}

} // static_files