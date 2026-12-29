// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t *lf_door, *lf_dw;
static float lf_s[2][3], lf_t[2], lf_h[2], lf_said[2];
static int lf_open;

static int lf_at(uint8_t* c, float* v)
{
    uint8_t p[32] = {0};
    if (!c || !obj_alive(c) || !de_call(c, "K2_GetComponentLocation", p))
        return 0;
    memcpy(v, p, 12);
    return 1;
}

static uint8_t* lf_comp(int k)
{
    return lf_door ? el_mem(lf_door, k ? "Door_Right" : "Door_Left") : NULL;
}

static float lf_dir(int k)
{
    uint8_t* g = lf_door ? el_mem(lf_door, k ? "Open_Door_Right" : "Open_Door_Left") : NULL;
    float v[3];
    static float d[2];
    if (lf_at(g, v))
        d[k] = v[1] < lf_s[k][1] ? -1.f : 1.f;
    return d[k] ? d[k] : k ? 1.f : -1.f;
}

static int lf_done(int k)
{
    uint8_t* g = lf_door ? el_mem(lf_door, k ? "LeverHandRange_R" : "LeverHandRange_L") : NULL;
    return !g || !obj_alive(g);
}

static int lf_mine(int k)
{
    int o = cb_prop(lf_door, k ? "DoorGripped_R" : "DoorGripped_L");
    return o && lf_door[o];
}

static void lf_set(int k, float d)
{
    uint8_t* c = lf_comp(k);
    if (!c || !obj_alive(c))
        return;
    uint8_t* f = de_method(c, "K2_SetWorldLocation");
    if (!f)
        return;
    uint8_t z[16] = {0};
    de_call(c, "SetSimulatePhysics", z);
    uint8_t p[512] = {0};
    float v[3] = {lf_s[k][0], lf_s[k][1] + lf_dir(k) * d, lf_s[k][2]};
    memcpy(p + ob_at(f, "NewLocation"), v, 12);
    o_PE(c, f, p);
    uint8_t q[64] = {0};
    de_call(c, "UpdateOverlaps", q);
}

static void lf_hear(const char* a, const char* b)
{
    float v[2] = {(float)atof(a), (float)atof(b)};
    for (int k = 0; k < 2; k++)
        if (v[k] > lf_h[k])
            lf_h[k] = v[k];
    if (g_hosting)
    {
        char m[60];
        snprintf(m, 60, "V|J|%.1f|%.1f", lf_h[0], lf_h[1]);
        tk_post(m);
    }
}

static void lf_state(void)
{
    char m[60];
    if (lf_h[0] < 2 && lf_h[1] < 2)
        return;
    snprintf(m, 60, "V|J|%.1f|%.1f", lf_h[0], lf_h[1]);
    tk_post(m);
}

static void lf_doors(uint8_t* me, uint8_t* w)
{
    static DWORD t, ts, tp;
    DWORD now = GetTickCount();
    if (now - t < 15)
        return;
    float dt = (now - t) * .001f;
    if (dt > .1f)
        dt = .1f;
    t = now;
    if (w != lf_dw)
    {
        lf_dw = w;
        lf_door = NULL;
        lf_open = 0;
        memset(lf_t, 0, 8);
        memset(lf_h, 0, 8);
        memset(lf_said, 0, 8);
        ts = now;
    }
    if (!lf_door)
    {
        if (now - ts < 1000)
            return;
        ts = now;
        char n[80];
        if (!strstr(cb_name(w, n), "Master_DT_Tower"))
            return;
        lf_door = de_alive_of("BP_PullApart_Elevator_Doors_C");
        if (!lf_door)
            return;
        for (int k = 0; k < 2; k++)
        {
            uint8_t* c = lf_comp(k);
            lf_at(c, lf_s[k]);
        };
    }
    if (!obj_alive(lf_door))
    {
        lf_dw = NULL;
        return;
    }
    float* z = wa_loc(me);
    if (!z || z[2] < 13100)
        return;
    int say = 0;
    if (rd_visit == 1)
        return;
    if (!lf_open && el_end >= 2 && g_is_flat && fabsf(z[0] - lf_s[0][0]) < 260 && fabsf(z[1] - lf_s[0][1]) < 160)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        if (pid == GetCurrentProcessId() && (GetAsyncKeyState('E') & 0x8000))
        {
            lf_open = 1;
        }
    }
    for (int k = 0; k < 2; k++)
    {
        uint8_t* c = lf_comp(k);
        if (!c || !obj_alive(c))
            continue;
        float cv[3];
        if (!lf_at(c, cv))
            continue;
        float d = (cv[1] - lf_s[k][1]) * lf_dir(k);
        if (d < 0)
            d = 0;
        if (lf_open && !lf_done(k) && d < 90)
        {
            lf_set(k, d + 45 * dt);
            d += 45 * dt;
        }
        else if (!lf_mine(k) && lf_h[k] > d + 1.5f && !lf_done(k))
        {
            float s = lf_h[k] - d;
            if (s > 90 * dt)
                s = 90 * dt;
            lf_set(k, d + s);
            continue;
        }
        if (lf_done(k) && d < 200)
            d += lf_h[k] > d ? lf_h[k] - d : 0;
        if (d > lf_said[k] + 2)
            say = 1;
        if (d > lf_t[k])
            lf_t[k] = d;
    }
    if (say && now - tp > 80)
    {
        tp = now;
        lf_said[0] = lf_t[0];
        lf_said[1] = lf_t[1];
        for (int k = 0; k < 2; k++)
            if (lf_t[k] > lf_h[k])
                lf_h[k] = lf_t[k];
        char m[60];
        snprintf(m, 60, "V|J|%.1f|%.1f", lf_t[0], lf_t[1]);
        tk_post(m);
    }
}

