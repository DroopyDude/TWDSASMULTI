// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static wchar_t pl_path[MAX_PATH];
static int pl_ses, pl_facts, pl_dead;
static char pl_pc[300];
static LONG pl_size;

static void plog(const char* fmt, ...)
{
    char b[900];
    SYSTEMTIME t;
    GetLocalTime(&t);
    int k = snprintf(b, 32, "%02d:%02d:%02d  ", t.wHour, t.wMinute, t.wSecond);
    va_list a;
    va_start(a, fmt);
    vsnprintf(b + k, sizeof b - k - 2, fmt, a);
    va_end(a);
    if (!g_plf || pl_size > 4000000)
        return;
    k = (int)strlen(b);
    b[k++] = '\r';
    b[k++] = '\n';
    DWORD w;
    WriteFile(g_plf, b, (DWORD)k, &w, NULL);
    InterlockedExchangeAdd(&pl_size, k);
}

static void pl_text(const char* s)
{
    DWORD w;
    if (g_plf)
        WriteFile(g_plf, s, (DWORD)strlen(s), &w, NULL);
}

static void pl_top(void)
{
    char b[400];
    SYSTEMTIME t;
    GetLocalTime(&t);
    snprintf(b, sizeof b, "TWDSASMULTI Mod by Droopy, version " TWDMP_VERSION "\r\n%02d/%02d/%d %02d:%02d\r\n%s\r\n", t.wDay, t.wMonth,
             t.wYear, t.wHour, t.wMinute, pl_pc);
    pl_text(b);
}

