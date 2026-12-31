// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int g_keep_ask, g_kept_told;
static DWORD g_kept_t, g_keep_done_t;
static char g_keep_got[16][64];
static const char* k_keep[] = {"InventoryItems",
                               "GrippedItems",
                               "StashItems",
                               "PersistentLevelData",
                               "CraftingTableLevels",
                               "CraftingTableSpecialUnlocks",
                               "CraftingTableHasNotBeenViewed",
                               NULL};

static int kp_is(const char* n)
{
    for (int i = 0; k_keep[i]; i++)
        if (!strcmp(n, k_keep[i]))
            return 1;
    return 0;
}

static void kp_path(int slot, const wchar_t* ext, wchar_t* p)
{
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Slot%d.%ls", g_saves_dir, slot, ext);
}

static void kp_dir(int slot, wchar_t* p)
{
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Players\\Keep%d", g_saves_dir, slot);
}

static int kp_there(const wchar_t* p)
{
    return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
}

static void kp_begin(int slot)
{
    wchar_t s[MAX_PATH], k[MAX_PATH], m[MAX_PATH], pl[MAX_PATH], kd[MAX_PATH];
    kp_path(slot, L"sav", s);
    kp_path(slot, L"keep", k);
    kp_path(slot, L"kept", m);
    players_dir(slot, pl);
    kp_dir(slot, kd);
    DeleteFileW(k);
    DeleteFileW(m);
    clear_bins(kd);
    if (!g_keep_ask)
        return;
    BOOL ok = CopyFileW(s, k, FALSE);
    copy_bins(pl, kd, 1);
    g_keep_ask = 0;
}

static uint8_t* kp_merge(const uint8_t* w, size_t wn, const uint8_t* o, size_t on, size_t* outn)
{
    static SRec a[1024], b[1024];
    int na, nb;
    size_t fa, fb, za, zb;
    *outn = 0;
    if (!sv_parse(w, wn, &fa, a, 1024, &na, &za) || !sv_parse(o, on, &fb, b, 1024, &nb, &zb))
        return NULL;
    uint8_t* r = (uint8_t*)malloc(wn + on + 16);
    if (!r)
        return NULL;
    memcpy(r, w, fa);
    size_t k = fa;
    for (int i = 0; i < na; i++)
        if (!kp_is(a[i].name))
        {
            memcpy(r + k, w + a[i].off, a[i].len);
            k += a[i].len;
        }
    for (int i = 0; i < nb; i++)
        if (kp_is(b[i].name))
        {
            memcpy(r + k, o + b[i].off, b[i].len);
            k += b[i].len;
        }
    memcpy(r + k, w + za, wn - za);
    k += wn - za;
    *outn = k;
    return r;
}

static uint8_t* kp_mem;
static size_t kp_memn;
static int kp_mems;

static void kp_drop(void)
{
    free(kp_mem);
    kp_mem = NULL;
    kp_memn = 0;
}

static void kp_again(int slot)
{
    if (!kp_mem || kp_mems != slot)
        return;
    wchar_t s[MAX_PATH];
    kp_path(slot, L"sav", s);
    size_t wn = 0, n = 0;
    uint8_t* w = read_all(s, &wn);
    uint8_t* r = w ? kp_merge(w, wn, kp_mem, kp_memn, &n) : NULL;
    int ok = r && write_all(s, r, n);
    plog(ok ? "The kept items were put into the new save again" : "The kept items could not be put into the new save");
    free(w);
    free(r);
}

static void kp_apply(int slot)
{
    wchar_t s[MAX_PATH], k[MAX_PATH], m[MAX_PATH], pl[MAX_PATH], kd[MAX_PATH];
    kp_path(slot, L"sav", s);
    kp_path(slot, L"keep", k);
    kp_path(slot, L"kept", m);
    players_dir(slot, pl);
    kp_dir(slot, kd);
    if (slot < 1 || slot > 6 || !kp_there(k))
        return;
    size_t wn = 0, on = 0, n = 0;
    uint8_t* w = read_all(s, &wn);
    uint8_t* o = read_all(k, &on);
    uint8_t* r = w && o ? kp_merge(w, wn, o, on, &n) : NULL;
    int ok = r && write_all(s, r, n);
    if (ok)
    {
        g_keep_done_t = GetTickCount();
        memset(g_keep_got, 0, sizeof g_keep_got);
        copy_bins(kd, pl, 1);
        write_all(m, (const uint8_t*)"1", 1);
        DeleteFileW(k);
        clear_bins(kd);
        kp_drop();
        kp_mem = o;
        kp_memn = on;
        kp_mems = slot;
        o = NULL;
    }
    free(w);
    free(o);
    free(r);
}

static int kp_on(void)
{
    if (g_client)
        return g_kept_told && GetTickCount() - g_kept_t < 180000;
    static DWORD t;
    static int on;
    DWORD now = GetTickCount();
    if (t && now - t < 3000)
        return on;
    t = now;
    on = 0;
    if (g_hosting && g_slot >= 1 && g_slot <= 6)
    {
        wchar_t m[MAX_PATH];
        kp_path(g_slot, L"kept", m);
        on = kp_there(m);
        if (on && g_hub_map)
        {
            DeleteFileW(m);
            on = 0;
        }
    }
    return on;
}

static void kp_got(const char* id)
{
    for (int i = 0; i < 16; i++)
    {
        if (!strcmp(g_keep_got[i], id))
            return;
        if (!g_keep_got[i][0])
        {
            snprintf(g_keep_got[i], 64, "%s", id);
            return;
        }
    }
}

static int kp_locked(const char* id)
{
    if (!g_keep_done_t || GetTickCount() - g_keep_done_t > 600000)
        return 0;
    for (int i = 0; i < 16; i++)
        if (!strcmp(g_keep_got[i], id))
            return 0;
    return 1;
}

static int kp_pending(void)
{
    wchar_t k[MAX_PATH], m[MAX_PATH];
    if (g_slot < 1 || g_slot > 6)
        return 0;
    kp_path(g_slot, L"keep", k);
    kp_path(g_slot, L"kept", m);
    return kp_there(k) || kp_there(m);
}