static void lf_empty(void)
{
    static uint8_t* w;
    static int st, gone;
    static DWORD t, at;
    DWORD now = GetTickCount();
    if (now - t < 40)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    uint8_t* v = me ? actor_world(me) : NULL;
    if (!v || !cb_names)
        return;
    char a[80], b[80];
    if (v != w)
    {
        int was = st;
        w = v;
        gone = 0;
        at = now;
        tw_first = -1;
        if (strstr(cb_name(v, a), "Master_DT_Tower") && was == 1)
        {
            tw_first = 1;
        }
    }
    static DWORD s;
    if (now - s > 1000)
    {
        s = now;
        int q = ck_story(152);
        if (q >= 0)
            st = q;
    }
    if (!strstr(cb_name(v, a), "Master_DT_Tower") || tw_first != 1 || now - at > 120000)
        return;
    static DWORD u;
    if (now - u < 200)
        return;
    u = now;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(CX("LevelStreaming", 2), 0); i < nn; i = cx_at(CX("LevelStreaming", 2), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || strncmp(cb_name(*(uint8_t**)(o + 0x10), a), "LevelStreaming", 14))
            continue;
        int ll = cb_prop(o, "LoadedLevel");
        uint8_t* lv = ll ? *(uint8_t**)(o + ll) : NULL;
        uint8_t* lw = lv && obj_alive(lv) ? *(uint8_t**)(lv + 0x20) : NULL;
        if (!lw || !strstr(cb_name(lw, b), "Tower_TowerMission0"))
            continue;
        uint8_t p[16] = {0};
        int r = de_call(o, "SetShouldBeVisible", p);
        memset(p, 0, 16);
        r += de_call(o, "SetShouldBeLoaded", p);
    }
}

static void lf_late(void)
{
    static uint8_t* car;
    static uint8_t* cw;
    uint8_t* me = gu_pawn();
    if (!me || !el_went || el_end >= 2 || !el_lv || !obj_alive(el_lv))
        return;
    uint8_t* w = actor_world(me);
    if (w != cw || !car || !obj_alive(car))
    {
        cw = w;
        car = el_mem(el_lv, "SM_DT_TowerInterior_Elevator_Car_Floor_2_ExecuteUbergraph_Map_DT_Tower_Interior_DES_RefProperty");
        if (!car || !obj_alive(car))
            return;
    }
    float *z = wa_loc(car), *m = wa_loc(me);
    if (!z || !m || fabsf(m[0] - z[0]) > 260 || fabsf(m[1] - z[1]) > 260)
        return;
    float up = m[2] - z[2];
    if (up < 20 || up > 220)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    static int hh;
    if (!hh)
        hh = cb_prop(me, "CapsuleComponent");
    static int ho = -1;
    uint8_t* mc = hh ? *(uint8_t**)(me + hh) : NULL;
    if (ho < 0 && mc)
        ho = cb_prop(mc, "CapsuleHalfHeight");
    for (int i = 0; i < k; i++)
    {
        if (l[i] == me || !obj_alive(l[i]) || tg_dead(l[i]))
            continue;
        float* q = wa_loc(l[i]);
        if (!q || fabsf(q[0] - z[0]) > 260 || fabsf(q[1] - z[1]) > 260 || fabsf(q[2] - z[2]) > 900)
            continue;
        float y = up;
        uint8_t* oc = hh ? *(uint8_t**)(l[i] + hh) : NULL;
        if (ho > 0 && mc && oc)
            y += *(float*)(oc + ho) - *(float*)(mc + ho);
        static uint8_t* f;
        if (!f)
            f = de_method(l[i], "K2_SetActorLocation");
        if (!f)
            return;
        uint8_t p[512] = {0};
        float v[3] = {q[0], q[1], z[2] + y};
        if (fabsf(v[2] - q[2]) < .05f)
            continue;
        memcpy(p + ob_at(f, "NewLocation"), v, 12);
        int tp = ob_parm(f, "bTeleport");
        if (tp > 0)
            p[tp] = 1;
        o_PE(l[i], f, p);
    }
}

static void lf_see(uint8_t* f)
{
    static uint8_t* cam;
    char a[80];
    if (f == cam)
    {
        lf_late();
        return;
    }
    if (!cam && el_went && !strcmp(cb_name(f, a), "BlueprintUpdateCamera"))
    {
        cam = f;
    }
}

static void lf_tick(void)
{
    uint8_t* me = gu_pawn();
    if (!cb_names || !me)
        return;
    lf_empty();
    if (g_hosting || g_client)
        lf_doors(me, actor_world(me));
}
