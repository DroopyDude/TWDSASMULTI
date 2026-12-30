// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define CK_MINE "/Game/Blueprints/Recipes/NationalGuardKnifeRecipe_WaveMode.NationalGuardKnifeRecipe_WaveMode_C"
#define CK_SHOP "/Game/Blueprints/Recipes/Online_MamasKnifeRecipe.Online_MamasKnifeRecipe_C"
typedef void* (*fnCkIn)(void*, const uint8_t*);
typedef char (*fnCkTry)(uint8_t*, uint8_t*);
static fnCkIn o_CkIn;
static fnCkTry o_CkTry;
static fnExec o_CkAll;
static uint8_t *ck_cls, *ck_cdo;
static uint64_t ck_mine, ck_shop;
static int ck_ok;
static const uint8_t ck_guid[16] = {0xb6, 0x51, 0x9f, 0xc9, 0x01, 0x65, 0xea, 0x47, 0xae, 0x87, 0x6f, 0xd9, 0xd0, 0x7c, 0x01, 0x18};
static const uint8_t ck_out[16] = {0xd5, 0xa1, 0xc3, 0xe2, 0x7b, 0x4f, 0x9a, 0x4e, 0x8c, 0x66, 0x25, 0xde, 0xc0, 0xff, 0xee, 0x2a};

static const struct
{
    uint8_t g[16];
    int32_t n;
} ck_cost[3] = {{{0xcd, 0xa2, 0xdc, 0x2d, 0x29, 0x5d, 0x19, 0x42, 0xbc, 0xa3, 0x68, 0xd1, 0x5e, 0xcd, 0x66, 0x3a}, 4},
                {{0xfc, 0x43, 0xf2, 0x47, 0x61, 0xcb, 0x8d, 0x40, 0xb4, 0x89, 0xa0, 0xf4, 0xda, 0x59, 0xd3, 0x1b}, 12},
                {{0xc1, 0x0a, 0xe0, 0x03, 0xd9, 0xf3, 0x71, 0x4a, 0x9b, 0x45, 0x23, 0xcd, 0x99, 0xec, 0x16, 0x30}, 12}};

static int tb_price(const uint8_t* g, uint8_t* coin);

static void* h_CkIn(void* out, const uint8_t* g)
{
    if (g_trial)
    {
        uint8_t c[16];
        int32_t n = tb_price(g, c);
        if (n > 0)
        {
            uint8_t* m = (uint8_t*)out;
            memset(m, 0, 0x50);
            *(int32_t*)(m + 0x2C) = 0x80;
            *(int32_t*)(m + 0x30) = -1;
            ((void* (*)(void*, const void*, const void*))(g_base + 0x2009AD0))(m, c, &n);
            return out;
        }
    }
    if (!ck_ok || g_trial || memcmp(g, ck_guid, 16))
        return o_CkIn(out, g);
    uint8_t* m = (uint8_t*)out;
    memset(m, 0, 0x50);
    *(int32_t*)(m + 0x2C) = 0x80;
    *(int32_t*)(m + 0x30) = -1;
    for (int i = 0; i < 3; i++)
    {
        int32_t n = ck_cost[i].n;
        ((void* (*)(void*, const void*, const void*))(g_base + 0x2009AD0))(m, ck_cost[i].g, &n);
    }
    return out;
}

static void* ck_malloc(size_t n)
{
    uint8_t** a = *(uint8_t***)(g_base + 0x6C40A10);
    return a ? ((void* (*)(void*, size_t, uint32_t))(*(void***)a)[2])(a, n, 16) : NULL;
}

static uint8_t* iv_add(uint8_t* me)
{
    static uint8_t* f;
    if (!f)
        f = de_method(me, "AddInventoryItem");
    if (!f)
        f = de_find("AddInventoryItem", "SDIInventoryHolderInterface");
    return f;
}

static int sn_wait;

static void ck_text(uint8_t* d, const uint8_t* s)
{
    uint8_t* c = *(uint8_t**)(s + 8);
    if (!c)
        return;
    InterlockedIncrement((volatile LONG*)(c + 8));
    memcpy(d, s, 0x18);
}

#define SN_CLASS "/Game/TWDMP_W/BP_Melee_Crafted_ImASinner.BP_Melee_Crafted_ImASinner_C"
#define SN_NAME "I'm a Sinner"
#define SN_ABOUT "Sharp at both ends. We must make our point known."
#define SN_ART "/Game/TWDMP/Weapons/T_UI_RecipeSinner.T_UI_RecipeSinner"
static const uint8_t sn_like[16] = {0x1f, 0xa9, 0x2d, 0x96, 0xed, 0xf6, 0x7e, 0x4c, 0xa1, 0xcf, 0xbe, 0x68, 0x0d, 0xbf, 0xae, 0xf5};

static void* sn_copy(const void* s, size_t n)
{
    if (!s || !n)
        return NULL;
    void* d = ck_malloc(n);
    if (d)
        memcpy(d, s, n);
    return d;
}

static void sn_str(uint8_t* f, const wchar_t* s)
{
    int n = (int)wcslen(s) + 1;
    void* d = sn_copy(s, (size_t)n * 2);
    *(void**)f = d;
    *(int32_t*)(f + 8) = d ? n : 0;
    *(int32_t*)(f + 12) = d ? n : 0;
}

static void sn_none(uint8_t* m)
{
    memset(m, 0, 0x50);
    *(int32_t*)(m + 0x2C) = 0x80;
    *(int32_t*)(m + 0x30) = -1;
}

