#pragma once

#include <string>

namespace pr4 {

bool selfTest();
int interactiveMenu();
void showVariantTasks();
void compressFile(const std::string& path);
void encodeName(const std::string& name);
std::string defaultStudentName();

} // namespace pr4
