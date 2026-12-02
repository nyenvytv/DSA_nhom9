#ifndef TEXT_DLL_H
#define TEXT_DLL_H

#include "common.h"
#include "VietnameseUnicode.h"

// ============================================================================
// PHẦN 1: CẤU TRÚC DỮ LIỆU 1 - DANH SÁCH LIÊN KẾT KÉP (DOUBLY LINKED LIST)
// Chức năng: Lưu trữ từng ký tự trong văn bản và quản lý vị trí con trỏ
// ============================================================================

struct CharNode {
    char32_t ch;
    CharNode* prev;
    CharNode* next;

    CharNode(char32_t c = 0) : ch(c), prev(nullptr), next(nullptr) {}
};

class TextDLL {
private:
    CharNode* head;      // Node giả đầu danh sách (Sentinel Head)
    CharNode* tail;      // Node giả cuối danh sách (Sentinel Tail)
    CharNode* cursor;    // Con trỏ soạn thảo: trỏ tới node NGAY TRƯỚC vạch nháy
    CharNode* selAnchor; // Mốc bắt đầu bôi đen (nullptr nếu không bôi đen)
    int length;          // Tổng số ký tự hiện có

public:
    TextDLL() {
        head = new CharNode('\0');
        tail = new CharNode('\0');
        head->next = tail;
        tail->prev = head;
        cursor = head;
        selAnchor = nullptr;
        length = 0;
    }

    ~TextDLL() {
        clearAll();
        delete head;
        delete tail;
    }

    // Xóa toàn bộ nội dung văn bản (dùng khi bấm New hoặc Open file mới)
    void clearAll() {
        CharNode* curr = head->next;
        while (curr != tail) {
            CharNode* nxt = curr->next;
            delete curr;
            curr = nxt;
        }
        head->next = tail;
        tail->prev = head;
        cursor = head;
        selAnchor = nullptr;
        length = 0;
    }

    int getLength() const { return length; }
    CharNode* getHead() const { return head; }
    CharNode* getTail() const { return tail; }
    CharNode* getCursor() const { return cursor; }
    CharNode* getSelAnchor() const { return selAnchor; }

    void clearSelection() { selAnchor = nullptr; }

    void startSelectionIfNeeded() {
        if (selAnchor == nullptr) {
            selAnchor = cursor;
        }
    }

    // Lấy chỉ số (0..length) hiện tại của con trỏ
    int getCursorIndex() const {
        int idx = 0;
        CharNode* curr = head;
        while (curr != cursor && curr != tail) {
            curr = curr->next;
            idx++;
        }
        return idx;
    }

    // Lấy chỉ số của một node bất kỳ
    int getNodeIndex(CharNode* target) const {
        int idx = 0;
        CharNode* curr = head;
        while (curr != target && curr != tail) {
            curr = curr->next;
            idx++;
        }
        return idx;
    }

    // Di chuyển con trỏ đến vị trí index (0..length)
    void setCursorIndex(int index) {
        if (index < 0) index = 0;
        if (index > length) index = length;
        CharNode* curr = head;
        for (int i = 0; i < index && curr->next != tail; ++i) {
            curr = curr->next;
        }
        cursor = curr;
    }

    // Di chuyển con trỏ sang TRÁI thông qua con trỏ prev - O(1)
    bool moveLeft(bool keepSelection = false) {
        if (keepSelection) startSelectionIfNeeded();
        else clearSelection();

        if (cursor != head) {
            cursor = cursor->prev;
            return true;
        }
        return false;
    }

    // Di chuyển con trỏ sang PHẢI thông qua con trỏ next - O(1)
    bool moveRight(bool keepSelection = false) {
        if (keepSelection) startSelectionIfNeeded();
        else clearSelection();

        if (cursor->next != tail) {
            cursor = cursor->next;
            return true;
        }
        return false;
    }

    // Chèn 1 ký tự ngay sau vị trí con trỏ hiện tại - O(1)
    void insertChar(char32_t c) {
        CharNode* newNode = new CharNode(c);
        CharNode* after = cursor->next;

        newNode->prev = cursor;
        newNode->next = after;
        cursor->next = newNode;
        after->prev = newNode;

        cursor = newNode;
        length++;
    }