static void sn_map(uint8_t* m, int st)
{
    int mx = *(int32_t*)(m + 12), bits = *(int32_t*)(m + 0x2C), hs = *(int32_t*)(m + 0x48);
    if (*(int32_t*)(m + 8) < 1 || mx < 1)
    {
        sn_none(m);
        return;
    }
    *(void**)m = sn_copy(*(void**)m, (size_t)mx * st);
    if (*(void**)(m + 0x20))
        *(void**)(m + 0x20) = sn_copy(*(void**)(m + 0x20), (size_t)bits / 8);
    if (*(void**)(m + 0x40))
        *(void**)(m + 0x40) = sn_copy(*(void**)(m + 0x40), (size_t)hs * 4);
}

static int sn_named(uint8_t* f, const wchar_t* s)
{
    wchar_t* d = *(wchar_t**)f;
    int n = *(int32_t*)(f + 8);
    return d && n == (int)wcslen(s) + 1 && !IsBadReadPtr(d, (size_t)n * 2) && !wcscmp(d, s);
}

static int sn_add(uint8_t* m)
{
    enum
    {
        SZ = 0x230,
        NX = 0x228
    };

    uint8_t* d = *(uint8_t**)m;
    int n = *(int32_t*)(m + 8), hs = *(int32_t*)(m + 0x48), src = -1;
    int32_t* h = *(int32_t**)(m + 0x40);
    if (!h)
        h = (int32_t*)(m + 0x38);
    if (!d || n < 100 || n > 60000 || hs < 1 || hs > 262144 || (hs & (hs - 1)) || *(int32_t*)(m + 0x34) != 0 ||
        *(int32_t*)(m + 0x28) != n || IsBadReadPtr(d, (size_t)n * SZ) || IsBadReadPtr(h, (size_t)hs * 4))
    {
        return 0;
    }
    for (int i = 0; i < n; i++)
    {
        if (!memcmp(d + (size_t)i * SZ, ck_out, 16))
            return 2;
        if (!memcmp(d + (size_t)i * SZ, sn_like, 16))
            src = i;
    }
    if (src < 0 || !sn_named(d + (size_t)src * SZ + 16, L"BP_Melee_Crafted_NationalGuard_Knife_C"))
    {
        return 0;
    }
    for (int i = 0; i < n; i++)
    {
        int32_t x = *(int32_t*)(d + (size_t)i * SZ + NX);
        if (x < -1 || x >= n)
        {
            return 0;
        }
    }
    for (int b = 0; b < hs; b++)
        if (h[b] < -1 || h[b] >= n)
            return 0;
    uint8_t* nd = (uint8_t*)ck_malloc((size_t)(n + 64) * SZ);
    if (!nd)
        return 0;
    memcpy(nd, d, (size_t)n * SZ);
    uint8_t* e = nd + (size_t)n * SZ;
    memcpy(e, nd + (size_t)src * SZ, SZ);
    int words = (n + 64 + 31) / 32;
    uint32_t* bits = *(uint32_t**)(m + 0x20);
    if (!bits || *(int32_t*)(m + 0x2C) <= n)
    {
        uint32_t* nb = (uint32_t*)ck_malloc((size_t)words * 4);
        if (!nb)
            return 0;
        memset(nb, 0, (size_t)words * 4);
        memcpy(nb, bits ? bits : (uint32_t*)(m + 0x10), (size_t)((n + 31) / 32) * 4);
        *(uint32_t**)(m + 0x20) = nb;
        *(int32_t*)(m + 0x2C) = words * 32;
        bits = nb;
    }
    memcpy(e, ck_out, 16);
    sn_str(e + 16, L"BP_Melee_Crafted_ImASinner_C");
    {
        char a[160];
        uint64_t k = *(uint64_t*)(e + 72 + 0x10);
        cb_name((uint8_t*)&k - 0x18, a);
    }
    uint64_t path = gu_name(SN_CLASS);
    memset(e + 72, 0, 0x28);
    *(int32_t*)(e + 72) = -1;
    memcpy(e + 72 + 0x10, &path, 8);
    uint8_t *gr = e + 152, *tx = gr + 0x50, *rt = tx + 0x50, *im = rt + 0x50, *nu = im + 0x50;
    sn_map(gr, 32);
    {
        uint8_t* q = *(uint8_t**)gr;
        for (int i = 0; q && i < *(int32_t*)(gr + 8); i++)
        {
            uint8_t* v = q + i * 32 + 8;
            *(void**)v = sn_copy(*(void**)v, (size_t) * (int32_t*)(v + 12) * 16);
        }
    }
    sn_map(tx, 80);
    {
        uint8_t* q = *(uint8_t**)tx;
        for (int i = 0; q && i < *(int32_t*)(tx + 8); i++)
        {
            char a[80];
            uint8_t* v = q + i * 80;
            cb_name(v - 0x18, a);
            sn_str(v + 8 + 16, L"TWDMP");
            sn_str(v + 8 + 32, !strcmp(a, "DisplayName") ? L"SinnerName" : L"SinnerAbout");
            wchar_t w[96];
            _snwprintf(w, 96, L"%hs", !strcmp(a, "DisplayName") ? SN_NAME : SN_ABOUT);
            if (!strcmp(a, "DisplayName") || !strcmp(a, "Description"))
                sn_str(v + 8 + 48, w);
            else
            {
                wchar_t z[2] = {0};
                sn_str(v + 8 + 48, z);
            };
        }
    }
    sn_none(rt);
    sn_map(im, 56);
    sn_map(nu, 20);
    *(int32_t*)(e + NX) = -1;
    *(int32_t*)(e + NX + 4) = 0;
    for (int b = 0; b < hs; b++)
    {
        int32_t* l = &h[b];
        int g = 0;
        while (*l != -1 && *l != n && g++ < 4096)
            l = (int32_t*)(nd + (size_t)*l * SZ + NX);
        if (*l == -1)
            *l = n;
    }
    bits[n / 32] |= 1u << (n % 32);
    *(uint8_t**)m = nd;
    *(int32_t*)(m + 8) = n + 1;
    *(int32_t*)(m + 12) = n + 64;
    *(int32_t*)(m + 0x28) = n + 1;
    return 1;
}

