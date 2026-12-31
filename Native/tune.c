// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    uint8_t *m, *o;
    int32_t id;
    DWORD at;
} TnOne;

static uint64_t tun_h[4096];
static int tun_hn;
static TnOne tun_q[64];
static int tun_n, tun_on, tun_left;
static DWORD tun_seen, tun_up;
static uint8_t* tun_w;
static double tun_end;
static int tun_new;

static double tun_ms(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER n;
    if (!f.QuadPart)
        QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&n);
    return n.QuadPart * 1000. / f.QuadPart;
}

static void (*o_Voice)(uint8_t*, uint8_t*);
static void* (*o_Line)(uint8_t*, void*, uint8_t, void**, uint8_t);

static void* h_Line(uint8_t* l, void* a, uint8_t s, void** v, uint8_t now)
{
    if (tun_on && GetCurrentThreadId() == g_main_tid)
    {
        uint64_t h = (uint64_t)(uintptr_t)l * 0x9E3779B97F4A7C15ull + s;
        uint16_t* q = *(uint16_t**)a;
        for (int i = 0; q && q[i] && i < 200; i++)
            h = (h ^ q[i]) * 0x100000001B3ull;
        q = *(uint16_t**)v;
        for (int i = 0; q && q[i] && i < 60; i++)
            h = (h ^ q[i]) * 0x100000001B3ull;
        if (!h)
            h = 1;
        uint32_t e = (uint32_t)(h >> 52);
        int k = 0;
        while (tun_h[e] && tun_h[e] != h && k++ < 4096)
            e = (e + 1) & 4095;
        int was = tun_h[e] == h;
        if (!was && (!tun_new || tun_ms() <= tun_end))
        {
            tun_new++;
            if (tun_hn < 4000 && !tun_h[e])
            {
                tun_h[e] = h;
                tun_hn++;
            }
            return o_Line(l, a, s, v, now);
        }
        tun_left += !was;
        if (*v)
            ((void (*)(void*))(g_base + 0x217AD00))(*v);
        return NULL;
    }
    return o_Line(l, a, s, v, now);
}

static int tun_some(uint8_t* m, uint8_t* o, double ms)
{
    tun_left = tun_new = 0;
    tun_end = tun_ms() + ms;
    tun_on = 1;
    o_Voice(m, o);
    tun_on = 0;
    return tun_left;
}

static void h_Voice(uint8_t* m, uint8_t* o)
{
    DWORD now = GetTickCount();
    if (tun_on || !tun_w || GetCurrentThreadId() != g_main_tid || now - tun_seen > 400 || now - tun_up < 6000 || tun_n >= 64 ||
        !obj_alive(m) || !obj_alive(o))
    {
        o_Voice(m, o);
        return;
    }
    if (!tun_n)
    {
        memset(tun_h, 0, sizeof tun_h);
        tun_hn = 0;
    }
    if (!tun_some(m, o, 1))
        return;
    for (int i = 0; i < tun_n; i++)
        if (tun_q[i].o == o)
            return;
    tun_q[tun_n].m = m;
    tun_q[tun_n].o = o;
    tun_q[tun_n].at = now;
    tun_q[tun_n++].id = *(int32_t*)(o + 0xC);
}

typedef struct
{
    const char* n;
    float a, b;
    int mul;
    float was, now;
} TunLow;

static TunLow tun_l[] = {{"r.Shadow.DistanceScale", .7f, .4f, 1, 0, -1},
                         {"r.ViewDistanceScale", .85f, .7f, 1, 0, -1},
                         {"r.CapsuleShadows", 0, 0, 0, 0, -1},
                         {"r.MinScreenRadiusForLights", .05f, .08f, 0, 0, -1},
                         {"r.Shadow.RadiusThreshold", .03f, .06f, 0, 0, -1}};
static int tun_step;

static uint8_t* tun_var(const char* n)
{
    uint8_t* c = *(uint8_t**)(g_base + 0x6ABA128);
    if (!c)
        return NULL;
    wchar_t w[80];
    _snwprintf(w, 80, L"%hs", n);
    w[79] = 0;
    return ((uint8_t * (*)(uint8_t*, const wchar_t*, uint8_t))(*(void***)c)[22])(c, w, 1);
}

