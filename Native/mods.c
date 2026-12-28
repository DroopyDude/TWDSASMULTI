// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define MD_MAX 64

typedef struct
{
    wchar_t path[MAX_PATH];
    char name[96];
    char why[80];
    int bad, nfiles;
    uint8_t* obj;
    int moff;
    wchar_t* mount;
    wchar_t first;
    int off;
} ModPak;

static ModPak g_md[MD_MAX];
static int g_mdn, g_md_ready, g_md_nbad, g_md_off, g_md_ok, g_md_ask;
static DWORD g_md_off_t;

static const char* md_base(const char* p)
{
    const char* b = p;
    for (; *p; p++)
        if (*p == '/' || *p == '\\')
            b = p + 1;
    return b;
}

static int md_soft(const char* path)
{
    static const char* k_pre[] = {"T_",   "TX_",   "TT_",   "M_",  "MI_",  "MF_",  "ML_", "MM_",   "MPC_",  "SM_", "SK_",
                                  "SKM_", "SKEL_", "PHYS_", "PA_", "A_",   "ADD_", "AM_", "BS1D_", "BS2D_", "P_",  "PS_",
                                  "NS_",  "FT_",   "FC_",   "F_",  "AKe_", "S_",   "SW_", "SC_",   "Font_", "Cue_"};
    static const char* k_dir[] = {"/Textures/", "/Materials/", "/Meshes/", "/StaticMeshes/", "/Animations/", "/WwiseAudio/", "/Audio/",
                                  "/Sounds/",   "/Fonts/",     "/Movies/", "/Effects/",      "/VFX/",        "/Particles/"};
    static const char* k_ext[] = {".uexp",  ".ubulk",           ".uptnl",  ".bnk", ".wem", ".mp4",     ".bk2", ".ttf",
                                  ".ufont", ".ushaderbytecode", ".locres", ".png", ".txt", ".uplugin", ".bin", ".json"};
    const char* b = md_base(path);
    const char* e = strrchr(b, '.');
    if (!e)
        return 1;
    for (int i = 0; i < (int)(sizeof k_ext / sizeof k_ext[0]); i++)
        if (!_stricmp(e, k_ext[i]))
            return 1;
    if (_stricmp(e, ".uasset"))
        return 0;
    static const char* k_hard[] = {"BP_", "WBP_", "ABP_", "DT_", "AIC_", "BT_", "BB_", "DA_", "BPI_", "BPFL_", "E_", "GM_"};
    for (int i = 0; i < (int)(sizeof k_hard / sizeof k_hard[0]); i++)
        if (!_strnicmp(b, k_hard[i], strlen(k_hard[i])))
            return 0;
    for (int i = 0; i < (int)(sizeof k_pre / sizeof k_pre[0]); i++)
        if (!_strnicmp(b, k_pre[i], strlen(k_pre[i])))
            return 1;
    for (int i = 0; i < (int)(sizeof k_dir / sizeof k_dir[0]); i++)
        if (strstr(path, k_dir[i]))
            return 1;
    return 0;
}

static int md_ours(const char* n)
{
    static const char* k[] = {"pakchunk0",  "pakchunk1",  "pakchunk4",  "pakchunk6",  "pakchunk7",  "pakchunk8", "pakchunk9",
                              "pakchunk10", "pakchunk11", "pakchunk16", "pakchunk17", "pakchunk18", "pakchunk19"};
    char a[80];
    for (int i = 0; i < 13; i++)
        for (int o = 0; o < 2; o++)
        {
            snprintf(a, 80, "%s%s-WindowsNoEditor.pak", k[i], o ? "optional" : "");
            if (!_stricmp(n, a))
                return 1;
        }
    return !_strnicmp(n, "TWDMP_", 6) || !_strnicmp(n, "TWDSASMULTI", 11);
}

typedef struct
{
    uint8_t* b;
    size_t n, p;
    int bad;
} MdR;

static uint32_t md_u32(MdR* r)
{
    if (r->p + 4 > r->n)
    {
        r->bad = 1;
        return 0;
    }
    uint32_t v;
    memcpy(&v, r->b + r->p, 4);
    r->p += 4;
    return v;
}

static uint64_t md_u64(MdR* r)
{
    if (r->p + 8 > r->n)
    {
        r->bad = 1;
        return 0;
    }
    uint64_t v;
    memcpy(&v, r->b + r->p, 8);
    r->p += 8;
    return v;
}