static int sn_list(void)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), ok = 0;
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !cb_is(o, "AssetDatabase_AutoGenerated_C"))
            continue;
        int a = cb_prop(o, "Assets");
        if (!a)
            continue;
        int r = sn_add(o + a);
        if (r)
            ok++;
    }
    return ok;
}

static uint8_t sn_was[104], sn_now[104];

static void sn_trial(void)
{
    static int on;
    int w = g_trial != 0;
    if (!ck_ok || !ck_cdo || w == on)
        return;
    on = w;
    uint8_t* d = ck_cdo;
    int in = cb_prop(d, "InputInfo"), ou = cb_prop(d, "OutputInfo"), nm = cb_prop(d, "RecipeName"), ds = cb_prop(d, "RecipeUIDescription"),
        im = cb_prop(d, "RecipeUIImage"), en = cb_prop(d, "OnlineEntitlementName");
    const uint8_t* s = w ? sn_was : sn_now;
    uint8_t* o = *(uint8_t**)(d + ou);
    if (!o)
        return;
    memcpy(d + in, s, 16);
    memcpy(o, s + 16, 20);
    memcpy(d + nm, s + 40, 24);
    memcpy(d + ds, s + 64, 24);
    memcpy(d + im, s + 88, 8);
    if (en)
        memcpy(d + en, s + 96, 8);
}

static void ck_setup(void)
{
    static DWORD t;
    static int tries;
    DWORD now = GetTickCount();
    if (ck_ok || tries > 20 || now - t < 3000)
        return;
    t = now;
    tries++;
    uint8_t* k = de_load_asset(SN_CLASS);
    if (!k)
    {
        return;
    }
    if (!sn_list())
    {
        return;
    }
    uint8_t* c = de_load_asset(CK_MINE);
    uint8_t* d = de_object("Default__NationalGuardKnifeRecipe_WaveMode_C");
    if (!c || !d)
        return;
    int in = cb_prop(d, "InputInfo"), ou = cb_prop(d, "OutputInfo"), nm = cb_prop(d, "RecipeName"), ds = cb_prop(d, "RecipeUIDescription"),
        im = cb_prop(d, "RecipeUIImage"), en = cb_prop(d, "OnlineEntitlementName"), ex = cb_prop(d, "ExportData");
    if (!in || !ou || !nm || !ds || !im || !ex)
        return;
    uint8_t* o = *(uint8_t**)(d + ou);
    if (!o || *(int32_t*)(d + ou + 8) < 1 || memcmp(d + ex, ck_guid, 16))
    {
        tries = 99;
        return;
    }
    memcpy(sn_was, d + in, 16);
    memcpy(sn_was + 16, o, 20);
    memcpy(sn_was + 40, d + nm, 24);
    memcpy(sn_was + 64, d + ds, 24);
    memcpy(sn_was + 88, d + im, 8);
    if (en)
        memcpy(sn_was + 96, d + en, 8);
    uint8_t tn[64] = {0}, ta[64] = {0};
    uint8_t* art = de_load_asset(SN_ART);
    if (!gu_text(SN_NAME, tn) || !gu_text(SN_ABOUT, ta) || !art)
    {
        return;
    }
    uint8_t* a = (uint8_t*)ck_malloc(0x14 * 3);
    if (!a)
        return;
    for (int i = 0; i < 3; i++)
    {
        memcpy(a + i * 0x14, ck_cost[i].g, 16);
        *(int32_t*)(a + i * 0x14 + 16) = ck_cost[i].n;
    }
    *(uint8_t**)(d + in) = a;
    *(int32_t*)(d + in + 8) = 3;
    *(int32_t*)(d + in + 12) = 3;
    memcpy(o, ck_out, 16);
    *(int32_t*)(o + 16) = 1;
    if (en)
        memset(d + en, 0, 8);
    ck_text(d + nm, tn);
    ck_text(d + ds, ta);
    memcpy(d + im, &art, 8);
    memcpy(sn_now, d + in, 16);
    memcpy(sn_now + 16, o, 20);
    memcpy(sn_now + 40, d + nm, 24);
    memcpy(sn_now + 64, d + ds, 24);
    memcpy(sn_now + 88, d + im, 8);
    ck_cls = c;
    ck_cdo = d;
    ck_mine = gu_name(CK_MINE);
    ck_shop = gu_name(CK_SHOP);
    ck_ok = ck_mine != 0;
}

