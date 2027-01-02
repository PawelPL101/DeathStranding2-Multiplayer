#pragma once
#include <string>
namespace st2::ear {
bool Open();
std::string Command(const std::string& what, const std::wstring& path);
}
