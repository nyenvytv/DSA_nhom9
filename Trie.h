#ifndef TRIE_H
#define TRIE_H

#include "common.h"
#include "VietnameseUnicode.h"

// ============================================================================
// PHẦN 3: CẤU TRÚC DỮ LIỆU 3 - CÂY TIỀN TỐ (TRIE) HỖ TRỢ TIẾNG VIỆT UNICODE
// Chức năng: Nạp file vietnamese_dict.txt (UTF-8), gợi ý tiếng Việt có dấu,
//            không dấu và hỗ trợ nối tiếp cụm từ ghép khi nhấn Tab liên tục.
// ============================================================================

struct TrieNode {
    std::unordered_map<char32_t, TrieNode*> children;
    bool isEndOfWord;
    std::string word;
    int rank;
    int bestRank;

    TrieNode() : isEndOfWord(false), rank(INT_MAX), bestRank(INT_MAX) {}
};

struct FoldedTrieNode {
    std::unordered_map<char32_t, FoldedTrieNode*> children;
    std::vector<std::pair<std::string, int>> words;
    int bestRank;

    FoldedTrieNode() : bestRank(INT_MAX) {}
};

class Trie {
private:
    TrieNode* root;
    FoldedTrieNode* rootTone;   // Giữ nguyên âm (ă, â, ê, ô, ơ, ư, đ), bỏ dấu thanh
    FoldedTrieNode* rootAscii;  // Bỏ toàn bộ dấu tiếng Việt
    int wordCount;
    int nextRank;

    void destroy(TrieNode* node) {
        if (!node) return;
        for (auto& kv : node->children) {
            destroy(kv.second);
        }
        delete node;
    }

    void destroyFolded(FoldedTrieNode* node) {
        if (!node) return;
        for (auto& kv : node->children) {
            destroyFolded(kv.second);
        }
        delete node;
    }

    // Duyệt Best-First theo độ phổ biến (bestRank) để gom các từ gợi ý ưu tiên nhất
    void collectWords(const TrieNode* startNode,
                      std::vector<std::pair<std::string, int>>& out,
                      int limit) const {
        if (!startNode) return;
        using Entry = std::pair<int, const TrieNode*>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pq;
        pq.emplace(startNode->bestRank, startNode);

        int added = 0;
        while (!pq.empty() && added < limit) {
            const TrieNode* node = pq.top().second;
            pq.pop();
            if (node->isEndOfWord) {
                out.emplace_back(node->word, node->rank);
                ++added;
            }
            for (const auto& kv : node->children) {
                pq.emplace(kv.second->bestRank, kv.second);
            }
        }
    }

    void collectFolded(const FoldedTrieNode* startNode,
                       std::vector<std::pair<std::string, int>>& out,
                       int limit) const {
        if (!startNode) return;
        using Entry = std::pair<int, const FoldedTrieNode*>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pq;
        pq.emplace(startNode->bestRank, startNode);

        int added = 0;
        while (!pq.empty() && added < limit) {
            const FoldedTrieNode* node = pq.top().second;
            pq.pop();
            for (const auto& w : node->words) {
                out.push_back(w);
                ++added;
            }
            for (const auto& kv : node->children) {
                pq.emplace(kv.second->bestRank, kv.second);
            }
        }
    }

public:
    Trie() : wordCount(0), nextRank(0) {
        root = new TrieNode();
        rootTone = new FoldedTrieNode();
        rootAscii = new FoldedTrieNode();
    }

    ~Trie() {
        destroy(root);
        destroyFolded(rootTone);
        destroyFolded(rootAscii);
    }

    // Chèn 1 từ hoặc cụm từ tiếng Việt UTF-8 vào cây Trie - O(L)
    void insert(const std::string& rawWord) {
        if (rawWord.empty()) return;
        std::u32string u32 = utf8ToUtf32(rawWord);
        if (u32.empty()) return;

        std::u32string lowerKey = toLowerVietnameseStr(u32);
        int rank = nextRank++;

        // Tầng 1: Khớp chính xác có dấu (giữ cả khoảng trắng cho cụm từ ghép)
        TrieNode* curr = root;
        if (rank < curr->bestRank) curr->bestRank = rank;
        for (char32_t ch : lowerKey) {
            auto it = curr->children.find(ch);
            if (it == curr->children.end()) {
                TrieNode* nextNode = new TrieNode();
                curr->children.emplace(ch, nextNode);
                curr = nextNode;
            } else {
                curr = it->second;
            }
            if (rank < curr->bestRank) curr->bestRank = rank;
        }
        if (!curr->isEndOfWord) {
            curr->isEndOfWord = true;
            curr->word = rawWord;
            curr->rank = rank;
            wordCount++;
        } else {
            return; // Từ đã tồn tại
        }

        // Tầng 2: Giữ nguyên âm (ă, â, ê, ô, ơ, ư, đ), bỏ dấu thanh
        std::u32string toneKey = stripVietnameseTonesStr(lowerKey);
        FoldedTrieNode* tcurr = rootTone;
        if (rank < tcurr->bestRank) tcurr->bestRank = rank;
        for (char32_t ch : toneKey) {
            auto it = tcurr->children.find(ch);
            if (it == tcurr->children.end()) {
                FoldedTrieNode* nextNode = new FoldedTrieNode();
                tcurr->children.emplace(ch, nextNode);
                tcurr = nextNode;
            } else {
                tcurr = it->second;
            }
            if (rank < tcurr->bestRank) tcurr->bestRank = rank;
        }
        tcurr->words.emplace_back(rawWord, rank);

        // Tầng 3: Bỏ toàn bộ dấu tiếng Việt
        std::u32string asciiKey = stripVietnameseAccentsStr(lowerKey);
        FoldedTrieNode* acurr = rootAscii;
        if (rank < acurr->bestRank) acurr->bestRank = rank;
        for (char32_t ch : asciiKey) {
            auto it = acurr->children.find(ch);
            if (it == acurr->children.end()) {
                FoldedTrieNode* nextNode = new FoldedTrieNode();
                acurr->children.emplace(ch, nextNode);
                acurr = nextNode;
            } else {
                acurr = it->second;
            }
            if (rank < acurr->bestRank) acurr->bestRank = rank;
        }
        acurr->words.emplace_back(rawWord, rank);
    }

