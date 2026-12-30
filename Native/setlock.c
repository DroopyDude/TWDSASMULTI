// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int (*o_SlHold)(void*), (*o_SlVoice)(void*);

static int sl_in(void)
{
    return (g_hosting || g_client) && !g_solo;
}

static int h_SlHold(void* s)
{
    return sl_in() ? 0 : o_SlHold(s) & 0xFF;
}

static int h_SlVoice(void* s)
{
    return sl_in() ? 0 : o_SlVoice(s) & 0xFF;
}

static void sl_hook(void)
{
    static int done;
    if (done)
        return;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 2000)
        return;
    t = now;
    uint8_t* lib = de_object("Default__TWDGameUserSettings");
    if (!lib)
        return;
    done = 1;
    void** v = *(void***)lib;
    if ((uint8_t*)v < g_base || (uint8_t*)v > g_base + 0x7000000)
    {
        return;
    }
    void** a[2] = {&v[0x458 / 8], &v[0x490 / 8]};
    void* n[2] = {h_SlHold, h_SlVoice};
    void* o[2];
    for (int i = 0; i < 2; i++)
    {
        DWORD old;
        if (!VirtualProtect(a[i], 8, PAGE_READWRITE, &old))
            return;
        o[i] = *a[i];
        if (i == 0)
            o_SlHold = (int (*)(void*))o[0];
        else
            o_SlVoice = (int (*)(void*))o[1];
        *a[i] = n[i];
        VirtualProtect(a[i], 8, old, &old);
    }
    o_SlHold(lib);
    o_SlVoice(lib);
}

static uint8_t* sl_prog(void)
{
    static uint8_t *c, *lib, *f, *pawn;
    static DWORD t;
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    int ok = c && obj_alive(c);
    if (ok && me == pawn && now - t < 1000)
        return c;
    if (!ok && now - t < 300)
        return NULL;
    t = now;
    if (!lib)
        lib = de_object("Default__TWDFunctionLibrary");
    if (lib && !f)
        f = de_method(lib, "GetTWDGameProgression");
    uint8_t* o = NULL;
    if (f && me)
    {
        uint8_t p[64] = {0};
        if (f[0xB4] > 1)
            memcpy(p, &me, 8);
        o_PE(lib, f, p);
        o = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
        if (o && !obj_alive(o))
            o = NULL;
    }
    if (o)
        pawn = me;
    if (!o)
        o = ok ? c : de_alive_of("TWDGameProgression_BP_C");
    if (o != c)
    {
        c = o;
    }
    return c;
}

static void sl_dump(const char* why)
{
    uint8_t* pr = sl_prog();
    if (!pr || !obj_alive(pr))
        return;
    uint8_t* s = ((uint8_t * (*)(uint8_t*))(g_base + 0x202CCB0))(pr);
    uint8_t* g = *(uint8_t**)(pr + 0x28);
}

static __attribute__((unused)) void sl_keep(void)
{
    if (g_solo || !(g_hosting || g_client) || !gu_pawn())
        return;
    uint8_t* pr = sl_prog();
    if (!pr || !obj_alive(pr))
        return;
    uint8_t* s = ((uint8_t * (*)(uint8_t*))(g_base + 0x202CCB0))(pr);
    uint8_t* f = de_method(pr, "SavePlayerState");
    if (!s || !obj_alive(s) || !f)
    {
        return;
    }
    sl_dump("before");
    uint8_t p[64] = {0};
    memcpy(p, &s, 8);
    o_PE(pr, f, p);
    sl_dump("after");
}

static int sl_get(uint8_t* pr)
{
    uint8_t* f = de_method(pr, "GetDifficultyMode");
    if (!f)
        return -1;
    uint8_t p[16] = {0};
    o_PE(pr, f, p);
    return p[*(uint16_t*)(f + 0xB8)];
}

static int sl_find(const char* const* cn, int n, uint8_t* (*out)[4])
{
    uint8_t* k[4] = {0};
    int c[4] = {0}, tot = 0;
    for (int i = 0; i < n; i++)
        k[i] = de_object(cn[i]);
    memset(out, 0, sizeof(*out) * n);
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int num = *(int32_t*)(g_base + 0x69D50A4);
    char all[120] = "";
    for (int i = 0; i < n; i++)
    {
        if (i)
            strcat(all, "|");
        strcat(all, cn[i]);
    }
    CxF* cf = cx_f(all, 0);
    for (int i = cx_at(cf, 0); i < num; i = cx_at(cf, i + 1))
    {
        uint8_t* q = chunks[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o)
            continue;
        for (int j = 0; j < n; j++)
            if (k[j] && *(uint8_t**)(o + 0x10) == k[j] && obj_live(o) && c[j] < 4 && de_member(o, "WidgetTree"))
            {
                out[j][c[j]++] = o;
                tot++;
            }
    }
    return tot;
}

