// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t* gx_next(int* i, CxF* f);

static void tg_say(const char* s)
{
    static char last[80];
    static DWORD t;
    DWORD now = GetTickCount();
    if (!strcmp(last, s) && now - t < 5000)
        return;
    snprintf(last, 80, "%s", s);
    t = now;
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    if ((g_note_t + 1) % NOTE_MAX != g_note_h)
    {
        snprintf(g_note_q[g_note_t], 80, "%s", s);
        g_note_t = (g_note_t + 1) % NOTE_MAX;
    }
    LeaveCriticalSection(&g_lb_cs);
}

static int tg_heard(uint8_t* p)
{
    static int at;
    if (!at)
        at = cb_prop(p, "ReplicatedMovement");
    if (!at)
        return 1;
    float* l = (float*)(p + at + 0x18);
    if (l[0] != 0 || l[1] != 0 || l[2] != 0)
        return 1;
    return 0;
}

static int tg_dead(uint8_t* p)
{
    uint8_t r[32] = {0};
    if (!de_call(p, "IsDeadOrDying", r) || !r[0])
        return 0;
    return !g_client || cb_is(p, "TWDPlayerCharacter") || tg_heard(p);
}

static int tg_all(void)
{
    float mx;
    int n;
    if (!all_together(&mx, &n))
        return 0;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    for (int i = 0; i < k; i++)
        if (tg_dead(l[i]))
            return 0;
    return 1;
}

static int bd_flask(uint8_t* o, uint8_t* f, const char* a, void* parms);

static int tg_flask(uint8_t* o, uint8_t* f, void* parms)
{
    static struct
    {
        uint8_t* c;
        int is;
    } h[512];

    uint8_t* c = *(uint8_t**)(o + 0x10);
    unsigned x = (unsigned)(((uintptr_t)c >> 5) * 2654435761u) >> 23;
    char a[80];
    if (!cb_names || g_solo)
        return 0;
    if (h[x].c != c)
    {
        h[x].c = c;
        h[x].is = !strcmp(cb_name(c, a), "BP_Sleep_Flask_C");
    }
    if (!h[x].is)
        return 0;
    cb_name(f, a);
    static int said;
    if (g_client)
    {
        if (strcmp(a, "NonVRGripPress") && strcmp(a, "OnGripPress") && strcmp(a, "Grab") && strcmp(a, "OnInteractPress") &&
            strcmp(a, "StartConsume"))
            return 0;
        tg_say("The host must sleep until morning.");
        uint16_t r = *(uint16_t*)(f + 0xB8);
        if (parms && r != 0xFFFF && r < 0x200)
            ((uint8_t*)parms)[r] = 0;
        return 1;
    }
    return bd_flask(o, f, a, parms);
}

static void tg_new(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 700)
        return;
    t = now;
    if (!g_hosting || g_solo || !cb_names)
        return;
    uint8_t* me = gu_pawn();
    uint8_t* w = g_world;
    if (!me || !w)
        return;
    static uint8_t* lw;
    static DWORD born;

    static struct
    {
        char who[40];
        DWORD at;
        int done;
    } p[8];

    if (lw != w)
    {
        lw = w;
        born = now;
        memset(p, 0, sizeof p);
    }
    uint8_t* l[8];
    int n = cb_players(me, l);
    char nm[40];
    for (int i = 0; i < n; i++)
    {
        if (l[i] == me || !de_pawn_name(l[i], nm))
            continue;
        int s = -1;
        for (int j = 0; j < 8; j++)
            if (!strcmp(p[j].who, nm))
                s = j;
        if (s < 0)
        {
            for (int j = 0; j < 8 && s < 0; j++)
                if (!p[j].who[0])
                    s = j;
            if (s < 0)
                continue;
            snprintf(p[s].who, 40, "%s", nm);
            p[s].at = now;
            p[s].done = now - born < 25000;
        }
        if (p[s].done || now - p[s].at < 4000)
            continue;
        p[s].done = 1;
        uint8_t* m = de_alive_of("BP_MPRules_C");
        uint8_t* rc = m ? *(uint8_t**)(m + 0x138) : NULL;
        uint8_t* f = de_method(l[i], "K2_TeleportTo");
        if (!rc || !f)
        {
            continue;
        }
        float a[3], b[3];
        memcpy(a, rc + 0x124, 12);
        memcpy(b, *(uint8_t**)(l[i] + 0x138) + 0x124, 12);
        float d = sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]));
        if (fabsf(a[0]) + fabsf(a[1]) < 1.f)
            continue;
        if (d < 400.f)
        {
            continue;
        }
        a[1] += 90.f * (float)(1 + s);
        uint8_t q[128] = {0};
        memcpy(q + gu_at(f, "DestLocation"), a, 12);
        o_PE(l[i], f, q);
    }
}