static uint8_t* ck_field(uint8_t* o, const char* n)
{
    char a[80];
    for (uint8_t* c = *(uint8_t**)(o + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!strcmp(cb_name(p + 0x10, a), n))
                return p;
    return NULL;
}

static void sn_noflip(void)
{
    static DWORD t;
    static uint8_t* c;
    DWORD now = GetTickCount();
    if (now - t < 2000)
        return;
    t = now;
    if (!c || !obj_live(c))
    {
        c = de_load_asset(SN_CLASS);
        if (!c)
            return;
    }
    int g = 0, was = 0, n = 0;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(CX("BP_Melee_Crafted_ImASinner_C", 0), 0); i < nn; i = cx_at(CX("BP_Melee_Crafted_ImASinner_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || *(uint8_t**)(o + 0x10) != c)
            continue;
        if (!g)
            g = cb_prop(o, "GripSwaps");
        if (!g)
            return;
        int32_t* m = (int32_t*)(o + g + 8);
        if (*m > 0)
        {
            was = *m;
            *m = 0;
            n++;
        }
    }
}

static void sn_slot(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1200)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    static uint8_t* rc;
    static uint8_t* cards[160];
    int n = 0;
    for (int i = cx_at(CX("BP_Recipe_C", 0), 0); i < nn && n < 160; i = cx_at(CX("BP_Recipe_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o)
            continue;
        uint8_t* c = *(uint8_t**)(o + 0x10);
        if (rc ? c != rc : 1)
        {
            if (rc)
                continue;
            char a[80];
            if (strcmp(cb_name(c, a), "BP_Recipe_C"))
                continue;
            rc = c;
        }
        if (!obj_live(o) || actor_world(o) != w)
            continue;
        cards[n++] = o;
    }
    for (int i = 0; i < n; i++)
    {
        uint8_t* s = de_member(cards[i], "BP_OwningStation");
        char a[80];
        if (!s || !obj_live(s) || strcmp(cb_name(*(uint8_t**)(s + 0x10), a), "BP_CH2ProgressStation_01_C"))
            continue;
        float p[4] = {0}, so[4] = {0};
        de_call(cards[i], "K2_GetActorLocation", p);
        de_call(s, "K2_GetActorLocation", so);
        float dx = p[0] - so[0], dy = p[1] - so[1], dz = p[2] - so[2];
        if (dx * dx + dy * dy + dz * dz < 400.f * 400.f)
            continue;
        uint8_t* rt = de_member(cards[i], "RecipeType");
        if (g_trial && rt == ck_cls)
        {
            uint8_t z[16] = {0};
            de_call(cards[i], "K2_DestroyActor", z);
            continue;
        }
        static const char* rn[3] = {"TopRowRecipes", "MiddleRowRecipes", "ThirdRowRecipes"};
        float l[4][4] = {{0}}, f[4] = {0}, r[4] = {0};
        int ok = 1;
        for (int k = 0; k < 3; k++)
        {
            uint8_t* c = de_member(s, rn[k]);
            if (!c || !obj_live(c))
            {
                ok = 0;
                break;
            }
            de_call(c, "K2_GetComponentLocation", l[k]);
            if (k == 2)
            {
                de_call(c, "GetForwardVector", f);
                de_call(c, "K2_GetComponentRotation", r);
            }
        }
        if (!ok)
            continue;
        for (int e = 0; e < 3; e++)
            l[3][e] = l[2][e] * 2 - l[1][e];
        int sp = cb_prop(s, "Spacing"), pr = cb_prop(s, "RecipesPerRow");
        float gap = sp ? *(float*)(s + sp) : 12.f;
        int per = pr ? *(int32_t*)(s + pr) : 5;
        if (per < 1 || per > 12)
            per = 5;
        int done = 0;
        for (int k = 0; k < 4 && !done; k++)
            for (int c = 0; c < per && !done; c++)
            {
                float d = c * gap + 10.f, v[3] = {l[k][0] + f[0] * d, l[k][1] + f[1] * d, l[k][2] + f[2] * d};
                int busy = 0;
                for (int j = 0; j < n; j++)
                {
                    float u[4] = {0};
                    if (j == i || de_member(cards[j], "BP_OwningStation") != s)
                        continue;
                    de_call(cards[j], "K2_GetActorLocation", u);
                    if (fabsf(u[0] - v[0]) + fabsf(u[1] - v[1]) + fabsf(u[2] - v[2]) < gap * .7f)
                        busy = 1;
                }
                if (busy)
                    continue;
                uint8_t* m = de_method(cards[i], "K2_SetActorLocationAndRotation");
                if (!m)
                    return;
                float cr[4] = {0};
                for (int j = 0; j < n; j++)
                {
                    float u[4] = {0};
                    if (j == i || de_member(cards[j], "BP_OwningStation") != s)
                        continue;
                    de_call(cards[j], "K2_GetActorLocation", u);
                    if (fabsf(u[0] - so[0]) + fabsf(u[1] - so[1]) + fabsf(u[2] - so[2]) > 500.f)
                        continue;
                    de_call(cards[j], "K2_GetActorRotation", r);
                    break;
                }
                de_call(cards[i], "K2_GetActorRotation", cr);
                uint8_t q[512] = {0};
                memcpy(q + ob_at(m, "NewLocation"), v, 12);
                memcpy(q + ob_at(m, "NewRotation"), r, 12);
                int tp = ob_parm(m, "bTeleport");
                if (tp > 0)
                    q[tp] = 1;
                o_PE(cards[i], m, q);
                done = 1;
                if (rt)
                    cb_name(rt, a);
            }
    }
}

static void ck_tough(void)
{
    static int done;
    static DWORD t;
    static int tries;
    DWORD now = GetTickCount();
    if (done || tries > 20 || now - t < 3000)
        return;
    t = now;
    tries++;
    uint8_t* c = de_load_asset(SN_CLASS);
    if (!c)
        return;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), hit = 0, parts = 0;
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || *(uint8_t**)(o + 0x20) != c || !cb_is(o, "TWDWeaponHitCapsuleComponent"))
            continue;
        uint8_t* f = ck_field(o, "StabSettings");
        if (!f)
            continue;
        parts++;
        {
            int md = cb_prop(o, "StabMaxDepth");
            if (md)
                *(float*)(o + md) = 9.f;
        }
        uint8_t* m = o + *(int32_t*)(f + 0x4C);
        uint8_t* d = *(uint8_t**)m;
        int n = *(int32_t*)(m + 8), st = *(int32_t*)(f + 0x9C);
        if (!d || n < 1 || n > 16 || st < 0x40 || st > 0x2000 || IsBadReadPtr(d, (size_t)n * st))
        {
            continue;
        }
        for (int k = 0; k + 4 <= n * st; k += 4)
        {
            float* v = (float*)(d + k);
            if (fabsf(*v - 6.66f) < .001f)
            {
                *v = 4.f;
                hit++;
            }
        }
    }
    done = parts > 0;
}

