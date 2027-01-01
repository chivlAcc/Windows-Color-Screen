#ifndef UNICODE
#define UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>

typedef BOOL (WINAPI *PFN_ChooseColorW)(LPCHOOSECOLORW);

enum {
    ID_BLACK = 1,
    ID_WHITE,
    ID_CUSTOM,
    ID_FULL,
    ID_CURSOR,
    ID_EXIT
};

static COLORREF g_color;      /* 0 = RGB(0, 0, 0) */
static COLORREF g_custom[16]; /* required RAM-only buffer for ChooseColorW */
static HBRUSH g_brush;
static HCURSOR g_arrow;
static WINDOWPLACEMENT g_wp;
static BOOL g_fullscreen;
static BOOL g_hideCursor;

static void SetColor(HWND hwnd, COLORREF c) {
    if (c == g_color) return;
    HBRUSH nb = CreateSolidBrush(c);
    if (!nb) return;
    DeleteObject(g_brush);
    g_brush = nb;
    g_color = c;
    InvalidateRect(hwnd, NULL, FALSE);
}

static void PickCustomColor(HWND hwnd) {
    static PFN_ChooseColorW pChooseColorW;
    static CHOOSECOLORW cc;
    if (!pChooseColorW) {
        HMODULE h = LoadLibraryW(L"comdlg32.dll");
        if (!h) return;
        pChooseColorW = (PFN_ChooseColorW)(void *)GetProcAddress(h, "ChooseColorW");
        if (!pChooseColorW) return;
    }
    BOOL wasHidden = g_hideCursor;
    g_hideCursor = FALSE;
    SetCursor(g_arrow);

    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = hwnd;
    cc.hInstance = NULL;
    cc.rgbResult = g_color;
    cc.lpCustColors = g_custom;
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    cc.lCustData = 0;
    cc.lpfnHook = NULL;
    cc.lpTemplateName = NULL;
    if (pChooseColorW(&cc)) {
        SetColor(hwnd, cc.rgbResult);
    }

    g_hideCursor = wasHidden;
    SetCursor(g_hideCursor ? NULL : g_arrow);
}

static void ToggleFullscreen(HWND hwnd) {
    DWORD style = (DWORD)GetWindowLongPtrW(hwnd, GWL_STYLE);
    if (style & WS_OVERLAPPEDWINDOW) {
        static MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        g_wp.length = sizeof(g_wp);
        if (GetWindowPlacement(hwnd, &g_wp) &&
            GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongPtrW(hwnd, GWL_STYLE,
                (LONG_PTR)((style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP));
            SetWindowPos(hwnd, HWND_TOP,
                mi.rcMonitor.left, mi.rcMonitor.top,
                mi.rcMonitor.right - mi.rcMonitor.left,
                mi.rcMonitor.bottom - mi.rcMonitor.top,
                SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            g_fullscreen = TRUE;
        }
    } else {
        SetWindowLongPtrW(hwnd, GWL_STYLE,
            (LONG_PTR)((style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW));
        SetWindowPlacement(hwnd, &g_wp);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
            SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        g_fullscreen = FALSE;
    }
    g_hideCursor = g_fullscreen;
    SetCursor(g_hideCursor ? NULL : g_arrow);
}

static void ShowContextMenu(HWND hwnd, LPARAM lp) {
    int x = (short)LOWORD(lp);
    int y = (short)HIWORD(lp);
    if (x == -1 && y == -1) {
        POINT pt;
        pt.x = 16;
        pt.y = 16;
        ClientToScreen(hwnd, &pt);
        x = pt.x;
        y = pt.y;
    }

    HMENU m = CreatePopupMenu();
    if (!m) return;
    AppendMenuW(m, MF_STRING, ID_BLACK,  L"Pure Black\tB");
    AppendMenuW(m, MF_STRING, ID_WHITE,  L"Pure White\tW");
    AppendMenuW(m, MF_STRING, ID_CUSTOM, L"Custom Color...\tC");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING | (g_fullscreen ? MF_CHECKED : 0), ID_FULL,   L"Fullscreen\tF / F11");
    AppendMenuW(m, MF_STRING | (g_hideCursor ? MF_CHECKED : 0), ID_CURSOR, L"Hide Cursor\tH");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, ID_EXIT, L"Exit\tEsc");

    BOOL wasHidden = g_hideCursor;
    g_hideCursor = FALSE;
    SetCursor(g_arrow);
    UINT cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, hwnd, NULL);
    DestroyMenu(m);
    g_hideCursor = wasHidden;

    switch (cmd) {
    case ID_BLACK:  SetColor(hwnd, RGB(0, 0, 0)); break;
    case ID_WHITE:  SetColor(hwnd, RGB(255, 255, 255)); break;
    case ID_CUSTOM: PickCustomColor(hwnd); break;
    case ID_FULL:   ToggleFullscreen(hwnd); break;
    case ID_CURSOR: g_hideCursor = !g_hideCursor; break;
    case ID_EXIT:   PostMessageW(hwnd, WM_CLOSE, 0, 0); break;
    }
    SetCursor(g_hideCursor ? NULL : g_arrow);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        FillRect(hdc, &ps.rcPaint, g_brush);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && g_hideCursor) {
            SetCursor(NULL);
            return TRUE;
        }
        break;
    case WM_LBUTTONDBLCLK:
        ToggleFullscreen(hwnd);
        return 0;
    case WM_CONTEXTMENU:
        ShowContextMenu(hwnd, lp);
        return 0;
    case WM_KEYDOWN:
        switch (wp) {
        case 'B': SetColor(hwnd, RGB(0, 0, 0)); break;
        case 'W': SetColor(hwnd, RGB(255, 255, 255)); break;
        case 'C': PickCustomColor(hwnd); break;
        case 'F':
        case VK_F11:
            ToggleFullscreen(hwnd);
            break;
        case 'H':
            g_hideCursor = !g_hideCursor;
            SetCursor(g_hideCursor ? NULL : g_arrow);
            break;
        case VK_ESCAPE:
        case 'Q':
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
            break;
        }
        return 0;
    case WM_DESTROY:
        DeleteObject(g_brush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void Entry(void) {
    SetProcessDPIAware();

    HINSTANCE hInst = GetModuleHandleW(NULL);
    g_brush = CreateSolidBrush(g_color);
    if (!g_brush) ExitProcess(1);
    g_arrow = LoadCursorW(NULL, IDC_ARROW);

    static WNDCLASSEXW wc;
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = g_arrow;
    wc.lpszClassName = L"SolidColor";
    if (!RegisterClassExW(&wc)) {
        DeleteObject(g_brush);
        ExitProcess(1);
    }

    HWND hwnd = CreateWindowExW(
        0, wc.lpszClassName, L"Color", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
        NULL, NULL, hInst, NULL);
    if (!hwnd) {
        DeleteObject(g_brush);
        ExitProcess(1);
    }

    ToggleFullscreen(hwnd);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

#ifdef TRIM_RAM
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
#endif

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    ExitProcess((UINT)msg.wParam);
}