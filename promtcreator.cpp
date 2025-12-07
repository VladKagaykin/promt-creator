#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <cctype>

namespace fs = std::filesystem;

// Функция для проверки, является ли файл текстовым (по расширению)
bool isTextFile(const std::string& extension) {
    static const std::set<std::string> textExtensions = {
        ".txt", ".py", ".php", ".html", ".htm", ".css", ".js", ".json", ".xml",
        ".md", ".markdown", ".csv", ".yml", ".yaml", ".ini", ".cfg", ".conf",
        ".sh", ".bat", ".ps1", ".java", ".cpp", ".h", ".hpp", ".c", ".cs",
        ".go", ".rs", ".swift", ".kt", ".scala", ".rb", ".pl", ".lua", ".sql",
        ".r", ".m", ".f", ".for", ".f90", ".adb", ".ads", ".v", ".sv", ".vhdl",
        ".asm", ".s", ".config", ".toml", ".env", ".gitignore", ".dockerfile",
        ".makefile", ".cmake", ".log", ".rtf", ".tex", ".bib", ".rst", ".adoc",
        ".wiki", ".creole", ".mediawiki", ".dokuwiki", ".zim", ".tiddlywiki",
        ".org", ".opml", ".fountain", ".scrivener", ".yaml-tmlanguage",
        ".json-tmLanguage", ".plist", ".xib", ".storyboard", ".strings",
        ".stringsdict", ".pbxproj", ".entitlements", ".pch", ".mm", ".m", ".h"
    };
    
    std::string lowerExt = extension;
    std::transform(lowerExt.begin(), lowerExt.end(), lowerExt.begin(), ::tolower);
    return textExtensions.find(lowerExt) != textExtensions.end();
}

// Функция для проверки, является ли файл текстовым (по содержимому)
bool isTextFileByContent(const fs::path& filepath) {
    try {
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) {
            return false;
        }
        
        // Читаем первые 1024 байта для анализа
        std::vector<char> buffer(1024);
        file.read(buffer.data(), buffer.size());
        size_t bytesRead = file.gcount();
        
        // Если файл пустой, считаем его текстовым
        if (bytesRead == 0) {
            return true;
        }
        
        // Проверяем наличие нулевых байтов
        for (size_t i = 0; i < bytesRead; ++i) {
            if (buffer[i] == 0) {
                // Нулевой байт - признак бинарного файла
                return false;
            }
        }
        
        // Также проверяем количество управляющих символов
        int controlChars = 0;
        for (size_t i = 0; i < bytesRead; ++i) {
            unsigned char c = buffer[i];
            if (c < 32 && c != 9 && c != 10 && c != 13 && c != 12 && c != 26) {
                controlChars++;
                // Если много управляющих символов - вероятно бинарный файл
                if (controlChars > bytesRead / 20) { // Более 5%
                    return false;
                }
            }
        }
        
        return true;
    } catch (...) {
        return false;
    }
}

// Функция для безопасного чтения файла
std::string readFileContent(const fs::path& filepath, bool& isBinary) {
    std::string content;
    
    try {
        // Пытаемся открыть как текстовый файл
        std::ifstream file(filepath, std::ios::in | std::ios::binary);
        if (!file.is_open()) {
            return "[Не удалось открыть файл]";
        }
        
        // Определяем размер файла
        file.seekg(0, std::ios::end);
        size_t fileSize = file.tellg();
        file.seekg(0, std::ios::beg);
        
        // Если файл слишком большой, читаем только часть
        const size_t MAX_SIZE = 1024 * 1024; // 1 МБ
        bool readPartial = (fileSize > MAX_SIZE);
        
        if (readPartial) {
            // Читаем первые MAX_SIZE байт
            std::vector<char> buffer(MAX_SIZE);
            file.read(buffer.data(), MAX_SIZE);
            size_t bytesRead = file.gcount();
            
            // Проверяем на бинарные данные
            isBinary = false;
            for (size_t i = 0; i < bytesRead; ++i) {
                if (buffer[i] == 0) {
                    isBinary = true;
                    break;
                }
            }
            
            if (isBinary) {
                // Для бинарных файлов показываем шестнадцатеричный дамп
                std::stringstream hexDump;
                hexDump << "[Бинарный файл, размер: " << fileSize << " байт]\n";
                hexDump << "Первые 64 байта в HEX:\n";
                
                for (size_t i = 0; i < std::min((size_t)64, bytesRead); ++i) {
                    hexDump << std::hex << std::setw(2) << std::setfill('0') 
                            << (int)(unsigned char)buffer[i] << " ";
                    if ((i + 1) % 16 == 0) hexDump << "\n";
                }
                
                if (bytesRead < 64) hexDump << "\n";
                hexDump << "[... файл обрезан ...]";
                return hexDump.str();
            } else {
                // Это текстовый файл, читаем как текст
                content.assign(buffer.data(), bytesRead);
                content += "\n[... файл обрезан, размер: " + std::to_string(fileSize) + " байт ...]";
            }
        } else {
            // Читаем весь файл
            std::vector<char> buffer(fileSize);
            file.read(buffer.data(), fileSize);
            size_t bytesRead = file.gcount();
            
            // Проверяем на бинарные данные
            isBinary = false;
            for (size_t i = 0; i < bytesRead; ++i) {
                if (buffer[i] == 0) {
                    isBinary = true;
                    break;
                }
            }
            
            if (isBinary && bytesRead > 0) {
                // Для бинарных файлов показываем информацию
                std::stringstream info;
                info << "[Бинарный файл, размер: " << fileSize << " байт]\n";
                info << "Первые 16 байт в HEX: ";
                
                for (size_t i = 0; i < std::min((size_t)16, bytesRead); ++i) {
                    info << std::hex << std::setw(2) << std::setfill('0') 
                         << (int)(unsigned char)buffer[i] << " ";
                }
                return info.str();
            } else {
                content.assign(buffer.data(), bytesRead);
            }
        }
        
        return content;
        
    } catch (const std::exception& e) {
        return "[Ошибка чтения файла: " + std::string(e.what()) + "]";
    }
}