static void ck_soft(uint8_t* p, uint64_t n)
{
    memset(p, 0, 0x28);
    *(int32_t*)p = -1;
    memcpy(p + 0x10, &n, 8);
}

static int ck_in(uint8_t* set)
{
    uint8_t p[0x28];
    int32_t id = -1;
    ck_soft(p, ck_mine);
    ((int32_t * (*)(void*, int32_t*, void*))(g_base + 0x1380EA0))(set, &id, p);
    return id != -1;
}

static int ck_table(uint8_t* o)
{
    char k[64];
    up_key(o, k);
    return !strcmp(k, "BP_CH2ProgressStation_01_C");
}

static int ck_ready(uint8_t* o)
{
    if (g_trial || !ck_ok || !ck_table(o))
        return 0;
    if (ck_in(o + 0x68))
        return 1;
    uint8_t p[0x28];
    int32_t id = -1;
    ck_soft(p, ck_mine);
    ((void* (*)(void*, int32_t*, void*))(g_base + 0x2009FF0))(o + 0x68, &id, p);
    return 1;
}

static int ck_story(int n)
{
    uint8_t* pr = sl_prog();
    uint8_t* f = pr ? de_method(pr, "GetStoryBool") : NULL;
    if (!f)
        return -1;
    uint8_t p[64] = {0};
    int k = ob_parm(f, "StoryKey"), v = ob_parm(f, "Value");
    if (k < 0 || v < 0)
        return -1;
    p[k] = (uint8_t)n;
    o_PE(pr, f, p);
    return p[v] != 0;
}

static int ck_wait, ck_self, ck_seen;

static void ck_taken(void)
{
    if (ck_wait)
        return;
    ck_wait = 1;
}

static char h_CkTry(uint8_t* o, uint8_t* p)
{
    if (!ck_ok || *(uint64_t*)(p + 0x10) != ck_mine)
        return o_CkTry(o, p);
    if (!ck_ready(o))
        return 0;
    if (ck_self)
        return o_CkTry(o, p);
    if (ck_in(o + 0xC0) || ck_wait)
        return 0;
    if (g_client)
    {
        tk_post("V|P|1");
        ck_wait = 1;
    }
    else
        ck_taken();
    ck_seen = 1;
    return 1;
}

static void h_CkAll(void* o, void* st, void* res)
{
    int r = ck_ready((uint8_t*)o);
    o_CkAll(o, st, res);
    if (!r || !res)
        return;
    uint8_t* d = *(uint8_t**)res;
    int n = *(int32_t*)((uint8_t*)res + 8), a = -1, b = -1;
    for (int i = 0; d && i < n; i++)
    {
        uint64_t v = *(uint64_t*)(d + i * 0x30 + 0x10);
        if (v == ck_mine)
            a = i;
        if (v == ck_shop)
            b = i;
    }
    if (a < 0 || b < 0)
        return;
    uint8_t t[0x28];
    memcpy(t, d + a * 0x30, 0x28);
    memcpy(d + a * 0x30, d + b * 0x30, 0x28);
    memcpy(d + b * 0x30, t, 0x28);
}

static uint8_t* ck_station(void)
{
    if (!up_on || !obj_alive(up_o[0]))
        up_scan();
    for (int i = 0; i < up_on; i++)
        if (obj_alive(up_o[i]) && ck_table(up_o[i]))
            return up_o[i];
    return NULL;
}

static void ck_popup(void)
{
    uint8_t* pc = gu_pc();
    uint8_t* f = pc ? de_method(pc, "GetHMDCamera") : NULL;
    if (!f)
        return;
    uint8_t p[64] = {0};
    o_PE(pc, f, p);
    uint8_t* h = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    if (!h || !obj_alive(h))
    {
        return;
    }
    uint8_t q[16] = {0};
    memcpy(q, &ck_cls, 8);
    int r = de_call(h, "EventOnRecipeUnlocked", q);
}

static int ck_unlock(void)
{
    uint8_t* o = ck_station();
    if (!ck_ok || !o || !ck_ready(o) || ck_in(o + 0xC0))
        return 0;
    uint8_t* f = de_method(o, "TrySpecificUnlock");
    if (!f)
        return 0;
    uint8_t p[128];
    memset(p, 0, 128);
    ck_soft(p, ck_mine);
    ck_self = 1;
    o_PE(o, f, p);
    ck_self = 0;
    return ck_in(o + 0xC0);
}

#define CK_CLUE "Queen of the skyline. Even she had paperwork."
#define CK_LETTER "/Game/Blueprints/Interactables/Props/BP_Note_MamaToDroopy.BP_Note_MamaToDroopy_C"