static void tun_low(int step)
{
    if (step == tun_step || !gu_pawn())
        return;
    for (int i = 0; i < (int)(sizeof tun_l / sizeof *tun_l); i++)
    {
        TunLow* l = &tun_l[i];
        uint8_t* c = tun_var(l->n);
        if (!c)
            continue;
        float v = ((float (*)(uint8_t*))(*(void***)c)[19])(c);
        if (l->now < 0 || fabsf(v - l->now) > .001f)
        {
            l->was = v;
            l->now = -1;
        }
        if (!step && l->now < 0)
            continue;
        float x = !step ? l->was : l->mul ? l->was * (step > 1 ? l->b : l->a) : step > 1 ? l->b : l->a;
        if (step && !l->mul && l->was > 0 && l->a > 0 && x < l->was)
            x = l->was;
        wchar_t w[40];
        _snwprintf(w, 40, L"%g", x);
        w[39] = 0;
        ((void (*)(uint8_t*, const wchar_t*, uint32_t))(*(void***)c)[16])(c, w, *(uint32_t*)(c + 0x18) & 0xFF000000u);
        l->now = step ? x : -1;
    }
    tun_step = step;
}

static void tun_pace(DWORD now)
{
    static DWORD t, last, good, up;
    static int n, bad, stay;
    static uint8_t* lw;
    DWORD d = now - last;
    last = now;
    if (lw != tun_w)
    {
        lw = tun_w;
        t = now;
        n = bad = stay = 0;
        good = now;
    }
    if (d > 700 || now - tun_up < 15000)
    {
        t = now;
        n = 0;
        return;
    }
    n++;
    if (now - t < 5000)
        return;
    float fps = n * 1000.f / (now - t);
    t = now;
    n = 0;
    if (g_is_flat)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        if (pid != GetCurrentProcessId())
        {
            bad = 0;
            good = now;
            return;
        }
    }
    if (fps < 50)
    {
        good = now;
        if (++bad < 2 || tun_step > 1)
            return;
        bad = -2;
        if (up && now - up < 120000)
            stay = 1;
        tun_low(tun_step + 1);
        static int said;
        if (said++ < 6)
            plog("Low frame rate, %.0f a second. Shadows and things far away are turned down%s", fps, tun_step > 1 ? " more" : " a little");
        return;
    }
    bad = 0;
    if (fps < 57)
        good = now;
    if (!tun_step || stay || now - good < 60000)
        return;
    good = up = now;
    tun_low(tun_step - 1);
    static int back;
    if (back++ < 6)
        plog("The frame rate is good again, %.0f a second. Shadows and things far away go back up", fps);
}

static void tun_tick(void)
{
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    uint8_t* w = me ? actor_world(me) : NULL;
    if (w != tun_w)
    {
        tun_w = w;
        tun_up = now;
        tun_n = 0;
    }
    tun_seen = now;
    if (w)
        tun_pace(now);
    static DWORD t;
    if (!tun_n || !w || now - t < 15)
        return;
    t = now;
    TnOne* e = &tun_q[0];
    int done = !obj_alive(e->m) || !obj_alive(e->o) || *(int32_t*)(e->o + 0xC) != e->id;
    if (!done && (now - e->at > 90000 || tun_hn >= 4000))
    {
        o_Voice(e->m, e->o);
        done = 1;
    }
    if (!done)
        done = !tun_some(e->m, e->o, 1.2);
    if (!done)
        return;
    if (tun_hn > 2500 || tun_n == 1)
    {
        memset(tun_h, 0, sizeof tun_h);
        tun_hn = 0;
    }
    memmove(tun_q, tun_q + 1, --tun_n * sizeof *tun_q);
    if (tun_n)
        tun_q[0].at = now;
}

static void tun_hook(void)
{
    static const uint8_t a[14] = {0x4C, 0x8B, 0xDC, 0x55, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x49, 0x8D, 0x6B, 0xA1},
                         b[15] = {0x48, 0x83, 0xEC, 0x28, 0x8B, 0x81, 0x00, 0x01, 0x00, 0x00, 0x48, 0x89, 0x5C, 0x24, 0x38};
    if (!verify("Voices", 0x1F26E00, a, 14) || !verify("VoiceLine", 0x210F510, b, 15))
        return;
    hook_fn("VoiceLine", 0x210F510, b, 15, (void*)h_Line, (void**)&o_Line);
    hook_fn("Voices", 0x1F26E00, a, 14, (void*)h_Voice, (void**)&o_Voice);
}
