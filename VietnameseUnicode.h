#ifndef VIETNAMESE_UNICODE_H
#define VIETNAMESE_UNICODE_H

#include <string>
#include <cstdint>

// ============================================================================
// MODULE XỬ LÝ UNICODE TIẾNG VIỆT & BỘ GÕ TELEX TÍCH HỢP
// ============================================================================

inline std::u32string utf8ToUtf32(const std::string& utf8) {
    std::u32string out;
    out.reserve(utf8.size());
    size_t i = 0;
    const size_t n = utf8.size();
    while (i < n) {
        unsigned char c = static_cast<unsigned char>(utf8[i]);
        char32_t cp = 0;
        if ((c & 0x80) == 0) {
            cp = c;
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < n) {
            cp = ((c & 0x1F) << 6) |
                 (static_cast<unsigned char>(utf8[i + 1]) & 0x3F);
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < n) {
            cp = ((c & 0x0F) << 12) |
                 ((static_cast<unsigned char>(utf8[i + 1]) & 0x3F) << 6) |
                 (static_cast<unsigned char>(utf8[i + 2]) & 0x3F);
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < n) {
            cp = ((c & 0x07) << 18) |
                 ((static_cast<unsigned char>(utf8[i + 1]) & 0x3F) << 12) |
                 ((static_cast<unsigned char>(utf8[i + 2]) & 0x3F) << 6) |
                 (static_cast<unsigned char>(utf8[i + 3]) & 0x3F);
            i += 4;
        } else {
            i += 1;
            continue;
        }
        out.push_back(cp);
    }
    return out;
}