static int ck_link(uint8_t* m, uint8_t* key, const uint8_t* text)
{
    enum
    {
        SZ = 0x28,
        NX = 0x20
    };

    uint8_t* d = *(uint8_t**)m;
    int n = *(int32_t*)(m + 8), hs = *(int32_t*)(m + 0x48);
    int32_t* h = *(int32_t**)(m + 0x40);
    if (!h)
        h = (int32_t*)(m + 0x38);
    if (!d || n < 2 || n > 256 || hs < 1 || hs > 1024 || (hs & (hs - 1)) || *(int32_t*)(m + 0x34) != 0)
        return 0;
    if (IsBadReadPtr(d, (size_t)n * SZ) || IsBadReadPtr(h, (size_t)hs * 4))
        return 0;
    for (int i = 0; i < n; i++)
        if (*(uint8_t**)(d + i * SZ) == key)
            return 2;
    static uint8_t reach[256];
    memset(reach, 0, sizeof reach);
    for (int b = 0; b < hs; b++)
        for (int e = h[b], g = 0; e != -1; e = *(int32_t*)(d + e * SZ + NX))
        {
            if (e < 0 || e >= n || g++ > n || reach[e])
                return 0;
            reach[e] = 1;
        }
    for (int i = 0; i < n; i++)
        if (!reach[i])
            return 0;
    int v = n - 1;
    for (int b = 0; b < hs; b++)
        for (int32_t* e = &h[b]; *e != -1; e = (int32_t*)(d + *e * SZ + NX))
            if (*e == v)
            {
                *e = *(int32_t*)(d + v * SZ + NX);
                goto cut;
            }
    return 0;
cut:
    *(uint8_t**)(d + v * SZ) = key;
    ck_text(d + v * SZ + 8, text);
    *(int32_t*)(d + v * SZ + NX) = -1;
    for (int b = 0; b < hs; b++)
    {
        int32_t* e = &h[b];
        while (*e != -1 && *e != v)
            e = (int32_t*)(d + *e * SZ + NX);
        *e = v;
    }
    return 1;
}

static void ck_clue(void)
{
    static uint8_t text[64];
    static int ready, said;
    static DWORD t;
    DWORD now = GetTickCount();
    if (!ck_ok || now - t < 500)
        return;
    t = now;
    if (!ready)
    {
        if (!gu_text(CK_CLUE, text))
            return;
        ready = 1;
    }
    for (int i = 0; i < g_skn[SK_PAGE]; i++)
    {
        uint8_t* w = g_sk[SK_PAGE][i];
        if (!obj_alive(w))
            continue;
        uint8_t* r = de_member(w, "BP_Recipe");
        if (!r || !obj_alive(r) || de_member(r, "RecipeType") != ck_cls)
            continue;
        int c = cb_prop(w, "FindableRecipeClues");
        if (!c)
            continue;
        int k = ck_link(w + c, ck_cls, text);
        if (k == 1)
        {
            uint8_t p[16] = {0};
            de_call(r, "UpdateWidgets", p);
        }
    }
}

static uint8_t* ck_paper;
static int lm_flag(uint8_t* o, const char* n, int v);

static void ck_journal(void)
{
    uint8_t* c = de_load_asset(CK_LETTER);
    uint8_t* pr = sl_prog();
    if (!c || !pr)
    {
        return;
    }
    uint8_t* hf = de_method(pr, "HasNoteInNotebook");
    uint8_t* af = de_method(pr, "AddNoteToNotebook");
    if (!hf || !af)
        return;
    uint8_t h[32] = {0};
    memcpy(h, &c, 8);
    o_PE(pr, hf, h);
    if (h[*(uint16_t*)(hf + 0xB8)])
        return;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t* t = NULL;
    for (int i = 0; i < nn && !t; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !cb_is(o, "TWDLookAtComponent"))
            continue;
        uint8_t* u = *(uint8_t**)(o + 0x20);
        if (u && (u == c || *(uint8_t**)(u + 0x20) == c || *(uint8_t**)(u + 0x10) == c))
            t = o;
    }
    int d = t ? cb_prop(t, "SavedNotebookData") : 0;
    if (!d)
    {
        return;
    }
    uint8_t p[128] = {0};
    memcpy(p, t + d, 0x38);
    ck_text(p + 8, t + d + 8);
    memcpy(p + 0x28, &c, 8);
    o_PE(pr, af, p);
    o_PE(pr, hf, h);
}

static int cl_is(uint8_t* o);

static int ck_ours(uint8_t* o, uint8_t* w)
{
    char n[80];
    uint8_t* k = *(uint8_t**)(o + 0x10);
    return k && !strcmp(cb_name(k, n), "BP_Note_MamaToDroopy_C") && obj_live(o) && actor_world(o) == w && !cl_is(o);
}