static DWORD g_scr_from;
static const char* k_tips[] = {"You can communicate from afar! Use the \"Droopy's Walkie\" item in your backpack, and press the button!",
                               "You can attack eachother! Watch your back.. You don't know who to trust.",
                               "Droopy Was Here...",
                               "You can unlock the \"I'm a Sinner\" Crafting Recipe for free once you complete the game!",
                               "You can play on VR and Flat Sessions!",
                               "You can send suggestions to Droopy via the Discord in the Main Menu!"};
static uint8_t* g_tip_on;
static wchar_t g_ws_text[400];
static int g_tip_now;

static void th_set(int on)
{
    static uint8_t* dt;

    static struct
    {
        uint8_t* r;
        uint8_t t[0x18], i[0x10];
    } b[96];

    static int n, is, tip = -1, ot, oi;
    static uint8_t tx[6][0x18];
    static int made;
    static uint64_t icon;
    if (on && dt && !obj_alive(dt))
    {
        n = 0;
        is = 0;
        dt = NULL;
    }
    if (!on && (!is || !dt || !obj_alive(dt)))
    {
        is = 0;
        return;
    }
    if (on && is && tip == g_tip_now)
        return;
    if (!cb_names)
        return;
    if (!dt)
    {
        static DWORD lt;
        if (GetTickCount() - lt < 2000)
            return;
        lt = GetTickCount();
        dt = de_load_asset("/Game/UI/Widgets/DT_LoadingScreenTutorials.DT_LoadingScreenTutorials");
        if (!dt)
            return;
    }
    if (!made)
    {
        for (int i = 0; i < 6; i++)
        {
            uint8_t p[64] = {0};
            if (!gu_text(k_tips[i], p) || !*(uint8_t**)(p + 8))
                return;
            memcpy(tx[i], p, 0x18);
            *(int32_t*)(*(uint8_t**)(p + 8) + 8) += 1000000;
        }
        icon = gu_name("/Game/TWDMP/T_MPNotify.T_MPNotify");
        made = 1;
    }
    int rs = cb_prop(dt, "RowStruct");
    uint8_t* st = rs ? *(uint8_t**)(dt + rs) : NULL;
    if (!st)
        return;
    if (!ot)
    {
        ot = ob_parm(st, "Text");
        oi = ob_parm(st, "Image");
        if (ot <= 0 || oi <= 0)
        {
            made = 0;
            ot = 0;
            return;
        }
    }
    if (!n)
    {
        uint8_t* d = *(uint8_t**)(dt + rs + 8);
        int c = *(int32_t*)(dt + rs + 16);
        for (int i = 0; d && i < c && n < 96; i++)
        {
            uint8_t* w = *(uint8_t**)(d + i * 24 + 8);
            if (!w || IsBadReadPtr(w, 0x60))
                continue;
            b[n].r = w;
            memcpy(b[n].t, w + ot, 0x18);
            memcpy(b[n].i, w + oi, 0x10);
            memcpy(b[n].i + 8, w + oi + 0x10, 8);
            n++;
        }
    }
    for (int i = 0; i < n; i++)
    {
        uint8_t* w = b[i].r;
        memcpy(w + ot, on ? tx[g_tip_now] : b[i].t, 0x18);
        *(int32_t*)(w + oi) = -1;
        *(int32_t*)(w + oi + 4) = 0;
        *(int32_t*)(w + oi + 8) = 0;
        memcpy(w + oi + 0x10, on ? (uint8_t*)&icon : b[i].i + 8, 8);
    }
    is = on;
    tip = on ? g_tip_now : -1;
}

static void th_tick(void)
{
    static DWORD t, busy;
    static int used, first;
    DWORD now = GetTickCount();
    if (now - t < 200)
        return;
    t = now;
    if (!first)
    {
        first = 1;
        g_tip_now = (int)((now / 7 + GetCurrentProcessId()) % 6);
    }
    if (g_gu_load || g_solo >= 2)
    {
        busy = now;
        used = 1;
    }
    else if (used && now - busy > 9000)
    {
        used = 0;
        g_tip_now = (g_tip_now + 1 + (int)(now / 7 % 5)) % 6;
    }
    th_set(g_hosting || g_client || g_solo || g_gu_load || g_st_pending);
}

