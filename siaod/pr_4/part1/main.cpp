#include "algorithms.hpp"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    try {
        if (argc >= 2 && std::string(argv[1]) == "--self-test") {
            if (!pr4::selfTest()) {
                std::cerr << "Самопроверка не пройдена\n";
                return 1;
            }
            std::cout << "Все проверки пройдены\n";
            return 0;
        }

        if (argc >= 2 && std::string(argv[1]) == "--variant-tasks") {
            pr4::showVariantTasks();
            return 0;
        }

        if (argc >= 3 && std::string(argv[1]) == "--file") {
            pr4::compressFile(argv[2]);
            return 0;
        }

        if (argc >= 2 && std::string(argv[1]) == "--huffman-name") {
            const std::string name = argc >= 3
                ? argv[2]
                : pr4::defaultStudentName();
            pr4::encodeName(name);
            return 0;
        }

        return pr4::interactiveMenu();
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
