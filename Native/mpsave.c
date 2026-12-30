// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static wchar_t g_saves_dir[MAX_PATH];
static char g_player_id[64];
static volatile int g_fetch_req;
static volatile int g_slot = 1;
static volatile DWORD g_ckpt_t;

static void slot_name(wchar_t* out, size_t n)
{
    _snwprintf(out, n, L"TWDMP_Slot%d.sav", g_slot);
}

static void solo_name(wchar_t* out, size_t n)
{
    if (st_is_client())
        _snwprintf(out, n, L"TWDMP_Solo.sav");
    else
        slot_name(out, n);
}

static int is_prof_sav(const wchar_t* p)
{
    return wcsstr(p, L"SaveGames\\Profile") || wcsstr(p, L"SaveGames/Profile");
}

static void mp_paths(void)
{
    wchar_t la[MAX_PATH];
    GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH);
    const wchar_t* cl = GetCommandLineW();
    const wchar_t* s = wcsstr(cl, L"-saveddirsuffix=");
    wchar_t suf[64] = L"";
    if (s)
    {
        s += 16;
        int i = 0;
        while (*s && *s != L' ' && *s != L'"' && i < 63)
            suf[i++] = *s++;
        suf[i] = 0;
    }
    if (suf[0])
        _snwprintf(g_saves_dir, MAX_PATH, L"%ls\\TWD\\Saved_%ls\\SaveGames", la, suf);
    else
        _snwprintf(g_saves_dir, MAX_PATH, L"%ls\\TWD\\Saved\\SaveGames", la);
    wchar_t idp[MAX_PATH];
    _snwprintf(idp, MAX_PATH, L"%ls\\TWD\\TWDMP_PlayerId.txt", la);
    FILE* f = _wfopen(idp, L"rb");
    if (f)
    {
        size_t n = fread(g_player_id, 1, 40, f);
        g_player_id[n] = 0;
        fclose(f);
    }
    if (strlen(g_player_id) < 16)
    {
        LARGE_INTEGER q;
        QueryPerformanceCounter(&q);
        uint64_t a = q.QuadPart ^ ((uint64_t)GetCurrentProcessId() << 32) ^ GetTickCount64() * 0x9E3779B97F4A7C15ULL;
        uint64_t b = a * 0xD6E8FEB86659FD93ULL ^ (uint64_t)(uintptr_t)&q;
        snprintf(g_player_id, sizeof g_player_id, "%016llx%016llx", (unsigned long long)a, (unsigned long long)b);
        f = _wfopen(idp, L"wb");
        if (f)
        {
            fwrite(g_player_id, 1, strlen(g_player_id), f);
            fclose(f);
        }
    }
}

