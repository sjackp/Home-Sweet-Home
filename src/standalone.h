#pragma once
#include <windows.h>

namespace standalone {
bool start(HMODULE module, void (*run)());
}