static void pl_open(void)
{
    if (g_plf)
        return;
    wchar_t p[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, p, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return;
    for (int i = 0; i < 4; i++)
    {
        wchar_t* s = wcsrchr(p, L'\\');
        if (!s)
            return;
        *s = 0;
    }
    _snwprintf(pl_path, MAX_PATH - 1, L"%ls\\TWDSASMULTI", p);
    CreateDirectoryW(pl_path, NULL);
    wcsncat(pl_path, L"\\TWDSASMULTI.log", MAX_PATH - 1 - wcslen(pl_path));
    HANDLE h = CreateFileW(pl_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE && GetLastError() != ERROR_SHARING_VIOLATION && GetEnvironmentVariableW(L"LOCALAPPDATA", p, MAX_PATH))
    {
        _snwprintf(pl_path, MAX_PATH - 1, L"%ls\\TWD", p);
        CreateDirectoryW(pl_path, NULL);
        wcsncat(pl_path, L"\\TWDSASMULTI.log", MAX_PATH - 1 - wcslen(pl_path));
        h = CreateFileW(pl_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    }
    if (h == INVALID_HANDLE_VALUE)
        return;
    g_plf = h;
    pl_top();
    plog("Game started");
}

static void md_names(void);

static void pl_new(int kind)
{
    if (pl_ses == kind)
        return;
    pl_ses = kind;
    if (!kind)
    {
        plog("Back at the main menu");
        return;
    }
    if (g_plf)
    {
        SetFilePointer(g_plf, 0, NULL, FILE_BEGIN);
        SetEndOfFile(g_plf);
        pl_size = 0;
        pl_top();
        md_names();
    }
}

static void pl_where(uint64_t a, char* o)
{
    HMODULE m = NULL;
    char p[MAX_PATH] = "";
    if (a && GetModuleHandleExA(6, (LPCSTR)(uintptr_t)a, &m) && m)
    {
        GetModuleFileNameA(m, p, MAX_PATH);
        char* s = strrchr(p, '\\');
        snprintf(o, 120, "%.60s+%llX", s ? s + 1 : p, (unsigned long long)(a - (uint64_t)(uintptr_t)m));
    }
    else
        o[0] = 0;
}

static LONG CALLBACK pl_crash(EXCEPTION_POINTERS* e)
{
    DWORD c = e->ExceptionRecord->ExceptionCode;
    if (pl_dead || (c != 0xC0000005 && c != 0xC000001D && c != 0xC0000094 && c != 0x4000 && c != 0x8000))
        return EXCEPTION_CONTINUE_SEARCH;
    char w[130], f[130] = "";
    uint64_t ip = e->ContextRecord->Rip, sp = e->ContextRecord->Rsp;
    pl_where(ip, w);
    if (!w[0] && c == 0xC0000005 && ip < 0x10000 && sp)
        pl_where(*(uint64_t*)(uintptr_t)sp, f);
    if (c >= 0xC0000000 && strncmp(w, "TWD-Win64", 9) && _strnicmp(w, "XINPUT1_3", 9) && strncmp(w, "PhysX", 5) &&
        strncmp(w, "EOSSDK", 6) && !f[0])
        return EXCEPTION_CONTINUE_SEARCH;
    pl_dead = 1;
    if (c == 0x4000)
        plog("The game stopped because of a fatal error");
    else if (c == 0x8000)
        plog("The game stopped because the graphics driver crashed");
    else if (f[0])
        plog("The game crashed, bad call from %s", f);
    else
        plog("The game crashed at %s (%s, address %llX)", w,
             c == 0xC0000005   ? "access violation"
             : c == 0xC0000094 ? "divide by zero"
                               : "illegal instruction",
             (unsigned long long)(e->ExceptionRecord->NumberParameters > 1 ? e->ExceptionRecord->ExceptionInformation[1] : 0));
    if (c == 0xC0000005)
    {
        char l[700];
        int k = 0;
        l[0] = 0;
        for (int i = 0, g = 0; i < 400 && g < 12; i++)
        {
            uint64_t v = ((uint64_t*)(uintptr_t)sp)[i];
            if (v < (uint64_t)(uintptr_t)g_base + 0x1000 || v > (uint64_t)(uintptr_t)g_base + 0x5100000)
                continue;
            g++;
            k += snprintf(l + k, sizeof l - k, " %llX", (unsigned long long)(v - (uint64_t)(uintptr_t)g_base));
        }
        plog("Stack:%s", l);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void pl_tick(uint8_t* self)
{
    if (!pl_facts)
    {
        pl_facts = 1;
        AddVectoredExceptionHandler(1, pl_crash);
        DISPLAY_DEVICEA d;
        memset(&d, 0, sizeof d);
        d.cb = sizeof d;
        char g[130] = "unknown graphics card", c[80] = "unknown processor";
        for (DWORD i = 0; EnumDisplayDevicesA(NULL, i, &d, 0); i++)
            if (d.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE)
            {
                snprintf(g, sizeof g, "%s", d.DeviceString);
                break;
            }
        HKEY k;
        DWORD n = sizeof c, bn = 32;
        char b[32] = "?";
        if (!RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &k))
        {
            RegQueryValueExA(k, "ProcessorNameString", NULL, NULL, (BYTE*)c, &n);
            RegCloseKey(k);
        }
        if (!RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_READ, &k))
        {
            RegQueryValueExA(k, "CurrentBuildNumber", NULL, NULL, (BYTE*)b, &bn);
            RegCloseKey(k);
        }
        c[79] = 0;
        b[31] = 0;
        for (int i = (int)strlen(c); i > 0 && c[i - 1] == ' '; i--)
            c[i - 1] = 0;
        MEMORYSTATUSEX m;
        m.dwLength = sizeof m;
        GlobalMemoryStatusEx(&m);
        wchar_t e[MAX_PATH];
        GetModuleFileNameW(NULL, e, MAX_PATH);
        snprintf(pl_pc, sizeof pl_pc, "%s version, Windows build %s\r\n%s, %s, %llu GB of memory\r\n",
                 wcsstr(e, L"steamapps") ? "Steam" : "Meta", b, c, g, (unsigned long long)((m.ullTotalPhys + (1ull << 29)) >> 30));
        pl_text(pl_pc);
    }
    static uint8_t* w;
    static char was[80];
    uint8_t* n = actor_world(self);
    if (!n || n == w || !cb_names)
        return;
    char m[80];
    cb_name(n, m);
    if (!m[0])
        return;
    w = n;
    int menu = strstr(m, "FrontEnd") != NULL;
    if (strstr(m, "Startup"))
        return;
    if (menu)
    {
        if (pl_ses)
            pl_new(0);
        else if (strcmp(was, m))
            plog("Main menu loaded");
        snprintf(was, 80, "%s", m);
        return;
    }
    snprintf(was, 80, "%s", m);
    if (!pl_ses)
    {
        int mp = g_solo || g_hosting || g_client || g_trial;
        pl_new(mp ? 1 : 2);
        plog(mp ? "Multiplayer" : "Singleplayer");
    }
    plog("Loaded %s", m);
}

static void pl_pace(double fps, double top)
{
    static DWORD t;
    static int said;
    DWORD n = GetTickCount();
    if (!pl_ses || top > 1500)
        return;
    if (fps < 50)
    {
        if (!said || n - t > 60000)
        {
            t = n;
            said = 1;
            plog("Low frame rate, %.0f fps", fps);
        }
    }
    else if (said && fps > 60)
    {
        said = 0;
        plog("Frame rate is back to %.0f fps", fps);
    }
}
