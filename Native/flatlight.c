// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef void* (*fnDP)(void*, void*, void*, void*);
typedef void (*fnCvSet)(void*, const wchar_t*, uint32_t);
static fnDP o_DPName;
static fnCvSet o_CvSet;
static void* g_fvt[96];

static void h_CvSet(void* v, const wchar_t* s, uint32_t f)
{
    int off = s && (s[0] == L'0' || s[0] == L'F' || s[0] == L'f');
    if (!off)
    {
        o_CvSet(v, s, f);
        return;
    }
}

static void fl_lock(void)
{
    static int done;
    if (done)
        return;
    void** v = *(void***)(g_base + 0x6BDDAF0);
    if (!v || IsBadReadPtr(v, 8))
        return;
    void** vt = *(void***)v;
    if (IsBadReadPtr(vt, sizeof g_fvt))
        return;
    done = 1;
    int now = ((int (*)(void*))vt[0x90 / 8])(v);
    memcpy(g_fvt, vt, sizeof g_fvt);
    o_CvSet = (fnCvSet)vt[0x80 / 8];
    g_fvt[0x80 / 8] = (void*)h_CvSet;
    *(void***)v = g_fvt;
}

static void* h_DPName(void* a, void* b, void* c, void* d)
{
    void* r = o_DPName(a, b, c, d);
    fl_lock();
    return r;
}

static void fl_hooks(void)
{
    static const uint8_t p[16] = {0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x68, 0x45, 0x33, 0xE4};
    hook_fn("FlatLight", 0x3F38E60, p, sizeof p, (void*)h_DPName, (void**)&o_DPName);
}

static void fg_tick(void* world)
{
    static float was;
    static int on;
    static DWORD at, since;
    DWORD now = GetTickCount();
    if (now - at < 1000)
        return;
    at = now;
    if (!world)
        return;
    wchar_t w[60];
    if (!g_is_flat)
    {
        since = 0;
        if (on)
        {
            on = 0;
            was = 0;
            wcscpy(w, L"r.TonemapperGamma 0");
            run_cmd(world, w);
            wcscpy(w, L"r.EyeAdaptationQuality 2");
            run_cmd(world, w);
        }
        return;
    }
    if (!since)
        since = now;
    if (now - since < 2500)
        return;
    static uint8_t* us;
    if (!us || !obj_live(us))
        us = de_alive_of("TWDGameUserSettings");
    float bias = .5f;
    if (us)
    {
        float r[2] = {.5f, 0};
        if (de_call(us, "GetBrightnessBias", r))
            bias = r[0];
    }
    if (!(bias >= 0 && bias <= 1))
        bias = .5f;
    float g = 2.3f + bias;
    if (on && fabsf(g - was) < .005f)
        return;
    was = g;
    on = 1;
    _snwprintf(w, 60, L"r.TonemapperGamma %.2f", g);
    w[59] = 0;
    int k = run_cmd(world, w);
    wcscpy(w, L"r.EyeAdaptationQuality 0");
    run_cmd(world, w);
}