static void ck_away(uint8_t* c)
{
    uint8_t* me = gu_pawn();
    if (g_client || !me)
        return;
    (void)c;
    uint8_t* l[8];
    int m = 0;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(CX("BP_Note_MamaToDroopy_C", 0), 0); i < nn && m < 8; i = cx_at(CX("BP_Note_MamaToDroopy_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && ck_ours(o, actor_world(me)))
            l[m++] = o;
    }
    for (int i = 0; i < m; i++)
    {
        uint8_t q[16] = {0};
        de_call(l[i], "K2_DestroyActor", q);
    }
    ck_paper = NULL;
}

static void ck_letter_got(void)
{
    ck_journal();
    uint8_t* o = ck_station();
    if (!ck_ok || !o || ck_wait || ck_in(o + 0xC0))
        return;
    ck_ready(o);
    if (g_client)
    {
        tk_post("V|P|1");
        ck_wait = 1;
    }
    else
        ck_taken();
    ck_seen = 1;
    ck_popup();
}

static int tb_ray(uint8_t* w, const float* s, const float* e, float* hit, float* nrm, uint8_t** comp);

static float ck_top(uint8_t* me, float x, float y, float z)
{
    static const float d[5][2] = {{0, 0}, {9, 6}, {-9, 6}, {9, -6}, {-9, -6}};
    float t = -1e9f;
    for (int i = 0; i < 5; i++)
    {
        float s[3] = {x + d[i][0], y + d[i][1], z + 14}, e[3] = {x + d[i][0], y + d[i][1], z - 14}, h[4], n[4];
        uint8_t* c = NULL;
        if (tb_ray(actor_world(me), s, e, h, n, &c) && h[2] > t && h[2] < z + 13)
            t = h[2];
    }
    return t;
}

static void ck_put(uint8_t* me, float x, float y, float z, float yaw)
{
    float top = ck_top(me, x, y, z);
    if (top > z - 14)
        z = top + 1.2f;
    uint8_t* c = de_load_asset(CK_LETTER);
    uint8_t* o = c ? gu_spawn(me, c) : NULL;
    if (!o)
    {
        return;
    }
    uint8_t* f = de_method(o, "K2_SetActorLocationAndRotation");
    if (f)
    {
        uint8_t p[512] = {0};
        float l[3] = {x, y, z}, r[3] = {0, yaw, 0};
        memcpy(p + ob_at(f, "NewLocation"), l, 12);
        memcpy(p + ob_at(f, "NewRotation"), r, 12);
        int tp = ob_parm(f, "bTeleport");
        if (tp > 0)
            p[tp] = 1;
        o_PE(o, f, p);
    }
    int ow = cb_prop(o, "Owner");
    if (ow)
    {
        uint8_t q[16] = {0};
        de_call(o, "SetOwner", q);
    }
    uint8_t* bm = de_member(o, "BP_Mesh");
    if (bm && obj_alive(bm))
    {
        uint8_t q[16] = {0};
        de_call(bm, "SetSimulatePhysics", q);
    }
    ck_paper = o;
}

static void ck_papers(uint8_t* me, uint8_t* x, const char* wn)
{
    static uint8_t* made;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 3000)
        return;
    t = now;
    int tower = strstr(wn, "DT_Tower") != NULL;
    if (!tower)
    {
        made = NULL;
        return;
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(CX("BP_Note_MamaToDroopy_C", 0), 0); i < nn; i = cx_at(CX("BP_Note_MamaToDroopy_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o)
            continue;
        if (ck_ours(o, x))
            ck_paper = o;
    }
    if (g_client || made == x || ck_wait)
        return;
    made = x;
    ck_put(me, 1008, -365, 16210.6f, 264);
}

static void sn_tick(void)
{
    static uint8_t* k[16];
    static float at[16][6];
    static DWORD tt[16];
    static uint8_t side[16];
    static int n;
    static DWORD scan;
    DWORD now = GetTickCount();
    if (now - scan > 900)
    {
        scan = now;
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        uint8_t* f[16];
        int m = 0;
        for (int i = cx_at(CX("BP_Melee_Crafted_ImASinner_C", 0), 0); i < nn && m < 16;
             i = cx_at(CX("BP_Melee_Crafted_ImASinner_C", 0), i + 1))
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            uint8_t* c = o ? *(uint8_t**)(o + 0x10) : NULL;
            char a[80];
            if (!c || !obj_live(o) || strcmp(cb_name(c, a), "BP_Melee_Crafted_ImASinner_C"))
                continue;
            f[m++] = o;
        }
        for (int i = 0; i < 16; i++)
            if (i >= m || f[i] != k[i])
            {
                k[i] = i < m ? f[i] : NULL;
                tt[i] = 0;
                side[i] = 0;
            }
        n = m;
    }
    for (int i = 0; i < n; i++)
    {
        uint8_t* o = k[i];
        if (!o || !obj_alive(o))
            continue;
        int ss = cb_prop(o, "StabState");
        if (ss && o[ss])
        {
            tt[i] = 0;
            continue;
        }
        float p[4] = {0}, r[4] = {0};
        if (!de_call(o, "K2_GetActorLocation", p))
            continue;
        de_call(o, "GetActorForwardVector", r);
        float a[6];
        for (int c = 0; c < 3; c++)
        {
            a[c] = p[c] - r[c] * 8.f;
            a[c + 3] = p[c] + r[c] * 21.f;
        }
        DWORD dt = now - tt[i];
        if (tt[i] && dt < 25)
            continue;
        if (tt[i] && dt < 200)
        {
            float e = 0, g = 0;
            for (int c = 0; c < 3; c++)
            {
                e -= (a[c] - at[i][c]) * r[c];
                g += (a[c + 3] - at[i][c + 3]) * r[c];
            }
            float le = 0, lg = 0;
            for (int c = 0; c < 3; c++)
            {
                le += (a[c] - at[i][c]) * (a[c] - at[i][c]);
                lg += (a[c + 3] - at[i][c + 3]) * (a[c + 3] - at[i][c + 3]);
            }
            e = (e + sqrtf(le) * .6f) * 1000.f / dt;
            g = (g + sqrtf(lg) * .6f) * 1000.f / dt;
            int want = g > e ? 1 : 0;
            if (want != side[i] && (want ? g : e) > 70.f && fabsf(g - e) > 40.f)
            {
                static const char* cn[] = {"BP_TWDWeaponHitCapsule", "BP_NonVRTWDWeaponHitCapsule"};
                int done = 0;
                for (int c = 0; c < 2; c++)
                {
                    uint8_t* w = de_member(o, cn[c]);
                    uint8_t* f = w && obj_alive(w) ? de_method(w, "K2_SetRelativeLocationAndRotation") : NULL;
                    if (!f)
                        continue;
                    uint8_t q[512] = {0};
                    float l[3] = {want ? 19.1f : -6.1f, .2f, 1.08f}, z[3] = {90.f, want ? 0.f : 180.f, 180.f};
                    memcpy(q + ob_at(f, "NewLocation"), l, 12);
                    memcpy(q + ob_at(f, "NewRotation"), z, 12);
                    int tp = ob_parm(f, "bTeleport");
                    if (tp > 0)
                        q[tp] = 1;
                    o_PE(w, f, q);
                    uint8_t h[16] = {0};
                    de_call(w, "ResetMotionHistory", h);
                    done++;
                }
                side[i] = (uint8_t)want;
                static int said;
            }
        }
        memcpy(at[i], a, sizeof a);
        tt[i] = now;
    }
}

static void mk_tick(void)
{
    sn_tick();
    sn_trial();
    ck_clue();
    if (ck_paper)
    {
        static int seen;
        static DWORD off;
        static uint8_t* out;
        if (!obj_alive(ck_paper))
        {
            ck_paper = NULL;
            if (seen && gu_pawn())
                ck_letter_got();
            seen = 0;
            off = 0;
        }
        else
        {
            uint8_t* m = gu_pawn();
            int r = m && cb_held_by(ck_paper) == m;
            DWORD n0 = GetTickCount();
            if (out != ck_paper)
            {
                out = ck_paper;
                uint8_t q[16] = {0};
                int c = de_call(ck_paper, "SetCanBePutInInventorySlot", q);
                uint8_t* lk = de_member(ck_paper, "TWDLookAt");
                int d = 0;
                if (lk && obj_alive(lk))
                {
                    uint8_t z[16] = {0};
                    de_call(lk, "HideLookAtActor", z);
                    memset(z, 0, 16);
                    d = de_call(lk, "SetComponentTickEnabled", z);
                    memset(z, 0, 16);
                    d += de_call(lk, "Deactivate", z);
                    int dr = cb_prop(lk, "DetectionRadius");
                    if (dr)
                        *(float*)(lk + dr) = 0;
                }
                d += lm_flag(ck_paper, "DoGrabLogic", 1) * 10;
            }
            if (g_is_flat && !seen)
            {
                uint8_t* ni = de_member(gu_pc(), "NonVRObjectInteractionActor");
                uint8_t cu[16] = {0};
                if (ni && obj_alive(ni) && de_call(ni, "GetCurrentActor", cu) && *(uint8_t**)cu == ck_paper)
                {
                    uint8_t z[16] = {1};
                    de_call(ck_paper, "SetActorHiddenInGame", z);
                    memset(z, 0, 16);
                    int st = de_call(ni, "StopInteraction", z);
                    seen = 1;
                    off = n0 - 300;
                    r = 0;
                }
            }
            if (r)
            {
                seen = 1;
                off = 0;
            }
            else if (seen && !off)
                off = n0 | 1;
            else if (seen && n0 - off > 250)
            {
                uint8_t* c = ck_paper;
                seen = 0;
                off = 0;
                ck_paper = NULL;
                ck_letter_got();
                if (g_client)
                {
                    tk_post("V|P|2");
                    uint8_t h[16] = {1};
                    de_call(c, "SetActorHiddenInGame", h);
                }
                else
                    ck_away(c);
            }
        }
    }
    static DWORD t, from;
    static uint8_t* w;
    static int had;
    DWORD now = GetTickCount();
    if (now - t < 2000 || !cb_names)
        return;
    t = now;
    static uint8_t* af;
    if (!af)
    {
        af = de_find("GetAllRecipes", "TWDCraftingTableProgression");
        if (af)
        {
            o_CkAll = *(fnExec*)(af + 0xD8);
            *(fnExec*)(af + 0xD8) = h_CkAll;
        }
    }
    ck_tough();
    sn_noflip();
    ck_setup();
    if (!ck_ok)
        return;
    sn_slot();
    uint8_t* o = ck_station();
    if (!o)
        return;
    ck_ready(o);
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* x = actor_world(me);
    char wn[80];
    cb_name(x, wn);
    if (x != w)
    {
        w = x;
        from = now;
        had = ck_in(o + 0xC0);
        if (g_client || had)
            ck_wait = 0;
        return;
    }
    if (now - from < 12000)
        return;
    if (!had && ck_in(o + 0xC0))
    {
        had = 1;
        ck_wait = 0;
        ck_journal();
        if (ck_seen)
            ck_seen = 0;
        else
            ck_popup();
        return;
    }
    if (had)
        return;
    ck_papers(me, x, wn);
    if (g_client || g_solo || !ck_wait)
        return;
    if (ck_story(152) == 1)
        ck_unlock();
    else if (strstr(wn, "Hub"))
    {
        ck_wait = 0;
        ck_seen = 0;
    }
}

static void ck_hooks(void)
{
    static const uint8_t a[19] = {0x40, 0x55, 0x53, 0x56, 0x41, 0x55, 0x41, 0x57, 0x48, 0x8D,
                                  0x6C, 0x24, 0xC9, 0x48, 0x81, 0xEC, 0xA0, 0x00, 0x00};
    static const uint8_t b[19] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x57, 0x48, 0x8D, 0x6C,
                                  0x24, 0xC9, 0x48, 0x81, 0xEC, 0xC0, 0x00, 0x00, 0x00};
    static uint8_t a20[20];
    memcpy(a20, a, 19);
    a20[19] = 0;
    hook_fn("KnifeCost", 0x20D9510, a20, 20, (void*)h_CkIn, (void**)&o_CkIn);
    hook_fn("KnifeUnlock", 0x1FFC2C0, b, 19, (void*)h_CkTry, (void**)&o_CkTry);
}

static void nl_tick(void);