static void tg_blank(uint8_t* w)
{
    const char* k[] = {"Text_Generic", "LoadScreenImage"};
    for (int i = 0; i < 2; i++)
    {
        uint8_t* x = de_member(w, k[i]);
        uint8_t v[16] = {0};
        v[0] = 2;
        if (x && obj_alive(x))
            de_call(x, "SetVisibility", v);
    }
    g_tip_on = w;
    wcscpy(g_ws_text, g_st_text);
}

static void tg_wait(uint8_t* w)
{
    if (!w || (g_solo < 2 && !g_ws_test) || !g_st_text[0] || (w == g_tip_on && !wcscmp(g_ws_text, g_st_text)))
        return;
    if (g_solo >= 2 && st_alone())
    {
        if (g_is_flat)
            tg_blank(w);
        else
        {
            g_tip_on = w;
            wcscpy(g_ws_text, g_st_text);
        }
        return;
    }
    uint8_t* x = de_member(w, "Text_Generic");
    if (!x || !obj_alive(x))
        return;
    if (w != g_tip_on)
    {
        static uint8_t* ic;
        uint8_t* im = de_member(w, "LoadScreenImage");
        uint8_t q[32] = {0};
        if (im && gu_keep("/Game/TWDMP/T_MPNotify.T_MPNotify", &ic))
        {
            *(uint8_t**)q = ic;
            de_call(im, "SetBrushFromTexture", q);
        }
    }
    if (w != g_tip_on)
    {
        uint8_t q[32] = {0};
        de_call(x, "GetParent", q);
        uint8_t* pr = *(uint8_t**)q;
        if (pr && obj_alive(pr))
        {
            uint8_t c[16] = {0};
            de_call(pr, "GetChildrenCount", c);
            int n = *(int32_t*)c, h = 0;
            for (int i = 0; i < n && i < 8; i++)
            {
                uint8_t e[32] = {0};
                *(int32_t*)e = i;
                de_call(pr, "GetChildAt", e);
                uint8_t* k = *(uint8_t**)(e + 8);
                if (k && k != x && obj_alive(k))
                {
                    uint8_t v[16] = {0};
                    v[0] = 1;
                    h += de_call(k, "SetVisibility", v);
                }
            };
        }
    }
    if (g_is_flat)
    {
        int rows = 0;
        for (const wchar_t* c = g_st_text; *c; c++)
            rows += *c == L'\n';
        float z = rows >= 5 ? .66f : rows == 4 ? .7f : rows == 3 && !wcsstr(g_st_text, L"\n\n") ? .74f : .78f;
        float sc[2] = {z, z};
        uint8_t v[16] = {0};
        memcpy(v, sc, 8);
        de_call(w, "SetRenderScale", v);
    }
    g_tip_on = w;
    wcscpy(g_ws_text, g_st_text);
    char s[500];
    snprintf(s, sizeof s, "%ls", g_ws_text);
    uint8_t p[64] = {0};
    if (gu_text(s, p))
        de_call(x, "SetText", p);
}

static void tg_tip(uint8_t* w)
{
    if (!w || w == g_tip_on)
        return;
    if (g_fall_alone && g_is_flat)
    {
        tg_blank(w);
        return;
    }
    uint8_t* x = de_member(w, "Text_Generic");
    if (!x || !obj_alive(x))
        return;
    g_tip_on = w;
    int i = g_tip_now;
    uint8_t p[64] = {0};
    if (!gu_text(k_tips[i], p))
        return;
    de_call(x, "SetText", p);
    static uint8_t* ic;
    uint8_t* im = de_member(w, "LoadScreenImage");
    uint8_t q[32] = {0};
    if (im && gu_keep("/Game/TWDMP/T_MPNotify.T_MPNotify", &ic))
    {
        *(uint8_t**)q = ic;
        de_call(im, "SetBrushFromTexture", q);
    };
}

static int g_early;