static void sl_page(void)
{
    static uint8_t* w[4][4];
    static const char* cn[] = {"WBP_OptionsGameplay_C", "WBP_OptionsControls_C", "WBP_OptionsAudio_C", "WBP_OptionsHUD_C"};
    uint8_t* pc = gu_pc();
    if (!pc)
        return;
    uint8_t* ui = *(uint8_t**)(pc + 0x2F08);
    static uint8_t* seen;
    static DWORD t, st;
    static int tries;
    DWORD now = GetTickCount();
    if (!ui || !obj_alive(ui))
    {
        seen = NULL;
        return;
    }
    if (seen != ui)
    {
        seen = ui;
        tries = 0;
        st = now;
        memset(w, 0, sizeof w);
    }
    if (now - t < 150)
        return;
    t = now;
    if (tries < 3 && now - st > (DWORD)tries * 700)
    {
        tries++;
        int n = sl_find(cn, 4, w);
        if (g_is_flat)
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    if (w[i][j])
                    {
                        uint8_t q[16] = {0};
                        q[0] = 1;
                        de_call(w[i][j], "ApplyLightMode", q);
                    }
    }
    if (g_is_flat)
        for (int j = 0; j < 4; j++)
            if (w[0][j] && obj_alive(w[0][j]))
            {
                uint8_t c[64] = {0};
                float col[4] = {1, 1, 1, 1};
                memcpy(c, col, 16);
                uint8_t* b = de_member(w[0][j], "HBOX_Difficulty");
                if (b && obj_alive(b))
                {
                    uint8_t* f = ob_fn(b, "GetChildAt");
                    uint8_t q[32] = {0};
                    if (f)
                    {
                        o_PE(b, f, q);
                        uint8_t* k = *(uint8_t**)(q + ob_at(f, "ReturnValue"));
                        if (k && obj_alive(k) && cb_is(k, "TextBlock"))
                            de_call(k, "SetColorAndOpacity", c);
                    }
                }
                static const char* rd[] = {"Radio_DifStory", "Radio_DifStandard", "Radio_DifAdvanced"};
                for (int i = 0; i < 3; i++)
                {
                    uint8_t* r = de_member(w[0][j], rd[i]);
                    uint8_t* x = r && obj_alive(r) ? de_member(r, "Text") : NULL;
                    if (x && obj_alive(x) && cb_is(x, "TextBlock"))
                        de_call(x, "SetColorAndOpacity", c);
                }
            }
    if (!sl_in())
        return;
    static const char* bx[] = {"HBOX_VoiceImmersion", "HBOX_DelayedPause", "HBOX_Difficulty"};
    for (int j = 0; j < 4; j++)
        if (w[0][j] && obj_alive(w[0][j]))
            for (int i = 0; i < 3; i++)
            {
                uint8_t* b = de_member(w[0][j], bx[i]);
                if (!b || !obj_alive(b))
                    continue;
                if (i < 2)
                    ob_flag(b, "SetVisibility", 1);
                else if (g_client)
                    ob_flag(b, "SetIsEnabled", 0);
            }
}

static void sl_tick(void)
{
    sl_hook();
    sl_page();
    if (!sl_in())
    {
        g_sl_diff = 0;
        return;
    }
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1000)
        return;
    t = now;
    uint8_t* pr = sl_prog();
    if (!pr)
        return;
    int d = sl_get(pr);
    if (d < 0 || d > 2)
        return;
    if (g_hosting)
    {
        g_sl_diff = d + 1;
        return;
    }
    int h = g_cf_valid ? (g_cf[4] >> 2 & 3) : 0;
    if (!h || h - 1 == d)
        return;
    uint8_t* f = de_method(pr, "SetDifficultyMode");
    if (!f)
        return;
    uint8_t p[16] = {0};
    p[0] = (uint8_t)(h - 1);
    o_PE(pr, f, p);
}