    // Chèn một chuỗi ký tự tại vị trí index
    void insertStringAt(int index, const std::string& str) {
        setCursorIndex(index);
        std::u32string u32 = utf8ToUtf32(str);
        for (char32_t c : u32) {
            insertChar(c);
        }
        clearSelection();
    }

    // Xóa 1 ký tự ngay trước con trỏ (phím Backspace) - O(1)
    bool backspaceChar(char32_t& deletedChar, int& deletedPos) {
        if (cursor == head) return false;
        deletedPos = getCursorIndex() - 1;
        deletedChar = cursor->ch;

        CharNode* toDelete = cursor;
        CharNode* before = toDelete->prev;
        CharNode* after = toDelete->next;

        before->next = after;
        after->prev = before;
        cursor = before;

        delete toDelete;
        length--;
        return true;
    }

    // Xóa 1 ký tự ngay sau con trỏ (phím Delete) - O(1)
    bool deleteForwardChar(char32_t& deletedChar, int& deletedPos) {
        if (cursor->next == tail) return false;
        deletedPos = getCursorIndex();
        CharNode* toDelete = cursor->next;
        deletedChar = toDelete->ch;

        CharNode* after = toDelete->next;
        cursor->next = after;
        after->prev = cursor;

        delete toDelete;
        length--;
        return true;
    }

    // Xóa đoạn gồm count ký tự bắt đầu từ index
    std::string deleteRangeAt(int index, int count) {
        std::u32string removed;
        if (count <= 0 || index < 0 || index >= length) return "";
        setCursorIndex(index);
        for (int i = 0; i < count && cursor->next != tail; ++i) {
            char32_t ch = 0;
            int pos = 0;
            if (deleteForwardChar(ch, pos)) {
                removed.push_back(ch);
            }
        }
        clearSelection();
        return utf32ToUtf8(removed);
    }

    // Kiểm tra và lấy vùng văn bản đang được bôi đen
    bool hasSelection() const {
        return (selAnchor != nullptr && selAnchor != cursor);
    }

    void getSelectionBounds(int& startIdx, int& endIdx) const {
        if (!hasSelection()) {
            startIdx = endIdx = getCursorIndex();
            return;
        }
        int a = getNodeIndex(selAnchor);
        int b = getCursorIndex();
        startIdx = std::min(a, b);
        endIdx = std::max(a, b);
    }

    std::string getSelectedText() const {
        if (!hasSelection()) return "";
        int startIdx, endIdx;
        getSelectionBounds(startIdx, endIdx);

        std::u32string res;
        CharNode* curr = head->next;
        int idx = 0;
        while (curr != tail && idx < endIdx) {
            if (idx >= startIdx) res.push_back(curr->ch);
            curr = curr->next;
            idx++;
        }
        return utf32ToUtf8(res);
    }

    // Chọn toàn bộ văn bản (Ctrl + A)
    void selectAll() {
        if (length == 0) return;
        selAnchor = head;
        cursor = tail->prev;
    }

    // Lấy tiền tố của từ đang gõ ngay trước con trỏ (để tra cứu cây Trie)
    std::string getCurrentWordPrefix() const {
        std::u32string rev;
        CharNode* p = cursor;
        while (p != head && isVietnameseWordChar(p->ch)) {
            rev.push_back(p->ch);
            p = p->prev;
        }
        std::reverse(rev.begin(), rev.end());
        return utf32ToUtf8(rev);
    }

    // Chuyển toàn bộ Danh sách liên kết kép thành chuỗi std::string (để lưu file)
    std::string toString() const {
        std::u32string out;
        out.reserve(length);
        CharNode* curr = head->next;
        while (curr != tail) {
            out.push_back(curr->ch);
            curr = curr->next;
        }
        return utf32ToUtf8(out);
    }

    // Đếm tổng số từ trong văn bản
    int countWords() const {
        int words = 0;
        bool inWord = false;
        CharNode* curr = head->next;
        while (curr != tail) {
            if (isUnicodeSpace(curr->ch)) {
                inWord = false;
            } else if (!inWord) {
                inWord = true;
                words++;
            }
            curr = curr->next;
        }
        return words;
    }
};


#endif // TEXT_DLL_H
