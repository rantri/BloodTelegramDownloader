// Win32 presentation adapter. The Blood event loop owns the queue, including IDs
// and state changes. No Telegram operation or download runs in a window procedure.
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define UNICODE
#define _UNICODE
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#ifdef _MSC_VER
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

// The first seven button IDs map directly to btd_poll's result.
enum {
    ADD = 101, CANCEL_JOB, RETRY, SETUP, LOGIN, FORGET, EXIT_APP,
    BROWSE, LINK, FOLDER, REPLACE, QUEUE, DETAILS, STATUS,
    TITLE, POST_LABEL, FOLDER_LABEL, QUEUE_LABEL, TRAY_SHOW,
    TRAY_MESSAGE = WM_APP + 1
};
static const WCHAR caption[] = L"Blood Telegram Downloader";
static HWND window, list;
static HFONT normal, heading;
static UINT dpi, taskbar_created;
static int busy, action, tray_visible, com_initialized;
static void tray(int show);

static int px(int value) { return MulDiv(value, dpi, 96); }
static HWND control(int id) { return GetDlgItem(window, id); }

static WCHAR *wide(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    WCHAR *w = n > 0 ? malloc((size_t)n * sizeof(*w)) : NULL;
    if (w) MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}

// Read the entire value or fail. Never silently truncate a destination or secret.
static int read_text(HWND edit, unsigned char *out, size_t capacity) {
    int n = GetWindowTextLengthW(edit);
    if (!n) return 0;
    size_t bytes = (size_t)(n + 1) * sizeof(WCHAR);
    WCHAR *w = malloc(bytes);
    if (!w) return -1;
    int len = GetWindowTextW(edit, w, n + 1);
    int need = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, len, NULL, 0, NULL, NULL);
    int result = -1;
    if (need > 0 && (size_t)need <= capacity &&
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, len, (char *)out, need, NULL, NULL))
        result = need;
    SecureZeroMemory(w, bytes);
    free(w);
    return result;
}

int btd_input(int field, unsigned char *out, size_t capacity) {
    return read_text(control(field ? FOLDER : LINK), out, capacity);
}

int btd_replace(void) { return IsDlgButtonChecked(window, REPLACE) == BST_CHECKED; }

void btd_notice(const char *message) {
    WCHAR *text = wide(message);
    if (text) SetWindowTextW(control(STATUS), text);
    free(text);
}

static void refresh_selected(void);

// 0 idle, 1 queue active (additional jobs welcome), 2 account dialog.
void btd_busy(int active) {
    if (active == busy) return;
    busy = active;
    EnableWindow(control(ADD), busy != 2);
    refresh_selected();
    for (int id = SETUP; id <= FORGET; ++id) EnableWindow(control(id), !busy);
}

