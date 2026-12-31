// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#include <winhttp.h>
#define UP_HOST L"github.com"
#define UP_FILE L"/DroopyDude/TWDSASMULTI/releases/download/Latest/version.txt"
#define UP_PAGE L"https://github.com/DroopyDude/TWDSASMULTI/releases/tag/Latest"
static char g_up_new[24];
static HHOOK up_hk;
static int up_setup;

static int up_num(const char* s, int v[3])
{
    v[0] = v[1] = v[2] = 0;
    int k = 0, d = 0;
    for (; *s && k < 3; s++)
    {
        if (*s >= '0' && *s <= '9' && d < 5)
        {
            v[k] = v[k] * 10 + (*s - '0');
            d++;
        }
        else if (*s == '.' && d)
        {
            k++;
            d = 0;
        }
        else
            return 0;
    }
    return d && k == 2;
}

static int up_newer(const char* a, const char* b)
{
    int x[3], y[3];
    if (!up_num(a, x) || !up_num(b, y))
        return 0;
    for (int i = 0; i < 3; i++)
        if (x[i] != y[i])
            return x[i] > y[i];
    return 0;
}

static int up_ask_web(char* out, int n)
{
    int got = 0;
    HINTERNET s = WinHttpOpen(L"TWDSASMULTI", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0);
    if (!s)
        return 0;
    WinHttpSetTimeouts(s, 5000, 5000, 5000, 5000);
    HINTERNET c = WinHttpConnect(s, UP_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", UP_FILE, NULL, NULL, NULL, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH) : NULL;
    DWORD st = 0, l = 4;
    if (r && WinHttpSendRequest(r, NULL, 0, NULL, 0, 0, 0) && WinHttpReceiveResponse(r, NULL) &&
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &st, &l, NULL) && st == 200)
    {
        DWORD k;
        while (got < n - 1 && WinHttpReadData(r, out + got, (DWORD)(n - 1 - got), &k) && k)
            got += (int)k;
    }
    out[got] = 0;
    if (r)
        WinHttpCloseHandle(r);
    if (c)
        WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return got;
}

static LRESULT CALLBACK up_names(int code, WPARAM w, LPARAM l)
{
    if (code == HCBT_ACTIVATE)
    {
        SetDlgItemTextW((HWND)w, IDYES, up_setup ? L"Update" : L"Open GitHub");
        SetDlgItemTextW((HWND)w, IDNO, L"Skip");
    }
    return CallNextHookEx(up_hk, code, w, l);
}

static DWORD WINAPI up_main(LPVOID a)
{
    char t[256];
    if (!up_ask_web(t, sizeof t))
        return 0;
    char v[24] = "";
    if (sscanf(t, "%23s", v) != 1 || !up_newer(v, TWDMP_VERSION))
        return 0;
    plog("Version %s of the mod is out", v);
    wchar_t e[MAX_PATH], p[MAX_PATH + 32];
    if (!GetModuleFileNameW(NULL, e, MAX_PATH))
        return 0;
    for (int i = 0; i < 4; i++)
    {
        wchar_t* s = wcsrchr(e, L'\\');
        if (!s)
            return 0;
        *s = 0;
    }
    _snwprintf(p, MAX_PATH + 32, L"%ls\\TWDSASMULTI\\Setup.exe", e);
    up_setup = GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
    strcpy(g_up_new, v);
    wchar_t m[400];
    _snwprintf(m, 400,
               up_setup ? L"TWDSASMULTI v%hs is out. You have v%hs.\n\nUpdate closes the game and opens Setup. Your saves are kept."
                        : L"TWDSASMULTI v%hs is out. You have v%hs.\n\nOpen GitHub to download the newest files. Your saves are kept.",
               v, TWDMP_VERSION);
    up_hk = SetWindowsHookExW(WH_CBT, up_names, NULL, GetCurrentThreadId());
    int r = MessageBoxW(NULL, m, L"TWDSASMULTI", MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST);
    if (up_hk)
        UnhookWindowsHookEx(up_hk);
    if (r != IDYES)
        return 0;
    if (!up_setup)
    {
        ShellExecuteW(NULL, L"open", UP_PAGE, NULL, NULL, SW_SHOWNORMAL);
        return 0;
    }
    if ((INT_PTR)ShellExecuteW(NULL, L"runas", p, L"/update", NULL, SW_SHOWNORMAL) > 32)
    {
        plog("Closing the game to update the mod");
        HWND h = NULL;
        while ((h = FindWindowExW(NULL, h, L"UnrealWindow", NULL)))
        {
            DWORD pid = 0;
            GetWindowThreadProcessId(h, &pid);
            if (pid == GetCurrentProcessId())
                PostMessageW(h, WM_CLOSE, 0, 0);
        }
    }
    return 0;
}

static void up_start(void)
{
    HANDLE t = CreateThread(NULL, 0, up_main, NULL, 0, NULL);
    if (t)
        CloseHandle(t);
}
