// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    uint8_t* o;
    DWORD t;
} GfHit;

static GfHit gf_h[8];
static int gf_on;

static struct
{
    uint8_t* cls;
    uint8_t* ev;
} gf_ev[24];

static int gf_word(const char* s)
{
    return strcasestr_(s, "Muzzle") || strcasestr_(s, "Exp_") || strcasestr_(s, "Explo") || strcasestr_(s, "Molotov") ||
           strcasestr_(s, "Blast");
}

static int gf_asset(uint8_t* a, char* out, int cap)
{
    char p[256], n[128];
    uint8_t* k = a && obj_alive(a) ? *(uint8_t**)(a + 0x20) : NULL;
    if (!k || !gr_name(k, p, 256) || !gr_name(a, n, 128) || strncmp(p, "/Game/", 6) || strchr(p, '|'))
        return 0;
    return snprintf(out, cap, "%s.%s", p, n) < cap;
}

static uint8_t* gf_ptr(uint8_t* o, const char* want)
{
    char n[90];
    for (uint8_t* c = *(uint8_t**)(o + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        {
            if (*(int32_t*)(p + 0x3C) != 8)
                continue;
            cb_name(p + 0x10, n);
            if (!strcasestr_(n, want))
                continue;
            uint8_t* v = *(uint8_t**)(o + *(int32_t*)(p + 0x4C));
            if (v && !((uintptr_t)v & 7) && !IsBadReadPtr(v, 0x40) && obj_alive(v) && cb_is(v, "AkAudioEvent"))
                return v;
        }
    return NULL;
}

static uint8_t* gf_code(uint8_t* c)
{
    char n[128];
    for (int lv = 0; !CB_BAD(c) && lv < 3; c = *(uint8_t**)(c + 0x40), lv++)
        for (uint8_t* f = *(uint8_t**)(c + 0x48); !CB_BAD(f); f = *(uint8_t**)(f + 0x28))
        {
            uint8_t* s = *(uint8_t**)(f + 0x60);
            int l = *(int32_t*)(f + 0x68);
            if (!s || l < 9 || l > 200000)
                continue;
            for (int i = 0; i + 8 <= l; i++)
            {
                uint8_t* v;
                memcpy(&v, s + i, 8);
                if (((uintptr_t)v & 7) || (uintptr_t)v < 0x100000000ull || (uintptr_t)v > 0x7FFFFFFFFFFFull || IsBadReadPtr(v, 0x40) ||
                    !obj_live(v) || !cb_is(v, "AkAudioEvent"))
                    continue;
                cb_name(v, n);
                if (strcasestr_(n, "Explo") || strcasestr_(n, "Exp_") || strcasestr_(n, "_Exp") || strcasestr_(n, "Detonat") ||
                    strcasestr_(n, "Blast") || strcasestr_(n, "Impact"))
                    return v;
            }
        }
    return NULL;
}

static uint8_t* gf_sound(uint8_t* o, int k)
{
    uint8_t* c = *(uint8_t**)(o + 0x10);
    int f = -1;
    for (int i = 0; i < 24; i++)
    {
        if (gf_ev[i].cls == c)
            return gf_ev[i].ev && obj_alive(gf_ev[i].ev) ? gf_ev[i].ev : NULL;
        if (f < 0 && !gf_ev[i].cls)
            f = i;
    }
    uint8_t* e = NULL;
    if (k)
    {
        e = gf_ptr(o, "Expl");
        if (!e)
            e = gf_code(c);
    }
    else
    {
        static const char* const w[3] = {"FiredRound", "Fired", "Fire"};
        for (int j = 0; j < 3 && !e; j++)
            e = gf_ptr(o, w[j]);
        int i = 0;
        uint8_t* m;
        while (!e && (m = gx_next(&i, CX("SDIWeaponFirearmFireModeComponent", 1))))
        {
            if (*(uint8_t**)(m + 0x20) != o)
                continue;
            for (int j = 0; j < 2 && !e; j++)
                e = gf_ptr(m, w[j]);
        }
    }
    char a[90], b[90];
    if (f >= 0)
    {
        gf_ev[f].cls = c;
        gf_ev[f].ev = e;
    }
    return e;
}

static void gf_pe(uint8_t* o, uint8_t* f)
{
    static uint64_t id;
    if (!cb_names)
        return;
    if (!id)
    {
        id = gu_name("ModeFiredRound");
        if (!id)
            return;
    }
    if (*(uint64_t*)(f + 0x18) != id || !obj_alive(o))
        return;
    int s = -1;
    for (int i = 0; i < 8; i++)
        if (!gf_h[i].o)
        {
            s = i;
            break;
        }
    if (s < 0)
        return;
    gf_h[s].o = o;
    gf_h[s].t = GetTickCount();
}

static void gf_send(uint8_t* p, uint8_t* snd, int k)
{
    char a[300], b[300] = "-", s[760];
    uint8_t* t = de_member(p, "Template");
    if (!gf_asset(t, a, 300))
        return;
    if (snd)
        if (!gf_asset(snd, b, 300))
            strcpy(b, "-");
    float z[3], r[3] = {0}, w[3] = {1, 1, 1};
    fo_spot(p, z);
    sc_vec(p, "K2_GetComponentRotation", r);
    sc_vec(p, "K2_GetComponentScale", w);
    snprintf(s, 760, "V|m|%s|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.2f|%d", my_disp(), a, b, z[0], z[1], z[2], r[0], r[1], r[2], w[0], k);
    tk_post(s);
}

static void gf_tick(void)
{
    gf_on = !g_solo && (g_hosting || g_client) && cb_names;
    if (!gf_on)
        return;
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    if (!me)
    {
        memset(gf_h, 0, sizeof gf_h);
        return;
    }
    for (int q = 0; q < 8; q++)
    {
        GfHit* h = &gf_h[q];
        if (!h->o)
            continue;
        DWORD e = now - h->t;
        if (e > 200 || !obj_alive(h->o))
        {
            h->o = NULL;
            continue;
        }
        int i = 0;
        uint8_t *p, *snd = gf_sound(h->o, 0);
        char n[90];
        while ((p = gx_next(&i, CX("ParticleSystemComponent", 1))))
        {
            if (*(uint8_t**)(p + 0x20) != h->o || !obj_alive(p) || fo_flag(p, "IsActive") != 1)
                continue;
            uint8_t* t = de_member(p, "Template");
            if (!t || !obj_alive(t) || !strcasestr_(cb_name(t, n), "Muzzle"))
                continue;
            gf_send(p, snd, 0);
            h->o = NULL;
            break;
        }
    }
}

static void ab_boom(const float* z);

static void h_Emit(void* ctx, void* stack, void* res)
{
    o_Emit(ctx, stack, res);
    if (!gf_on || !g_hosting || !res || GetCurrentThreadId() != g_main_tid)
        return;
    uint8_t* p = *(uint8_t**)res;
    if (!p || !obj_alive(p) || !cb_is(p, "ParticleSystemComponent"))
        return;
    uint8_t* t = de_member(p, "Template");
    char n[90];
    if (!t || !obj_alive(t) || !gf_word(cb_name(t, n)) || strcasestr_(n, "Muzzle"))
        return;
    uint8_t* by = *(uint8_t**)((uint8_t*)stack + 0x18);
    static uint8_t* last;
    static DWORD lt;
    DWORD now = GetTickCount();
    int again = by == last && now - lt < 1500;
    uint8_t* snd = by && obj_alive(by) && !again ? gf_sound(by, 1) : NULL;
    last = by;
    lt = now;
    gf_send(p, snd, 1);
    {
        float bz[3];
        fo_spot(p, bz);
        ab_boom(bz);
    }
}

static uint8_t* gf_mine[32];
static unsigned gf_mn;

static int gf_ours(uint8_t* p)
{
    for (int i = 0; i < 32; i++)
        if (gf_mine[i] == p)
            return 1;
    return 0;
}

static void gf_hear(char** f, int n)
{
    uint8_t* me = gu_pawn();
    if (!me || n < 13 || !strcmp(f[2], my_disp()))
        return;
    if (g_hosting)
        lz_pass(f, n);
    if (strncmp(f[3], "/Game/", 6) || strstr(f[3], ".."))
        return;
    float z[3], r[3];
    for (int i = 0; i < 3; i++)
    {
        z[i] = (float)atof(f[5 + i]);
        r[i] = (float)atof(f[8 + i]);
    }
    float w = (float)atof(f[11]);
    if (!(w > .05f && w < 20))
        w = 1;
    if (hn_gap(z, wa_loc(me)) > 30000)
        return;
    uint8_t* t = de_load_asset(f[3]);
    if (!t || !cb_is(t, "ParticleSystem"))
        return;
    int i = 0;
    uint8_t* p;
    while ((p = gx_next(&i, CX("ParticleSystemComponent", 1))))
    {
        float v[3];
        if (!obj_alive(p) || de_member(p, "Template") != t || fo_flag(p, "IsActive") != 1 || gf_ours(p))
            continue;
        fo_spot(p, v);
        if (hn_gap(v, z) < 120)
            return;
    }
    uint8_t *gs = de_object("Default__GameplayStatics"), *g = gs ? de_method(gs, "SpawnEmitterAtLocation") : NULL;
    if (!g)
        return;
    _Alignas(16) uint8_t q[256] = {0};
    float sc[3] = {w, w, w};
    memcpy(q + ob_at(g, "WorldContextObject"), &me, 8);
    memcpy(q + ob_at(g, "EmitterTemplate"), &t, 8);
    memcpy(q + ob_at(g, "Location"), z, 12);
    memcpy(q + ob_at(g, "Rotation"), r, 12);
    memcpy(q + ob_at(g, "Scale"), sc, 12);
    q[ob_at(g, "bAutoDestroy")] = 1;
    q[ob_at(g, "bAutoActivateSystem")] = 1;
    o_PE(gs, g, q);
    gf_mine[gf_mn++ & 31] = *(uint8_t**)(q + ob_at(g, "ReturnValue"));
    int snd = 0;
    if (!strncmp(f[4], "/Game/", 6) && !strstr(f[4], ".."))
    {
        uint8_t *e = de_load_asset(f[4]), *ak = de_object("Default__AkGameplayStatics"),
                *a = ak ? de_method(ak, "PostEventAtLocation") : NULL;
        if (e && a && cb_is(e, "AkAudioEvent"))
        {
            _Alignas(16) uint8_t s[256] = {0};
            memcpy(s + ob_at(a, "WorldContextObject"), &me, 8);
            memcpy(s + ob_at(a, "AkEvent"), &e, 8);
            memcpy(s + ob_at(a, "Location"), z, 12);
            o_PE(ak, a, s);
            snd = *(int32_t*)(s + ob_at(a, "ReturnValue"));
        }
    }
}
