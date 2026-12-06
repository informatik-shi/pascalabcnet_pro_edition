#pragma once
#include <filesystem>
#include <string>
#include <string_view>
namespace abc::runtime_log {
void initialize(std::string_view role) noexcept;
void record(std::string_view message) noexcept;
void critical(std::string_view message) noexcept;
std::filesystem::path file();
std::filesystem::path directory();
std::string utf8(const std::filesystem::path&);
[[noreturn]] void test_fault();
}