static HWND child(HWND parent, int id, const WCHAR *type, const WCHAR *text, DWORD style) {
    DWORD edge = (!wcscmp(type, WC_EDITW) || !wcscmp(type, WC_LISTVIEWW)) ? WS_EX_CLIENTEDGE : 0;
    HWND h = CreateWindowExW(edge, type, text, WS_CHILD | WS_VISIBLE | style,
        0, 0, 0, 0, parent, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(h, WM_SETFONT, (WPARAM)(id == TITLE ? heading : normal), TRUE);
    return h;
}

static void place(HWND parent, int id, int x, int y, int width, int height) {
    MoveWindow(GetDlgItem(parent, id), px(x), px(y), px(width), px(height), TRUE);
}

static void scale(UINT value) {
    HFONT old_normal = normal, old_heading = heading;
    dpi = value;
    normal = CreateFontW(-px(15), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    heading = CreateFontW(-px(25), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    if (window) {
        for (int id = ADD; id <= QUEUE_LABEL; ++id)
            SendMessageW(control(id), WM_SETFONT, (WPARAM)(id == TITLE ? heading : normal), TRUE);
    }
    DeleteObject(old_normal);
    DeleteObject(old_heading);
}

static void layout(void) {
    RECT r;
    GetClientRect(window, &r);
    int right = MulDiv(r.right, 96, dpi) - 22;
    int bottom = MulDiv(r.bottom, 96, dpi) - 16;
    place(window, TITLE, 22, 16, right - 432, 37);
    place(window, SETUP, right - 400, 18, 137, 32);
    place(window, LOGIN, right - 255, 18, 86, 32);
    place(window, FORGET, right - 161, 18, 161, 32);
    place(window, POST_LABEL, 22, 66, 150, 22);
    place(window, LINK, 22, 90, right - 22, 29);
    place(window, FOLDER_LABEL, 22, 130, 200, 22);
    place(window, FOLDER, 22, 154, right - 136, 29);
    place(window, BROWSE, right - 106, 152, 106, 33);
    place(window, REPLACE, 22, 201, right - 210, 25);
    place(window, ADD, right - 163, 194, 163, 38);
    place(window, QUEUE_LABEL, 22, 254, right - 330, 22);
    place(window, CANCEL_JOB, right - 288, 247, 146, 32);
    place(window, RETRY, right - 134, 247, 134, 32);
    place(window, QUEUE, 22, 288, right - 22, bottom - 430);
    place(window, DETAILS, 22, bottom - 133, right - 22, 80);
    place(window, STATUS, 22, bottom - 40, right - 130, 40);
    place(window, EXIT_APP, right - 90, bottom - 37, 90, 32);
    int available = right - 50;
    int widths[] = {32, 15, 24, 29};
    for (int i = 0; i < 4; ++i) ListView_SetColumnWidth(list, i, px(available * widths[i] / 100));
}

// The list control can abbreviate long cell values. Keep full details on the row
// so the user can always inspect or copy the original link, output path and error.
typedef struct {
    int id;
    int retry, cancel;
    WCHAR *details;
} Row;

static Row *item(int index) {
    LVITEMW it = { .mask = LVIF_PARAM, .iItem = index };
    if (index < 0 || !ListView_GetItem(list, &it)) return NULL;
    return (Row *)it.lParam;
}

static Row *selected(void) { return item(ListView_GetNextItem(list, -1, LVNI_SELECTED)); }

int btd_selected(void) {
    Row *row = selected();
    return row ? row->id : 0;
}

static void refresh_selected(void) {
    Row *row = selected();
    EnableWindow(control(CANCEL_JOB), row && row->cancel);
    EnableWindow(control(RETRY), busy != 2 && row && row->retry);
    SetWindowTextW(control(DETAILS), row ? row->details : L"");
}

void btd_row(int id, const char *link, const char *path, const char *status, const char *progress) {
    if (id < 1) return;
    WCHAR *url = wide(link), *dest = wide(path), *state = wide(status), *amount = wide(progress);
    if (!url || !dest || !state || !amount) goto done;
    size_t n = wcslen(url) + wcslen(dest) + wcslen(state) + 8;
    WCHAR *details = malloc(n * sizeof(WCHAR));
    if (!details) goto done;
    swprintf(details, n, L"%ls\r\n%ls\r\n%ls", url, dest, state);

    int index = id - 1;
    Row *row = item(index);
    int added = !row;
    if (added) {
        row = calloc(1, sizeof(Row));
        if (!row) { free(details); goto done; }
        row->id = id;
        LVITEMW it = { .mask = LVIF_PARAM, .iItem = index, .lParam = (LPARAM)row };
        index = ListView_InsertItem(list, &it);
        if (index < 0) { free(row); free(details); goto done; }
    }
    int changed = !row->details || wcscmp(row->details, details);
    free(row->details);
    row->details = details;
    row->retry = !wcsncmp(state, L"Failed", 6) || !wcsncmp(state, L"Cancelled", 9);
    row->cancel = !row->retry && wcsncmp(state, L"Complete", 8) && wcsncmp(state, L"Cancelling", 10);
    if (changed) {
        WCHAR *name = wcsrchr(dest, L'\\');
        if (!name) name = wcsrchr(dest, L'/');
        int has_file = !wcsncmp(state, L"Downloading", 11) || !wcsncmp(state, L"Saving", 6)
            || !wcsncmp(state, L"Complete", 8);
        ListView_SetItemText(list, index, 0, has_file && name && name[1] ? name + 1 : url);
        ListView_SetItemText(list, index, 1, state);
        ListView_SetItemText(list, index, 3, dest);
        if (added) {
            ListView_SetItemState(list, index, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            ListView_EnsureVisible(list, index, FALSE);
            // A retry may be added while a different post is in the edit box.
            int len = GetWindowTextLengthW(control(LINK));
            WCHAR *draft = malloc(((size_t)len + 1) * sizeof(WCHAR));
            if (draft && GetWindowTextW(control(LINK), draft, len + 1) && !wcscmp(draft, url)) {
                SetWindowTextW(control(LINK), L"");
                SetFocus(control(LINK));
            }
            free(draft);
        }
        if (row == selected()) refresh_selected();
    }
    ListView_SetItemText(list, index, 2, amount);
done:
    free(url);
    free(dest);
    free(state);
    free(amount);
}

static void choose_folder(void) {
    IFileOpenDialog *dialog;
    HRESULT hr = CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER,
        &IID_IFileOpenDialog, (void **)&dialog);
    if (FAILED(hr)) { btd_notice("Type the destination folder in the box."); return; }
    IFileOpenDialog_SetTitle(dialog, L"Choose the destination folder");
    IFileOpenDialog_SetOptions(dialog, FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR);
    IShellItem *result;
    if (SUCCEEDED(IFileOpenDialog_Show(dialog, window)) &&
        SUCCEEDED(IFileOpenDialog_GetResult(dialog, &result))) {
        WCHAR *path;
        if (SUCCEEDED(IShellItem_GetDisplayName(result, SIGDN_FILESYSPATH, &path))) {
            SetWindowTextW(control(FOLDER), path);
            CoTaskMemFree(path);
        }
        IShellItem_Release(result);
    }
    IFileOpenDialog_Release(dialog);
}

// An in-memory dialog template gives Tab, Enter, Escape, and modal focus handling
// without a resource file. Collect credentials directly into the caller's buffer.
typedef struct {
    WCHAR *label;
    int masked;
    unsigned char *out;
    size_t capacity;
} Prompt;

static INT_PTR CALLBACK prompt_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        Prompt *p = (Prompt *)lp;
        SetWindowLongPtrW(h, DWLP_USER, lp);
        SetWindowTextW(h, caption);
        child(h, 10, WC_STATICW, p->label, SS_NOPREFIX);
        HWND edit = child(h, 11, WC_EDITW, L"", WS_TABSTOP | ES_AUTOHSCROLL | (p->masked ? ES_PASSWORD : 0));
        child(h, IDOK, WC_BUTTONW, L"Continue", BS_DEFPUSHBUTTON | WS_TABSTOP);
        child(h, IDCANCEL, WC_BUTTONW, L"Cancel", WS_TABSTOP);
        place(h, 10, 18, 18, 408, 50);
        place(h, 11, 18, 72, 408, 30);
        place(h, IDOK, 213, 120, 105, 32);
        place(h, IDCANCEL, 326, 120, 100, 32);
        RECT r = {0, 0, px(444), px(170)}, owner;
        AdjustWindowRectExForDpi(&r, (DWORD)GetWindowLongPtrW(h, GWL_STYLE), FALSE,
            (DWORD)GetWindowLongPtrW(h, GWL_EXSTYLE), dpi);
        GetWindowRect(window, &owner);
        int width = r.right - r.left, height = r.bottom - r.top;
        SetWindowPos(h, NULL, (owner.left + owner.right - width) / 2,
            (owner.top + owner.bottom - height) / 2, width, height, SWP_NOZORDER);
        SetFocus(edit);
        return FALSE;
    }
    if (msg == WM_COMMAND && (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL)) {
        Prompt *p = (Prompt *)GetWindowLongPtrW(h, DWLP_USER);
        HWND edit = GetDlgItem(h, 11);
        int len = LOWORD(wp) == IDOK ? read_text(edit, p->out, p->capacity) : -1;
        if (len < 0 && LOWORD(wp) == IDOK) {
            MessageBoxW(h, L"That value is too long or invalid.", caption, MB_OK | MB_ICONWARNING);
            return TRUE;
        }
        SetWindowTextW(edit, L"");
        SendMessageW(edit, EM_EMPTYUNDOBUFFER, 0, 0);
        EndDialog(h, len);
        return TRUE;
    }
    return FALSE;
}

int btd_prompt(const char *label, int masked, unsigned char *out, size_t capacity) {
    if (tray_visible || IsIconic(window)) {
        tray(0);
        ShowWindow(window, SW_RESTORE);
    }
    struct {
        DLGTEMPLATE dialog;
        WORD menu, class_id, title;
    } template = { .dialog = { .style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME } };
    Prompt prompt = { wide(label), masked, out, capacity };
    if (!prompt.label) return -1;
    int n = (int)DialogBoxIndirectParamW(GetModuleHandleW(NULL), &template.dialog, window, prompt_proc, (LPARAM)&prompt);
    free(prompt.label);
    return n;
}

static void tray(int show) {
    NOTIFYICONDATAW icon = { .cbSize = sizeof(icon), .hWnd = window, .uID = 1 };
    if (show) {
        icon.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_INFO;
        icon.hIcon = LoadIconW(NULL, IDI_APPLICATION);
        icon.uCallbackMessage = TRAY_MESSAGE;
        wcscpy(icon.szTip, caption);
        wcscpy(icon.szInfoTitle, caption);
        wcscpy(icon.szInfo, L"Downloads are still running. Double-click the tray icon to restore the window.");
        if (Shell_NotifyIconW(NIM_ADD, &icon)) {
            tray_visible = 1;
            ShowWindow(window, SW_HIDE);
        } else {
            ShowWindow(window, SW_MINIMIZE);
        }
    } else if (tray_visible) {
        Shell_NotifyIconW(NIM_DELETE, &icon);
        tray_visible = 0;
    }
}

static void tray_click(LPARAM message) {
    int cmd = 0;
    if (message == WM_LBUTTONDBLCLK) cmd = TRAY_SHOW;
    if (message == WM_RBUTTONUP) {
        HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING, TRAY_SHOW, L"Show");
        AppendMenuW(menu, MF_STRING, EXIT_APP, L"Exit");
        POINT p;
        GetCursorPos(&p);
        SetForegroundWindow(window);
        cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, window, NULL);
        PostMessageW(window, WM_NULL, 0, 0);
        DestroyMenu(menu);
    }
    if (cmd == EXIT_APP) action = EXIT_APP;
    if (cmd == TRAY_SHOW) {
        tray(0);
        ShowWindow(window, SW_RESTORE);
        SetForegroundWindow(window);
    }
}

