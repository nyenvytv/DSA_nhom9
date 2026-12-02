// Điểm bắt đầu chương trình.
#include "GUI.h"

// ============================================================================
// HÀM MAIN KHỞI CHẠY ỨNG DỤNG GUI
// ============================================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    // 1. Hiển thị màn hình chào khởi động 3.5 giây kèm LOGO.jpg (đồng thời nạp từ điển vào Trie)
    ShowSplashScreen(hInstance);

    int viWords = g_app.dictionaryVi.getWordCount();
    int enWords = g_app.dictionaryEn.getWordCount();
    g_app.statusMessage = L"Đã nạp " + ToWString(viWords) + L" từ Việt & " + ToWString(enWords) + L" từ Anh - Sẵn sàng soạn thảo";

    // 2. Nạp 8 ảnh .jpg cho thanh công cụ
    InitToolbarButtons();

    // 3. Mở cửa sổ trình soạn thảo chính
    const wchar_t CLASS_NAME[] = L"MiniTextEditorAutoCompleteGUI";
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Trình Soạn Thảo Văn Bản Mini & Auto-Complete (DLL + 2 Stacks + Trie)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1180, 740,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd) {
        CleanupToolbarButtons();
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return 0;
    }

    EnableWin11RoundedWindow(hwnd);
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CleanupToolbarButtons();
    Gdiplus::GdiplusShutdown(gdiplusToken);
    return 0;
}