static void tg_dark(int on)
{
    uint8_t* pc = gu_pc();
    uint8_t* cm = pc ? de_member(pc, "PlayerCameraManager") : NULL;
    uint8_t* f = cm && obj_alive(cm) ? de_method(cm, "SetManualCameraFade") : NULL;
    if (!f)
        return;
    uint8_t p[64] = {0};
    float c[4] = {0, 0, 0, 1}, a = 1;
    memcpy(p + ob_at(f, "InFadeAmount"), &a, 4);
    memcpy(p + ob_at(f, "Color"), c, 16);
    o_PE(cm, f, p);
    static int was = -1;
    if (was != on)
    {
        was = on;
    }
}

static void tg_tips(void)
{
    static DWORD t;
    static int vw;
    DWORD now = GetTickCount();
    if (g_solo >= 2 && !g_is_flat && gu_pc())
    {
        if (!g_gu_load)
            de_vr_check(gu_pc());
        if (!g_gu_load && !g_is_flat)
        {
            if (st_saved(now) || g_early)
            {
                tg_dark(0);
                gu_load(1);
            }
            else
                tg_dark(1);
        }
        vw = 1;
        g_gu_when = now;
    }
    else if (vw && !g_solo)
    {
        vw = 0;
        if (g_gu_load && !g_hosting && !g_client && g_join_state != 9 && g_join_state != 10 && g_join_state != 5)
            gu_load(0);
    }
    if (!g_gu_load)
    {
        return;
    }
    if (now - t < 150)
        return;
    t = now;
    if (g_is_flat)
        return;
    uint8_t* w = de_alive_of("WBP_LoadingScreen_C");
    if (w)
    {
        if (g_solo >= 2)
            tg_wait(w);
        else if (!g_solo)
            tg_tip(w);
    }
}

static void tg_screen(void)
{
    th_tick();
    tg_tips();
    static uint8_t *w, *ww, *bk;
    static DWORD t, up;
    DWORD now = GetTickCount();
    if (now - t < 60)
        return;
    t = now;
    if (!cb_names)
        return;
    uint8_t* pc = gu_pc();
    if (!pc)
        return;
    if (g_gu_load)
        g_scr_from = now;
    if (g_ws_test)
        wcscpy(g_st_text, L"Waiting for Players: 3/5\nDroopy [ / ]\nA_Very_Long_Player_Name27 [ / ]\nWWWWWWWWWWWWWWWWWWWWWWWWWWW [ / "
                          L"]\nBob [   ]\nSomeone Else [   ]");
    if (g_solo >= 2 || g_ws_test)
        g_scr_from = now;
    int want = g_scr_from && now - g_scr_from < 5000 && g_solo != 1 && !(g_solo >= 2 && st_alone()) && !g_fall_alone;
    uint8_t* wd = actor_world(pc);
    if (w && (!obj_alive(w) || ww != wd))
        w = NULL;
    if (!want)
    {
        if (w)
        {
            uint8_t z[16] = {0};
            de_call(w, "RemoveFromParent", z);
            if (bk && obj_alive(bk))
                de_call(bk, "RemoveFromParent", z);
            bk = NULL;
            w = NULL;
        }
        return;
    }
    if (w)
    {
        tg_wait(w);
        return;
    }
    de_vr_check(pc);
    if (!g_is_flat)
        return;
    uint8_t* gi = de_alive_of("TWDGameInstance");
    int o = gi ? cb_prop(gi, "LoadingScreenSettings") : 0;
    uint8_t* cls = o ? *(uint8_t**)(gi + o) : NULL;
    uint8_t* k = de_object("Default__WidgetBlueprintLibrary");
    uint8_t* f = de_method(k, "Create");
    if (!cls || !obj_alive(cls) || !f)
    {
        g_scr_from = 0;
        return;
    }
    uint8_t p[64] = {0};
    *(uint8_t**)(p + gu_at(f, "WorldContextObject")) = pc;
    *(uint8_t**)(p + gu_at(f, "WidgetType")) = cls;
    *(uint8_t**)(p + gu_at(f, "OwningPlayer")) = pc;
    o_PE(k, f, p);
    w = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    if (!w)
        return;
    uint8_t* bc = *(uint8_t**)(gi + o + 8);
    bk = NULL;
    if (bc && obj_alive(bc))
    {
        uint8_t pb[64] = {0};
        memcpy(pb, p, *(uint16_t*)(f + 0xB8));
        *(uint8_t**)(pb + gu_at(f, "WidgetType")) = bc;
        o_PE(k, f, pb);
        bk = *(uint8_t**)(pb + *(uint16_t*)(f + 0xB8));
        if (bk)
        {
            uint8_t qb[16] = {0};
            *(int32_t*)qb = 4999;
            de_call(bk, "AddToViewport", qb);
        }
    }
    uint8_t q[16] = {0};
    *(int32_t*)q = 5000;
    int r = de_call(w, "AddToViewport", q);
    {
        float sc[2] = {.78f, .78f};
        uint8_t v[16] = {0};
        memcpy(v, sc, 8);
        de_call(w, "SetRenderScale", v);
    }
    {
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char a[80];
        for (int i = 0; ch && i < nn; i++)
        {
            uint8_t* kk = ch[i >> 16];
            uint8_t* x = kk ? *(uint8_t**)(kk + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!x || !obj_live(x) || strcmp(cb_name(x, a), "LoadingBarBackground") || !cb_is(x, "Image"))
                continue;
            uint8_t v[16] = {0};
            v[0] = 2;
            de_call(x, "SetVisibility", v);
        }
    }
    g_tip_on = NULL;
    if (g_solo >= 2 || g_ws_test)
        tg_wait(w);
    else
        tg_tip(w);
    ww = wd;
    up = now;
}

