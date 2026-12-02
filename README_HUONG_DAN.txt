HUONG DAN SU DUNG - MINI TEXT EDITOR (HO TRO TIENG VIET & GOI Y LIEN TIEP)

1. Cau truc cac file
- common.h: Thu vien va cau hinh dung chung (bo sung unordered_map, unordered_set, queue, cstdint).
- VietnameseUnicode.h: Module xu ly chuoi UTF-8/UTF-32, chuan hoa chu thuong va tach dau tieng Viet.
- vietnamese_dict.txt: Tu dien 25.440 tu va cum tu ghep tieng Viet chuan UTF-8.
- TextDLL.h: Danh sach lien ket kep luu ky tu Unicode (char32_t), quan ly con tro/vung chon.
- UndoRedo.h: Hai ngan xep quan ly Undo/Redo ho tro chuoi tieng Viet da byte.
- Trie.h: Cay Trie 3 tang ho tro goi y tu tieng Viet co dau, khong dau va noi tiep cum tu.
- FileClipboard.h: Ho tro Open/Save va Cut/Copy/Paste.
- GUI.h: Giao dien Win32 + GDI+, ve ky tu Unicode tieng Viet, phim tat Alt+Len/Xuong va Tab chon goi y.
- main.cpp: Ham WinMain, khoi dong va vong lap cua ung dung.

2. Bien dich bang MinGW g++
Mo terminal tai thu muc chua main.cpp va chay:

g++ main.cpp -o MiniTextEditor.exe -std=c++17 -lgdiplus -lcomdlg32 -limm32 -mwindows

Neu dung VS Code, hay dam bao da cai MinGW-w64 va da them thu muc bin vao PATH.

3. Chay chuong trinh
- Chay MiniTextEditor.exe sau khi bien dich thanh cong.
- De chuong trinh doc duoc tu dien tieng Viet va hinh anh, giu vietnamese_dict.txt
  (va cac file JPG) cung thu muc voi file EXE.
- Phim tat goi y: Go tieng Viet -> Alt+Mui ten Len/Xuong de chon tu -> nhan Tab de chen (ho tro chen noi tiep).

4. Luu y
- Cac file header (.h) duoc include vao main.cpp, vi vay chi can bien dich main.cpp,
  khong bien dich rieng tung file .h.
- Neu them/sua ham giao dien hoac phim tat, xem GUI.h.
- Neu sua cau truc danh sach lien ket kep Unicode, xem TextDLL.h.
- Neu sua xu ly chuoi/dau tieng Viet, xem VietnameseUnicode.h.
- Neu sua Undo/Redo, xem UndoRedo.h.
- Neu sua goi y tu tieng Viet, xem Trie.h va vietnamese_dict.txt.
- Neu sua doc/ghi file hoac clipboard, xem FileClipboard.h.