static uint8_t* read_all(const wchar_t* p, size_t* n)
{
    *n = 0;
    FILE* f = _wfopen(p, L"rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* b = (uint8_t*)malloc(sz > 0 ? sz : 1);
    if (!b)
    {
        fclose(f);
        return NULL;
    }
    *n = fread(b, 1, sz, f);
    fclose(f);
    return b;
}

static int write_all(const wchar_t* p, const uint8_t* b, size_t n)
{
    wchar_t tmp[MAX_PATH + 8], bak[MAX_PATH + 8];
    _snwprintf(tmp, MAX_PATH + 8, L"%ls.tmp", p);
    tmp[MAX_PATH + 7] = 0;
    _snwprintf(bak, MAX_PATH + 8, L"%ls.bak", p);
    bak[MAX_PATH + 7] = 0;
    HANDLE h = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    DWORD w = 0;
    BOOL ok = WriteFile(h, b, (DWORD)n, &w, NULL) && w == n && FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok)
    {
        DeleteFileW(tmp);
        return 0;
    }
    if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES)
    {
        if (ReplaceFileW(p, tmp, bak, REPLACEFILE_IGNORE_MERGE_ERRORS, NULL, NULL))
            return 1;
    }
    if (MoveFileExW(tmp, p, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return 1;
    DeleteFileW(tmp);
    return 0;
}

static uint8_t* read_safe(const wchar_t* p, size_t* n)
{
    uint8_t* b = read_all(p, n);
    if (b && *n >= 4 && memcmp(b, "GVAS", 4) == 0)
        return b;
    if (b && *n > 0 && memcmp(b, "GVAS", 4) != 0 && wcsstr(p, L".bin"))
        return b;
    free(b);
    wchar_t bak[MAX_PATH + 8];
    _snwprintf(bak, MAX_PATH + 8, L"%ls.bak", p);
    bak[MAX_PATH + 7] = 0;
    b = read_all(bak, n);
    if (b && *n > 0)
        plog("A multiplayer save was damaged, the backup is used");
    return b;
}

typedef struct
{
    size_t off, len;
    char name[64];
} SRec;

static int sv_str(const uint8_t* d, size_t n, size_t* p, char* out, size_t outn)
{
    if (*p + 4 > n)
        return 0;
    int32_t l;
    memcpy(&l, d + *p, 4);
    *p += 4;
    if (out)
        out[0] = 0;
    if (l >= 0)
    {
        if (*p + l > n)
            return 0;
        if (out)
        {
            size_t c = l < (int)outn ? l : outn - 1;
            memcpy(out, d + *p, c);
            out[c] = 0;
        }
        *p += l;
    }
    else
    {
        size_t w = (size_t)(-(int64_t)l) * 2;
        if (*p + w > n)
            return 0;
        if (out)
        {
            size_t c = 0;
            for (size_t i = 0; i < w && c < outn - 1; i += 2)
                out[c++] = (char)d[*p + i];
            out[c] = 0;
        }
        *p += w;
    }
    return 1;
}

static int sv_one(const uint8_t* d, size_t n, size_t* p, char* name)
{
    char typ[64];
    if (!sv_str(d, n, p, name, 64))
        return 0;
    if (!strcmp(name, "None"))
        return 2;
    if (!name[0] || !sv_str(d, n, p, typ, sizeof typ))
        return 0;
    int64_t size;
    if (*p + 8 > n)
        return 0;
    memcpy(&size, d + *p, 8);
    *p += 8;
    if (size < 0 || (uint64_t)size > n)
        return 0;
    if (!strcmp(typ, "StructProperty"))
    {
        if (!sv_str(d, n, p, NULL, 0))
            return 0;
        *p += 16;
    }
    else if (!strcmp(typ, "ArrayProperty") || !strcmp(typ, "SetProperty") || !strcmp(typ, "ByteProperty") || !strcmp(typ, "EnumProperty"))
    {
        if (!sv_str(d, n, p, NULL, 0))
            return 0;
    }
    else if (!strcmp(typ, "MapProperty"))
    {
        if (!sv_str(d, n, p, NULL, 0) || !sv_str(d, n, p, NULL, 0))
            return 0;
    }
    else if (!strcmp(typ, "BoolProperty"))
    {
        *p += 1;
        size = 0;
    }
    if (*p >= n)
        return 0;
    uint8_t hg = d[*p];
    *p += 1;
    if (hg)
        *p += 16;
    *p += (size_t)size;
    return *p <= n;
}

static int sv_parse(const uint8_t* d, size_t n, size_t* first, SRec* recs, int maxr, int* nr, size_t* none_off)
{
    if (n < 30 || memcmp(d, "GVAS", 4))
        return 0;
    size_t p = 4 + 4 + 4 + 10;
    if (!sv_str(d, n, &p, NULL, 0))
        return 0;
    p += 4;
    int32_t cn;
    if (p + 4 > n)
        return 0;
    memcpy(&cn, d + p, 4);
    p += 4;
    if (cn < 0 || (size_t)cn > (n - p) / 20)
        return 0;
    p += (size_t)cn * 20;
    if (!sv_str(d, n, &p, NULL, 0))
        return 0;
    *first = p;
    *nr = 0;
    while (p < n)
    {
        size_t st = p;
        char name[64];
        int r = sv_one(d, n, &p, name);
        if (!r)
            return 0;
        if (r == 2)
        {
            *none_off = st;
            return 1;
        }
        if (*nr >= maxr)
            return 0;
        recs[*nr].off = st;
        recs[*nr].len = p - st;
        snprintf(recs[*nr].name, 64, "%s", name);
        (*nr)++;
    }
    return 0;
}

static int is_personal(const char* n);

static uint8_t* sv_clean(const uint8_t* d, size_t n, size_t* outn)
{
    uint8_t* o = (uint8_t*)malloc(n + 1);
    size_t p = 0, k = 0;
    char seen[16][64];
    int sn = 0;
    *outn = 0;
    if (!o)
        return NULL;
    while (p < n)
    {
        size_t st = p;
        char name[64];
        if (sv_one(d, n, &p, name) != 1)
        {
            free(o);
            return NULL;
        }
        if (!is_personal(name))
            continue;
        int dup = 0;
        for (int i = 0; i < sn; i++)
            if (!strcmp(seen[i], name))
                dup = 1;
        if (dup || sn >= 16)
            continue;
        snprintf(seen[sn++], 64, "%s", name);
        memcpy(o + k, d + st, p - st);
        k += p - st;
    }
    *outn = k;
    return o;
}

static const char* k_personal[] = {
    "InventoryItems",     "GrippedItems",   "CurrentHealth",      "CurrentStamina",          "CurrentMaxStamina",
    "PlayerSicknessInfo", "TemporaryBuffs", "bStealthModeActive", "PlayerCustomizationInfo", NULL};

static int is_personal(const char* n)
{
    for (int i = 0; k_personal[i]; i++)
        if (!strcmp(n, k_personal[i]))
            return 1;
    return 0;
}

static uint8_t* sv_extract_personal(const uint8_t* d, size_t n, size_t* outn)
{
    static SRec r[1024];
    int nr;
    size_t first, none;
    *outn = 0;
    if (!sv_parse(d, n, &first, r, 1024, &nr, &none))
        return NULL;
    uint8_t* o = (uint8_t*)malloc(n + 1);
    size_t k = 0;
    if (!o)
        return NULL;
    for (int i = 0; i < nr; i++)
        if (is_personal(r[i].name))
        {
            memcpy(o + k, d + r[i].off, r[i].len);
            k += r[i].len;
        }
    *outn = k;
    return o;
}

static uint8_t* sv_merge(const uint8_t* w, size_t wn, const uint8_t* pers, size_t pn, size_t* outn)
{
    static SRec r[1024];
    int nr;
    size_t first, none;
    *outn = 0;
    if (!sv_parse(w, wn, &first, r, 1024, &nr, &none))
        return NULL;
    uint8_t* o = (uint8_t*)malloc(wn + pn + 16);
    size_t k = 0;
    if (!o)
        return NULL;
    memcpy(o, w, first);
    k = first;
    for (int i = 0; i < nr; i++)
    {
        int drop = !strcmp(r[i].name, "InventoryItems") || !strcmp(r[i].name, "GrippedItems") || !strcmp(r[i].name, "TemporaryBuffs") ||
                   !strcmp(r[i].name, "PlayerSicknessInfo");
        if (pers && pn && is_personal(r[i].name))
            drop = 1;
        if (!drop)
        {
            memcpy(o + k, w + r[i].off, r[i].len);
            k += r[i].len;
        }
    }
    if (pers && pn)
    {
        memcpy(o + k, pers, pn);
        k += pn;
    }
    memcpy(o + k, w + none, wn - none);
    k += wn - none;
    *outn = k;
    return o;
}

static int find_newest(const wchar_t* dir, const wchar_t* fname, wchar_t* out, FILETIME* best)
{
    wchar_t pat[MAX_PATH];
    _snwprintf(pat, MAX_PATH, L"%ls\\*", dir);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    int found = 0;
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    do
    {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
            continue;
        wchar_t full[MAX_PATH];
        _snwprintf(full, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            if (find_newest(full, fname, out, best))
                found = 1;
        }
        else if (!_wcsicmp(fd.cFileName, fname) && CompareFileTime(&fd.ftLastWriteTime, best) > 0)
        {
            *best = fd.ftLastWriteTime;
            wcscpy(out, full);
            found = 1;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return found;
}

static int sock_all(SOCKET s, void* b, int n, int send_)
{
    char* c = (char*)b;
    while (n > 0)
    {
        int r = send_ ? send(s, c, n, 0) : recv(s, c, n, 0);
        if (r <= 0)
            return 0;
        c += r;
        n -= r;
    }
    return 1;
}

static CRITICAL_SECTION g_mp_cs;

static int sock_till(SOCKET s, void* b, int n, DWORD ms)
{
    char* c = (char*)b;
    DWORD t = GetTickCount();
    while (n > 0)
    {
        if (GetTickCount() - t > ms)
            return 0;
        int r = recv(s, c, n, 0);
        if (r <= 0)
            return 0;
        c += r;
        n -= r;
    }
    return 1;
}

static int valid_id(const char* id)
{
    size_t l = strlen(id);
    if (l < 8 || l > 40)
        return 0;
    for (size_t i = 0; i < l; i++)
        if (!isalnum((unsigned char)id[i]))
            return 0;
    return 1;
}

static void lobby_handle(SOCKET c, const char* req);
static void lobby_leave_msg(const char* req);
#include "saves.c"
#include "keep.c"
static void lobby_ping_msg(SOCKET c, const char* req);
static void lobby_flags_msg(SOCKET c, const char* req);
static void lobby_voice_msg(SOCKET c, const char* req);
static void lobby_looks_msg(SOCKET c, const char* req);
static int is_banned(const char* id);
static void lb_init(void);
static void lobby_ready_msg(SOCKET c, const char* req);
static void lobby_revive_msg(SOCKET c, const char* req);
static int eos_conn_who(SOCKET c, char* ids, char* pid, int* auth);
static int eos_tcp_port(void);
static int ev_local(void);

static void handle_client(SOCKET c)
{
    DWORD to = 8000;
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (char*)&to, sizeof to);
    setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, (char*)&to, sizeof to);
    char line[200];
    int k = 0;
    DWORD t0 = GetTickCount();
    while (k < 199)
    {
        char ch;
        if (GetTickCount() - t0 > 8000 || recv(c, &ch, 1, 0) != 1)
            return;
        if (ch == '\n')
            break;
        line[k++] = ch;
    }
    line[k] = 0;
    char who[40], pid[64];
    int auth;
    int tun = eos_conn_who(c, who, pid, &auth);
    if (!tun && !ev_local())
    {
        return;
    }
    if (tun && strncmp(line, "CODE ", 5))
    {
        if ((!auth || !pid[0]) && !strncmp(line, "PING ", 5))
        {
            const char* g = is_banned(who) ? "BAN\n" : "GONE\n";
            send(c, g, (int)strlen(g), 0);
            return;
        }
        if (!auth || !pid[0])
        {
            return;
        }
        char a1[64] = {0}, a2[64] = {0};
        sscanf(line, "%*s %63s %63s", a1, a2);
        if (strcmp(a1, pid) && strcmp(a2, pid))
        {
            return;
        }
        if ((!strncmp(line, "GET ", 4) || !strncmp(line, "PUT ", 4)) && strcmp(a1, pid))
            return;
        if (strncmp(line, "GET ", 4) && strncmp(line, "PUT ", 4) && strcmp(a2, pid))
            return;
    }
    if (!strncmp(line, "CODE ", 5))
    {
        lobby_handle(c, line + 5);
        return;
    }
    if (!strncmp(line, "LEAVE ", 6))
    {
        lobby_leave_msg(line + 6);
        return;
    }
    if (!strncmp(line, "PING ", 5))
    {
        lobby_ping_msg(c, line + 5);
        return;
    }
    if (!strncmp(line, "VOICE ", 6))
    {
        lobby_voice_msg(c, line + 6);
        return;
    }
    if (!strncmp(line, "LOOKS ", 6))
    {
        lobby_looks_msg(c, line + 6);
        return;
    }
    if (!strncmp(line, "FLAGS ", 6))
    {
        lobby_flags_msg(c, line + 6);
        return;
    }
    if (!strncmp(line, "REVIVE ", 7))
    {
        lobby_revive_msg(c, line + 7);
        return;
    }
    if (!strncmp(line, "READY ", 6))
    {
        lobby_ready_msg(c, line + 6);
        return;
    }
    if (!g_hosting)
        return;
    char cmd[8], id[64];
    long long len = 0;
    if (sscanf(line, "%7s %63s %lld", cmd, id, &len) < 2 || !valid_id(id))
        return;
    wchar_t pdir[MAX_PATH];
    players_dir(g_slot, pdir);
    mk_dirs(pdir);
    wchar_t ppath[MAX_PATH];
    _snwprintf(ppath, MAX_PATH, L"%ls\\%hs.bin", pdir, id);
    if (!strcmp(cmd, "PUT") && len > 0 && len < 8 * 1024 * 1024)
    {
        uint8_t* b = (uint8_t*)malloc((size_t)len);
        if (b && sock_till(c, b, (int)len, 60000))
        {
            size_t cn = 0;
            uint8_t* q = sv_clean(b, (size_t)len, &cn);
            EnterCriticalSection(&g_mp_cs);
            if (!kp_locked(id))
            {
                if (q && cn)
                    write_all(ppath, q, cn);
                else
                    plog("A player sent damaged items, they were not saved");
            }
            LeaveCriticalSection(&g_mp_cs);
            free(q);
        }
        free(b);
        return;
    }
    if (!strcmp(cmd, "GET"))
    {
        EnterCriticalSection(&g_mp_cs);
        kp_got(id);
        wchar_t hp[MAX_PATH];
        FILETIME best = {0, 0};
        uint64_t outlen = 0;
        uint8_t* out = NULL;
        wchar_t sn[64];
        slot_name(sn, 64);
        if (find_newest(g_saves_dir, sn, hp, &best))
        {
            size_t wn, pn = 0;
            uint8_t* w = read_all(hp, &wn);
            uint8_t* pers = read_safe(ppath, &pn);
            size_t mn = 0;
            out = w ? sv_merge(w, wn, pers, pn, &mn) : NULL;
            outlen = mn;
            free(w);
            free(pers);
        };
        LeaveCriticalSection(&g_mp_cs);
        sock_all(c, &outlen, 8, 1);
        if (out && outlen)
            sock_all(c, out, (int)outlen, 1);
        free(out);
    }
}

static volatile LONG g_mp_busy;

static DWORD WINAPI mp_one(void* u)
{
    SOCKET c = (SOCKET)(uintptr_t)u;
    handle_client(c);
    shutdown(c, SD_SEND);
    closesocket(c);
    InterlockedDecrement(&g_mp_busy);
    return 0;
}

static DWORD WINAPI mp_server(void* u)
{
    (void)u;
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    InitializeCriticalSection(&g_mp_cs);
    lb_init();
    SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(7778);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int up = bind(ls, (struct sockaddr*)&a, sizeof a);
    if (up)
    {
        a.sin_port = 0;
        up = bind(ls, (struct sockaddr*)&a, sizeof a);
    }
    int al = sizeof a;
    if (up || listen(ls, 8) || getsockname(ls, (struct sockaddr*)&a, &al))
    {
        plog("The mod could not open a port on this PC (%d)", WSAGetLastError());
        closesocket(ls);
        return 0;
    }
    g_mp_port = ntohs(a.sin_port);
    for (;;)
    {
        SOCKET c = accept(ls, NULL, NULL);
        if (c == INVALID_SOCKET)
            continue;
        if (InterlockedIncrement(&g_mp_busy) > 24)
        {
            InterlockedDecrement(&g_mp_busy);
            closesocket(c);
            continue;
        }
        HANDLE h = CreateThread(NULL, 0, mp_one, (void*)(uintptr_t)c, 0, NULL);
        if (h)
            CloseHandle(h);
        else
        {
            InterlockedDecrement(&g_mp_busy);
            closesocket(c);
        }
    }
}

static SOCKET mp_connect(void)
{
    int port = eos_tcp_port();
    if (!port)
        return INVALID_SOCKET;
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET)
        return s;
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons((USHORT)port);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    DWORD to = 15000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char*)&to, sizeof to);
    if (connect(s, (struct sockaddr*)&a, sizeof a))
    {
        closesocket(s);
        return INVALID_SOCKET;
    }
    return s;
}

