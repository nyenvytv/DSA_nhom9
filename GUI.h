#ifndef GUI_H
#define GUI_H

#include "common.h"
#include "TextDLL.h"
#include "UndoRedo.h"
#include "Trie.h"
#include "VietnameseUnicode.h"
#include "FileClipboard.h"

// PHẦN 5: GIAO DIỆN ĐỒ HỌA GUI BO GÓC & MÀU SẮC CHUYỂN SẮC (WIN32 + GDI+)
// ============================================================================

enum ButtonId {
    BTN_NEW = 0,
    BTN_OPEN,
    BTN_SAVE,
    BTN_UNDO,
    BTN_REDO,
    BTN_CUT,
    BTN_COPY,
    BTN_PASTE,
    BTN_COUNT
};

struct ToolbarButton {
    ButtonId id;
    std::wstring label;
    std::string imageFile;
    Gdiplus::Image* icon;
    Gdiplus::RectF bounds;
    Gdiplus::Color bgColor;
    Gdiplus::Color hoverColor;
    Gdiplus::Color borderColor;
    Gdiplus::Color textColor;
};

struct LayoutItem {
    CharNode* node;
    int nodeIndex;
    int row;
    int col;
};

// Trạng thái toàn cục của ứng dụng
enum DictLang {
    LANG_VI = 0,
    LANG_EN = 1
};

struct AppState {
    TextDLL document;
    UndoRedoManager history;
    Trie dictionaryVi;
    Trie dictionaryEn;
    DictLang currentLang = LANG_VI;
    bool telexEnabled = true;
    Gdiplus::RectF langViBtnRect;
    Gdiplus::RectF langEnBtnRect;
    Gdiplus::RectF telexBtnRect;
    Gdiplus::RectF sugUpBtnRect;
    Gdiplus::RectF sugDownBtnRect;

    Trie& activeDictionary() { return currentLang == LANG_VI ? dictionaryVi : dictionaryEn; }
    int visibleSuggestionCount() const {
        int total = static_cast<int>(suggestions.size());
        int shown = static_cast<int>(suggestionRects.size());
        if (shown > 0 && shown < total) return shown;
        return total;
    }

    ToolbarButton buttons[BTN_COUNT];
    int hoveredButton = -1;
    int pressedButton = -1;

    std::vector<std::string> suggestions;
    std::vector<Gdiplus::RectF> suggestionRects;
    int hoveredSuggestion = -1;
    int selectedSuggestion = 0;

    Gdiplus::RectF toolbarCardRect;
    Gdiplus::RectF sidebarCardRect;
    Gdiplus::RectF editorCardRect;
    Gdiplus::RectF textAreaRect;

    std::vector<LayoutItem> charLayout;
    int charWidth = 10;
    int lineHeight = 24;
    int scrollRow = 0;
    bool caretVisible = true;
    bool isDraggingMouse = false;

    std::string currentFilePath = "";
    std::wstring statusMessage = L"Sẵn sàng - Gõ tiếng Việt để tự động hiện gợi ý từ";
} g_app;

