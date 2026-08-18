#include "serializing_listener.h"

namespace game
{

void SerializingListener::Tick([[maybe_unused]] std::chrono::milliseconds delta)
{
    time_since_save_ += delta;
    
    if (time_since_save_ >= save_period_)
    {
        try {
            // Формируем путь к временному файлу
            temp_file_path_ = state_file_path_;
            temp_file_path_ += ".tmp";
            
            // Сохраняем во временный файл
            saver_->Save(temp_file_path_.string());
            
            // Переименовываем (атомарная операция)
            std::filesystem::rename(temp_file_path_, state_file_path_);
            
            // Сбрасываем счётчик
            time_since_save_ = std::chrono::milliseconds(0);
            
        } catch (const std::exception& e) {
            std::cerr << "Auto-save failed: " << e.what() << std::endl;
            
            // Удаляем временный файл в случае ошибки
            try {
                if (std::filesystem::exists(temp_file_path_)) {
                    std::filesystem::remove(temp_file_path_);
                }
            } catch (...) {
                // Игнорируем ошибки при удалении
            }
            
            // Сбрасываем счётчик, чтобы не пытаться сохранять каждый тик
            time_since_save_ = std::chrono::milliseconds(0);
        }
    }
}

} // game
