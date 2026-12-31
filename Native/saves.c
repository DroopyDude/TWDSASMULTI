// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void ss_path(int n, wchar_t* p);
#define HIST_MAX 7

typedef struct
{
    wchar_t dir[64];
    char label[96];
    float secs;
} hist_t;

static hist_t g_hist[HIST_MAX];
static int g_hist_n, g_hist_slot;
static CRITICAL_SECTION g_hist_cs;

static const uint8_t* sv_prop(const uint8_t* d, size_t n, const char* name, const char* type)
{
    size_t nl = strlen(name) + 1, tl = strlen(type) + 1;
    for (size_t i = 4; i + nl + tl + 32 < n; i++)
    {
        if (d[i] != (uint8_t)name[0] || memcmp(d + i, name, nl) || *(const int32_t*)(d + i - 4) != (int32_t)nl)
            continue;
        size_t j = i + nl;
        if (*(const int32_t*)(d + j) != (int32_t)tl || memcmp(d + j + 4, type, tl))
            continue;
        j += 4 + tl + 8;
        if (!strcmp(type, "EnumProperty"))
        {
            int32_t m = *(const int32_t*)(d + j);
            if (m < 0 || m > 200 || j + 4 + m + 5 > n)
                return NULL;
            j += 4 + m;
        }
        return j + 1 + 8 < n ? d + j + 1 : NULL;
    }
    return NULL;
}

static void sv_text(const uint8_t* p, const uint8_t* end, char* out, size_t n)
{
    out[0] = 0;
    if (!p)
        return;
    int32_t m = *(const int32_t*)p;
    if (m < 1 || m > 120 || p + 4 + m > end)
        return;
    snprintf(out, n, "%.*s", (int)m - 1, (const char*)p + 4);
}

static void map_label(const char* m, char* out, size_t n)
{
    static const char* t[][2] = {{"hub", "The Resting Place"},  {"hotel", "Hotel E'Claire"},  {"approach", "The Tower"},
                                 {"tower", "The Tower"},        {"duplex", "Bastion"},        {"school", "Rampart"},
                                 {"oldtown", "Old Town"},       {"mansion", "The Shallows"},  {"industrial1", "Bywater"},
                                 {"industrial2", "The Ward"},   {"mvp", "Memorial Lane"},     {"bougie", "Via Carolla"},
                                 {"bourbon", "Bourbon Street"}, {"prologue", "Henri's Camp"}, {"tutorial", "Tutorial"}};
    if (!m[0])
    {
        snprintf(out, n, "Tutorial");
        return;
    }
    char l[128];
    size_t k = 0;
    for (; m[k] && k < 127; k++)
        l[k] = (char)tolower((unsigned char)m[k]);
    l[k] = 0;
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++)
        if (strstr(l, t[i][0]))
        {
            snprintf(out, n, "%s", t[i][1]);
            return;
        }
    if (!strncmp(m, "Map_Master_", 11))
        m += 11;
    snprintf(out, n, "%s", m);
    for (char* q = out; *q; q++)
        if (*q == '_' || *q == ';' || *q == ',')
            *q = ' ';
}

static int sv_label(const wchar_t* path, char* out, size_t n, float* secs)
{
    size_t k = 0;
    uint8_t* d = read_all(path, &k);
    if (!d)
        return 0;
    if (k < 64 || memcmp(d, "GVAS", 4))
    {
        free(d);
        return 0;
    }
    const uint8_t *e = d + k, *p;
    int day = (p = sv_prop(d, k, "CurrentDay", "IntProperty")) ? *(const int32_t*)p : 1;
    float s = (p = sv_prop(d, k, "TimeInSecondsPlayed", "FloatProperty")) ? *(const float*)p : 0;
    char map[128], dif[128], loc[64];
    sv_text(sv_prop(d, k, "CurrentMapName", "NameProperty"), e, map, sizeof map);
    sv_text(sv_prop(d, k, "DifficultyMode", "EnumProperty"), e, dif, sizeof dif);
    map_label(map, loc, sizeof loc);
    if (!(s >= 0 && s < 3.6e7f))
        s = 0;
    int mi = (int)(s / 60);
    snprintf(out, n, "Day %d - %s - %dh %dm - %s", day, loc, mi / 60, mi % 60,
             strstr(dif, "_Low")    ? "Story"
             : strstr(dif, "_High") ? "Advanced"
                                    : "Standard");
    *secs = s;
    free(d);
    return 1;
}