void createFileList(const std::string& folderPath) {
    try {
        // Проверяем существование папки
        if (!fs::exists(folderPath)) {
            std::cerr << "Ошибка: Папка не существует: " << folderPath << std::endl;
            return;
        }

        // Создаём файл для записи
        std::ofstream outputFile("file_list.txt");
        if (!outputFile.is_open()) {
            std::cerr << "Ошибка: Не удалось создать файл file_list.txt" << std::endl;
            return;
        }

        outputFile << "Список файлов в папке: " << folderPath << "\n";
        outputFile << "========================================\n\n";

        // Счётчики файлов
        size_t totalFiles = 0;
        size_t textFiles = 0;
        size_t binaryFiles = 0;

        // Рекурсивно обходим все файлы в папке
        for (const auto& entry : fs::recursive_directory_iterator(folderPath)) {
            if (entry.is_regular_file()) {
                totalFiles++;
                
                std::string filePath = entry.path().string();
                std::string extension = entry.path().extension().string();
                
                // Выводим путь к файлу
                outputFile << "Файл " << totalFiles << ": " << filePath << "\n";
                
                try {
                    // Определяем, текстовый ли файл
                    bool isBinary = false;
                    std::string content = readFileContent(entry.path(), isBinary);
                    
                    if (isBinary) {
                        binaryFiles++;
                        outputFile << "[Бинарный файл]\n";
                    } else {
                        textFiles++;
                        outputFile << "[Текстовый файл]\n";
                    }
                    
                    // Выводим содержимое файла
                    outputFile << "Содержимое:\n";
                    outputFile << "----------------------------------------\n";
                    outputFile << content;
                    outputFile << "\n----------------------------------------\n\n";
                    
                } catch (const std::exception& e) {
                    outputFile << "[Ошибка при обработке файла: " << e.what() << "]\n\n";
                }
                
                // Выводим прогресс каждые 10 файлов
                if (totalFiles % 10 == 0) {
                    std::cout << "Обработано файлов: " << totalFiles << "\n";
                }
            }
        }

        outputFile << "\n========================================\n";
        outputFile << "Статистика:\n";
        outputFile << "- Всего файлов: " << totalFiles << "\n";
        outputFile << "- Текстовых файлов: " << textFiles << "\n";
        outputFile << "- Бинарных файлов: " << binaryFiles << "\n";

        outputFile.close();
        
        std::cout << "\n========================================\n";
        std::cout << "Файл file_list.txt успешно создан!\n";
        std::cout << "Статистика:\n";
        std::cout << "- Всего файлов: " << totalFiles << "\n";
        std::cout << "- Текстовых файлов: " << textFiles << "\n";
        std::cout << "- Бинарных файлов: " << binaryFiles << "\n";
        std::cout << "========================================\n";

    } catch (const fs::filesystem_error& ex) {
        std::cerr << "Ошибка файловой системы: " << ex.what() << std::endl;
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка: " << ex.what() << std::endl;
    }
}

int main() {
    std::string folderPath;
    
    std::cout << "Программа для создания списка файлов с содержимым\n";
    std::cout << "========================================\n";
    std::cout << "Введите путь к папке: ";
    std::getline(std::cin, folderPath);
    
    // Убираем кавычки если они есть
    if (!folderPath.empty() && folderPath.front() == '"' && folderPath.back() == '"') {
        folderPath = folderPath.substr(1, folderPath.length() - 2);
    }
    
    // Убираем завершающий слеш если он есть
    if (!folderPath.empty() && (folderPath.back() == '/' || folderPath.back() == '\\')) {
        folderPath.pop_back();
    }
    
    std::cout << "\nОбработка папки: " << folderPath << "\n";
    std::cout << "Это может занять некоторое время...\n\n";
    
    createFileList(folderPath);
    
    std::cout << "\nНажмите Enter для выхода...";
    std::cin.get();
    
    return 0;
}