static void md_str(MdR* r, char* o, int cap)
{
    int32_t l = (int32_t)md_u32(r);
    o[0] = 0;
    int w = l < 0;
    if (l == INT_MIN)
    {
        r->bad = 1;
        return;
    }
    if (w)
        l = -l;
    size_t by = (size_t)l * (w ? 2 : 1);
    if (r->bad || l > 4096 || r->p + by > r->n)
    {
        r->bad = 1;
        return;
    }
    int k = 0;
    for (int i = 0; i < l && k < cap - 1; i++)
    {
        int c = w ? (r->b[r->p + i * 2] | r->b[r->p + i * 2 + 1] << 8) : r->b[r->p + i];
        if (!c)
            break;
        o[k++] = c > 126 ? '?' : (char)c;
    }
    o[k] = 0;
    r->p += by;
}

static uint8_t* md_read(FILE* f, int64_t at, int64_t n)
{
    if (n <= 0 || n > 256ll << 20)
        return NULL;
    uint8_t* b = (uint8_t*)malloc((size_t)n);
    if (b && (_fseeki64(f, at, SEEK_SET) || fread(b, 1, (size_t)n, f) != (size_t)n))
    {
        free(b);
        b = NULL;
    }
    return b;
}

static void md_file(ModPak* m, const char* path)
{
    m->nfiles++;
    if (!m->bad && !md_soft(path))
    {
        m->bad = 1;
        snprintf(m->why, sizeof m->why, "%s", md_base(path));
    }
}

static void md_scan(ModPak* m)
{
    FILE* f = _wfopen(m->path, L"rb");
    m->bad = 0;
    if (!f)
    {
        m->bad = 1;
        strcpy(m->why, "not readable");
        return;
    }
    _fseeki64(f, 0, SEEK_END);
    int64_t sz = _ftelli64(f);
    int64_t tn = sz < 512 ? sz : 512;
    uint8_t* t = md_read(f, sz - tn, tn);
    int ok = 0;
    for (int64_t i = tn - 44; t && i >= 0; i--)
    {
        uint32_t mg;
        memcpy(&mg, t + i, 4);
        if (mg != 0x5A6F12E1)
            continue;
        uint32_t ver;
        int64_t off, n;
        memcpy(&ver, t + i + 4, 4);
        memcpy(&off, t + i + 8, 8);
        memcpy(&n, t + i + 16, 8);
        if (ver > 20 || off < 0 || n < 0 || off + n > sz)
            break;
        if (ver >= 4 && i > 0 && t[i - 1])
            break;
        uint8_t* ix = md_read(f, off, n);
        if (!ix)
            break;
        MdR r = {ix, (size_t)n, 0, 0};
        char mp[300], d[400], nm[400], full[1100];
        md_str(&r, mp, 300);
        int cnt = (int)md_u32(&r);
        if (ver >= 10)
        {
            md_u64(&r);
            if (md_u32(&r))
            {
                md_u64(&r);
                md_u64(&r);
                r.p += 20;
            }
            if (md_u32(&r))
            {
                int64_t o2 = (int64_t)md_u64(&r), n2 = (int64_t)md_u64(&r);
                uint8_t* di = r.bad ? NULL : md_read(f, o2, n2);
                if (di)
                {
                    MdR q = {di, (size_t)n2, 0, 0};
                    int nd = (int)md_u32(&q);
                    for (int a = 0; a < nd && !q.bad; a++)
                    {
                        md_str(&q, d, 400);
                        int nf = (int)md_u32(&q);
                        for (int b = 0; b < nf && !q.bad; b++)
                        {
                            md_str(&q, nm, 400);
                            md_u32(&q);
                            if (!q.bad)
                            {
                                snprintf(full, sizeof full, "%s%s%s", mp, d[0] == '/' ? d + 1 : d, nm);
                                md_file(m, full);
                            }
                        }
                    }
                    ok = !q.bad;
                    free(di);
                }
            }
        }
        else
        {
            for (int a = 0; a < cnt && !r.bad; a++)
            {
                md_str(&r, nm, 400);
                md_u64(&r);
                md_u64(&r);
                md_u64(&r);
                uint32_t c = md_u32(&r);
                if (ver <= 1)
                    md_u64(&r);
                r.p += 20;
                if (ver >= 3)
                {
                    if (c)
                    {
                        uint32_t nb = md_u32(&r);
                        if (nb > 1000000)
                        {
                            r.bad = 1;
                            break;
                        }
                        r.p += (size_t)nb * 16;
                    }
                    r.p += 1;
                    md_u32(&r);
                }
                if (!r.bad)
                {
                    snprintf(full, sizeof full, "%s%s", mp, nm);
                    md_file(m, full);
                }
            }
            ok = !r.bad;
        }
        free(ix);
        break;
    }
    free(t);
    fclose(f);
    if (!ok)
    {
        m->bad = 1;
        strcpy(m->why, "could not be checked");
    }
    if (wcsstr(m->path, L"LogicMods") || wcsstr(m->path, L"logicmods"))
    {
        m->bad = 1;
        if (!m->why[0])
            strcpy(m->why, "script mod");
    }
}