static volatile int g_ptt_vr;
static int g_bind_step;
static const char* k_vr[] = {"OculusTouch_Left_X_Click",
                             "OculusTouch_Left_Y_Click",
                             "OculusTouch_Left_Thumbstick_Click",
                             "OculusTouch_Right_A_Click",
                             "OculusTouch_Right_B_Click",
                             "OculusTouch_Right_Thumbstick_Click",
                             "ValveIndex_Left_A_Click",
                             "ValveIndex_Left_B_Click",
                             "ValveIndex_Left_Thumbstick_Click",
                             "ValveIndex_Right_A_Click",
                             "ValveIndex_Right_B_Click",
                             "ValveIndex_Right_Thumbstick_Click",
                             "MixedReality_Left_Thumbstick_Click",
                             "MixedReality_Left_Trackpad_Down",
                             "MixedReality_Left_Trackpad_Right",
                             "MixedReality_Left_Trackpad_Up",
                             "MixedReality_Right_Thumbstick_Click",
                             "MixedReality_Right_Trackpad_Down",
                             "MixedReality_Right_Trackpad_Right",
                             "MixedReality_Right_Trackpad_Up",
                             "PicoTouch_Left_X_Click",
                             "PicoTouch_Left_Y_Click",
                             "PicoTouch_Left_Thumbstick_Click",
                             "PicoTouch_Right_A_Click",
                             "PicoTouch_Right_B_Click",
                             "PicoTouch_Right_Thumbstick_Click",
                             "Vive_Left_Trackpad_Down",
                             "Vive_Left_Trackpad_Right",
                             "Vive_Left_Trackpad_Up",
                             "Vive_Right_Trackpad_Down",
                             "Vive_Right_Trackpad_Left",
                             "Vive_Right_Trackpad_Right",
                             "Vive_Right_Trackpad_Up",
                             "Vive_Left_Trackpad_Click",
                             "Vive_Right_Trackpad_Click",
                             "OculusTouch_Left_Grip_Axis",
                             "OculusTouch_Right_Grip_Axis",
                             "OculusTouch_Left_Trigger_Axis",
                             "OculusTouch_Right_Trigger_Axis",
                             "ValveIndex_Left_Grip_Axis",
                             "ValveIndex_Right_Grip_Axis",
                             "ValveIndex_Left_Trigger_Axis",
                             "ValveIndex_Right_Trigger_Axis",
                             "MixedReality_Left_Trigger_Axis",
                             "MixedReality_Right_Trigger_Axis",
                             "PicoTouch_Left_Grip_Axis",
                             "PicoTouch_Right_Grip_Axis",
                             "PicoTouch_Left_Trigger_Axis",
                             "PicoTouch_Right_Trigger_Axis",
                             "Vive_Left_Grip_Click",
                             "Vive_Right_Grip_Click",
                             "MixedReality_Left_Grip_Click",
                             "MixedReality_Right_Grip_Click",
                             "Vive_Left_Trigger_Axis",
                             "Vive_Right_Trigger_Axis"};
#define VRN ((int)(sizeof k_vr / sizeof k_vr[0]))