static void mp_fetch_join_save(void)
{
    SOCKET s = mp_connect();
    if (s == INVALID_SOCKET)
    {
        plog("Could not get the save from the host");
        return;
    }
    char line[128];
    int l = snprintf(line, sizeof line, "GET %s\n", g_player_id);
    uint64_t n = 0;
    if (sock_all(s, line, l, 1) && sock_all(s, &n, 8, 0) && n > 0 && n < 64ull * 1024 * 1024)
    {
        uint8_t* b = (uint8_t*)malloc((size_t)n);
        if (b && sock_all(s, b, (int)n, 0))
        {
            wchar_t p[MAX_PATH];
            _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Join.sav", g_saves_dir);
            CreateDirectoryW(g_saves_dir, NULL);
            write_all(p, b, (size_t)n);
        }
        free(b);
    };
    closesocket(s);
}

static void mp_upload_personal(const wchar_t* path)
{
    size_t n;
    uint8_t* d = read_all(path, &n);
    if (!d)
        return;
    size_t pn;
    uint8_t* pers = sv_extract_personal(d, n, &pn);
    free(d);
    if (!pers)
    {
        return;
    }
    SOCKET s = mp_connect();
    if (s != INVALID_SOCKET)
    {
        char line[128];
        int l = snprintf(line, sizeof line, "PUT %s %u\n", g_player_id, (unsigned)pn);
        int ok = sock_all(s, line, l, 1) && sock_all(s, pers, (int)pn, 1);
        closesocket(s);
    }
    free(pers);
}

