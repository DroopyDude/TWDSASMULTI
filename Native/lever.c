// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t* lv_down;
static int lv_jams;

static void lv_cocked(uint8_t* o, int v)
{
    uint8_t* m = de_member(o, "BP_LeverActionRifleMesh");
    uint8_t* a = m && obj_alive(m) ? de_member(m, "AnimScriptInstance") : NULL;
    uint8_t* p = a && obj_alive(a) ? cr_prop(a, "BP_Cocked") : NULL;
    if (p)
        ((const wchar_t* (*)(uint8_t*, const wchar_t*, uint8_t*, int, uint8_t*, void*))(g_base + 0x109E8E0))(
            p, v ? L"1" : L"0", a + *(int32_t*)(p + 0x4C), 0, a, *(void**)(g_base + 0x6C62AE0));
}

static void lv_tick(void)
{
    static uint8_t* on;
    static int was, r0;
    static DWORD odd, t;
    uint8_t* me = gu_pawn();
    if (!me || !cb_names)
        return;
    DWORD now = GetTickCount();
    uint8_t* o = NULL;
    static uint8_t* cand[2];
    if (now - t > 150)
    {
        t = now;
        int n = 0;
        cand[0] = cand[1] = NULL;
        for (int i = 0; i < g_skn[SK_PROP] && n < 2; i++)
        {
            uint8_t* g = g_sk[SK_PROP][i];
            if (obj_alive(g) && cb_is(g, "BP_LeverActionRifle_C") && cb_held_by(g) == me)
                cand[n++] = g;
        }
    }
    for (int i = 0; i < 2 && !o; i++)
        if (cand[i] && obj_alive(cand[i]))
            o = cand[i];
    if (!o)
    {
        on = NULL;
        return;
    }
    int al = ob_byte(o, "BP_ShouldAllowLever"), st = cb_prop(o, "LeverActionState"), pu = cb_prop(o, "LeverPullAmount"),
        cu = cb_prop(o, "BP_LeverCurve");
    if (al < 0 || !st || !pu || !cu)
        return;
    if (on != o)
    {
        on = o;
        was = o[st];
        odd = 0;
    }
    int jam = qi_yes(o, "IsJammed", 0), s = o[st], free_ = ob_bool(o, al);
    float pull = *(float*)(o + pu);
    static uint8_t* vf;
    static int tries;
    if (!vf && tries++ < 3)
        vf = de_find("InVRMode", "SDIUtil");
    int vr = kb_vr();
    if (vf)
    {
        uint8_t q[64] = {0};
        o_PE(o, vf, q);
        vr = q[*(uint16_t*)(vf + 0xB8)] != 0;
    }
    static int sv = -1;
    if (sv != vr)
    {
        sv = vr;
    }
    if (!vr)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        int r = pid == GetCurrentProcessId() && (GetAsyncKeyState('R') & 0x8000);
        if (jam && r && !r0)
        {
            int k = 0;
            while (k++ < 20 && qi_yes(o, "IsJammed", 0))
            {
                uint8_t p[16] = {0};
                de_call(o, "PerformUnJamAction", p);
            }
            lv_jams++;
        }
        r0 = r;
        return;
    }
    if (jam && s == 2 && was != 2)
    {
        uint8_t p[16] = {0};
        int r = de_call(o, "PerformUnJamAction", p);
        jam = qi_yes(o, "IsJammed", 0);
        lv_jams++;
    }
    was = s;
    if (s != 0 || pull > .02f)
    {
        odd = 0;
        return;
    }
    if (!lv_down || !obj_alive(lv_down))
    {
        uint8_t* k = de_object("Default__BP_LeverActionRifle_C");
        lv_down = k ? *(uint8_t**)(k + cu) : NULL;
        if (!lv_down)
            return;
    }
    uint8_t p[16] = {0};
    int ch = de_call(o, "GetChamberedAmmoCount", p) ? *(int32_t*)p : -1;
    memset(p, 0, 16);
    uint8_t* f = de_method(o, "GetAmmoCount");
    int am = 0;
    if (f)
    {
        o_PE(o, f, p);
        am = *(int32_t*)(p + *(uint16_t*)(f + 0xB8));
    }
    int want = jam || (ch == 0 && am > 0) ? 1 : ch > 0 ? 0 : -1;
    uint8_t** c = (uint8_t**)(o + cu);
    if (want < 0 || (want == free_ && *c == lv_down))
    {
        odd = 0;
        return;
    }
    if (!odd)
    {
        odd = now | 1;
        return;
    }
    if ((int)(now - odd) < 700)
        return;
    odd = 0;
    if (want)
        o[al >> 8] |= (uint8_t)al;
    else
        o[al >> 8] &= (uint8_t)~al;
    *c = lv_down;
    int pm = ob_byte(o, "BP_Pumped");
    if (pm >= 0)
        o[pm >> 8] &= (uint8_t)~pm;
    lv_cocked(o, !want);
}
