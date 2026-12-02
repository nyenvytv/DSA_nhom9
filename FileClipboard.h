#ifndef FILE_CLIPBOARD_H
#define FILE_CLIPBOARD_H

#include "common.h"

// PHẦN 4: HỖ TRỢ FILE TRÊN THIẾT BỊ (OPEN / SAVE) & CLIPBOARD (CUT/COPY/PASTE)
// ============================================================================

std::string getExeDirectory() {
    char buffer[MAX_PATH] = {0};
    GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    std::string fullPath(buffer);
    size_t pos = fullPath.find_last_of("\\/");
    if (pos != std::string::npos) {
        return fullPath.substr(0, pos + 1);
    }
    return "";
}

std::wstring utf8ToWide(const std::string& str) {
    if (str.empty()) return L"";
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    std::wstring wstr(sizeNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], sizeNeeded);
    if (!wstr.empty() && wstr.back() == L'\0') wstr.pop_back();
    return wstr;
}

bool copyTextToClipboard(HWND hwnd, const std::string& text) {
    if (text.empty()) return false;
    if (!OpenClipboard(hwnd)) return false;
    EmptyClipboard();

    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, text.size() + 1);
    if (!hMem) {
        CloseClipboard();
        return false;
    }
    char* pMem = static_cast<char*>(GlobalLock(hMem));
    memcpy(pMem, text.c_str(), text.size() + 1);
    GlobalUnlock(hMem);

    SetClipboardData(CF_TEXT, hMem);
    CloseClipboard();
    return true;
}

std::string getTextFromClipboard(HWND hwnd) {
    std::string result;
    if (!IsClipboardFormatAvailable(CF_TEXT)) return result;
    if (!OpenClipboard(hwnd)) return result;

    HANDLE hData = GetClipboardData(CF_TEXT);
    if (hData) {
        char* pText = static_cast<char*>(GlobalLock(hData));
        if (pText) {
            for (size_t i = 0; pText[i] != '\0'; ++i) {
                if (pText[i] != '\r') { // Chuẩn hóa CRLF -> LF
                    result.push_back(pText[i]);
                }
            }
            GlobalUnlock(hData);
        }
    }
    CloseClipboard();
    return result;
}

// ============================================================================

#endif // FILE_CLIPBOARD_H