// Hàm phụ trợ vẽ hình chữ nhật bo góc mượt bằng GDI+
void AddRoundedRect(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float r) {
    if (r <= 0.0f) {
        path.AddRectangle(Gdiplus::RectF(x, y, w, h));
        return;
    }
    float d = r * 2.0f;
    if (d > w) d = w;
    if (d > h) d = h;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

void FillAndStrokeRoundedRect(Gdiplus::Graphics& g, const Gdiplus::RectF& r, float radius,
                              const Gdiplus::Color& fill, const Gdiplus::Color& border, float borderWidth = 1.2f) {
    Gdiplus::GraphicsPath path;
    AddRoundedRect(path, r.X, r.Y, r.Width, r.Height, radius);
    Gdiplus::SolidBrush brush(fill);
    g.FillPath(&brush, &path);
    if (borderWidth > 0.0f) {
        Gdiplus::Pen pen(border, borderWidth);
        g.DrawPath(&pen, &path);
    }
}

void FillRoundedRectGradient(Gdiplus::Graphics& g, const Gdiplus::RectF& r, float radius,
                             const Gdiplus::Color& c1, const Gdiplus::Color& c2,
                             Gdiplus::LinearGradientMode mode,
                             const Gdiplus::Color& border, float borderWidth = 1.4f) {
    Gdiplus::GraphicsPath path;
    AddRoundedRect(path, r.X, r.Y, r.Width, r.Height, radius);
    Gdiplus::LinearGradientBrush gradBrush(r, c1, c2, mode);
    g.FillPath(&gradBrush, &path);
    if (borderWidth > 0.0f) {
        Gdiplus::Pen pen(border, borderWidth);
        g.DrawPath(&pen, &path);
    }
}

// ============================================================================
// MÀN HÌNH CHÀO KHỞI ĐỘNG (SPLASH SCREEN - CÓ LOGO TRƯỜNG HCMUS, CHẠY 3.5 GIÂY)
// ============================================================================

struct SplashState {
    int progress = 0; // 0 -> 100
    bool dictLoaded = false;
    int loadedWordsCount = 0;
    Gdiplus::Image* logoImg = nullptr;
} g_splash;

void EnsureDictionaryExists(const std::string& dictPath);

void EnableWin11RoundedWindow(HWND hwnd) {
    HMODULE hDwm = LoadLibraryA("dwmapi.dll");
    if (hDwm) {
        typedef HRESULT(WINAPI* PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
        auto pDwmSetWindowAttribute = reinterpret_cast<PFN_DwmSetWindowAttribute>(
            GetProcAddress(hDwm, "DwmSetWindowAttribute"));
        if (pDwmSetWindowAttribute) {
            DWORD pref = 2; // DWMWCP_ROUND
            pDwmSetWindowAttribute(hwnd, 33, &pref, sizeof(pref));
        }
        FreeLibrary(hDwm);
    }
}

void RenderSplashScreen(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBitmap = static_cast<HBITMAP>(SelectObject(memDC, memBitmap));

    Gdiplus::Graphics g(memDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);

    // 1. Nền chuyển sắc chéo hiện đại (Chàm đậm -> Tím Indigo -> Xanh Biển)
    Gdiplus::RectF fullRect(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
    Gdiplus::LinearGradientBrush bgBrush(
        fullRect,
        Gdiplus::Color(255, 49, 46, 129),
        Gdiplus::Color(255, 2, 132, 199),
        Gdiplus::LinearGradientModeForwardDiagonal
    );
    g.FillRectangle(&bgBrush, fullRect);

    // Các vòng tròn trang trí mờ tạo chiều sâu
    Gdiplus::SolidBrush decorCircle1(Gdiplus::Color(26, 255, 255, 255));
    Gdiplus::SolidBrush decorCircle2(Gdiplus::Color(20, 196, 181, 253));
    g.FillEllipse(&decorCircle1, -60.0f, -60.0f, 240.0f, 240.0f);
    g.FillEllipse(&decorCircle2, static_cast<float>(w) - 190.0f, static_cast<float>(h) - 160.0f, 250.0f, 250.0f);

    // Viền sáng bao quanh Splash Screen
    Gdiplus::Pen outerBorder(Gdiplus::Color(150, 255, 255, 255), 2.0f);
    g.DrawRectangle(&outerBorder, 1.0f, 1.0f, static_cast<float>(w) - 2.0f, static_cast<float>(h) - 2.0f);

    Gdiplus::FontFamily uiFamily(L"Segoe UI");
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    // 2. Thẻ trắng bo góc chứa ảnh LOGO.jpg của trường HCMUS ở chính giữa phía trên
    float cardW = 118.0f;
    float cardH = 130.0f;
    Gdiplus::RectF logoCard((w - cardW) / 2.0f, 20.0f, cardW, cardH);

    // Bóng đổ nhẹ dưới thẻ Logo
    Gdiplus::RectF logoShadow(logoCard.X + 2.0f, logoCard.Y + 4.0f, logoCard.Width, logoCard.Height);
    FillAndStrokeRoundedRect(g, logoShadow, 18.0f, Gdiplus::Color(55, 15, 23, 42), Gdiplus::Color(0, 0, 0, 0), 0.0f);

    // Nền trắng tinh khiết giúp tệp LOGO.jpg hòa quyện tự nhiên
    FillAndStrokeRoundedRect(g, logoCard, 18.0f,
                             Gdiplus::Color(255, 255, 255, 255),
                             Gdiplus::Color(255, 186, 230, 253), 2.0f);

    if (g_splash.logoImg) {
        // Vẽ ảnh LOGO.jpg giữ nguyên tỷ lệ gốc để chữ và biểu tượng sắc nét
        float pad = 8.0f;
        float maxW = logoCard.Width - 2.0f * pad;
        float maxH = logoCard.Height - 2.0f * pad;
        float imgW = static_cast<float>(g_splash.logoImg->GetWidth());
        float imgH = static_cast<float>(g_splash.logoImg->GetHeight());

        float scale = std::min(maxW / imgW, maxH / imgH);
        float drawW = imgW * scale;
        float drawH = imgH * scale;
        float drawX = logoCard.X + (logoCard.Width - drawW) / 2.0f;
        float drawY = logoCard.Y + (logoCard.Height - drawH) / 2.0f;

        g.DrawImage(g_splash.logoImg, Gdiplus::RectF(drawX, drawY, drawW, drawH));
    } else {
        // Biểu tượng dự phòng nếu chưa đặt file LOGO.jpg vào thư mục
        Gdiplus::Font fallbackFont(&uiFamily, 14.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
        Gdiplus::SolidBrush navyBrush(Gdiplus::Color(255, 30, 58, 138));
        g.DrawString(L"HCMUS", -1, &fallbackFont, logoCard, &centerFmt, &navyBrush);
    }

    // 3. Nhãn môn học phía dưới Logo
    Gdiplus::RectF tagRect((w - 320.0f) / 2.0f, 162.0f, 320.0f, 24.0f);
    FillAndStrokeRoundedRect(g, tagRect, 12.0f,
                             Gdiplus::Color(55, 255, 255, 255),
                             Gdiplus::Color(110, 255, 255, 255), 1.0f);
    Gdiplus::Font tagFont(&uiFamily, 8.8f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush softYellowBrush(Gdiplus::Color(255, 254, 240, 138));
    g.DrawString(L"ĐỒ ÁN CẤU TRÚC DỮ LIỆU & GIẢI THUẬT", -1, &tagFont, tagRect, &centerFmt, &softYellowBrush);

    // 4. Tên chính của ứng dụng
    Gdiplus::Font titleFont(&uiFamily, 17.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush whiteBrush(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::RectF titleRect(20.0f, 193.0f, static_cast<float>(w) - 40.0f, 36.0f);
    g.DrawString(L"Mini Text Editor & Auto-Complete", -1, &titleFont, titleRect, &centerFmt, &whiteBrush);

    // 5. Ba thẻ cấu trúc dữ liệu cốt lõi
    Gdiplus::Font pillFont(&uiFamily, 8.8f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    float pillY = 238.0f;
    float p1W = 148.0f, p2W = 132.0f, p3W = 122.0f, pGap = 10.0f;
    float startPillX = (w - (p1W + p2W + p3W + 2 * pGap)) / 2.0f;

    Gdiplus::RectF pill1(startPillX, pillY, p1W, 26.0f);
    Gdiplus::RectF pill2(startPillX + p1W + pGap, pillY, p2W, 26.0f);
    Gdiplus::RectF pill3(startPillX + p1W + p2W + 2 * pGap, pillY, p3W, 26.0f);

    FillAndStrokeRoundedRect(g, pill1, 9.0f, Gdiplus::Color(255, 224, 242, 254), Gdiplus::Color(255, 125, 211, 252), 1.0f);
    FillAndStrokeRoundedRect(g, pill2, 9.0f, Gdiplus::Color(255, 254, 243, 199), Gdiplus::Color(255, 252, 211, 77), 1.0f);
    FillAndStrokeRoundedRect(g, pill3, 9.0f, Gdiplus::Color(255, 209, 250, 229), Gdiplus::Color(255, 110, 231, 183), 1.0f);

    Gdiplus::SolidBrush c1Txt(Gdiplus::Color(255, 3, 105, 161));
    Gdiplus::SolidBrush c2Txt(Gdiplus::Color(255, 180, 83, 9));
    Gdiplus::SolidBrush c3Txt(Gdiplus::Color(255, 4, 120, 87));

    g.DrawString(L"Doubly Linked List", -1, &pillFont, pill1, &centerFmt, &c1Txt);
    g.DrawString(L"2 Stacks (Undo/Redo)", -1, &pillFont, pill2, &centerFmt, &c2Txt);
    g.DrawString(L"Cây Tiền Tố Trie", -1, &pillFont, pill3, &centerFmt, &c3Txt);

    // 6. Dòng trạng thái tải & Thanh tiến trình (Progress Bar)
    std::wstring loadingStepText;
    if (g_splash.progress < 30) {
        loadingStepText = L"Đang khởi tạo Danh sách liên kết kép (TextDLL)...";
    } else if (g_splash.progress < 62) {
        loadingStepText = L"Đang cấu hình 2 ngăn xếp Undo / Redo...";
    } else if (g_splash.progress < 90) {
        loadingStepText = L"Đang nạp từ điển vietnamese_dict.txt vào cây Trie (" +
                          ToWString(g_splash.loadedWordsCount) + L" từ)...";
    } else {
        loadingStepText = L"Hoàn tất! Đang mở trình soạn thảo...";
    }

    Gdiplus::Font statusFont(&uiFamily, 9.2f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::Font pctFont(&uiFamily, 9.2f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::StringFormat leftFmt, rightFmt;
    leftFmt.SetAlignment(Gdiplus::StringAlignmentNear);
    rightFmt.SetAlignment(Gdiplus::StringAlignmentFar);

    float barMarginX = 44.0f;
    float barW = static_cast<float>(w) - 2.0f * barMarginX;
    float barY = 312.0f;

    Gdiplus::RectF stepRect(barMarginX, 288.0f, barW - 50.0f, 20.0f);
    Gdiplus::RectF pctRect(barMarginX + barW - 55.0f, 288.0f, 55.0f, 20.0f);
    std::wstring pctStr = ToWString(g_splash.progress) + L"%";

    g.DrawString(loadingStepText.c_str(), -1, &statusFont, stepRect, &leftFmt, &whiteBrush);
    g.DrawString(pctStr.c_str(), -1, &pctFont, pctRect, &rightFmt, &softYellowBrush);

    // Khung nền thanh tiến trình
    Gdiplus::RectF trackRect(barMarginX, barY, barW, 11.0f);
    FillAndStrokeRoundedRect(g, trackRect, 5.5f,
                             Gdiplus::Color(70, 255, 255, 255),
                             Gdiplus::Color(110, 255, 255, 255), 1.0f);

    // Phần thanh tiến trình đã chạy (chuyển sắc Xanh Ngọc -> Vàng Sáng)
    float fillW = (barW * g_splash.progress) / 100.0f;
    if (fillW >= 8.0f) {
        Gdiplus::RectF fillRect(barMarginX, barY, fillW, 11.0f);
        FillRoundedRectGradient(g, fillRect, 5.5f,
                                Gdiplus::Color(255, 52, 211, 153),
                                Gdiplus::Color(255, 250, 204, 21),
                                Gdiplus::LinearGradientModeHorizontal,
                                Gdiplus::Color(255, 255, 255, 255), 0.8f);
    }

    // Dòng gợi ý nhỏ phía dưới cùng
    Gdiplus::Font hintFont(&uiFamily, 8.2f, Gdiplus::FontStyleItalic, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush lightBlueBrush(Gdiplus::Color(210, 224, 242, 254));
    Gdiplus::RectF footerRect(20.0f, static_cast<float>(h) - 30.0f, static_cast<float>(w) - 40.0f, 20.0f);
    g.DrawString(L"Nhấn phím bất kỳ hoặc click chuột để vào thẳng trình soạn thảo", -1, &hintFont, footerRect, &centerFmt, &lightBlueBrush);

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}

LRESULT CALLBACK SplashWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            // 100 bước * 35ms = 3.5 giây chạy màn hình chào
            SetTimer(hwnd, 100, 35, nullptr);
            return 0;
        }
        case WM_TIMER: {
            if (wParam == 100) {
                g_splash.progress++;
                if (g_splash.progress == 62 && !g_splash.dictLoaded) {
                    std::string viPath = getExeDirectory() + "vietnamese_dict.txt";
                    EnsureDictionaryExists(viPath);
                    int loadedVi = g_app.dictionaryVi.loadFromFile(viPath);
                    if (loadedVi == 0) loadedVi = g_app.dictionaryVi.loadFromFile("vietnamese_dict.txt");
                    int loadedEn = g_app.dictionaryEn.loadFromFile(getExeDirectory() + "dictionary.txt");
                    if (loadedEn == 0) loadedEn = g_app.dictionaryEn.loadFromFile("dictionary.txt");
                    g_splash.loadedWordsCount = loadedVi + loadedEn;
                    g_splash.dictLoaded = true;
                }
                if (g_splash.progress >= 100) {
                    KillTimer(hwnd, 100);
                    DestroyWindow(hwnd);
                    return 0;
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONDOWN:
        case WM_KEYDOWN: {
            if (!g_splash.dictLoaded) {
                std::string viPath = getExeDirectory() + "vietnamese_dict.txt";
                EnsureDictionaryExists(viPath);
                int loadedVi = g_app.dictionaryVi.loadFromFile(viPath);
                if (loadedVi == 0) loadedVi = g_app.dictionaryVi.loadFromFile("vietnamese_dict.txt");
                int loadedEn = g_app.dictionaryEn.loadFromFile(getExeDirectory() + "dictionary.txt");
                if (loadedEn == 0) loadedEn = g_app.dictionaryEn.loadFromFile("dictionary.txt");
                g_splash.loadedWordsCount = loadedVi + loadedEn;
                g_splash.dictLoaded = true;
            }
            KillTimer(hwnd, 100);
            DestroyWindow(hwnd);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RenderSplashScreen(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

void ShowSplashScreen(HINSTANCE hInstance) {
    // Nạp ảnh LOGO.jpg từ thư mục chạy chương trình
    std::string exeDir = getExeDirectory();
    std::wstring path1 = utf8ToWide(exeDir + "LOGO.jpg");
    Gdiplus::Image* img = Gdiplus::Image::FromFile(path1.c_str());
    if (!img || img->GetLastStatus() != Gdiplus::Ok) {
        delete img;
        img = Gdiplus::Image::FromFile(L"LOGO.jpg");
    }
    if (img && img->GetLastStatus() == Gdiplus::Ok) {
        g_splash.logoImg = img;
    } else {
        delete img;
        g_splash.logoImg = nullptr;
    }

    const wchar_t SPLASH_CLASS[] = L"MiniEditorSplashScreenClass";
    WNDCLASSW wc = {};
    wc.lpfnWndProc = SplashWindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = SPLASH_CLASS;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    int splashW = 560;
    int splashH = 390;
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX = (screenW - splashW) / 2;
    int posY = (screenH - splashH) / 2;

    HWND splashHwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        SPLASH_CLASS,
        L"",
        WS_POPUP,
        posX, posY, splashW, splashH,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!splashHwnd) {
        delete g_splash.logoImg;
        g_splash.logoImg = nullptr;
        return;
    }

    EnableWin11RoundedWindow(splashHwnd);
    ShowWindow(splashHwnd, SW_SHOW);
    UpdateWindow(splashHwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    delete g_splash.logoImg;
    g_splash.logoImg = nullptr;
    UnregisterClassW(SPLASH_CLASS, hInstance);
}

// ============================================================================
// CÁC HÀM GIAO DIỆN CỦA CỬA SỔ SOẠN THẢO CHÍNH
// ============================================================================

// Khởi tạo 8 nút công cụ với 8 màu sắc riêng biệt & load 8 file ảnh .jpg
void InitToolbarButtons() {
    std::string exeDir = getExeDirectory();

    g_app.buttons[BTN_NEW]   = { BTN_NEW,   L"New",   "new.jpg",   nullptr, {},
        Gdiplus::Color(255, 186, 230, 253), Gdiplus::Color(255, 125, 211, 252),
        Gdiplus::Color(255, 14, 165, 233),  Gdiplus::Color(255, 3, 105, 161) };

    g_app.buttons[BTN_OPEN]  = { BTN_OPEN,  L"Open",  "open.jpg",  nullptr, {},
        Gdiplus::Color(255, 191, 219, 254), Gdiplus::Color(255, 147, 197, 253),
        Gdiplus::Color(255, 59, 130, 246),  Gdiplus::Color(255, 29, 78, 216) };

    g_app.buttons[BTN_SAVE]  = { BTN_SAVE,  L"Save",  "save.jpg",  nullptr, {},
        Gdiplus::Color(255, 221, 214, 254), Gdiplus::Color(255, 196, 181, 253),
        Gdiplus::Color(255, 139, 92, 246),  Gdiplus::Color(255, 109, 40, 217) };

    g_app.buttons[BTN_UNDO]  = { BTN_UNDO,  L"Undo",  "undo.jpg",  nullptr, {},
        Gdiplus::Color(255, 253, 230, 138), Gdiplus::Color(255, 252, 211, 77),
        Gdiplus::Color(255, 245, 158, 11),  Gdiplus::Color(255, 180, 83, 9) };

    g_app.buttons[BTN_REDO]  = { BTN_REDO,  L"Redo",  "redo.jpg",  nullptr, {},
        Gdiplus::Color(255, 251, 207, 232), Gdiplus::Color(255, 249, 168, 212),
        Gdiplus::Color(255, 236, 72, 153),  Gdiplus::Color(255, 190, 24, 93) };

    g_app.buttons[BTN_CUT]   = { BTN_CUT,   L"Cut",   "cut.jpg",   nullptr, {},
        Gdiplus::Color(255, 254, 205, 211), Gdiplus::Color(255, 253, 164, 175),
        Gdiplus::Color(255, 244, 63, 94),   Gdiplus::Color(255, 190, 18, 60) };

    g_app.buttons[BTN_COPY]  = { BTN_COPY,  L"Copy",  "copy.jpg",  nullptr, {},
        Gdiplus::Color(255, 153, 246, 228), Gdiplus::Color(255, 94, 234, 212),
        Gdiplus::Color(255, 20, 184, 166),  Gdiplus::Color(255, 15, 118, 110) };

    g_app.buttons[BTN_PASTE] = { BTN_PASTE, L"Paste", "paste.jpg", nullptr, {},
        Gdiplus::Color(255, 187, 247, 208), Gdiplus::Color(255, 134, 239, 172),
        Gdiplus::Color(255, 34, 197, 94),   Gdiplus::Color(255, 21, 128, 61) };

    for (int i = 0; i < BTN_COUNT; ++i) {
        std::wstring path1 = utf8ToWide(exeDir + g_app.buttons[i].imageFile);
        Gdiplus::Image* img = Gdiplus::Image::FromFile(path1.c_str());
        if (!img || img->GetLastStatus() != Gdiplus::Ok) {
            delete img;
            std::wstring path2 = utf8ToWide(g_app.buttons[i].imageFile);
            img = Gdiplus::Image::FromFile(path2.c_str());
        }
        if (img && img->GetLastStatus() == Gdiplus::Ok) {
            g_app.buttons[i].icon = img;
        } else {
            delete img;
            g_app.buttons[i].icon = nullptr;
        }
    }
}

void CleanupToolbarButtons() {
    for (int i = 0; i < BTN_COUNT; ++i) {
        delete g_app.buttons[i].icon;
        g_app.buttons[i].icon = nullptr;
    }
}

// Cập nhật danh sách gợi ý tự động dựa trên tiền tố từ cây Trie
void UpdateAutocomplete() {
    std::string prefix = g_app.document.getCurrentWordPrefix();
    int minLen = (g_app.currentLang == LANG_VI) ? 1 : 2;
    if (utf8CharLength(prefix) >= minLen) {
        g_app.suggestions = g_app.activeDictionary().getSuggestions(prefix, 15);
    } else {
        g_app.suggestions.clear();
    }
    g_app.hoveredSuggestion = -1;
    g_app.selectedSuggestion = 0;
}

// Chèn từ gợi ý đã chọn thay thế cho phần tiền tố đang gõ
void ApplySuggestion(int suggestionIndex) {
    if (suggestionIndex < 0 || suggestionIndex >= static_cast<int>(g_app.suggestions.size())) return;

    std::string prefix = g_app.document.getCurrentWordPrefix();
    if (prefix.empty()) return;

    int prefixCharCount = utf8CharLength(prefix);
    std::string chosenWord = g_app.suggestions[suggestionIndex];

    int cursorIdx = g_app.document.getCursorIndex();
    int startIdx = cursorIdx - prefixCharCount;

    // Xóa phần tiền tố cũ (tính theo số ký tự Unicode) và ghi vào Undo Stack
    std::string removed = g_app.document.deleteRangeAt(startIdx, prefixCharCount);
    g_app.history.recordAction(ActionType::DELETE_TEXT, startIdx, removed);

    // Tiếng Việt: giữ con trỏ cuối từ để nối tiếp gợi ý; Tiếng Anh: chèn thêm dấu cách
    std::string insertText = (g_app.currentLang == LANG_VI) ? chosenWord : (chosenWord + " ");
    g_app.document.insertStringAt(startIdx, insertText);
    g_app.history.recordAction(ActionType::INSERT_TEXT, startIdx, insertText);

    UpdateAutocomplete();
    g_app.statusMessage = L"Đã chèn từ gợi ý: " + utf8ToWide(chosenWord);
}

// Xóa vùng đang bôi đen nếu có trước khi gõ hoặc dán nội dung mới
void DeleteSelectionIfAny() {
    if (!g_app.document.hasSelection()) return;
    int startIdx, endIdx;
    g_app.document.getSelectionBounds(startIdx, endIdx);
    std::string deleted = g_app.document.deleteRangeAt(startIdx, endIdx - startIdx);
    g_app.history.recordAction(ActionType::DELETE_TEXT, startIdx, deleted);
}

// Tính toán bố cục tọa độ các khung bo góc khi cửa sổ thay đổi kích thước
void RecalculateLayout(int clientW, int clientH) {
    float margin = 16.0f;
    float gap = 14.0f;
    float toolbarH = 84.0f;
    float sidebarW = 252.0f;

    g_app.toolbarCardRect = Gdiplus::RectF(margin, margin, clientW - 2 * margin, toolbarH);

    float contentTop = margin + toolbarH + gap;
    float contentH = std::max(200.0f, clientH - contentTop - margin);

    g_app.sidebarCardRect = Gdiplus::RectF(margin, contentTop, sidebarW, contentH);
    g_app.editorCardRect = Gdiplus::RectF(margin + sidebarW + gap, contentTop,
                                          std::max(300.0f, clientW - 2 * margin - sidebarW - gap), contentH);

    // Định vị 8 nút trên thanh công cụ (chia 3 cụm rõ ràng)
    float btnW = 78.0f;
    float btnH = 62.0f;
    float btnY = g_app.toolbarCardRect.Y + (toolbarH - btnH) / 2.0f;
    float curX = g_app.toolbarCardRect.X + 16.0f;

    for (int i = 0; i < BTN_COUNT; ++i) {
        g_app.buttons[i].bounds = Gdiplus::RectF(curX, btnY, btnW, btnH);
        curX += btnW + 10.0f;
        if (i == BTN_SAVE || i == BTN_REDO) {
            curX += 16.0f;
        }
    }

    // Vùng soạn thảo văn bản bên trong thẻ Editor
    g_app.textAreaRect = Gdiplus::RectF(
        g_app.editorCardRect.X + 22.0f,
        g_app.editorCardRect.Y + 48.0f,
        std::max(100.0f, g_app.editorCardRect.Width - 44.0f),
        std::max(100.0f, g_app.editorCardRect.Height - 90.0f)
    );
}

// Tính vị trí (row, col) cho từng node trong Doubly Linked List
void BuildTextLayout() {
    g_app.charLayout.clear();
    int maxCols = std::max(10, static_cast<int>(g_app.textAreaRect.Width) / g_app.charWidth);

    int row = 0;
    int col = 0;
    int idx = 1;

    CharNode* curr = g_app.document.getHead()->next;
    CharNode* tail = g_app.document.getTail();

    while (curr != tail) {
        if (curr->ch == '\n') {
            g_app.charLayout.push_back({curr, idx, row, col});
            row++;
            col = 0;
        } else {
            if (col >= maxCols) {
                row++;
                col = 0;
            }
            g_app.charLayout.push_back({curr, idx, row, col});
            col++;
        }
        curr = curr->next;
        idx++;
    }
}

// Đảm bảo con trỏ luôn nằm trong vùng nhìn thấy khi cuộn
void EnsureCaretVisible() {
    BuildTextLayout();
    int visibleRows = std::max(1, static_cast<int>(g_app.textAreaRect.Height) / g_app.lineHeight);
    int caretRow = 0;
    int caretCol = 0;
    int maxCols = std::max(10, static_cast<int>(g_app.textAreaRect.Width) / g_app.charWidth);

    CharNode* cursor = g_app.document.getCursor();
    if (cursor != g_app.document.getHead()) {
        for (const auto& item : g_app.charLayout) {
            if (item.node == cursor) {
                if (item.node->ch == '\n') {
                    caretRow = item.row + 1;
                    caretCol = 0;
                } else {
                    caretRow = item.row;
                    caretCol = item.col + 1;
                    if (caretCol >= maxCols) {
                        caretRow++;
                        caretCol = 0;
                    }
                }
                break;
            }
        }
    }

    if (caretRow < g_app.scrollRow) {
        g_app.scrollRow = caretRow;
    } else if (caretRow >= g_app.scrollRow + visibleRows) {
        g_app.scrollRow = caretRow - visibleRows + 1;
    }
    if (g_app.scrollRow < 0) g_app.scrollRow = 0;
}

// Chuyển tọa độ click chuột trên vùng soạn thảo thành chỉ số node trong DLL
int HitTestTextPosition(int mouseX, int mouseY) {
    if (g_app.charLayout.empty()) return 0;

    int targetRow = g_app.scrollRow + std::max(0, static_cast<int>((mouseY - g_app.textAreaRect.Y) / g_app.lineHeight));
    int targetCol = std::max(0, static_cast<int>((mouseX - g_app.textAreaRect.X + g_app.charWidth / 2.0f) / g_app.charWidth));

    int bestIndex = g_app.document.getLength();
    int maxRowSeen = -1;

    for (const auto& item : g_app.charLayout) {
        maxRowSeen = std::max(maxRowSeen, item.row);
        if (item.row == targetRow) {
            if (item.node->ch == '\n') {
                return item.nodeIndex - 1;
            }
            if (targetCol <= item.col) {
                return item.nodeIndex - 1;
            }
            bestIndex = item.nodeIndex;
        } else if (item.row > targetRow) {
            return item.nodeIndex - 1;
        }
    }
    if (targetRow > maxRowSeen) {
        return g_app.document.getLength();
    }
    return bestIndex;
}

// Thực thi hành động của 8 nút công cụ
void ExecuteButtonCommand(HWND hwnd, ButtonId id) {
    switch (id) {
        case BTN_NEW: {
            if (g_app.document.getLength() > 0) {
                int ans = MessageBoxW(hwnd,
                    L"Bạn có chắc muốn tạo văn bản mới?\nNội dung hiện tại chưa lưu sẽ bị xóa.",
                    L"Xác nhận tạo mới (New)", MB_YESNO | MB_ICONQUESTION);
                if (ans != IDYES) return;
            }
            g_app.document.clearAll();
            g_app.history.resetAll();
            g_app.currentFilePath.clear();
            g_app.scrollRow = 0;
            UpdateAutocomplete();
            g_app.statusMessage = L"Đã tạo văn bản mới (Untitled.txt)";
            break;
        }

        case BTN_OPEN: {
            char filePath[MAX_PATH] = {0};
            OPENFILENAMEA ofn;
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = "Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
            ofn.lpstrFile = filePath;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrDefExt = "txt";
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

            if (GetOpenFileNameA(&ofn)) {
                std::ifstream fin(filePath, std::ios::binary);
                if (fin.is_open()) {
                    std::ostringstream ss;
                    ss << fin.rdbuf();
                    std::string raw = ss.str();
                    std::string normalized;
                    for (char c : raw) {
                        if (c != '\r') normalized.push_back(c);
                    }

                    g_app.document.clearAll();
                    g_app.document.insertStringAt(0, normalized);
                    g_app.document.setCursorIndex(0);
                    g_app.history.resetAll();
                    g_app.currentFilePath = filePath;
                    g_app.scrollRow = 0;
                    UpdateAutocomplete();
                    g_app.statusMessage = L"Đã mở file: " + utf8ToWide(g_app.currentFilePath);
                } else {
                    MessageBoxW(hwnd, L"Không thể mở file đã chọn!", L"Lỗi mở file", MB_OK | MB_ICONERROR);
                }
            }
            break;
        }

        case BTN_SAVE: {
            char filePath[MAX_PATH] = {0};
            if (!g_app.currentFilePath.empty()) {
                strncpy(filePath, g_app.currentFilePath.c_str(), MAX_PATH - 1);
            } else {
                strncpy(filePath, "van_ban_moi.txt", MAX_PATH - 1);
            }

            OPENFILENAMEA ofn;
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = "Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
            ofn.lpstrFile = filePath;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrDefExt = "txt";
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

            if (GetSaveFileNameA(&ofn)) {
                std::ofstream fout(filePath, std::ios::binary);
                if (fout.is_open()) {
                    std::string content = g_app.document.toString();
                    fout.write(content.c_str(), content.size());
                    fout.close();
                    g_app.currentFilePath = filePath;
                    g_app.statusMessage = L"Đã lưu thành công: " + utf8ToWide(g_app.currentFilePath);
                } else {
                    MessageBoxW(hwnd, L"Không thể lưu file vào vị trí này!", L"Lỗi lưu file", MB_OK | MB_ICONERROR);
                }
            }
            break;
        }

        case BTN_UNDO: {
            if (g_app.history.undo(g_app.document)) {
                UpdateAutocomplete();
                EnsureCaretVisible();
                g_app.statusMessage = L"Đã hoàn tác (Undo) - Có thể bấm Redo để làm lại";
            } else {
                g_app.statusMessage = L"Không còn thao tác nào để Undo";
            }
            break;
        }

        case BTN_REDO: {
            if (g_app.history.redo(g_app.document)) {
                UpdateAutocomplete();
                EnsureCaretVisible();
                g_app.statusMessage = L"Đã làm lại thao tác (Redo)";
            } else {
                g_app.statusMessage = L"Redo Stack đang trống";
            }
            break;
        }

        case BTN_CUT: {
            if (!g_app.document.hasSelection()) {
                g_app.statusMessage = L"Hãy bôi đen đoạn văn bản (Shift + Mũi tên hoặc kéo chuột) trước khi Cut";
                break;
            }
            std::string selected = g_app.document.getSelectedText();
            if (copyTextToClipboard(hwnd, selected)) {
                int startIdx, endIdx;
                g_app.document.getSelectionBounds(startIdx, endIdx);
                std::string removed = g_app.document.deleteRangeAt(startIdx, endIdx - startIdx);
                g_app.history.recordAction(ActionType::DELETE_TEXT, startIdx, removed);
                UpdateAutocomplete();
                EnsureCaretVisible();
                g_app.statusMessage = L"Đã cắt (Cut) " + ToWString(removed.size()) + L" ký tự vào Clipboard";
            }
            break;
        }

        case BTN_COPY: {
            if (!g_app.document.hasSelection()) {
                g_app.statusMessage = L"Hãy bôi đen đoạn văn bản trước khi Copy";
                break;
            }
            std::string selected = g_app.document.getSelectedText();
            if (copyTextToClipboard(hwnd, selected)) {
                g_app.statusMessage = L"Đã sao chép (Copy) " + ToWString(selected.size()) + L" ký tự";
            }
            break;
        }

        case BTN_PASTE: {
            std::string clip = getTextFromClipboard(hwnd);
            if (clip.empty()) {
                g_app.statusMessage = L"Clipboard đang trống";
                break;
            }
            DeleteSelectionIfAny();
            int insertPos = g_app.document.getCursorIndex();
            g_app.document.insertStringAt(insertPos, clip);
            g_app.history.recordAction(ActionType::INSERT_TEXT, insertPos, clip);
            UpdateAutocomplete();
            EnsureCaretVisible();
            g_app.statusMessage = L"Đã dán (Paste) " + ToWString(clip.size()) + L" ký tự";
            break;
        }

        default:
            break;
    }

    g_app.caretVisible = true;
    InvalidateRect(hwnd, nullptr, FALSE);
}

// Vẽ icon vector dự phòng nếu thiếu file .jpg
void DrawFallbackVectorIcon(Gdiplus::Graphics& g, ButtonId id, const Gdiplus::RectF& box, const Gdiplus::Color& color) {
    Gdiplus::Pen pen(color, 1.8f);
    float cx = box.X + box.Width / 2.0f;
    float cy = box.Y + box.Height / 2.0f;
    switch (id) {
        case BTN_NEW:
            g.DrawLine(&pen, cx - 6.0f, cy, cx + 6.0f, cy);
            g.DrawLine(&pen, cx, cy - 6.0f, cx, cy + 6.0f);
            break;
        case BTN_UNDO:
            g.DrawArc(&pen, cx - 6.0f, cy - 5.0f, 12.0f, 10.0f, 180.0f, 180.0f);
            g.DrawLine(&pen, cx - 6.0f, cy, cx - 9.0f, cy - 3.0f);
            break;
        case BTN_REDO:
            g.DrawArc(&pen, cx - 6.0f, cy - 5.0f, 12.0f, 10.0f, 180.0f, 180.0f);
            g.DrawLine(&pen, cx + 6.0f, cy, cx + 9.0f, cy - 3.0f);
            break;
        default:
            g.DrawRectangle(&pen, cx - 6.0f, cy - 6.0f, 12.0f, 12.0f);
            break;
    }
}

// Hàm vẽ toàn bộ giao diện (Double-Buffered chống nhấp nháy)
void RenderWindow(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBitmap = static_cast<HBITMAP>(SelectObject(memDC, memBitmap));

    Gdiplus::Graphics g(memDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);

    // 1. Nền tổng thể cửa sổ chuyển sắc chéo (Xanh trời pastel -> Tím oải hương dịu)
    Gdiplus::RectF fullRect(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
    Gdiplus::LinearGradientBrush bgBrush(
        fullRect,
        Gdiplus::Color(255, 214, 232, 252),
        Gdiplus::Color(255, 235, 224, 252),
        Gdiplus::LinearGradientModeForwardDiagonal
    );
    g.FillRectangle(&bgBrush, fullRect);

    // Bóng đổ nhẹ dưới 3 thẻ chính tạo chiều sâu nổi 3D
    Gdiplus::Color shadowCol(34, 30, 58, 138);
    FillAndStrokeRoundedRect(g, Gdiplus::RectF(g_app.toolbarCardRect.X + 2.0f, g_app.toolbarCardRect.Y + 4.0f,
                             g_app.toolbarCardRect.Width, g_app.toolbarCardRect.Height), 16.0f, shadowCol, shadowCol, 0.0f);
    FillAndStrokeRoundedRect(g, Gdiplus::RectF(g_app.sidebarCardRect.X + 2.0f, g_app.sidebarCardRect.Y + 4.0f,
                             g_app.sidebarCardRect.Width, g_app.sidebarCardRect.Height), 16.0f, shadowCol, shadowCol, 0.0f);
    FillAndStrokeRoundedRect(g, Gdiplus::RectF(g_app.editorCardRect.X + 2.0f, g_app.editorCardRect.Y + 4.0f,
                             g_app.editorCardRect.Width, g_app.editorCardRect.Height), 16.0f, shadowCol, shadowCol, 0.0f);

    // 2. Thẻ Toolbar bo góc phía trên (Nền chuyển sắc Xanh Chàm -> Xanh Biển nổi bật)
    FillRoundedRectGradient(g, g_app.toolbarCardRect, 16.0f,
                            Gdiplus::Color(255, 67, 56, 202),
                            Gdiplus::Color(255, 2, 132, 199),
                            Gdiplus::LinearGradientModeHorizontal,
                            Gdiplus::Color(255, 49, 46, 129), 1.6f);

    // Đường phân cách trắng mờ giữa 3 cụm nút
    Gdiplus::Pen sepPen(Gdiplus::Color(135, 255, 255, 255), 1.8f);
    float sep1X = g_app.buttons[BTN_SAVE].bounds.GetRight() + 12.0f;
    float sep2X = g_app.buttons[BTN_REDO].bounds.GetRight() + 12.0f;
    g.DrawLine(&sepPen, sep1X, g_app.toolbarCardRect.Y + 14.0f, sep1X, g_app.toolbarCardRect.GetBottom() - 14.0f);
    g.DrawLine(&sepPen, sep2X, g_app.toolbarCardRect.Y + 14.0f, sep2X, g_app.toolbarCardRect.GetBottom() - 14.0f);

    // Vẽ 8 nút chức năng nhiều màu sắc nổi bật trên nền thanh công cụ
    Gdiplus::FontFamily uiFamily(L"Segoe UI");
    Gdiplus::Font btnFont(&uiFamily, 9.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    for (int i = 0; i < BTN_COUNT; ++i) {
        const ToolbarButton& btn = g_app.buttons[i];
        bool isDisabled = (i == BTN_UNDO && !g_app.history.canUndo()) ||
                          (i == BTN_REDO && !g_app.history.canRedo());

        Gdiplus::Color fill = btn.bgColor;
        Gdiplus::Color border = Gdiplus::Color(225, 255, 255, 255);
        Gdiplus::Color txtCol = btn.textColor;

        if (isDisabled) {
            fill = Gdiplus::Color(215, 226, 232, 240);
            border = Gdiplus::Color(150, 255, 255, 255);
            txtCol = Gdiplus::Color(255, 100, 116, 139);
        } else if (g_app.hoveredButton == i) {
            fill = btn.hoverColor;
            border = Gdiplus::Color(255, 255, 255, 255);
        }

        Gdiplus::RectF drawRect = btn.bounds;
        if (g_app.pressedButton == i && !isDisabled) {
            drawRect.Y += 1.5f;
        }

        FillAndStrokeRoundedRect(g, drawRect, 12.0f, fill, border, 1.6f);

        // Khung trắng bo góc chứa ảnh .jpg
        Gdiplus::RectF iconBadge(drawRect.X + (drawRect.Width - 30.0f) / 2.0f, drawRect.Y + 6.0f, 30.0f, 30.0f);
        FillAndStrokeRoundedRect(g, iconBadge, 8.0f,
                                 Gdiplus::Color(255, 255, 255, 255),
                                 btn.borderColor, 1.0f);

        if (btn.icon) {
            Gdiplus::RectF imgRect(iconBadge.X + 3.0f, iconBadge.Y + 3.0f, 24.0f, 24.0f);
            g.DrawImage(btn.icon, imgRect);
        } else {
            DrawFallbackVectorIcon(g, btn.id, iconBadge, txtCol);
        }

        Gdiplus::RectF labelRect(drawRect.X, drawRect.Y + 38.0f, drawRect.Width, 20.0f);
        Gdiplus::SolidBrush txtBrush(txtCol);
        g.DrawString(btn.label.c_str(), -1, &btnFont, labelRect, &centerFmt, &txtBrush);
    }

    // 3. Cột dọc gợi ý bên trái màn hình (Nền chuyển sắc Xanh Chàm - Tím Lavender tách biệt hẳn)
    FillRoundedRectGradient(g, g_app.sidebarCardRect, 16.0f,
                            Gdiplus::Color(255, 219, 234, 254),
                            Gdiplus::Color(255, 237, 233, 254),
                            Gdiplus::LinearGradientModeVertical,
                            Gdiplus::Color(255, 129, 140, 248), 1.6f);

    // Thanh tiêu đề chuyển sắc Tím - Xanh Indigo rực rỡ ở đỉnh cột gợi ý
    Gdiplus::RectF sideBannerRect(g_app.sidebarCardRect.X + 10.0f, g_app.sidebarCardRect.Y + 10.0f,
                                  g_app.sidebarCardRect.Width - 20.0f, 32.0f);
    FillRoundedRectGradient(g, sideBannerRect, 10.0f,
                            Gdiplus::Color(255, 79, 70, 229),
                            Gdiplus::Color(255, 124, 58, 237),
                            Gdiplus::LinearGradientModeHorizontal,
                            Gdiplus::Color(255, 67, 56, 202), 1.0f);

    Gdiplus::Font sideTitleFont(&uiFamily, 10.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font sideSubFont(&uiFamily, 8.8f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font sugFont(&uiFamily, 10.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);

    Gdiplus::SolidBrush whiteBrush(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush indigoTitleBrush(Gdiplus::Color(255, 55, 48, 163));
    Gdiplus::SolidBrush subBrush(Gdiplus::Color(255, 71, 85, 105));

    g.DrawString(L"GỢI Ý TỪ (CÂY TRIE)", -1, &sideTitleFont, sideBannerRect, &centerFmt, &whiteBrush);

    // Thanh chọn ngôn ngữ gợi ý: [Tiếng Việt] | [Tiếng Anh] và nút [Telex]
    float tabY = g_app.sidebarCardRect.Y + 46.0f;
    float tabGap = 6.0f;
    float halfW = (g_app.sidebarCardRect.Width - 24.0f - tabGap) / 2.0f;
    g_app.langViBtnRect = Gdiplus::RectF(g_app.sidebarCardRect.X + 12.0f, tabY, halfW, 28.0f);
    g_app.langEnBtnRect = Gdiplus::RectF(g_app.langViBtnRect.GetRight() + tabGap, tabY, halfW, 28.0f);
    g_app.telexBtnRect  = Gdiplus::RectF(g_app.sidebarCardRect.X + 12.0f, tabY + 34.0f, g_app.sidebarCardRect.Width - 24.0f, 24.0f);

    auto drawLangTab = [&](const Gdiplus::RectF& r, const wchar_t* label, bool active) {
        if (active) {
            FillRoundedRectGradient(g, r, 8.0f,
                                    Gdiplus::Color(255, 109, 40, 217),
                                    Gdiplus::Color(255, 139, 92, 246),
                                    Gdiplus::LinearGradientModeHorizontal,
                                    Gdiplus::Color(255, 91, 33, 182), 1.1f);
            g.DrawString(label, -1, &sideSubFont, r, &centerFmt, &whiteBrush);
        } else {
            FillAndStrokeRoundedRect(g, r, 8.0f,
                                     Gdiplus::Color(255, 255, 255, 255),
                                     Gdiplus::Color(255, 196, 181, 253), 1.1f);
            g.DrawString(label, -1, &sideSubFont, r, &centerFmt, &indigoTitleBrush);
        }
    };
    drawLangTab(g_app.langViBtnRect, L"Tiếng Việt", g_app.currentLang == LANG_VI);
    drawLangTab(g_app.langEnBtnRect, L"Tiếng Anh", g_app.currentLang == LANG_EN);

    // Nút bật/tắt bộ gõ Telex tích hợp
    bool telexActive = (g_app.currentLang == LANG_VI && g_app.telexEnabled);
    FillAndStrokeRoundedRect(g, g_app.telexBtnRect, 7.0f,
                             telexActive ? Gdiplus::Color(255, 237, 233, 254) : Gdiplus::Color(255, 248, 250, 252),
                             telexActive ? Gdiplus::Color(255, 139, 92, 246) : Gdiplus::Color(255, 203, 213, 225), 1.0f);
    std::wstring telexLabel = (g_app.currentLang == LANG_VI)
        ? (g_app.telexEnabled ? L"Gõ Telex tích hợp: BẬT (bấm tắt)" : L"Gõ Telex tích hợp: TẮT (UniKey)")
        : L"Chế độ Tiếng Anh (gõ trực tiếp)";
    g.DrawString(telexLabel.c_str(), -1, &sideSubFont, g_app.telexBtnRect, &centerFmt, telexActive ? &indigoTitleBrush : &subBrush);

    std::string curPrefix = g_app.document.getCurrentWordPrefix();
    std::wstring prefixInfo = curPrefix.empty()
        ? L"Đang gõ: (chưa có từ)"
        : L"Tiền tố: \"" + utf8ToWide(curPrefix) + L"\"";
    Gdiplus::RectF sideSubRect(g_app.sidebarCardRect.X + 14.0f, tabY + 64.0f,
                               g_app.sidebarCardRect.Width - 28.0f, 20.0f);
    g.DrawString(prefixInfo.c_str(), -1, &sideSubFont, sideSubRect, nullptr, &indigoTitleBrush);

    // Nút bấm chuyển gợi ý Lên / Xuống ngay phía trên danh sách gợi ý
    float navY = tabY + 86.0f;
    g_app.sugUpBtnRect   = Gdiplus::RectF(g_app.sidebarCardRect.X + 12.0f, navY, halfW, 26.0f);
    g_app.sugDownBtnRect = Gdiplus::RectF(g_app.sugUpBtnRect.GetRight() + tabGap, navY, halfW, 26.0f);
    bool hasSug = !g_app.suggestions.empty();
    Gdiplus::Color navFill   = hasSug ? Gdiplus::Color(255, 237, 233, 254) : Gdiplus::Color(255, 241, 245, 249);
    Gdiplus::Color navBorder = hasSug ? Gdiplus::Color(255, 139, 92, 246)  : Gdiplus::Color(255, 203, 213, 225);
    FillAndStrokeRoundedRect(g, g_app.sugUpBtnRect, 7.0f, navFill, navBorder, 1.0f);
    FillAndStrokeRoundedRect(g, g_app.sugDownBtnRect, 7.0f, navFill, navBorder, 1.0f);
    g.DrawString(L"▲ Lên", -1, &sideSubFont, g_app.sugUpBtnRect, &centerFmt, hasSug ? &indigoTitleBrush : &subBrush);
    g.DrawString(L"▼ Xuống", -1, &sideSubFont, g_app.sugDownBtnRect, &centerFmt, hasSug ? &indigoTitleBrush : &subBrush);

    // Vẽ danh sách các từ gợi ý trong cột trái
    g_app.suggestionRects.clear();
    float itemY = navY + 34.0f;
    float itemH = 34.0f;
    float itemW = g_app.sidebarCardRect.Width - 24.0f;

    int minPrefixLen = (g_app.currentLang == LANG_VI) ? 1 : 2;
    if (utf8CharLength(curPrefix) < minPrefixLen) {
        Gdiplus::RectF hintBox(g_app.sidebarCardRect.X + 12.0f, itemY, itemW, 76.0f);
        FillAndStrokeRoundedRect(g, hintBox, 12.0f,
                                 Gdiplus::Color(235, 255, 255, 255),
                                 Gdiplus::Color(255, 165, 180, 252), 1.2f);
        Gdiplus::RectF hintTextRect(hintBox.X + 10.0f, hintBox.Y + 10.0f, hintBox.Width - 20.0f, 56.0f);
        std::wstring hintMsg = (g_app.currentLang == LANG_VI)
            ? L"Gõ tiếng Việt để gợi ý từ (Ctrl+↑/↓ đổi từ, Tab chèn nối tiếp)"
            : L"Gõ từ 2 chữ cái tiếng Anh để gợi ý từ (Ctrl+↑/↓ đổi từ, Tab chèn)";
        g.DrawString(hintMsg.c_str(),
                     -1, &sideSubFont, hintTextRect, nullptr, &subBrush);
    } else if (g_app.suggestions.empty()) {
        Gdiplus::RectF emptyBox(g_app.sidebarCardRect.X + 12.0f, itemY, itemW, 56.0f);
        FillAndStrokeRoundedRect(g, emptyBox, 12.0f,
                                 Gdiplus::Color(255, 255, 241, 242),
                                 Gdiplus::Color(255, 253, 164, 175), 1.2f);
        Gdiplus::RectF emptyTextRect(emptyBox.X + 10.0f, emptyBox.Y + 10.0f, emptyBox.Width - 20.0f, 36.0f);
        Gdiplus::SolidBrush roseBrush(Gdiplus::Color(255, 190, 18, 60));
        g.DrawString(L"Không tìm thấy từ khớp trong từ điển.", -1, &sideSubFont, emptyTextRect, nullptr, &roseBrush);
    } else {
        Gdiplus::StringFormat leftCenterFmt;
        leftCenterFmt.SetAlignment(Gdiplus::StringAlignmentNear);
        leftCenterFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        int maxVisible = 0;
        for (float probeY = itemY; maxVisible < static_cast<int>(g_app.suggestions.size()); ++maxVisible) {
            if (probeY + itemH > g_app.sidebarCardRect.GetBottom() - 12.0f) break;
            probeY += itemH + 6.0f;
        }
        if (maxVisible > 0 && g_app.selectedSuggestion >= maxVisible) {
            g_app.selectedSuggestion = maxVisible - 1;
        }

        for (size_t i = 0; i < g_app.suggestions.size(); ++i) {
            if (itemY + itemH > g_app.sidebarCardRect.GetBottom() - 12.0f) break;

            Gdiplus::RectF pill(g_app.sidebarCardRect.X + 12.0f, itemY, itemW, itemH);
            g_app.suggestionRects.push_back(pill);

            bool isPrimary = (static_cast<int>(i) == g_app.selectedSuggestion);
            bool isHovered = (g_app.hoveredSuggestion == static_cast<int>(i));

            if (isPrimary) {
                FillRoundedRectGradient(g, pill, 10.0f,
                                        Gdiplus::Color(255, 79, 70, 229),
                                        Gdiplus::Color(255, 147, 51, 234),
                                        Gdiplus::LinearGradientModeHorizontal,
                                        Gdiplus::Color(255, 67, 56, 202), 1.2f);
            } else {
                Gdiplus::Color pillFill = isHovered
                    ? Gdiplus::Color(255, 238, 242, 255)
                    : Gdiplus::Color(255, 255, 255, 255);
                FillAndStrokeRoundedRect(g, pill, 10.0f, pillFill,
                                         Gdiplus::Color(255, 165, 180, 252), 1.1f);
            }

            // Huy hiệu số thứ tự bên trái mỗi từ gợi ý
            Gdiplus::RectF numBadge(pill.X + 7.0f, pill.Y + 6.0f, 22.0f, 22.0f);
            Gdiplus::Color badgeBg = isPrimary
                ? Gdiplus::Color(255, 250, 204, 21)
                : Gdiplus::Color(255, 224, 231, 255);
            Gdiplus::Color badgeTxt = isPrimary
                ? Gdiplus::Color(255, 30, 27, 75)
                : Gdiplus::Color(255, 67, 56, 202);
            FillAndStrokeRoundedRect(g, numBadge, 6.0f, badgeBg, badgeBg, 0.0f);

            std::wstring numStr = ToWString(i + 1);
            Gdiplus::SolidBrush badgeTxtBrush(badgeTxt);
            g.DrawString(numStr.c_str(), -1, &sideSubFont, numBadge, &centerFmt, &badgeTxtBrush);

            std::wstring wWord = utf8ToWide(g_app.suggestions[i]);
            if (isPrimary) wWord += L"  [Tab]";

            Gdiplus::RectF textPillRect(pill.X + 35.0f, pill.Y, pill.Width - 42.0f, pill.Height);
            Gdiplus::SolidBrush pillTxtBrush(isPrimary ? Gdiplus::Color(255, 255, 255, 255)
                                                       : Gdiplus::Color(255, 30, 41, 59));
            g.DrawString(wWord.c_str(), -1, &sugFont, textPillRect, &leftCenterFmt, &pillTxtBrush);

            itemY += itemH + 6.0f;
        }
    }

    // 4. Khung soạn thảo chính bên phải (Bo góc trắng tinh khiết + viền xanh dịu)
    FillAndStrokeRoundedRect(g, g_app.editorCardRect, 16.0f,
                             Gdiplus::Color(255, 255, 255, 255),
                             Gdiplus::Color(255, 165, 198, 240), 1.5f);

    // Dải tiêu đề màu xanh nhạt phía trên trang giấy
    Gdiplus::RectF editorTopBar(g_app.editorCardRect.X + 8.0f, g_app.editorCardRect.Y + 6.0f,
                                g_app.editorCardRect.Width - 16.0f, 34.0f);
    FillRoundedRectGradient(g, editorTopBar, 10.0f,
                            Gdiplus::Color(255, 239, 246, 255),
                            Gdiplus::Color(255, 245, 243, 255),
                            Gdiplus::LinearGradientModeHorizontal,
                            Gdiplus::Color(255, 219, 234, 254), 1.0f);

    std::wstring docTitle = g_app.currentFilePath.empty()
        ? L"Tài liệu: Untitled.txt"
        : L"Tài liệu: " + utf8ToWide(g_app.currentFilePath);
    Gdiplus::RectF docHeaderRect(g_app.editorCardRect.X + 22.0f, g_app.editorCardRect.Y + 12.0f,
                                 g_app.editorCardRect.Width - 280.0f, 22.0f);
    g.DrawString(docTitle.c_str(), -1, &sideTitleFont, docHeaderRect, nullptr, &indigoTitleBrush);

    // 2 Huy hiệu tách màu riêng cho Undo Stack (Vàng cam) & Redo Stack (Hồng tím)
    Gdiplus::RectF undoBadgeRect(g_app.editorCardRect.GetRight() - 224.0f, g_app.editorCardRect.Y + 11.0f, 100.0f, 24.0f);
    FillAndStrokeRoundedRect(g, undoBadgeRect, 8.0f,
                             Gdiplus::Color(255, 254, 243, 199),
                             Gdiplus::Color(255, 245, 158, 11), 1.1f);
    Gdiplus::SolidBrush amberTxt(Gdiplus::Color(255, 180, 83, 9));
    std::wstring undoStr = L"Undo: " + ToWString(g_app.history.undoCount());
    g.DrawString(undoStr.c_str(), -1, &sideSubFont, undoBadgeRect, &centerFmt, &amberTxt);

    Gdiplus::RectF redoBadgeRect(g_app.editorCardRect.GetRight() - 116.0f, g_app.editorCardRect.Y + 11.0f, 100.0f, 24.0f);
    FillAndStrokeRoundedRect(g, redoBadgeRect, 8.0f,
                             Gdiplus::Color(255, 252, 231, 243),
                             Gdiplus::Color(255, 236, 72, 153), 1.1f);
    Gdiplus::SolidBrush pinkTxt(Gdiplus::Color(255, 190, 24, 93));
    std::wstring redoStr = L"Redo: " + ToWString(g_app.history.redoCount());
    g.DrawString(redoStr.c_str(), -1, &sideSubFont, redoBadgeRect, &centerFmt, &pinkTxt);

    // 5. Vẽ từng node ký tự từ DOUBLY LINKED LIST lên vùng soạn thảo
    BuildTextLayout();
    int visibleRows = std::max(1, static_cast<int>(g_app.textAreaRect.Height) / g_app.lineHeight);
    int selStart = -1, selEnd = -1;
    if (g_app.document.hasSelection()) {
        g_app.document.getSelectionBounds(selStart, selEnd);
    }

    Gdiplus::FontFamily monoFamily(L"Consolas");
    Gdiplus::Font editorFont(&monoFamily, 13.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush selBrush(Gdiplus::Color(255, 191, 219, 254));

    if (g_app.document.getLength() == 0) {
        Gdiplus::SolidBrush placeholderBrush(Gdiplus::Color(255, 148, 163, 184));
        Gdiplus::RectF phRect(g_app.textAreaRect.X, g_app.textAreaRect.Y, g_app.textAreaRect.Width, 30.0f);
        g.DrawString(L"Bắt đầu nhập văn bản tại đây...", -1, &editorFont, phRect, nullptr, &placeholderBrush);
    }

    for (const auto& item : g_app.charLayout) {
        if (item.row < g_app.scrollRow || item.row >= g_app.scrollRow + visibleRows) continue;

        float x = g_app.textAreaRect.X + item.col * g_app.charWidth;
        float y = g_app.textAreaRect.Y + (item.row - g_app.scrollRow) * g_app.lineHeight;

        int charZeroIdx = item.nodeIndex - 1;
        if (selStart != -1 && charZeroIdx >= selStart && charZeroIdx < selEnd) {
            g.FillRectangle(&selBrush, x, y, static_cast<float>(g_app.charWidth), static_cast<float>(g_app.lineHeight));
        }

        if (item.node->ch != U'\n') {
            wchar_t wch[2] = { static_cast<wchar_t>(item.node->ch), L'\0' };
            g.DrawString(wch, 1, &editorFont, Gdiplus::PointF(x - 1.0f, y + 1.0f), &textBrush);
        }
    }

    // Vẽ con trỏ soạn thảo màu xanh Indigo nổi bật
    if (g_app.caretVisible) {
        int caretRow = 0;
        int caretCol = 0;
        int maxCols = std::max(10, static_cast<int>(g_app.textAreaRect.Width) / g_app.charWidth);
        CharNode* cursor = g_app.document.getCursor();

        if (cursor != g_app.document.getHead()) {
            for (const auto& item : g_app.charLayout) {
                if (item.node == cursor) {
                    if (item.node->ch == '\n') {
                        caretRow = item.row + 1;
                        caretCol = 0;
                    } else {
                        caretRow = item.row;
                        caretCol = item.col + 1;
                        if (caretCol >= maxCols) {
                            caretRow++;
                            caretCol = 0;
                        }
                    }
                    break;
                }
            }
        }

        if (caretRow >= g_app.scrollRow && caretRow < g_app.scrollRow + visibleRows) {
            float cx = g_app.textAreaRect.X + caretCol * g_app.charWidth;
            float cy = g_app.textAreaRect.Y + (caretRow - g_app.scrollRow) * g_app.lineHeight;
            Gdiplus::Pen caretPen(Gdiplus::Color(255, 79, 70, 229), 2.4f);
            g.DrawLine(&caretPen, cx, cy + 2.0f, cx, cy + g_app.lineHeight - 2.0f);
        }
    }

    // 6. Thanh trạng thái màu xanh ngọc nhạt phía đáy khung soạn thảo
    float statusY = g_app.editorCardRect.GetBottom() - 34.0f;
    Gdiplus::RectF statusBarRect(g_app.editorCardRect.X + 8.0f, statusY - 4.0f,
                                 g_app.editorCardRect.Width - 16.0f, 30.0f);
    FillRoundedRectGradient(g, statusBarRect, 10.0f,
                            Gdiplus::Color(255, 240, 253, 250),
                            Gdiplus::Color(255, 239, 246, 255),
                            Gdiplus::LinearGradientModeHorizontal,
                            Gdiplus::Color(255, 204, 251, 241), 1.0f);

    std::wstring statsRight = L"Con trỏ: " + ToWString(g_app.document.getCursorIndex()) +
                              L"/" + ToWString(g_app.document.getLength()) +
                              L"  |  Từ: " + ToWString(g_app.document.countWords()) +
                              L"  |  " + std::wstring(g_app.currentLang == LANG_VI ? L"Từ điển Việt: " : L"Từ điển Anh: ") +
                              ToWString(g_app.activeDictionary().getWordCount());

    Gdiplus::RectF statusLeftRect(g_app.editorCardRect.X + 20.0f, statusY + 2.0f, g_app.editorCardRect.Width - 360.0f, 22.0f);
    Gdiplus::RectF statusRightRect(g_app.editorCardRect.GetRight() - 335.0f, statusY + 2.0f, 315.0f, 22.0f);
    Gdiplus::StringFormat rightFmt;
    rightFmt.SetAlignment(Gdiplus::StringAlignmentFar);

    Gdiplus::SolidBrush tealTxt(Gdiplus::Color(255, 15, 118, 110));
    g.DrawString(g_app.statusMessage.c_str(), -1, &sideSubFont, statusLeftRect, nullptr, &tealTxt);
    g.DrawString(statsRight.c_str(), -1, &sideSubFont, statusRightRect, &rightFmt, &indigoTitleBrush);

    // Đẩy khung hình lên màn hình
    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}

// Tạo file từ điển tiếng Việt mẫu nếu trong thư mục chưa có vietnamese_dict.txt
void EnsureDictionaryExists(const std::string& dictPath) {
    std::ifstream check(dictPath, std::ios::binary);
    if (check.good()) return;

    std::ofstream fout(dictPath, std::ios::binary);
    if (!fout.is_open()) return;
    const char* sampleWords[] = {
        "đi", "đi học", "đi làm", "đi chơi", "học", "học sinh", "học tập",
        "sinh viên", "viên chức", "chức vụ", "vụ việc", "công nghệ", "nghệ thuật",
        "thuật toán", "toán học", "cấu trúc dữ liệu", "danh sách liên kết kép",
        "ngăn xếp", "cây tiền tố", "văn bản", "từ điển", "gợi ý", "tiếng Việt",
        "xin chào", "cảm ơn", "hạnh phúc", "gia đình", "bạn bè", "tình cảm"
    };
    for (const char* w : sampleWords) {
        fout << w << "\n";
    }
    fout.close();
}

// Hàm xử lý thông điệp cửa sổ Win32
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            // Giữ nguyên ngữ cảnh IME để hỗ trợ gõ tiếng Việt có dấu (UniKey / EVKey / Telex)
            SetTimer(hwnd, 1, 500, nullptr);    // Timer nhấp nháy con trỏ 0.5s
            return 0;
        }

        case WM_SIZE: {
            RecalculateLayout(LOWORD(lParam), HIWORD(lParam));
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 920;
            mmi->ptMinTrackSize.y = 560;
            return 0;
        }

        case WM_TIMER: {
            if (wParam == 1) {
                g_app.caretVisible = !g_app.caretVisible;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            float mx = static_cast<float>(LOWORD(lParam));
            float my = static_cast<float>(HIWORD(lParam));

            int prevHoverBtn = g_app.hoveredButton;
            g_app.hoveredButton = -1;
            for (int i = 0; i < BTN_COUNT; ++i) {
                if (g_app.buttons[i].bounds.Contains(mx, my)) {
                    g_app.hoveredButton = i;
                    break;
                }
            }

            int prevHoverSug = g_app.hoveredSuggestion;
            g_app.hoveredSuggestion = -1;
            for (size_t i = 0; i < g_app.suggestionRects.size(); ++i) {
                if (g_app.suggestionRects[i].Contains(mx, my)) {
                    g_app.hoveredSuggestion = static_cast<int>(i);
                    break;
                }
            }

            if (g_app.isDraggingMouse && (wParam & MK_LBUTTON)) {
                g_app.document.startSelectionIfNeeded();
                int idx = HitTestTextPosition(static_cast<int>(mx), static_cast<int>(my));
                g_app.document.setCursorIndex(idx);
                g_app.caretVisible = true;
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (prevHoverBtn != g_app.hoveredButton || prevHoverSug != g_app.hoveredSuggestion) {
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            SetFocus(hwnd);
            float mx = static_cast<float>(LOWORD(lParam));
            float my = static_cast<float>(HIWORD(lParam));

            // 1. Kiểm tra click vào 8 nút công cụ
            for (int i = 0; i < BTN_COUNT; ++i) {
                if (g_app.buttons[i].bounds.Contains(mx, my)) {
                    g_app.pressedButton = i;
                    SetCapture(hwnd);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }

            // 2. Kiểm tra click nút chọn ngôn ngữ gợi ý (Tiếng Việt / Tiếng Anh / Telex)
            if (g_app.langViBtnRect.Contains(mx, my)) {
                g_app.currentLang = LANG_VI;
                UpdateAutocomplete();
                g_app.statusMessage = L"Đã chuyển sang gợi ý Tiếng Việt (" + ToWString(g_app.dictionaryVi.getWordCount()) + L" từ)";
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (g_app.langEnBtnRect.Contains(mx, my)) {
                g_app.currentLang = LANG_EN;
                UpdateAutocomplete();
                g_app.statusMessage = L"Đã chuyển sang gợi ý Tiếng Anh (" + ToWString(g_app.dictionaryEn.getWordCount()) + L" từ)";
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (g_app.telexBtnRect.Contains(mx, my) && g_app.currentLang == LANG_VI) {
                g_app.telexEnabled = !g_app.telexEnabled;
                g_app.statusMessage = g_app.telexEnabled ? L"Đã BẬT bộ gõ Telex tích hợp" : L"Đã TẮT Telex tích hợp (dùng UniKey/EVKey)";
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (g_app.sugUpBtnRect.Contains(mx, my) && g_app.visibleSuggestionCount() > 0) {
                int n = g_app.visibleSuggestionCount();
                g_app.selectedSuggestion = (g_app.selectedSuggestion - 1 + n) % n;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (g_app.sugDownBtnRect.Contains(mx, my) && g_app.visibleSuggestionCount() > 0) {
                int n = g_app.visibleSuggestionCount();
                g_app.selectedSuggestion = (g_app.selectedSuggestion + 1) % n;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }

            // 2b. Kiểm tra click vào danh sách từ gợi ý cột bên trái
            for (size_t i = 0; i < g_app.suggestionRects.size(); ++i) {
                if (g_app.suggestionRects[i].Contains(mx, my)) {
                    ApplySuggestion(static_cast<int>(i));
                    EnsureCaretVisible();
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }

            // 3. Click vào vùng soạn thảo để đặt con trỏ
            if (g_app.editorCardRect.Contains(mx, my)) {
                g_app.document.clearSelection();
                int idx = HitTestTextPosition(static_cast<int>(mx), static_cast<int>(my));
                g_app.document.setCursorIndex(idx);
                g_app.isDraggingMouse = true;
                SetCapture(hwnd);
                UpdateAutocomplete();
                g_app.caretVisible = true;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            float mx = static_cast<float>(LOWORD(lParam));
            float my = static_cast<float>(HIWORD(lParam));

            if (g_app.pressedButton != -1) {
                int clickedBtn = g_app.pressedButton;
                g_app.pressedButton = -1;
                ReleaseCapture();
                if (g_app.buttons[clickedBtn].bounds.Contains(mx, my)) {
                    ExecuteButtonCommand(hwnd, static_cast<ButtonId>(clickedBtn));
                } else {
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            }

            if (g_app.isDraggingMouse) {
                g_app.isDraggingMouse = false;
                ReleaseCapture();
                if (!g_app.document.hasSelection()) {
                    g_app.document.clearSelection();
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            if (delta > 0) g_app.scrollRow = std::max(0, g_app.scrollRow - 2);
            else g_app.scrollRow += 2;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_KEYDOWN: {
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;

            if (ctrl) {
                switch (wParam) {
                    case 'Z': ExecuteButtonCommand(hwnd, BTN_UNDO); return 0;
                    case 'Y': ExecuteButtonCommand(hwnd, BTN_REDO); return 0;
                    case 'X': ExecuteButtonCommand(hwnd, BTN_CUT); return 0;
                    case 'C': ExecuteButtonCommand(hwnd, BTN_COPY); return 0;
                    case 'V': ExecuteButtonCommand(hwnd, BTN_PASTE); return 0;
                    case 'S': ExecuteButtonCommand(hwnd, BTN_SAVE); return 0;
                    case 'O': ExecuteButtonCommand(hwnd, BTN_OPEN); return 0;
                    case 'N': ExecuteButtonCommand(hwnd, BTN_NEW); return 0;
                    case 'A':
                        g_app.document.selectAll();
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    case 'L':
                        g_app.currentLang = (g_app.currentLang == LANG_VI) ? LANG_EN : LANG_VI;
                        UpdateAutocomplete();
                        g_app.statusMessage = (g_app.currentLang == LANG_VI) ? L"Đã chuyển gợi ý: Tiếng Việt" : L"Đã chuyển gợi ý: Tiếng Anh";
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    case VK_UP:
                        if (g_app.visibleSuggestionCount() > 0) {
                            int n = g_app.visibleSuggestionCount();
                            g_app.selectedSuggestion = (g_app.selectedSuggestion - 1 + n) % n;
                            InvalidateRect(hwnd, nullptr, FALSE);
                        }
                        return 0;
                    case VK_DOWN:
                        if (g_app.visibleSuggestionCount() > 0) {
                            int n = g_app.visibleSuggestionCount();
                            g_app.selectedSuggestion = (g_app.selectedSuggestion + 1) % n;
                            InvalidateRect(hwnd, nullptr, FALSE);
                        }
                        return 0;
                }
            }

            switch (wParam) {
                case VK_LEFT:
                    g_app.document.moveLeft(shift);
                    UpdateAutocomplete();
                    EnsureCaretVisible();
                    break;

                case VK_RIGHT:
                    g_app.document.moveRight(shift);
                    UpdateAutocomplete();
                    EnsureCaretVisible();
                    break;

                case VK_UP: {
                    if (shift) g_app.document.startSelectionIfNeeded();
                    else g_app.document.clearSelection();
                    BuildTextLayout();
                    int curIdx = g_app.document.getCursorIndex();
                    if (curIdx > 0) {
                        int maxCols = std::max(10, static_cast<int>(g_app.textAreaRect.Width) / g_app.charWidth);
                        int curRow = 0, curCol = 0;
                        for (const auto& item : g_app.charLayout) {
                            if (item.nodeIndex == curIdx) {
                                if (item.node->ch == '\n') { curRow = item.row + 1; curCol = 0; }
                                else { curRow = item.row; curCol = item.col + 1; if (curCol >= maxCols) { curRow++; curCol = 0; } }
                                break;
                            }
                        }
                        if (curRow > 0) {
                            float targetX = g_app.textAreaRect.X + curCol * g_app.charWidth;
                            float targetY = g_app.textAreaRect.Y + (curRow - 1 - g_app.scrollRow) * g_app.lineHeight + 4.0f;
                            g_app.document.setCursorIndex(HitTestTextPosition(static_cast<int>(targetX), static_cast<int>(targetY)));
                        } else {
                            g_app.document.setCursorIndex(0);
                        }
                    }
                    UpdateAutocomplete();
                    EnsureCaretVisible();
                    break;
                }

                case VK_DOWN: {
                    if (shift) g_app.document.startSelectionIfNeeded();
                    else g_app.document.clearSelection();
                    BuildTextLayout();
                    int curIdx = g_app.document.getCursorIndex();
                    int maxCols = std::max(10, static_cast<int>(g_app.textAreaRect.Width) / g_app.charWidth);
                    int curRow = 0, curCol = 0;
                    if (curIdx > 0) {
                        for (const auto& item : g_app.charLayout) {
                            if (item.nodeIndex == curIdx) {
                                if (item.node->ch == '\n') { curRow = item.row + 1; curCol = 0; }
                                else { curRow = item.row; curCol = item.col + 1; if (curCol >= maxCols) { curRow++; curCol = 0; } }
                                break;
                            }
                        }
                    }
                    float targetX = g_app.textAreaRect.X + curCol * g_app.charWidth;
                    float targetY = g_app.textAreaRect.Y + (curRow + 1 - g_app.scrollRow) * g_app.lineHeight + 4.0f;
                    g_app.document.setCursorIndex(HitTestTextPosition(static_cast<int>(targetX), static_cast<int>(targetY)));
                    UpdateAutocomplete();
                    EnsureCaretVisible();
                    break;
                }

                case VK_HOME:
                    if (shift) g_app.document.startSelectionIfNeeded();
                    else g_app.document.clearSelection();
                    while (g_app.document.getCursor() != g_app.document.getHead() &&
                           g_app.document.getCursor()->ch != '\n') {
                        g_app.document.moveLeft(shift);
                    }
                    UpdateAutocomplete();
                    EnsureCaretVisible();
                    break;

                case VK_END:
                    if (shift) g_app.document.startSelectionIfNeeded();
                    else g_app.document.clearSelection();
                    while (g_app.document.getCursor()->next != g_app.document.getTail() &&
                           g_app.document.getCursor()->next->ch != '\n') {
                        g_app.document.moveRight(shift);
                    }
                    UpdateAutocomplete();
                    EnsureCaretVisible();
                    break;

                case VK_BACK: {
                    if (g_app.document.hasSelection()) {
                        DeleteSelectionIfAny();
                    } else {
                        char32_t deletedChar = 0;
                        int deletedPos = 0;
                        if (g_app.document.backspaceChar(deletedChar, deletedPos)) {
                            g_app.history.recordAction(ActionType::DELETE_TEXT, deletedPos, utf32CharToUtf8(deletedChar));
                        }
                    }
                    UpdateAutocomplete();
                    EnsureCaretVisible();
                    break;
                }

                case VK_DELETE: {
                    if (g_app.document.hasSelection()) {
                        DeleteSelectionIfAny();
                    } else {
                        char32_t deletedChar = 0;
                        int deletedPos = 0;
                        if (g_app.document.deleteForwardChar(deletedChar, deletedPos)) {
                            g_app.history.recordAction(ActionType::DELETE_TEXT, deletedPos, utf32CharToUtf8(deletedChar));
                        }
                    }
                    UpdateAutocomplete();
                    EnsureCaretVisible();
                    break;
                }

                case VK_ESCAPE: {
                    if (!g_app.suggestions.empty()) {
                        g_app.suggestions.clear();
                        g_app.selectedSuggestion = 0;
                    }
                    break;
                }

                case VK_TAB: {
                    if (!g_app.suggestions.empty()) {
                        ApplySuggestion(g_app.selectedSuggestion);
                    } else {
                        DeleteSelectionIfAny();
                        int pos = g_app.document.getCursorIndex();
                        g_app.document.insertStringAt(pos, "    ");
                        g_app.history.recordAction(ActionType::INSERT_TEXT, pos, "    ");
                        UpdateAutocomplete();
                    }
                    EnsureCaretVisible();
                    break;
                }

                default:
                    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
            }

            g_app.caretVisible = true;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_IME_COMPOSITION: {
            // Nhận chuỗi tiếng Việt có dấu từ Windows Telex / IME chuẩn
            if (lParam & GCS_RESULTSTR) {
                HIMC hImc = ImmGetContext(hwnd);
                if (hImc) {
                    LONG bytes = ImmGetCompositionStringW(hImc, GCS_RESULTSTR, nullptr, 0);
                    if (bytes > 0) {
                        std::wstring wstr(bytes / sizeof(wchar_t), L'\0');
                        ImmGetCompositionStringW(hImc, GCS_RESULTSTR, &wstr[0], bytes);
                        DeleteSelectionIfAny();
                        int pos = g_app.document.getCursorIndex();
                        std::u32string u32;
                        for (wchar_t wc : wstr) {
                            if (wc >= 32 || wc == L'\n') u32.push_back(static_cast<char32_t>(wc));
                        }
                        if (!u32.empty()) {
                            std::string utf8 = utf32ToUtf8(u32);
                            g_app.document.insertStringAt(pos, utf8);
                            g_app.history.recordAction(ActionType::INSERT_TEXT, pos, utf8);
                            UpdateAutocomplete();
                            EnsureCaretVisible();
                            g_app.caretVisible = true;
                            InvalidateRect(hwnd, nullptr, FALSE);
                        }
                    }
                    ImmReleaseContext(hwnd, hImc);
                }
                return 0;
            }
            return DefWindowProcW(hwnd, uMsg, wParam, lParam);
        }

        case WM_UNICHAR: {
            if (wParam == UNICODE_NOCHAR) return TRUE;
            char32_t cp = static_cast<char32_t>(wParam);
            if (cp == U'\r') cp = U'\n';
            if (cp == U'\n' || cp >= 32) {
                DeleteSelectionIfAny();
                int pos = g_app.document.getCursorIndex();
                g_app.document.insertChar(cp);
                g_app.history.recordAction(ActionType::INSERT_TEXT, pos, utf32CharToUtf8(cp));
                UpdateAutocomplete();
                EnsureCaretVisible();
                g_app.caretVisible = true;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_CHAR: {
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            bool alt  = (GetKeyState(VK_MENU) & 0x8000) != 0;
            if (ctrl && !alt) return 0;

            wchar_t wch = static_cast<wchar_t>(wParam);
            if (wch == L'\r') wch = L'\n';

            if (wch == L'\n' || wch >= 32) {
                DeleteSelectionIfAny();
                char32_t cp = static_cast<char32_t>(wch);

                // Nếu đang ở chế độ Tiếng Việt + Telex tích hợp BẬT và phím gõ là chữ cái ASCII
                if (g_app.currentLang == LANG_VI && g_app.telexEnabled && ((cp >= U'a' && cp <= U'z') || (cp >= U'A' && cp <= U'Z'))) {
                    std::string curPrefUtf8 = g_app.document.getCurrentWordPrefix();
                    if (!curPrefUtf8.empty()) {
                        std::u32string curWord = utf8ToUtf32(curPrefUtf8);
                        std::u32string transformed;
                        if (TelexEngine::applyTelexKey(curWord, cp, transformed)) {
                            int charLen = static_cast<int>(curWord.size());
                            int startIdx = g_app.document.getCursorIndex() - charLen;
                            std::string oldUtf8 = g_app.document.deleteRangeAt(startIdx, charLen);
                            g_app.history.recordAction(ActionType::DELETE_TEXT, startIdx, oldUtf8);
                            std::string newUtf8 = utf32ToUtf8(transformed);
                            g_app.document.insertStringAt(startIdx, newUtf8);
                            g_app.history.recordAction(ActionType::INSERT_TEXT, startIdx, newUtf8);
                            UpdateAutocomplete();
                            EnsureCaretVisible();
                            g_app.caretVisible = true;
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                }

                int pos = g_app.document.getCursorIndex();
                g_app.document.insertChar(cp);
                g_app.history.recordAction(ActionType::INSERT_TEXT, pos, utf32CharToUtf8(cp));
                UpdateAutocomplete();
                EnsureCaretVisible();
                g_app.caretVisible = true;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RenderWindow(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY: {
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}


#endif // GUI_H