static int md_find_mount(uint8_t* f, wchar_t** mp)
{
    for (int o = 0x18; o < 0x200; o += 8)
    {
        wchar_t* s = *(wchar_t**)(f + o);
        int l = *(int*)(f + o + 8), m = *(int*)(f + o + 12);
        if (l > 3 && l <= m && m < 1024 && s && !((uintptr_t)s & 1) && !IsBadReadPtr(s, (size_t)l * 2) && !s[l - 1] &&
            !wcsncmp(s, L"../", 3) && s[l - 2] == L'/')
        {
            *mp = s;
            return o;
        }
    }
    return 0;
}

static void md_find(void)
{
    if (g_md_ready)
        return;
    uint8_t* p = *(uint8_t**)(g_base + 0x6D058C0);
    if (!p || IsBadReadPtr(p, 0x100))
        return;
    g_md_ready = 1;
    g_mdn = g_md_nbad = 0;
    int seen = 0;
    for (int d = 0; d < 6 && p && !IsBadReadPtr(p, 0x60); d++, p = *(uint8_t**)(p + 8))
    {
        uint8_t* a = *(uint8_t**)(p + 0x10);
        int n = *(int*)(p + 0x18), mx = *(int*)(p + 0x1C);
        if (n < 5 || n > 2000 || mx < n || !a || ((uintptr_t)a & 7) || IsBadReadPtr(a, (size_t)n * 16))
            continue;
        for (int i = 0; i < n; i++)
        {
            uint8_t* f = *(uint8_t**)(a + i * 16 + 8);
            if (!f || ((uintptr_t)f & 7) || IsBadReadPtr(f, 0x200))
                continue;
            wchar_t* s = NULL;
            for (int o = 8; o < 0x60 && !s; o += 8)
            {
                wchar_t* q = *(wchar_t**)(f + o);
                int l = *(int*)(f + o + 8);
                if (l > 5 && l < 1024 && q && !((uintptr_t)q & 1) && !IsBadReadPtr(q, (size_t)l * 2) && !q[l - 1] &&
                    !_wcsicmp(q + l - 5, L".pak"))
                    s = q;
            }
            if (!s)
                continue;
            seen++;
            char nb[300];
            snprintf(nb, 300, "%ls", s);
            const char* bn = md_base(nb);
            if (md_ours(bn) || g_mdn >= MD_MAX)
                continue;
            ModPak* m = &g_md[g_mdn];
            memset(m, 0, sizeof *m);
            wcsncpy(m->path, s, MAX_PATH - 1);
            snprintf(m->name, sizeof m->name, "%s", bn);
            m->obj = f;
            m->moff = md_find_mount(f, &m->mount);
            if (m->mount)
                m->first = m->mount[0];
            md_scan(m);
            g_mdn++;
            if (m->bad)
                g_md_nbad++;
        }
        break;
    }
}

static void md_names(void)
{
    if (!g_md_ready)
        return;
    char b[800];
    int k = 0;
    b[0] = 0;
    for (int i = 0; i < g_mdn && k < 680; i++)
        k += snprintf(b + k, sizeof b - k, "%s%s", k ? ", " : "", g_md[i].name);
    if (GetModuleHandleA("UE4SS.dll"))
        k += snprintf(b + k, sizeof b - k, "%sUE4SS", k ? ", " : "");
    plog(k ? "Other mods installed: %s" : "No other mods installed%s", b);
}

static void md_switch(int off)
{
    if (off == g_md_off)
        return;
    int n = 0;
    for (int i = 0; i < g_mdn; i++)
    {
        ModPak* m = &g_md[i];
        if (!m->bad || !m->mount || IsBadReadPtr(m->obj, 0x200) || *(wchar_t**)(m->obj + m->moff) != m->mount)
            continue;
        m->mount[0] = off ? L'?' : m->first;
        m->off = off;
        n++;
    }
    g_md_off = off;
    g_md_off_t = GetTickCount();
    if (off)
        for (int i = 0; i < g_mdn; i++)
            if (g_md[i].off)
                plog("Mod switched off for multiplayer: %s", g_md[i].name);
}