static void hist_root(int slot, wchar_t* p)
{
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Saves\\Server%d", g_saves_dir, slot);
}

static void players_dir(int slot, wchar_t* p)
{
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Players\\Server%d", g_saves_dir, slot);
}

static void mk_dirs(const wchar_t* p)
{
    wchar_t t[MAX_PATH];
    _snwprintf(t, MAX_PATH, L"%ls", p);
    t[MAX_PATH - 1] = 0;
    for (wchar_t* q = t + 3; *q; q++)
        if (*q == L'\\')
        {
            *q = 0;
            CreateDirectoryW(t, NULL);
            *q = L'\\';
        }
    CreateDirectoryW(t, NULL);
}

static void clear_bins(const wchar_t* dir)
{
    wchar_t pat[MAX_PATH], a[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    _snwprintf(pat, MAX_PATH, L"%ls\\*.bin", dir);
    if ((h = FindFirstFileW(pat, &fd)) == INVALID_HANDLE_VALUE)
        return;
    do
    {
        _snwprintf(a, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName);
        DeleteFileW(a);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void copy_bins(const wchar_t* from, const wchar_t* to, int wipe)
{
    wchar_t pat[MAX_PATH], a[MAX_PATH], b[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    mk_dirs(to);
    if (wipe)
    {
        _snwprintf(pat, MAX_PATH, L"%ls\\*.bin", to);
        if ((h = FindFirstFileW(pat, &fd)) != INVALID_HANDLE_VALUE)
        {
            do
            {
                _snwprintf(a, MAX_PATH, L"%ls\\%ls", to, fd.cFileName);
                DeleteFileW(a);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }
    _snwprintf(pat, MAX_PATH, L"%ls\\*.bin", from);
    if ((h = FindFirstFileW(pat, &fd)) == INVALID_HANDLE_VALUE)
        return;
    do
    {
        _snwprintf(a, MAX_PATH, L"%ls\\%ls", from, fd.cFileName);
        _snwprintf(b, MAX_PATH, L"%ls\\%ls", to, fd.cFileName);
        CopyFileW(a, b, FALSE);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static int cmp_hist(const void* a, const void* b)
{
    return -wcscmp(((const hist_t*)a)->dir, ((const hist_t*)b)->dir);
}

static void hist_drop(int slot, const wchar_t* name)
{
    wchar_t root[MAX_PATH], p[MAX_PATH], pat[MAX_PATH], q[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    if (wcslen(name) != 17)
        return;
    hist_root(slot, root);
    _snwprintf(p, MAX_PATH, L"%ls\\%ls", root, name);
    _snwprintf(pat, MAX_PATH, L"%ls\\*.bin", p);
    if ((h = FindFirstFileW(pat, &fd)) != INVALID_HANDLE_VALUE)
    {
        do
        {
            _snwprintf(q, MAX_PATH, L"%ls\\%ls", p, fd.cFileName);
            DeleteFileW(q);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    _snwprintf(q, MAX_PATH, L"%ls\\world.sav", p);
    DeleteFileW(q);
    RemoveDirectoryW(p);
}

static void hist_scan(int slot)
{
    static hist_t all[64];
    int n = 0;
    wchar_t root[MAX_PATH], pat[MAX_PATH], f[MAX_PATH];
    hist_root(slot, root);
    _snwprintf(pat, MAX_PATH, L"%ls\\*", root);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || wcslen(fd.cFileName) != 17 || n >= 64)
                continue;
            _snwprintf(all[n].dir, 64, L"%ls", fd.cFileName);
            n++;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    qsort(all, n, sizeof all[0], cmp_hist);
    int k = 0;
    static hist_t keep[HIST_MAX];
    for (int i = 0; i < n; i++)
    {
        if (k >= HIST_MAX)
        {
            hist_drop(slot, all[i].dir);
            continue;
        }
        _snwprintf(f, MAX_PATH, L"%ls\\%ls\\world.sav", root, all[i].dir);
        if (sv_label(f, all[i].label, sizeof all[i].label, &all[i].secs))
            keep[k++] = all[i];
    }
    EnterCriticalSection(&g_hist_cs);
    memcpy(g_hist, keep, sizeof keep);
    g_hist_n = k;
    g_hist_slot = slot;
    LeaveCriticalSection(&g_hist_cs);
}

static int hist_add(int slot)
{
    wchar_t src[MAX_PATH], root[MAX_PATH], d[MAX_PATH], f[MAX_PATH], pl[MAX_PATH];
    _snwprintf(src, MAX_PATH, L"%ls\\TWDMP_Slot%d.sav", g_saves_dir, slot);
    char lab[96];
    float s;
    if (!sv_label(src, lab, sizeof lab, &s))
        return 0;
    hist_scan(slot);
    for (int i = 0; i < g_hist_n; i++)
        if (!strcmp(g_hist[i].label, lab) && g_hist[i].secs == s)
            return 0;
    SYSTEMTIME t;
    GetLocalTime(&t);
    hist_root(slot, root);
    _snwprintf(d, MAX_PATH, L"%ls\\%04d%02d%02d-%02d%02d%02d%02d", root, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
               t.wMilliseconds / 10);
    mk_dirs(d);
    _snwprintf(f, MAX_PATH, L"%ls\\world.sav", d);
    BOOL ok = CopyFileW(src, f, FALSE);
    players_dir(slot, pl);
    copy_bins(pl, d, 0);
    hist_scan(slot);
    return ok;
}

static void hist_load(int slot, int i)
{
    if (g_hosting || g_client || slot < 1 || slot > 6)
    {
        return;
    }
    hist_add(slot);
    hist_t h;
    int ok = 0;
    EnterCriticalSection(&g_hist_cs);
    if (g_hist_slot == slot && i >= 0 && i < g_hist_n)
    {
        h = g_hist[i];
        ok = 1;
    }
    LeaveCriticalSection(&g_hist_cs);
    if (!ok)
        return;
    wchar_t root[MAX_PATH], d[MAX_PATH], f[MAX_PATH], tmp[MAX_PATH], dst[MAX_PATH], pl[MAX_PATH];
    hist_root(slot, root);
    _snwprintf(d, MAX_PATH, L"%ls\\%ls", root, h.dir);
    _snwprintf(f, MAX_PATH, L"%ls\\world.sav", d);
    _snwprintf(dst, MAX_PATH, L"%ls\\TWDMP_Slot%d.sav", g_saves_dir, slot);
    _snwprintf(tmp, MAX_PATH, L"%ls.tmp", dst);
    if (!CopyFileW(f, tmp, FALSE) || !MoveFileExW(tmp, dst, MOVEFILE_REPLACE_EXISTING))
    {
        plog("An older save could not be loaded (error %lu)", GetLastError());
        return;
    }
    players_dir(slot, pl);
    copy_bins(d, pl, 1);
    {
        wchar_t sp[MAX_PATH];
        ss_path(slot, sp);
        WritePrivateProfileStringW(L"Server", L"Opening", L"0", sp);
    }
    plog("Server %d went back to an older save", slot);
}

static DWORD WINAPI hist_watch(void* u)
{
    (void)u;
    FILETIME done[8];
    memset(done, 0, sizeof done);
    FILETIME seen[8];
    memset(seen, 0, sizeof seen);
    for (;;)
    {
        Sleep(2000);
        int s = g_slot;
        if (s < 1 || s > 6)
            continue;
        wchar_t p[MAX_PATH];
        _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Slot%d.sav", g_saves_dir, s);
        WIN32_FILE_ATTRIBUTE_DATA a;
        if (!GetFileAttributesExW(p, GetFileExInfoStandard, &a))
        {
            if (g_hist_slot != s)
                hist_scan(s);
            continue;
        }
        if (CompareFileTime(&a.ftLastWriteTime, &seen[s]))
        {
            seen[s] = a.ftLastWriteTime;
            continue;
        }
        if (!CompareFileTime(&a.ftLastWriteTime, &done[s]))
        {
            if (g_hist_slot != s)
                hist_scan(s);
            continue;
        }
        done[s] = a.ftLastWriteTime;
        hist_add(s);
    }
    return 0;
}

static void hist_text(int slot, wchar_t* out, size_t n)
{
    out[0] = 0;
    EnterCriticalSection(&g_hist_cs);
    for (int i = 0; i < HIST_MAX; i++)
    {
        size_t l = wcslen(out);
        _snwprintf(out + l, n - l, L";%hs", g_hist_slot == slot && i < g_hist_n ? g_hist[i].label : "-");
    }
    LeaveCriticalSection(&g_hist_cs);
    out[n - 1] = 0;
}

static void hist_init(void)
{
    InitializeCriticalSection(&g_hist_cs);
    CreateThread(NULL, 0, hist_watch, NULL, 0, NULL);
}
