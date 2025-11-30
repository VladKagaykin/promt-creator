#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

void createFileList(const std::string& folderPath) {
    try {
        // Проверяем существование папки
        if (!fs::exists(folderPath)) {
            std::cerr << "Ошибка: Папка не существует: " << folderPath << std::endl;
            return;
        }

        // Создаём файл для записи в текущей директории
        std::ofstream outputFile("file_list.txt");
        if (!outputFile.is_open()) {
            std::cerr << "Ошибка: Не удалось создать файл file_list.txt" << std::endl;
            return;
        }

        // Рекурсивно обходим все файлы в папке
        for (const auto& entry : fs::recursive_directory_iterator(folderPath)) {
            if (entry.is_regular_file()) {
                // Записываем полный путь к файлу
                outputFile << entry.path().string() << std::endl;
                
                // Если это PHP файл, записываем его содержимое
                if (entry.path().extension() == ".php") {
                    std::ifstream phpFile(entry.path());
                    if (phpFile.is_open()) {
                        outputFile << "\n";
                        std::string line;
                        while (std::getline(phpFile, line)) {
                            outputFile << line << std::endl;
                        }
                        outputFile << "\n";
                        phpFile.close();
                    }
                }
            }
        }

        outputFile.close();
        std::cout << "Файл file_list.txt успешно создан в текущей папке!" << std::endl;

    } catch (const fs::filesystem_error& ex) {
        std::cerr << "Ошибка файловой системы: " << ex.what() << std::endl;
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка: " << ex.what() << std::endl;
    }
}

int main() {
    std::string folderPath;
    
    std::cout << "Введите путь к папке: ";
    std::getline(std::cin, folderPath);
    
    // Убираем кавычки если они есть (удобно для копирования пути)
    if (!folderPath.empty() && folderPath.front() == '"' && folderPath.back() == '"') {
        folderPath = folderPath.substr(1, folderPath.length() - 2);
    }
    
    createFileList(folderPath);
    
    std::cout << "Нажмите Enter для выхода...";
    std::cin.get();
    
    return 0;
}