static int tg_vrdown(uint8_t* pc, int i)
{
    static uint64_t nm[VRN];
    if (!nm[i])
        nm[i] = gu_name(k_vr[i]);
    int ax = strstr(k_vr[i], "_Axis") != NULL;
    uint8_t* f = de_method(pc, ax ? "GetInputAnalogKeyState" : "IsInputKeyDown");
    if (!f)
        return 0;
    uint8_t p[64] = {0};
    memcpy(p, &nm[i], 8);
    o_PE(pc, f, p);
    uint8_t* r = p + *(uint16_t*)(f + 0xB8);
    return ax ? *(float*)r > .7f : r[0] != 0;
}

static const char* tg_label(void)
{
    if (g_bind)
        return "Press a button...";
    uint8_t* pc = gu_pc();
    if (pc)
        de_vr_check(pc);
    if (g_is_flat)
    {
        wchar_t w[32] = {0};
        UINT sc = MapVirtualKeyW((UINT)g_me.key, 4);
        LONG lp = (LONG)((sc & 0xFF) << 16) | ((sc & 0xFF00) ? 1 << 24 : 0);
        if (g_me.key == VK_MBUTTON)
            return "Middle Mouse";
        if (g_me.key == VK_XBUTTON1)
            return "Mouse 4";
        if (g_me.key == VK_XBUTTON2)
            return "Mouse 5";
        if (!GetKeyNameTextW(lp, w, 31))
            return "Key";
        int k = 0;
        for (; w[k] && k < 30; k++)
            g_key_label[k] = w[k] < 127 && w[k] != ';' ? (char)w[k] : '?';
        g_key_label[k] = 0;
        return g_key_label;
    }
    const char* a = g_me.vrkey[0] ? strchr(g_me.vrkey, '_') : NULL;
    if (!a)
        return "Right Stick Click";
    snprintf(g_key_label, 40, "%s", a + 1);
    char* e = strrchr(g_key_label, '_');
    if (e && (!strcmp(e, "_Click") || !strcmp(e, "_Axis")))
        *e = 0;
    if (strstr(g_key_label, "Thumbstick"))
    {
        char t[40];
        int l = !strncmp(g_key_label, "Left", 4);
        snprintf(t, 40, "%s Stick Click", l ? "Left" : "Right");
        snprintf(g_key_label, 40, "%s", t);
    }
    for (char* q = g_key_label; *q; q++)
        if (*q == '_')
            *q = ' ';
    return g_key_label;
}

static void tg_bind(void)
{
    me_load();
    g_bind = GetTickCount() | 1;
    g_bind_step = 0;
}

static int tg_pttdown(uint8_t* pc)
{
    for (int i = 0; i < VRN; i++)
        if (g_me.vrkey[0] ? !strcmp(g_me.vrkey, k_vr[i])
                          : strstr(k_vr[i], "Right_Thumbstick_Click") || !strcmp(k_vr[i], "Vive_Right_Trackpad_Click"))
            if (tg_vrdown(pc, i))
                return 1;
    return 0;
}

static void (*o_Recentre)(uint8_t*);

static void h_Recentre(uint8_t* pc)
{
    if ((g_hosting || g_client) && ((g_me.ptt && (g_ptt_vr || tg_pttdown(pc))) || g_bind))
    {
        return;
    }
    o_Recentre(pc);
}

static void tg_recentre(void)
{
    static int done;
    if (done)
        return;
    done = 1;
    uint8_t* s = g_base + 0x5A867F0;
    uint8_t* was = *(uint8_t**)s;
    if (was != g_base + 0x20B4A30)
    {
        return;
    }
    o_Recentre = (void (*)(uint8_t*))was;
    void* f = (void*)h_Recentre;
    write_code(s, (uint8_t*)&f, 8);
}