static uint8_t* md_front(void)
{
    static uint8_t* w;
    static int want;
    if (w && obj_alive(w) && want == g_md_ask)
        return w;
    w = NULL;
    want = g_md_ask;
    int best = -1, n = 0;
    char a[80];
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int num = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = 0; i < num; i++)
    {
        uint8_t* c = chunks[i >> 16];
        uint8_t* o = c ? *(uint8_t**)(c + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || strcmp(cb_name(*(uint8_t**)(o + 0x10), a), "WBP_MPFront_C") || !strncmp(cb_name(o, a), "Default__", 9))
            continue;
        uint8_t* pg = de_member(o, "Pages");
        if (!pg || !obj_alive(pg))
            continue;
        uint8_t p[32] = {0}, q[32] = {0}, v[32] = {0};
        de_call(pg, "GetActiveWidgetIndex", p);
        de_call(o, "GetParent", q);
        de_call(o, "IsVisible", v);
        int ix = *(int32_t*)p, sc = (*(uint8_t**)q != NULL) * 4 + (v[0] != 0) * 2 + (ix == (want == 2 ? 3 : 2)) * 8 + (ix > 12) * 8;
        n++;
        if (sc > best)
        {
            best = sc;
            w = o;
        }
    };
    return w;
}

static void md_page(int i)
{
    uint8_t* w = md_front();
    uint8_t* pg = w ? de_member(w, "Pages") : NULL;
    uint8_t p[16] = {0};
    memcpy(p, &i, 4);
    if (pg)
        de_call(pg, "SetActiveWidgetIndex", p);
}

static void md_text(const char* n, const char* s)
{
    uint8_t* w = md_front();
    uint8_t* t = w ? de_member(w, n) : NULL;
    uint8_t p[64] = {0};
    if (t && gu_text(s, p))
        de_call(t, "SetText", p);
}

static void md_btn(const char* n, const char* s)
{
    uint8_t* w = md_front();
    uint8_t* b = w ? de_member(w, n) : NULL;
    uint8_t* t = b && obj_alive(b) ? de_member(b, "TextBlock_MainText") : NULL;
    uint8_t p[64] = {0};
    if (t && gu_text(s, p))
        de_call(t, "SetText", p);
}

static void md_go(void)
{
    uint8_t z[64] = {0};
    uint8_t* w = md_front();
    if (w)
        de_call(w, g_md_ask == 2 ? "OnDoJoin" : "OnStart", z);
    g_md_ask = 0;
}

static int md_cmd(const wchar_t* a)
{
    if (!_wcsnicmp(a, L"MODASK ", 7))
    {
        g_md_ask = !_wcsnicmp(a + 7, L"JOIN", 4) ? 2 : 1;
        md_find();
        if (!g_md_nbad || g_md_off)
        {
            md_go();
            return 1;
        }
        md_btn("BtnModCancel", g_md_ask == 2 ? "Cancel Join" : "Cancel Start");
        md_page(13);
        return 1;
    }
    if (!_wcsicmp(a, L"MODOK"))
    {
        md_switch(1);
        md_page(g_md_ask == 2 ? 3 : 2);
        md_go();
        return 1;
    }
    if (!_wcsicmp(a, L"MODCANCEL"))
    {
        md_page(g_md_ask == 2 ? 3 : 2);
        g_md_ask = 0;
        return 1;
    }
    if (!_wcsicmp(a, L"MODBACK"))
    {
        md_page(13);
        return 1;
    }
    if (!_wcsicmp(a, L"MODLIST"))
    {
        static char s[8000];
        int k = 0;
        s[0] = 0;
        for (int i = 0; i < g_mdn && k < 7800; i++)
            if (g_md[i].bad)
                k += snprintf(s + k, sizeof s - k, "%s%s", k ? "\n" : "", g_md[i].name);
        md_text("TxtModList", s);
        md_page(14);
        return 1;
    }
    return 0;
}

static int kb_mode;

static void md_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1000)
        return;
    t = now;
    if (!cb_names)
        return;
    if (!g_md_ready)
    {
        md_find();
        md_names();
    }
    static DWORD idle;
    if (!g_md_off || kb_mode || g_hosting || g_client || g_code[0] || join_busy() || g_join_state == 4 || g_join_state == 5 ||
        g_join_state == 8 || g_join_state == 9 || g_join_state == 10 || g_auto_back)
    {
        idle = 0;
        return;
    }
    if (!idle)
    {
        idle = now;
        return;
    }
    if (now - idle > 1500)
    {
        idle = 0;
        md_switch(0);
    }
}