static LRESULT CALLBACK window_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == taskbar_created && tray_visible) {
        tray_visible = 0;
        tray(1);
        return 0;
    }
    switch (msg) {
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize = (POINT){px(790), px(590)};
        return 0;
    case WM_DPICHANGED: {
        RECT *r = (RECT *)lp;
        scale(HIWORD(wp));
        SetWindowPos(h, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER);
        return 0;
    }
    case WM_SIZE:
        if (list && wp != SIZE_MINIMIZED) layout();
        return 0;
    case WM_COMMAND: {
        if (HIWORD(wp) != BN_CLICKED) break;
        int id = LOWORD(wp);
        if (id == BROWSE) choose_folder();
        if (id == FORGET && MessageBoxW(h, L"Remove the saved account and local session?\n\n"
            L"Your videos will stay in their destination folders.", L"Forget local account",
            MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return 0;
        if (id >= ADD && id <= EXIT_APP) action = id;
        return 0;
    }
    case WM_NOTIFY:
        if (((NMHDR *)lp)->hwndFrom == list) {
            NMLISTVIEW *n = (NMLISTVIEW *)lp;
            if (n->hdr.code == LVN_ITEMCHANGED && ((n->uNewState ^ n->uOldState) & LVIS_SELECTED))
                refresh_selected();
            if (n->hdr.code == LVN_DELETEITEM && n->lParam) {
                Row *row = (Row *)n->lParam;
                free(row->details);
                free(row);
            }
        }
        break;
    case TRAY_MESSAGE:
        if (IsWindowEnabled(h)) tray_click(lp);
        return 0;
    case WM_CLOSE:
        if (busy == 1) tray(1);
        else action = EXIT_APP;
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

void btd_finish(void) {
    tray(0);
    if (window) DestroyWindow(window);
    window = list = NULL;
    DeleteObject(normal);
    DeleteObject(heading);
    normal = heading = NULL;
    if (com_initialized) CoUninitialize();
    busy = action = com_initialized = 0;
}

int btd_window(void) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    com_initialized = SUCCEEDED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));
    INITCOMMONCONTROLSEX init = { sizeof(init), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&init);
    scale(GetDpiForSystem());
    taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW cls = {
        .lpfnWndProc = window_proc, .hInstance = GetModuleHandleW(NULL),
        .hIcon = LoadIconW(NULL, IDI_APPLICATION), .hCursor = LoadCursorW(NULL, IDC_ARROW),
        .hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1), .lpszClassName = L"BloodTelegramDownloader"
    };
    if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) goto failed;
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int w = min(px(1030), work.right - work.left), h = min(px(730), work.bottom - work.top);
    window = CreateWindowExW(WS_EX_CONTROLPARENT, cls.lpszClassName, caption, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        (work.left + work.right - w) / 2, (work.top + work.bottom - h) / 2, w, h, NULL, NULL, cls.hInstance, NULL);
    if (!window) goto failed;
    child(window, TITLE, WC_STATICW, L"Video downloads", 0);
    child(window, SETUP, WC_BUTTONW, L"Set up &account", WS_TABSTOP);
    child(window, LOGIN, WC_BUTTONW, L"&Sign in", WS_TABSTOP);
    child(window, FORGET, WC_BUTTONW, L"&Forget local account", WS_TABSTOP);
    child(window, POST_LABEL, WC_STATICW, L"Telegram post &link", 0);
    child(window, LINK, WC_EDITW, L"", WS_TABSTOP | ES_AUTOHSCROLL);
    child(window, FOLDER_LABEL, WC_STATICW, L"Destination f&older", 0);
    child(window, FOLDER, WC_EDITW, L"", WS_TABSTOP | ES_AUTOHSCROLL);
    child(window, BROWSE, WC_BUTTONW, L"&Browse...", WS_TABSTOP);
    child(window, REPLACE, WC_BUTTONW, L"Replace an existing file after the download succeeds", WS_TABSTOP | BS_AUTOCHECKBOX);
    child(window, ADD, WC_BUTTONW, L"Add &download", WS_TABSTOP | BS_DEFPUSHBUTTON);
    child(window, QUEUE_LABEL, WC_STATICW, L"&Queue   /   Up to 3 downloads at once", 0);
    list = child(window, QUEUE, WC_LISTVIEWW, L"", WS_TABSTOP | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL | LVS_NOSORTHEADER);
    child(window, CANCEL_JOB, WC_BUTTONW, L"&Cancel selected", WS_TABSTOP);
    child(window, RETRY, WC_BUTTONW, L"&Retry selected", WS_TABSTOP);
    child(window, DETAILS, WC_EDITW, L"", WS_TABSTOP | ES_MULTILINE | ES_READONLY | WS_VSCROLL);
    child(window, STATUS, WC_STATICW, L"Get your API ID and hash at my.telegram.org/apps. Choose Set up account, then Sign in.", SS_NOPREFIX);
    child(window, EXIT_APP, WC_BUTTONW, L"E&xit", WS_TABSTOP);
    for (int id = ADD; id <= QUEUE_LABEL; ++id) if (!control(id)) goto failed;
    SendMessageW(control(LINK), EM_SETCUEBANNER, TRUE, (LPARAM)L"https://t.me/channel/42");
    SendMessageW(control(FOLDER), EM_SETCUEBANNER, TRUE, (LPARAM)L"Choose an existing folder");
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
    WCHAR *labels[] = { L"Video or post", L"Status", L"Progress", L"Destination" };
    for (int i = 0; i < 4; ++i) {
        LVCOLUMNW col = { .mask = LVCF_TEXT, .pszText = labels[i] };
        ListView_InsertColumn(list, i, &col);
    }
    refresh_selected();
    layout();
    DWORD pid;
    if (GetConsoleProcessList(&pid, 1) == 1 && pid == GetCurrentProcessId())
        ShowWindow(GetConsoleWindow(), SW_HIDE);
    ShowWindow(window, SW_SHOW);
    SetFocus(control(LINK));
    return 1;
failed:
    btd_finish();
    return 0;
}

int btd_poll(int active) {
    btd_busy(active);
    MSG msg;
    // Stop at one action, preserving the edit text and selected row until Blood
    // has consumed them. Bound the work so a stream of input cannot starve TDLib.
    for (int i = 0; i < 64 && !action && PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE); ++i) {
        if (msg.message == WM_QUIT) action = EXIT_APP;
        else if (busy != 2 && msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN &&
                 (msg.hwnd == control(LINK) || msg.hwnd == control(FOLDER))) action = ADD;
        else if (!IsDialogMessageW(window, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    int result = action ? action - 100 : 0;
    action = 0;
    return result;
}