inline std::string utf32ToUtf8(const std::u32string& utf32) {
    std::string out;
    out.reserve(utf32.size() * 2);
    for (char32_t cp : utf32) {
        if (cp <= 0x7F) {
            out.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp <= 0xFFFF) {
            out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp <= 0x10FFFF) {
            out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

inline std::string utf32CharToUtf8(char32_t cp) {
    return utf32ToUtf8(std::u32string(1, cp));
}

inline int utf8CharLength(const std::string& utf8) {
    return static_cast<int>(utf8ToUtf32(utf8).size());
}

inline char32_t toLowerVietnamese(char32_t cp) {
    if (cp >= U'A' && cp <= U'Z') return cp + 32;
    if ((cp >= 0x00C0 && cp <= 0x00D6) || (cp >= 0x00D8 && cp <= 0x00DE)) return cp + 32;
    switch (cp) {
        case 0x0102: return 0x0103;
        case 0x0110: return 0x0111;
        case 0x0128: return 0x0129;
        case 0x0168: return 0x0169;
        case 0x01A0: return 0x01A1;
        case 0x01AF: return 0x01B0;
        default: break;
    }
    if (cp >= 0x1EA0 && cp <= 0x1EF8 && (cp % 2 == 0)) {
        return cp + 1;
    }
    return cp;
}

inline char32_t toUpperVietnamese(char32_t cp) {
    if (cp >= U'a' && cp <= U'z') return cp - 32;
    if ((cp >= 0x00E0 && cp <= 0x00F6) || (cp >= 0x00F8 && cp <= 0x00FE)) return cp - 32;
    switch (cp) {
        case 0x0103: return 0x0102;
        case 0x0111: return 0x0110;
        case 0x0129: return 0x0128;
        case 0x0169: return 0x0168;
        case 0x01A1: return 0x01A0;
        case 0x01B0: return 0x01AF;
        default: break;
    }
    if (cp >= 0x1EA1 && cp <= 0x1EF9 && (cp % 2 == 1)) {
        return cp - 1;
    }
    return cp;
}

inline bool isUpperVietnamese(char32_t cp) {
    return cp != toLowerVietnamese(cp);
}

inline char32_t removeVietnameseToneOnly(char32_t cp) {
    cp = toLowerVietnamese(cp);
    if (cp == 0x00E0 || cp == 0x00E1 || cp == 0x00E3 || cp == 0x1EA1 || cp == 0x1EA3) return U'a';
    if (cp == 0x1EA5 || cp == 0x1EA7 || cp == 0x1EA9 || cp == 0x1EAB || cp == 0x1EAD) return 0x00E2;
    if (cp == 0x1EAF || cp == 0x1EB1 || cp == 0x1EB3 || cp == 0x1EB5 || cp == 0x1EB7) return 0x0103;
    if (cp == 0x00E8 || cp == 0x00E9 || cp == 0x1EB9 || cp == 0x1EBB || cp == 0x1EBD) return U'e';
    if (cp == 0x1EBF || cp == 0x1EC1 || cp == 0x1EC3 || cp == 0x1EC5 || cp == 0x1EC7) return 0x00EA;
    if (cp == 0x00EC || cp == 0x00ED || cp == 0x0129 || cp == 0x1EC9 || cp == 0x1ECB) return U'i';
    if (cp == 0x00F2 || cp == 0x00F3 || cp == 0x00F5 || cp == 0x1ECD || cp == 0x1ECF) return U'o';
    if (cp == 0x1ED1 || cp == 0x1ED3 || cp == 0x1ED5 || cp == 0x1ED7 || cp == 0x1ED9) return 0x00F4;
    if (cp == 0x1EDB || cp == 0x1EDD || cp == 0x1EDF || cp == 0x1EE1 || cp == 0x1EE3) return 0x01A1;
    if (cp == 0x00F9 || cp == 0x00FA || cp == 0x0169 || cp == 0x1EE5 || cp == 0x1EE7) return U'u';
    if (cp == 0x1EE9 || cp == 0x1EEB || cp == 0x1EED || cp == 0x1EEF || cp == 0x1EF1) return 0x01B0;
    if (cp == 0x00FD || cp == 0x1EF3 || cp == 0x1EF5 || cp == 0x1EF7 || cp == 0x1EF9) return U'y';
    return cp;
}

inline char32_t removeVietnameseAccent(char32_t cp) {
    cp = removeVietnameseToneOnly(cp);
    switch (cp) {
        case 0x00E2: case 0x0103: return U'a';
        case 0x0111: return U'd';
        case 0x00EA: return U'e';
        case 0x00F4: case 0x01A1: return U'o';
        case 0x01B0: return U'u';
        default: return cp;
    }
}

inline std::u32string toLowerVietnameseStr(const std::u32string& s) {
    std::u32string out;
    out.reserve(s.size());
    for (char32_t cp : s) out.push_back(toLowerVietnamese(cp));
    return out;
}

inline std::u32string stripVietnameseTonesStr(const std::u32string& s) {
    std::u32string out;
    out.reserve(s.size());
    for (char32_t cp : s) out.push_back(removeVietnameseToneOnly(cp));
    return out;
}

inline std::u32string stripVietnameseAccentsStr(const std::u32string& s) {
    std::u32string out;
    out.reserve(s.size());
    for (char32_t cp : s) out.push_back(removeVietnameseAccent(cp));
    return out;
}

inline bool isVietnameseWordChar(char32_t cp) {
    if ((cp >= U'a' && cp <= U'z') || (cp >= U'A' && cp <= U'Z')) return true;
    if (cp >= U'0' && cp <= U'9') return true;
    if ((cp >= 0x00C0 && cp <= 0x024F) || (cp >= 0x1E00 && cp <= 0x1EFF)) return true;
    return false;
}

inline bool isUnicodeSpace(char32_t cp) {
    return cp == U' ' || cp == U'\t' || cp == U'\n' || cp == U'\r';
}

// ============================================================================
// BỘ GÕ TELEX TIẾNG VIỆT TÍCH HỢP (Hỗ trợ gõ trực tiếp không cần UniKey/EVKey)
// ============================================================================
namespace TelexEngine {

// Bảng 12 nguyên âm gốc x 6 thanh điệu (0=ngang, 1=sắc, 2=huyền, 3=hỏi, 4=ngã, 5=nặng)
static const char32_t VOWEL_TABLE[12][6] = {
    { U'a',   0x00E1, 0x00E0, 0x1EA3, 0x00E3, 0x1EA1 }, // 0: a
    { 0x0103, 0x1EAF, 0x1EB1, 0x1EB3, 0x1EB5, 0x1EB7 }, // 1: ă
    { 0x00E2, 0x1EA5, 0x1EA7, 0x1EA9, 0x1EAB, 0x1EAD }, // 2: â
    { U'e',   0x00E9, 0x00E8, 0x1EBB, 0x1EBD, 0x1EB9 }, // 3: e
    { 0x00EA, 0x1EBF, 0x1EC1, 0x1EC3, 0x1EC5, 0x1EC7 }, // 4: ê
    { U'i',   0x00ED, 0x00EC, 0x1EC9, 0x0129, 0x1ECB }, // 5: i
    { U'o',   0x00F3, 0x00F2, 0x1ECF, 0x00F5, 0x1ECD }, // 6: o
    { 0x00F4, 0x1ED1, 0x1ED3, 0x1ED5, 0x1ED7, 0x1ED9 }, // 7: ô
    { 0x01A1, 0x1EDB, 0x1EDD, 0x1EDF, 0x1EE1, 0x1EE3 }, // 8: ơ
    { U'u',   0x00FA, 0x00F9, 0x1EE7, 0x0169, 0x1EE5 }, // 9: u
    { 0x01B0, 0x1EE9, 0x1EEB, 0x1EED, 0x1EEF, 0x1EF1 }, // 10: ư
    { U'y',   0x00FD, 0x1EF3, 0x1EF7, 0x1EF9, 0x1EF5 }  // 11: y
};

inline bool findVowel(char32_t cp, int& outRow, int& outTone) {
    char32_t low = toLowerVietnamese(cp);
    for (int r = 0; r < 12; ++r) {
        for (int t = 0; t < 6; ++t) {
            if (VOWEL_TABLE[r][t] == low) {
                outRow = r;
                outTone = t;
                return true;
            }
        }
    }
    return false;
}

inline char32_t makeVowel(int row, int tone, bool upper) {
    char32_t c = VOWEL_TABLE[row][tone];
    return upper ? toUpperVietnamese(c) : c;
}

// Tìm vị trí đặt dấu thanh chuẩn trong từ tiếng Việt
inline int findToneTargetIndex(const std::u32string& word) {
    int n = static_cast<int>(word.size());
    std::vector<int> vIdx;
    for (int i = 0; i < n; ++i) {
        int r, t;
        if (findVowel(word[i], r, t)) {
            // Bỏ qua 'u' trong "qu..." và 'i' trong "gi..." nếu sau nó còn nguyên âm
            char32_t low = toLowerVietnamese(word[i]);
            if (low == U'u' && i > 0 && toLowerVietnamese(word[i - 1]) == U'q') continue;
            if (low == U'i' && i > 0 && toLowerVietnamese(word[i - 1]) == U'g' && i + 1 < n) {
                int r2, t2;
                if (findVowel(word[i + 1], r2, t2)) continue;
            }
            vIdx.push_back(i);
        }
    }
    if (vIdx.empty()) return -1;
    // Ưu tiên nguyên âm có mũ/móc (ă, â, ê, ô, ơ, ư)
    for (int idx : vIdx) {
        int r, t;
        findVowel(word[idx], r, t);
        if (r == 1 || r == 2 || r == 4 || r == 7 || r == 8 || r == 10) return idx;
    }
    if (vIdx.size() == 1) return vIdx[0];
    if (vIdx.size() == 2) {
        // Nếu có phụ âm cuối sau nguyên âm thứ 2 -> đặt dấu ở nguyên âm thứ 2 (vd: "hoàn", "toán")
        bool hasFinalConsonant = (vIdx[1] + 1 < n);
        return hasFinalConsonant ? vIdx[1] : vIdx[0];
    }
    return vIdx[1]; // 3 nguyên âm (vd: "nguyên", "tươi") -> nguyên âm giữa
}

// Thử biến đổi từ hiện tại theo phím Telex vừa bấm; trả về true nếu biến đổi thành công
inline bool applyTelexKey(const std::u32string& currentWord, char32_t key, std::u32string& outWord) {
    if (currentWord.empty()) return false;
    char32_t k = toLowerVietnamese(key);
    outWord = currentWord;
    int n = static_cast<int>(outWord.size());

    // 1. Phím dấu thanh: s(sắc=1), f(huyền=2), r(hỏi=3), x(ngã=4), j(nặng=5), z(xóa dấu=0)
    int newTone = -1;
    if (k == U's') newTone = 1;
    else if (k == U'f') newTone = 2;
    else if (k == U'r') newTone = 3;
    else if (k == U'x') newTone = 4;
    else if (k == U'j') newTone = 5;
    else if (k == U'z') newTone = 0;

    if (newTone != -1) {
        int target = findToneTargetIndex(outWord);
        if (target < 0) return false;
        int r, oldTone;
        findVowel(outWord[target], r, oldTone);
        if (newTone == 0 && oldTone == 0) return false;
        if (oldTone == newTone) return false; // Gõ lặp dấu -> trả lại ký tự gốc
        bool up = isUpperVietnamese(outWord[target]);
        outWord[target] = makeVowel(r, newTone, up);
        return true;
    }

    // 2. dd -> đ
    if (k == U'd') {
        for (int i = n - 1; i >= 0; --i) {
            char32_t low = toLowerVietnamese(outWord[i]);
            if (low == U'd') {
                bool up = isUpperVietnamese(outWord[i]);
                outWord[i] = up ? 0x0110 : 0x0111;
                return true;
            }
        }
        return false;
    }

    // 3. aa -> â, ee -> ê, oo -> ô
    if (k == U'a' || k == U'e' || k == U'o') {
        int baseRow = (k == U'a') ? 0 : (k == U'e' ? 3 : 6);
        int hatRow  = (k == U'a') ? 2 : (k == U'e' ? 4 : 7);
        for (int i = n - 1; i >= 0; --i) {
            int r, t;
            if (findVowel(outWord[i], r, t) && r == baseRow) {
                bool up = isUpperVietnamese(outWord[i]);
                outWord[i] = makeVowel(hatRow, t, up);
                return true;
            }
        }
        return false;
    }

    // 4. w -> aw=ă, ow=ơ, uw=ư, uow=ươ
    if (k == U'w') {
        bool changed = false;
        // Xử lý đặc biệt "uo" -> "ươ"
        for (int i = n - 2; i >= 0; --i) {
            int r1, t1, r2, t2;
            if (findVowel(outWord[i], r1, t1) && findVowel(outWord[i + 1], r2, t2) &&
                r1 == 9 && r2 == 6) {
                outWord[i] = makeVowel(10, t1, isUpperVietnamese(outWord[i]));
                outWord[i + 1] = makeVowel(8, t2, isUpperVietnamese(outWord[i + 1]));
                return true;
            }
        }
        for (int i = n - 1; i >= 0; --i) {
            int r, t;
            if (findVowel(outWord[i], r, t)) {
                bool up = isUpperVietnamese(outWord[i]);
                if (r == 0) { outWord[i] = makeVowel(1, t, up); changed = true; break; }
                if (r == 6) { outWord[i] = makeVowel(8, t, up); changed = true; break; }
                if (r == 9) { outWord[i] = makeVowel(10, t, up); changed = true; break; }
            }
        }
        return changed;
    }

    return false;
}

} // namespace TelexEngine

#endif // VIETNAMESE_UNICODE_H