static void tg_ptt(void)
{
    tg_recentre();
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 40)
        return;
    t = now;
    if (!cb_names)
        return;
    uint8_t* pc = gu_pc();
    if (!pc)
        return;
    static uint8_t* p0;
    if (pc != p0)
    {
        p0 = pc;
        de_vr_check(pc);
    }
    if (g_bind)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        int hit = -1, any = 0;
        if (g_is_flat)
        {
            if (pid != GetCurrentProcessId())
            {
                if (now - g_bind > 10000)
                    g_bind = 0;
                return;
            }
            for (int k = 1; k < 255; k++)
            {
                if (k == 0x10 || k == 0x11 || k == 0x12 || k == 3 || !(GetAsyncKeyState(k) & 0x8000))
                    continue;
                any = 1;
                if (k > VK_RBUTTON)
                    hit = k;
            }
        }
        else
            for (int i = 0; i < VRN; i++)
                if (tg_vrdown(pc, i))
                {
                    any = 1;
                    hit = i;
                    break;
                }
        if (!g_bind_step)
        {
            if (!any && now - g_bind > 200)
                g_bind_step = 1;
        }
        else if (hit >= 0)
        {
            if (!(g_is_flat && hit == VK_ESCAPE))
            {
                if (g_is_flat)
                    g_me.key = hit;
                else
                    snprintf(g_me.vrkey, sizeof g_me.vrkey, "%s", k_vr[hit]);
                me_save();
            }
            g_bind = 0;
            return;
        }
        if (now - g_bind > 10000)
        {
            g_bind = 0;
        }
        return;
    }
    if (!g_me.ptt || !(g_hosting || g_client) || g_is_flat)
    {
        g_ptt_vr = 0;
        return;
    }
    int dn = tg_pttdown(pc);
    if (dn != g_ptt_vr)
    {
        g_ptt_vr = dn;
    }
}

static volatile DWORD g_page_t;

static void tg_tabs(void)
{
    static uint8_t* w;
    static int last = -1;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 100)
        return;
    t = now;
    if (!g_page_t)
        return;
    static DWORD ft;
    if (!w || !obj_alive(w))
    {
        if (now - ft < 1000)
            return;
        ft = now;
        w = de_alive_of("WBP_MPPause_C");
        last = -1;
        if (!w)
            return;
    }
    uint8_t* pv = de_member(w, "PnlVoice");
    static int vo;
    if (!pv || !obj_alive(pv))
        return;
    if (!vo)
        vo = cb_prop(pv, "Visibility");
    if (!vo)
        return;
    int voice = pv[vo] != 1;
    static DWORD lp;
    if (lp != g_page_t)
    {
        lp = g_page_t;
        last = -1;
    }
    if (voice == last)
        return;
    last = voice;
    static const char* bn[] = {"BtnTabGeneral", "BtnTabVoice"};
    for (int i = 0; i < 2; i++)
    {
        uint8_t* b = de_member(w, bn[i]);
        if (!b || !obj_alive(b))
            continue;
        uint8_t q[16] = {0};
        q[0] = i == voice;
        de_call(b, "SetButtonActive", q);
    }
}

static void tg_page(void)
{
    static DWORD done;
    static uint8_t* w;
    DWORD now = GetTickCount(), p0 = g_page_t;
    if (!p0 || p0 == done || now - p0 < 30)
        return;
    done = p0;
    if (!w || !obj_alive(w))
        w = de_alive_of("WBP_MPPause_C");
    if (!w)
        return;

    uint8_t* kb = de_member(w, "BtnPTTKey");
    uint8_t* sb = kb ? de_member(kb, "Button") : NULL;
    if (sb && cb_is(sb, "SizeBox"))
    {
        float wd = 290.f;
        uint8_t v[16] = {0};
        memcpy(v, &wd, 4);
        de_call(sb, "SetWidthOverride", v);
        de_call(sb, "SetMinDesiredWidth", v);
    }
    if (!g_is_flat)
        de_vr_check(gu_pc());
    if (!g_is_flat)
        return;
    static const char* tx[] = {"LblTags",   "LblBars",     "LblTagDist", "LblVVol",   "LblMic",  "LblVoice",
                               "LblNotify", "LblStreamer", "LblInDev",   "LblOutDev", "LblPTT",  "ValTagDist",
                               "ValVVol",   "ValMic",      "TxtStatus",  "TxtVer",    "TxtTitle"};
    int c = 0;
    float col[4] = {.62f, .58f, .5f, 1.f};
    uint8_t s[64] = {0};
    memcpy(s, col, 16);
    for (int i = 0; i < 17; i++)
    {
        uint8_t* b = de_member(w, tx[i]);
        if (b)
            c += de_call(b, "SetColorAndOpacity", s);
    }
    static const char* rd[] = {"RadOpen", "RadPTT"};
    for (int i = 0; i < 2; i++)
    {
        uint8_t* a = de_member(w, rd[i]);
        uint8_t* b = a ? de_member(a, "Text") : NULL;
        if (b && cb_is(b, "TextBlock"))
            c += de_call(b, "SetColorAndOpacity", s);
    }
}
