#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <tlhelp32.h>
#include <shellapi.h>

#define ROOT L"Software\\Classes\\CLSID\\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}"
#define KEY ROOT L"\\InprocServer32"
#define TITLE L"Classic Right-Click Menu"
#define BLUE RGB(0, 95, 184)
#define TEXT_COLOR RGB(25, 25, 25)
enum { ID_YES = 101, ID_NO, ID_EXIT, ID_ABOUT };

typedef struct { const wchar_t *body; int done, result; } Dialog;

static int dpi = 96;
static HFONT bodyFont, headFont, buttonFont;

static int S(int v) { return MulDiv(v, dpi, 96); }

static HFONT MakeFont(int pt, int weight, const wchar_t *face)
{
    return CreateFontW(-MulDiv(pt, dpi, 72), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET,
                       0, 0, CLEARTYPE_QUALITY, 0, face);
}

static int ShowDialog(HWND owner, const wchar_t *caption, const wchar_t *body,
                      const wchar_t *yes, const wchar_t *no, BOOL menu);

static void ShowAbout(HWND owner)
{
    ShowDialog(owner, L"About This Program", L"Written By: C. Williams\nVersion 0.2.1",
               L"OK", NULL, FALSE);
}

static void DrawButton(const DRAWITEMSTRUCT *d)
{
    BOOL solid = d->CtlID == ID_YES;
    HBRUSH fill = CreateSolidBrush(solid ? BLUE : RGB(255, 255, 255));
    HBRUSH edge = CreateSolidBrush(BLUE);
    RECT r = d->rcItem;
    wchar_t text[16];

    FillRect(d->hDC, &r, fill);
    FrameRect(d->hDC, &r, edge);
    InflateRect(&r, -1, -1);
    FrameRect(d->hDC, &r, edge);

    GetWindowTextW(d->hwndItem, text, 16);
    SelectObject(d->hDC, buttonFont);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, solid ? RGB(255, 255, 255) : BLUE);
    DrawTextW(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    if (d->itemState & ODS_FOCUS) {
        InflateRect(&r, -4, -4);
        SetTextColor(d->hDC, TEXT_COLOR);
        DrawFocusRect(d->hDC, &r);
    }
    DeleteObject(fill);
    DeleteObject(edge);
}

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    Dialog *d = (Dialog *)GetWindowLongPtrW(w, GWLP_USERDATA);

    switch (msg) {
    case WM_NCCREATE:
        SetWindowLongPtrW(w, GWLP_USERDATA,
                          (LONG_PTR)((CREATESTRUCTW *)lp)->lpCreateParams);
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        RECT r;
        GetClientRect(w, &r);
        r.left = r.top = S(28);
        r.right -= S(28);
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, headFont);
        SetTextColor(dc, BLUE);
        DrawTextW(dc, TITLE, -1, &r, DT_SINGLELINE);
        r.top += S(52);
        SelectObject(dc, bodyFont);
        SetTextColor(dc, TEXT_COLOR);
        DrawTextW(dc, d->body, -1, &r, DT_WORDBREAK);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DRAWITEM:
        DrawButton((const DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_EXIT:  ExitProcess(0);
        case ID_ABOUT: ShowAbout(w); return 0;
        case IDOK:     d->result = GetDlgCtrlID(GetFocus()) == ID_YES; break;
        case ID_YES:   d->result = 1; break;
        case ID_NO:
        case IDCANCEL: d->result = 0; break;
        default:       return 0;
        }
        d->done = 1;
        return 0;
    case WM_CLOSE:
        d->done = 1;
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HWND MakeButton(HWND parent, const wchar_t *text, int id, int x, int y)
{
    return CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                         x, y, S(120), S(46), parent, (HMENU)(INT_PTR)id, NULL, NULL);
}

