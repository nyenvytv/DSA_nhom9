#ifndef COMMON_H
#define COMMON_H

// Các thư viện và cấu hình dùng chung
#include <windows.h>
#include <gdiplus.h>
#include <commdlg.h>
#include <imm.h>

#ifndef WM_UNICHAR
#define WM_UNICHAR 0x0109
#endif
#ifndef UNICODE_NOCHAR
#define UNICODE_NOCHAR 0xFFFF
#endif

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <cstdint>
#include <climits>
#include <unordered_map>
#include <unordered_set>
#include <queue>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "imm32.lib")

template <typename T>
inline std::wstring ToWString(T value) {
    std::wostringstream stream;
    stream << value;
    return stream.str();
}

#endif // COMMON_H
