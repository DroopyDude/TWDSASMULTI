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
    {
        wchar_t o[MAX_PATH];
        HANDLE k = CreateFileW(pl_path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (k != INVALID_HANDLE_VALUE)
        {
            CloseHandle(k);
            _snwprintf(o, MAX_PATH - 1, L"%.*ls_LastGame.log", (int)wcslen(pl_path) - 4, pl_path);
            o[MAX_PATH - 1] = 0;
            MoveFileExW(pl_path, o, MOVEFILE_REPLACE_EXISTING);
        }
    }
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

static uint64_t pl_m0, pl_m1;
static volatile LONG pl_saved;

static int pl_mine(uint64_t a)
{
    return a >= pl_m0 && a < pl_m1;
}

static int pl_up(CONTEXT* c)
{
    DWORD64 b = 0, fr = 0;
    void* hd = NULL;
    if (IsBadReadPtr((void*)(uintptr_t)c->Rsp, 8))
        return 0;
    RUNTIME_FUNCTION* f = RtlLookupFunctionEntry(c->Rip, &b, NULL);
    if (f)
        RtlVirtualUnwind(0, b, c->Rip, f, c, &hd, &fr, NULL);
    else
    {
        c->Rip = *(uint64_t*)(uintptr_t)c->Rsp;
        c->Rsp += 8;
    }
    return c->Rip > 0x10000;
}

static void pl_trail(const CONTEXT* from, char* o, int size)
{
    CONTEXT c = *from;
    int k = 0;
    char w[130];
    o[0] = 0;
    for (int i = 0; i < 24 && k < size - 100; i++)
    {
        if (i && !pl_up(&c))
            break;
        pl_where(c.Rip, w);
        if (!w[0])
        {
            if (i)
                break;
            continue;
        }
        if (!_strnicmp(w, "KERNEL32", 8) || !_strnicmp(w, "ntdll", 5))
            break;
        k += snprintf(o + k, size - k, " %s",
                      !_strnicmp(w, "TWD-Win64-Shipping.exe", 22) ? w + 22
                      : !_strnicmp(w, "XINPUT1_3.dll", 13)        ? w + 9
                                                                  : w);
    }
}

static struct
{
    uint64_t f;
    LONG n;
} pl_cnt[32];

static void pl_tally(uint64_t f)
{
    for (int i = 0; i < 32; i++)
    {
        if (pl_cnt[i].f != f && pl_cnt[i].f)
            continue;
        pl_cnt[i].f = f;
        InterlockedIncrement(&pl_cnt[i].n);
        return;
    }
}

static int pl_save(EXCEPTION_POINTERS* e)
{
    static char none[96];
    if (!pl_m0 || e->ExceptionRecord->ExceptionCode != 0xC0000005)
        return 0;
    CONTEXT c = *e->ContextRecord;
    int i = 0;
    if (!pl_mine(c.Rip))
    {
        char w[130];
        pl_where(c.Rip, w);
        if (_strnicmp(w, "msvcrt", 6) && _strnicmp(w, "ucrtbase", 8))
            return 0;
        while (i++ < 4 && !pl_mine(c.Rip))
            if (!pl_up(&c))
                return 0;
        if (!pl_mine(c.Rip))
            return 0;
    }
    if (c.Rip >= (uint64_t)(uintptr_t)obj_live && c.Rip < (uint64_t)(uintptr_t)obj_live + 0x40)
    {
        pl_tally((uint64_t)(uintptr_t)obj_live);
        if (!pl_up(&c))
            return 0;
        c.Rax = 0;
        *e->ContextRecord = c;
        return 1;
    }
    LONG n = InterlockedIncrement(&pl_saved);
    if (n > 20000)
        return 0;
    DWORD64 b = 0;
    RUNTIME_FUNCTION* f = RtlLookupFunctionEntry(c.Rip, &b, NULL);
    if (!f)
        return 0;
    uint64_t at = b + f->BeginAddress;
    pl_tally(at);
    if (n <= 12)
    {
        char s[900];
        pl_trail(e->ContextRecord, s, sizeof s);
        plog("Skipped a problem at%s", s);
    }
    if (!pl_up(&c))
        return 0;
    c.Rax = at == (uint64_t)(uintptr_t)cb_name ? (uint64_t)(uintptr_t)none : 0;
    memset(&c.Xmm0, 0, sizeof c.Xmm0);
    none[0] = 0;
    *e->ContextRecord = c;
    return 1;
}

static LONG CALLBACK pl_crash(EXCEPTION_POINTERS* e)
{
    DWORD c = e->ExceptionRecord->ExceptionCode;
    if (pl_dead || (c != 0xC0000005 && c != 0xC000001D && c != 0xC0000094 && c != 0x4000 && c != 0x8000))
        return EXCEPTION_CONTINUE_SEARCH;
    if (pl_save(e))
        return EXCEPTION_CONTINUE_EXECUTION;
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
        char l[900];
        pl_trail(e->ContextRecord, l, sizeof l);
        plog("Stack:%s", l);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void pl_tick(uint8_t* self)
{
    if (!pl_facts)
    {
        pl_facts = 1;
        {
            HMODULE m = NULL;
            if (GetModuleHandleExA(6, (LPCSTR)(uintptr_t)pl_crash, &m) && m)
            {
                IMAGE_NT_HEADERS* h = (IMAGE_NT_HEADERS*)((uint8_t*)m + ((IMAGE_DOS_HEADER*)m)->e_lfanew);
                pl_m0 = (uint64_t)(uintptr_t)m;
                pl_m1 = pl_m0 + h->OptionalHeader.SizeOfImage;
            }
        }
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
        plog(mp && !(g_trial && !g_solo && !g_hosting && !g_client) ? "Multiplayer" : "Singleplayer");
    }
    plog("Loaded %s", m);
}

static double pl_net, pl_nett, pt_s[12];
static LARGE_INTEGER pt_l;
static int pt_n;
static void gw_text(char* out, size_t cap);
static void xt_text(char* b, size_t cap);

static void pl_at(int i)
{
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    if (i >= 0)
        pt_s[i] += (double)(q.QuadPart - pt_l.QuadPart);
    else
        pt_n++;
    pt_l = q;
}

static int cx_ln, cx_n;
static uint8_t* gu_pawn(void);

typedef struct
{
    DWORD cb, faults;
    size_t peak, ws, a, b, c, d, commit, peak2;
} PlMem;

static int cd_read(void);
static double cd_use, cd_max;

static void mem_say(void)
{
    static BOOL(WINAPI * f)(HANDLE, PlMem*, DWORD);
    static int tried;
    if (!tried)
    {
        tried = 1;
        f = (BOOL(WINAPI*)(HANDLE, PlMem*, DWORD))(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetProcessMemoryInfo");
    }
    MEMORYSTATUSEX m;
    m.dwLength = sizeof m;
    if (!GlobalMemoryStatusEx(&m))
        return;
    PlMem p;
    memset(&p, 0, sizeof p);
    p.cb = sizeof p;
    if (!f || !f(GetCurrentProcess(), &p, sizeof p))
        return;
    char g[90] = "";
    if (cd_read())
        snprintf(g, sizeof g, ". Graphics card: %.1f of %.1f GB used", cd_use, cd_max);
    plog("Memory: the game uses %.1f GB, %.1f of %.1f GB are free on this PC%s", p.commit / 1073741824., m.ullAvailPhys / 1073741824.,
         m.ullTotalPhys / 1073741824., g);
}

static void pl_sum(void)
{
    static DWORD t;
    DWORD n = GetTickCount();
    if (n - t < 60000)
        return;
    double m = (n - t) / 60000.;
    int first = !t;
    t = n;
    LONG all = 0;
    int b = -1;
    LONG v[32];
    for (int i = 0; i < 32; i++)
    {
        v[i] = InterlockedExchange(&pl_cnt[i].n, 0);
        all += v[i];
        if (v[i] && (b < 0 || v[i] > v[b]))
            b = i;
    }
    if (first || b < 0 || all / m < 60)
        return;
    char w[130];
    pl_where(pl_cnt[b].f, w);
    char* e = strrchr(w, '+');
    plog("Skipped %.0f small problems a minute, most of them at mod%s", all / m, e ? e : "");
}

static double cpu_ghz(void)
{
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    double best = 0;
    for (int r = 0; r < 3; r++)
    {
        uint64_t x = 3;
        QueryPerformanceCounter(&a);
        for (int i = 0; i < 40000; i++)
            __asm__ volatile("imulq %0, %0" : "+r"(x));
        QueryPerformanceCounter(&b);
        double s = (double)(b.QuadPart - a.QuadPart) / f.QuadPart, g = s > 0 ? 120000. / s / 1e9 : 0;
        if (g > best)
            best = g;
    }
    return best;
}

static void pl_pace(double fps, double top, double mod)
{
    static DWORD t;
    static int said;
    DWORD n = GetTickCount();
    double send = fps > 0 ? pl_net / (fps * 10) : 0;
    pl_net = pl_nett = 0;
    int pw = 0;
    for (int i = 1; i < 12; i++)
        if (pt_s[i] > pt_s[pw])
            pw = i;
    LARGE_INTEGER pf;
    QueryPerformanceFrequency(&pf);
    char tops[90] = "";
    {
        double k = pt_n ? 1000. / pf.QuadPart / pt_n : 0;
        double v[12];
        memcpy(v, pt_s, sizeof v);
        int c = 0;
        for (int r = 0; r < 4; r++)
        {
            int b = 0;
            for (int i = 1; i < 12; i++)
                if (v[i] > v[b])
                    b = i;
            c += snprintf(tops + c, sizeof tops - c, "%s%d (%.2f ms)", r ? ", " : "", b + 1, v[b] * k);
            v[b] = -1;
        }
    };
    char xs[140];
    xt_text(xs, sizeof xs);
    memset(pt_s, 0, sizeof pt_s);
    pt_n = 0;
    pl_sum();
    if (!pl_ses || top > 1500)
        return;
    {
        uint8_t* sm = gu_pawn();
        uint8_t* sl[8];
        slw_look(mod > 3 && fps > 19 ? 19 : fps, sm && cb_names ? cb_players(sm, sl) : 0);
    }
    if (fps < 50)
    {
        if (!said || n - t > 60000 || (fps < 20 && said < 2))
        {
            t = n;
            said = fps < 20 ? 2 : 1;
            uint8_t* me = gu_pawn();
            uint8_t* l[8];
            int k = me && cb_names ? cb_players(me, l) : 0;
            plog("Low frame rate, %.0f fps. The mod takes %.1f ms and sending to players %.1f ms of every frame, %d players, %d things "
                 "loaded, %d kinds, %d searches",
                 fps, mod, send, k, *(int32_t*)(g_base + 0x69D50A4), cx_n, cx_ln);
            char gt[420];
            gw_text(gt, sizeof gt);
            plog("The busiest parts of the mod are %s%s%s", tops, gt[0] ? ". Since the map loaded: " : "", gt);
            plog("Inside part 5 the busiest jobs are %s", xs);
            plog("The processor runs at about %.1f GHz right now", cpu_ghz());
            mem_say();
        }
    }
    {
        static DWORD ct;
        static int cs;
        if (cs != pl_ses)
        {
            cs = pl_ses;
            ct = n;
        }
        if (n - ct > 600000)
        {
            ct = n;
            uint8_t* me = gu_pawn();
            uint8_t* l[8];
            int k = me && cb_names ? cb_players(me, l) : 0;
            char gt[420];
            gw_text(gt, sizeof gt);
            if (k)
                plog("%.0f fps with %d %s, the mod takes %.1f ms of every frame, %d things loaded%s%s", fps, k,
                     k == 1 ? "player" : "players", mod, *(int32_t*)(g_base + 0x69D50A4), gt[0] ? ". Since the map loaded: " : "", gt);
            if (k)
                mem_say();
        }
    }
    if (fps >= 50 && said && fps > 60)
    {
        said = 0;
        plog("Frame rate is back to %.0f fps", fps);
    }
}
