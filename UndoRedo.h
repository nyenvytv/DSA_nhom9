#ifndef UNDO_REDO_H
#define UNDO_REDO_H

#include "TextDLL.h"

// ============================================================================
// PHẦN 2: CẤU TRÚC DỮ LIỆU 2 - HAI NGĂN XẾP (2 STACKS) CHO UNDO & REDO
// Chức năng: Lưu lịch sử thao tác; XÓA SẠCH Redo Stack khi nhập nội dung mới
// ============================================================================

enum class ActionType {
    INSERT_TEXT,
    DELETE_TEXT
};

struct EditAction {
    ActionType type;
    int position;       // Vị trí trong văn bản xảy ra thao tác
    std::string text;   // Chuỗi ký tự đã thêm hoặc đã xóa
};

struct StackNode {
    EditAction data;
    StackNode* next;
    StackNode(const EditAction& act, StackNode* nxt = nullptr) : data(act), next(nxt) {}
};

// Tự cài đặt cấu trúc Ngăn xếp (Stack) bằng danh sách liên kết
class ActionStack {
private:
    StackNode* topNode;
    int count;

public:
    ActionStack() : topNode(nullptr), count(0) {}

    ~ActionStack() {
        clear();
    }

    void push(const EditAction& act) {
        topNode = new StackNode(act, topNode);
        count++;
    }

    bool pop(EditAction& outAct) {
        if (isEmpty()) return false;
        StackNode* temp = topNode;
        outAct = temp->data;
        topNode = topNode->next;
        delete temp;
        count--;
        return true;
    }

    bool isEmpty() const { return topNode == nullptr; }
    int size() const { return count; }

    // Giải phóng toàn bộ ngăn xếp
    void clear() {
        while (topNode != nullptr) {
            StackNode* temp = topNode;
            topNode = topNode->next;
            delete temp;
        }
        count = 0;
    }
};

class UndoRedoManager {
private:
    ActionStack undoStack;
    ActionStack redoStack;

public:
    // Ghi nhận thao tác mới của người dùng:
    // Đẩy vào Undo Stack VÀ BẮT BUỘC XÓA SẠCH Redo Stack
    void recordAction(ActionType type, int pos, const std::string& text) {
        if (text.empty()) return;
        undoStack.push(EditAction{type, pos, text});
        redoStack.clear(); // <--- LOGIC QUAN TRỌNG THEO YÊU CẦU ĐỀ BÀI
    }

    // Thực hiện Undo: Đảo ngược hành động và đẩy sang Redo Stack
    bool undo(TextDLL& doc) {
        EditAction act;
        if (!undoStack.pop(act)) return false;

        if (act.type == ActionType::INSERT_TEXT) {
            doc.deleteRangeAt(act.position, utf8CharLength(act.text));
            doc.setCursorIndex(act.position);
        } else {
            doc.insertStringAt(act.position, act.text);
            doc.setCursorIndex(act.position + static_cast<int>(act.text.size()));
        }

        redoStack.push(act);
        return true;
    }

    // Thực hiện Redo: Tái thực hiện hành động và đẩy lại vào Undo Stack
    bool redo(TextDLL& doc) {
        EditAction act;
        if (!redoStack.pop(act)) return false;

        if (act.type == ActionType::INSERT_TEXT) {
            doc.insertStringAt(act.position, act.text);
            doc.setCursorIndex(act.position + static_cast<int>(act.text.size()));
        } else {
            doc.deleteRangeAt(act.position, utf8CharLength(act.text));
            doc.setCursorIndex(act.position);
        }

        undoStack.push(act);
        return true;
    }

    void resetAll() {
        undoStack.clear();
        redoStack.clear();
    }

    bool canUndo() const { return !undoStack.isEmpty(); }
    bool canRedo() const { return !redoStack.isEmpty(); }
    int undoCount() const { return undoStack.size(); }
    int redoCount() const { return redoStack.size(); }
};


#endif // UNDO_REDO_H