static int ShowDialog(HWND owner, const wchar_t *caption, const wchar_t *body,
                      const wchar_t *yes, const wchar_t *no, BOOL menu)
{
    Dialog d = { body, 0, 0 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    int width = S(520), bodyHeight, height, x;
    RECT r = { 0, 0, width, 0 };
    HDC dc = GetDC(NULL);
    HMENU bar = NULL;
    HWND w, first, last;
    MSG msg;

    SelectObject(dc, bodyFont);
    DrawTextW(dc, body, -1, &r, DT_WORDBREAK | DT_CALCRECT);
    ReleaseDC(NULL, dc);
    bodyHeight = r.bottom;
    height = S(28 + 52) + bodyHeight + S(28 + 46 + 28);

    if (menu) {
        HMENU file = CreatePopupMenu(), about = CreatePopupMenu();
        bar = CreateMenu();
        AppendMenuW(file, MF_STRING, ID_EXIT, L"E&xit");
        AppendMenuW(about, MF_STRING, ID_ABOUT, L"About This Program");
        AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, L"&File");
        AppendMenuW(bar, MF_POPUP, (UINT_PTR)about, L"&About");
    }

    SetRect(&r, 0, 0, width + S(56), height);
    AdjustWindowRect(&r, style, menu);
    w = CreateWindowW(L"ClassicMenuWindow", caption, style,
                      (GetSystemMetrics(SM_CXSCREEN) - (r.right - r.left)) / 2,
                      (GetSystemMetrics(SM_CYSCREEN) - (r.bottom - r.top)) / 2,
                      r.right - r.left, r.bottom - r.top, owner, bar, NULL, &d);
    if (!w) return 0;

    x = width + S(28) - S(120);
    if (no) {
        first = MakeButton(w, yes, ID_YES, x - S(132), height - S(74));
        last = MakeButton(w, no, ID_NO, x, height - S(74));
    } else {
        first = last = MakeButton(w, yes, ID_YES, x, height - S(74));
    }
    (void)first;

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(w, SW_SHOW);
    SetForegroundWindow(w);
    SetFocus(last);

    while (!d.done && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(w, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (owner) EnableWindow(owner, TRUE);
    DestroyWindow(w);
    return d.result;
}

/* Counts Explorer processes in this session, optionally ending them. */
static int Explorers(BOOL end)
{
    DWORD mine, theirs;
    int count = 0;
    PROCESSENTRY32W p = { sizeof p };
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (snap == INVALID_HANDLE_VALUE) return 0;
    ProcessIdToSessionId(GetCurrentProcessId(), &mine);
    if (Process32FirstW(snap, &p)) do {
        if (lstrcmpiW(p.szExeFile, L"explorer.exe")) continue;
        if (!ProcessIdToSessionId(p.th32ProcessID, &theirs) || theirs != mine) continue;
        count++;
        if (end) {
            HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, p.th32ProcessID);
            if (h) {
                TerminateProcess(h, 1);
                WaitForSingleObject(h, 5000);
                CloseHandle(h);
            }
        }
    } while (Process32NextW(snap, &p));
    CloseHandle(snap);
    return count;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR cmd, int show)
{
    WNDCLASSW wc = { 0 };
    wchar_t value[8];
    DWORD size = sizeof value;
    BOOL enabled;
    LONG status;
    HKEY key;
    HDC dc;

    SetProcessDPIAware();
    dc = GetDC(NULL);
    dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(NULL, dc);
    bodyFont = MakeFont(13, FW_SEMIBOLD, L"Segoe UI");
    headFont = MakeFont(18, FW_BOLD, L"Segoe UI");
    buttonFont = MakeFont(12, FW_BOLD, L"Segoe UI");

    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = L"ClassicMenuWindow";
    RegisterClassW(&wc);

    enabled = RegGetValueW(HKEY_CURRENT_USER, KEY, NULL, RRF_RT_REG_SZ, NULL,
                           value, &size) == ERROR_SUCCESS && value[0] == 0;

    if (!ShowDialog(NULL, TITLE, enabled
            ? L"WARNING: This changes the Windows registry.\nUse at your own risk.\n\n"
              L"The classic menu is already turned on.\n\n"
              L"Do you want to go back to the Windows 11 menu?"
            : L"WARNING: This changes the Windows registry.\nUse at your own risk.\n\n"
              L"Do you want to restore the classic right-click menu?",
            L"Yes", L"No", TRUE))
        return 0;

    if (enabled) {
        status = RegDeleteTreeW(HKEY_CURRENT_USER, ROOT);
    } else {
        status = RegCreateKeyExW(HKEY_CURRENT_USER, KEY, 0, NULL, 0, KEY_SET_VALUE,
                                 NULL, &key, NULL);
        if (status == ERROR_SUCCESS) {
            status = RegSetValueExW(key, NULL, 0, REG_SZ, (const BYTE *)L"", sizeof(wchar_t));
            RegCloseKey(key);
        }
    }
    if (status != ERROR_SUCCESS) {
        MessageBoxW(NULL, L"The registry could not be changed.", TITLE, MB_ICONERROR);
        return 1;
    }

    if (ShowDialog(NULL, TITLE,
            L"Done. Restart Windows Explorer now to apply the change?\n\n"
            L"Your taskbar WILL disappear briefly and  ALL open folder windows will close. "
            L"FINISH ALL file copies first.\n\nChoose NO to apply it at your next reboot.",
            L"Yes", L"No", TRUE)) {
        Explorers(TRUE);
        Sleep(3000);
        if (!Explorers(FALSE))
            ShellExecuteW(NULL, L"open", L"explorer.exe", NULL, NULL, SW_SHOWNORMAL);
    }
    return 0;
}