    // Tìm danh sách từ gợi ý tiếng Việt khớp tiền tố (prefix)
    std::vector<std::string> getSuggestions(const std::string& prefix, int maxResults = 15) const {
        std::vector<std::string> results;
        if (prefix.empty() || maxResults <= 0) return results;

        std::u32string u32 = utf8ToUtf32(prefix);
        if (u32.empty()) return results;

        std::u32string lowerKey = toLowerVietnameseStr(u32);
        std::u32string toneKey = stripVietnameseTonesStr(lowerKey);
        std::u32string asciiKey = stripVietnameseAccentsStr(lowerKey);
        std::string lowerPrefixUtf8 = utf32ToUtf8(lowerKey);

        std::unordered_set<std::string> seen;
        seen.insert(lowerPrefixUtf8);

        const int poolLimit = maxResults * 5;

        auto appendPool = [&](std::vector<std::pair<std::string, int>>& pool) {
            std::sort(pool.begin(), pool.end(),
                      [](const auto& a, const auto& b) { return a.second < b.second; });
            for (const auto& item : pool) {
                std::string itemLower = utf32ToUtf8(toLowerVietnameseStr(utf8ToUtf32(item.first)));
                if (seen.insert(itemLower).second) {
                    results.push_back(item.first);
                    if (static_cast<int>(results.size()) >= maxResults) break;
                }
            }
        };

        const TrieNode* exactCur = root;
        for (char32_t ch : lowerKey) {
            auto it = exactCur->children.find(ch);
            if (it == exactCur->children.end()) { exactCur = nullptr; break; }
            exactCur = it->second;
        }

        // 1. Ưu tiên gợi ý cụm từ nối tiếp (prefix + ' ') khi gõ từ >= 2 ký tự
        if (exactCur && lowerKey.size() >= 2) {
            auto spIt = exactCur->children.find(U' ');
            if (spIt != exactCur->children.end()) {
                std::vector<std::pair<std::string, int>> phrasePool;
                collectWords(spIt->second, phrasePool, poolLimit);
                appendPool(phrasePool);
            }
        }

        // 2. Nếu gõ không dấu -> hợp nhất khớp chính xác và khớp không dấu theo độ phổ biến
        if (static_cast<int>(results.size()) < maxResults && lowerKey == asciiKey) {
            std::vector<std::pair<std::string, int>> mergedPool;
            if (exactCur) collectWords(exactCur, mergedPool, poolLimit);

            const FoldedTrieNode* acur = rootAscii;
            for (char32_t ch : asciiKey) {
                auto it = acur->children.find(ch);
                if (it == acur->children.end()) { acur = nullptr; break; }
                acur = it->second;
            }
            if (acur) collectFolded(acur, mergedPool, poolLimit);
            appendPool(mergedPool);
        } else {
            // 2a. Bổ sung các từ dài hơn khớp chính xác có dấu
            if (static_cast<int>(results.size()) < maxResults && exactCur) {
                std::vector<std::pair<std::string, int>> exactPool;
                collectWords(exactCur, exactPool, poolLimit);
                appendPool(exactPool);
            }
            // 2b. Bổ sung từ cùng nguyên âm bỏ dấu thanh (ví dụ "hôn" -> "hồn", "hồng"...)
            if (static_cast<int>(results.size()) < maxResults) {
                const FoldedTrieNode* tcur = rootTone;
                for (char32_t ch : toneKey) {
                    auto it = tcur->children.find(ch);
                    if (it == tcur->children.end()) { tcur = nullptr; break; }
                    tcur = it->second;
                }
                if (tcur) {
                    std::vector<std::pair<std::string, int>> tonePool;
                    collectFolded(tcur, tonePool, poolLimit);
                    appendPool(tonePool);
                }
            }
        }

        return results;
    }

    // Nạp từ điển từ file UTF-8 (vietnamese_dict.txt hoặc dictionary.txt)
    int loadFromFile(const std::string& filepath) {
        std::ifstream fin(filepath, std::ios::binary);
        if (!fin.is_open()) return 0;

        std::string line;
        bool firstLine = true;
        while (std::getline(fin, line)) {
            if (firstLine) {
                firstLine = false;
                if (line.size() >= 3 &&
                    static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF) {
                    line.erase(0, 3);
                }
            }
            size_t start = line.find_first_not_of(" \t\r\n");
            size_t end = line.find_last_not_of(" \t\r\n");
            if (start != std::string::npos && end != std::string::npos) {
                insert(line.substr(start, end - start + 1));
            }
        }
        fin.close();
        return wordCount;
    }

    int getWordCount() const { return wordCount; }
};

// ============================================================================

#endif // TRIE_H