static DWORD WINAPI mp_client_watch(void* u)
{
    (void)u;
    FILETIME last = {0, 0};
    for (;;)
    {
        Sleep(4000);
        if (!g_client)
            continue;
        wchar_t p[MAX_PATH];
        FILETIME best = last;
        if (find_newest(g_saves_dir, L"TWDMP_ClientAuto.sav", p, &best) && CompareFileTime(&best, &last) > 0)
        {
            last = best;
            Sleep(1500);
            mp_upload_personal(p);
        }
    }
    return 0;
}

typedef HANDLE(WINAPI* fnCFW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static fnCFW o_CFW;

static HANDLE WINAPI h_CFW(LPCWSTR p, DWORD acc, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD fl, HANDLE tf)
{
    if (p)
    {
        const wchar_t* fn = wcsrchr(p, L'\\');
        const wchar_t* fn2 = wcsrchr(p, L'/');
        if (fn2 > fn)
            fn = fn2;
        fn = fn ? fn + 1 : p;
        size_t L = wcslen(fn);
        int is_sav = L > 4 && !_wcsicmp(fn + L - 4, L".sav") && (wcsstr(p, L"SaveGames") || wcsstr(p, L"savegames"));
        int host_named = is_sav && !_wcsicmp(fn, L"TWDMP_Host.sav");
        int host_auto = is_sav && g_hosting && !g_client && (acc & GENERIC_WRITE) && _wcsnicmp(fn, L"TWDMP_", 6) &&
                        _wcsicmp(fn, L"GeneralSaveData.sav");
        int solo_sav = is_sav && g_solo && is_prof_sav(p);
        if (is_sav && g_trial && (acc & GENERIC_WRITE) && _wcsicmp(fn, L"GeneralSaveData.sav"))
        {
            static wchar_t tred[MAX_PATH];
            _snwprintf(tred, MAX_PATH, L"%ls\\TWDMP_Trial.sav", g_saves_dir);
            return o_CFW(tred, acc, sh, sa, disp, fl, tf);
        }
        if (host_named || host_auto || solo_sav)
        {
            static wchar_t hred[MAX_PATH];
            wchar_t sn[64];
            solo_name(sn, 64);
            if ((g_solo || g_hosting) && (acc & GENERIC_WRITE))
                g_ckpt_t = GetTickCount();
            _snwprintf(hred, MAX_PATH, L"%ls\\%ls", g_saves_dir, sn);
            return o_CFW(hred, acc, sh, sa, disp, fl, tf);
        }
    }
    if (g_client && p && (acc & GENERIC_WRITE))
    {
        const wchar_t* fn = wcsrchr(p, L'\\');
        const wchar_t* fn2 = wcsrchr(p, L'/');
        if (fn2 > fn)
            fn = fn2;
        fn = fn ? fn + 1 : p;
        size_t L = wcslen(fn);
        if (L > 4 && !_wcsicmp(fn + L - 4, L".sav") && (wcsstr(p, L"SaveGames") || wcsstr(p, L"savegames")) &&
            _wcsnicmp(fn, L"TWDMP_", 6) && _wcsicmp(fn, L"GeneralSaveData.sav"))
        {
            static wchar_t red[MAX_PATH];
            _snwprintf(red, MAX_PATH, L"%ls\\TWDMP_ClientAuto.sav", g_saves_dir);
            return o_CFW(red, acc, sh, sa, disp, fl, tf);
        }
    }
    return o_CFW(p, acc, sh, sa, disp, fl, tf);
}

typedef BOOL(WINAPI* fnGFAE)(LPCWSTR, GET_FILEEX_INFO_LEVELS, LPVOID);
static fnGFAE o_GFAE;

static BOOL WINAPI h_GFAE(LPCWSTR p, GET_FILEEX_INFO_LEVELS lv, LPVOID info)
{
    if (p)
    {
        const wchar_t* fn = wcsrchr(p, L'\\');
        const wchar_t* fn2 = wcsrchr(p, L'/');
        if (fn2 > fn)
            fn = fn2;
        fn = fn ? fn + 1 : p;
        size_t L = wcslen(fn);
        int solo_sav = g_solo && L > 4 && !_wcsicmp(fn + L - 4, L".sav") && is_prof_sav(p);
        if (solo_sav || (!_wcsicmp(fn, L"TWDMP_Host.sav") && (wcsstr(p, L"SaveGames") || wcsstr(p, L"savegames"))))
        {
            wchar_t red[MAX_PATH], sn[64];
            solo_name(sn, 64);
            _snwprintf(red, MAX_PATH, L"%ls\\%ls", g_saves_dir, sn);
            return o_GFAE(red, lv, info);
        }
    }
    return o_GFAE(p, lv, info);
}

static void eos_init_cs(void);

static void mp_init(void)
{
    eos_init_cs();
    mp_paths();
    hist_init();
    hook_iat("CreateFileW", (void*)h_CFW, (void**)&o_CFW);
    hook_iat("GetFileAttributesExW", (void*)h_GFAE, (void**)&o_GFAE);
    CreateThread(NULL, 0, mp_server, NULL, 0, NULL);
    CreateThread(NULL, 0, mp_client_watch, NULL, 0, NULL);
}
