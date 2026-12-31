// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static struct
{
    int st, day, nw, have, on, vr, done, lock;
    DWORD t, from, heard;
    float at[3], yaw;
    uint8_t *w, *wd;
} dc;

static int dc_dark;

static struct
{
    uint8_t* p;
    float at[3];
    DWORD t;
} dc_m[8];

static int dl_busy(void)
{
    static uint8_t* v[400];
    uint8_t* me = gu_pawn();
    uint8_t* w = me ? actor_world(me) : NULL;
    char s[120];
    if (!w)
        return 0;
    int n = dl_list(w, v, 400);
    for (int i = 0; i < n; i++)
    {
        dl_short(v[i], s, 120);
        if (!s[0] || !dl_is(s) || wa_bit(v[i], "bShouldBeVisible") != 1)
            continue;
        uint8_t p[16] = {0};
        if (de_call(v[i], "IsLevelVisible", p) && !p[0])
            return 1;
    }
    return 0;
}

static void dc_vis(uint8_t* w, int v)
{
    uint8_t p[16] = {0};
    p[0] = (uint8_t)v;
    if (w && obj_alive(w))
        de_call(w, "SetVisibility", p);
}

static void dc_lock(int on)
{
    if (dc.lock == on)
        return;
    uint8_t* pc = gu_pc();
    uint8_t p[16] = {0};
    p[0] = (uint8_t)on;
    if (pc)
        de_call(pc, "SetIgnoreMoveInput", p);
    dc.lock = on;
}

static uint8_t* dc_level(void)
{
    uint8_t* l = de_alive_of("CH2_Hub_Bus_DES_C");
    return l && actor_world(l) == dc.w ? l : NULL;
}

static int dc_room(const char* who, float* z)
{
    uint8_t* l = de_alive_of("CH2_Hub_Bus_DES_C");
    uint8_t* a = l ? de_member(l, "SleepBlackScreenLocator_ExecuteUbergraph_CH2_Hub_Bus_DES_RefProperty") : NULL;
    float* c = a && obj_alive(a) ? wa_loc(a) : NULL;
    if (!c)
        return 0;
    unsigned h = 0;
    for (; *who; who++)
        h = h * 31 + (unsigned char)*who;
    static const float y[4] = {-60, 60, -120, 120};
    z[0] = c[0] - 50;
    z[1] = c[1] + y[h & 3];
    z[2] = c[2];
    return 1;
}

static uint8_t* dc_card(void)
{
    uint8_t p[16] = {0};
    if (dc.vr)
    {
        uint8_t* l = dc_level();
        uint8_t* a = l ? de_member(l, "BP_DayNightWidget_ExecuteUbergraph_CH2_Hub_Bus_DES_RefProperty") : NULL;
        uint8_t* c = a && obj_alive(a) ? de_member(a, "TWDWidget") : NULL;
        return c && obj_alive(c) && de_call(c, "GetUserWidgetObject", p) && *(uint8_t**)p ? *(uint8_t**)p : NULL;
    }
    uint8_t* h = gu_hmd();
    if (!h || !de_call(h, "GetLogoPrologueSleepWidget", p))
        return NULL;
    uint8_t* o = *(uint8_t**)p;
    if (!o || !obj_alive(o))
        return NULL;
    dc_vis(o, 0);
    return de_member(o, "WBP_SleepSequence");
}

static int dc_show(void)
{
    uint8_t* w = dc_card();
    if (!w || !obj_alive(w))
    {
        return 0;
    }
    int first = dc.day < 2;
    dc_vis(de_member(w, "Text_TimeOfDay"), 0);
    dc_vis(de_member(w, "Text_Tower"), 1);
    uint8_t p[64] = {0};
    if (dc.nw)
        de_call(w, "UpdateTextVisibility", p);
    dc_vis(de_member(w, "Text_Loot"), first ? 2 : 0);
    dc_vis(de_member(w, "Text_Walkers"), first ? 2 : 0);
    char s[12];
    snprintf(s, 12, "%d", dc.day);
    memset(p, 0, 64);
    if (gu_text(s, p))
    {
        p[0x18] = (uint8_t)dc.nw;
        de_call(w, "SetText", p);
    }
    dc_vis(w, 0);
    dc.wd = w;
    uint8_t* e = de_load_asset(dc.nw ? "/Game/WwiseAudio/Events/UI/Sleeping/AKe_Play_SFX_NewDay_Stinger.AKe_Play_SFX_NewDay_Stinger"
                                     : "/Game/WwiseAudio/Events/UI/Sleeping/AKe_Play_SFX_Morning_Evening.AKe_Play_SFX_Morning_Evening");
    if (e)
    {
        uint8_t q[256] = {0};
        *(uint8_t**)q = e;
        de_call(gu_pc(), "PostUIAkEvent", q);
    }
    return 1;
}

static void dc_tell(int k)
{
    char nm[40] = "", m[60];
    if (!de_pawn_name(gu_pawn(), nm))
        return;
    snprintf(m, 60, "Z|%s|%d", nm, k);
    tk_post(m);
}

static void dc_host(int on, int day, int nw)
{
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    dc.on = on;
    dc.heard = now;
    if (!on)
    {
        dc.done = 0;
        return;
    }
    if (day >= 0 && day < 100000)
    {
        dc.day = day;
        dc.nw = nw != 0;
        dc.have = 1;
    }
    if (dc.st || dc.done || !me || en_on || tg_dead(me) || dc.w != actor_world(me) || now - dc.from < 8000 || !dc_level())
        return;
    float* z = wa_loc(me);
    uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
    float r[4] = {0};
    if (!z || !cm || !obj_alive(cm))
        return;
    memcpy(dc.at, z, 12);
    de_call(cm, "GetCameraRotation", r);
    dc.yaw = r[1];
    dc.vr = !g_is_flat;
    dc.have = day >= 0;
    dc.wd = NULL;
    dc.st = 1;
    dc.t = dc.from = now;
    dc.done = 1;
    dc_lock(1);
    rd_fade(0, 1, .8f);
}

static void dc_end(void)
{
    if (dc.wd)
        dc_vis(dc.wd, 2);
    dc.wd = NULL;
    dc_dark = 0;
    dc_lock(0);
    dc.st = 0;
}

static void dc_tick(DWORD now)
{
    uint8_t* me = gu_pawn();
    if (!g_client || !me)
        return;
    uint8_t* w = actor_world(me);
    if (w != dc.w)
    {
        if (dc.st)
        {
            dc.lock = 0;
            dc.wd = NULL;
            dc_dark = 0;
            rd_fade(1, 0, .5f);
        }
        memset(&dc, 0, sizeof dc);
        dc.w = w;
        dc.from = now;
        return;
    }
    if (!dc.st)
        return;
    if (tg_dead(me))
    {
        rd_fade(1, 0, .5f);
        dc_end();
        return;
    }
    int over = !dc.on || now - dc.heard > 25000 || now - dc.from > 70000;
    DWORD d = now - dc.t;
    if (dc.st == 1 && d > 900)
    {
        if (dc.vr && !dc_dark)
        {
            char nm[40] = "";
            float z[3];
            de_pawn_name(me, nm);
            if (dc_room(nm, z))
            {
                dc_dark = 1;
                dc_tell(2);
                int r = wa_put(me, z[0], z[1], z[2]);
                rd_look(0);
            }
        }
        if (over)
        {
            dc.st = 3;
            dc.t = now;
        }
        else if (dc.have)
        {
            dc_show();
            if (dc.vr && dc_dark)
                rd_fade(1, 0, 1.5f);
            dc.st = 2;
            dc.t = now;
        }
        return;
    }
    if (dc.st == 2 && over && d > 3000)
    {
        if (dc.vr)
            rd_fade(0, 1, .7f);
        dc.st = 3;
        dc.t = now;
        return;
    }
    if (dc.st == 3 && d > 800)
    {
        if (dc.wd)
            dc_vis(dc.wd, 2);
        dc.wd = NULL;
        if (dc_dark)
        {
            dc_tell(3);
            int r = wa_put(me, dc.at[0], dc.at[1], dc.at[2]);
            rd_look(dc.yaw);
            dc_dark = 0;
        }
        dc.st = 4;
        dc.t = now;
        return;
    }
    if (dc.st == 4 && d > 700 && (!dl_busy() || d > 10000))
    {
        rd_fade(1, 0, 1.5f);
        dc_end();
        plog("The host slept, the day screen was up for %.1f seconds", (now - dc.from) * .001f);
    }
}

static void dc_move(const char* who, int k, int asleep)
{
    uint8_t *me = gu_pawn(), *l[8];
    int n = me ? cb_players(me, l) : 0;
    char nm[40];
    for (int i = 0; i < n; i++)
    {
        if (l[i] == me || !de_pawn_name(l[i], nm) || strcmp(nm, who))
            continue;
        float* z = wa_loc(l[i]);
        int j = -1, e = -1;
        for (int q = 0; q < 8; q++)
        {
            if (dc_m[q].p == l[i])
                j = q;
            else if (e < 0 && !dc_m[q].p)
                e = q;
        }
        if (k == 2 && asleep && z && j < 0 && e >= 0)
        {
            float c[3];
            if (!dc_room(who, c))
                return;
            dc_m[e].p = l[i];
            memcpy(dc_m[e].at, z, 12);
            dc_m[e].t = GetTickCount();
            wa_put(l[i], c[0], c[1], c[2]);
        }
        if (k == 3 && j >= 0)
        {
            wa_put(l[i], dc_m[j].at[0], dc_m[j].at[1], dc_m[j].at[2]);
            dc_m[j].p = NULL;
        }
        return;
    }
}

static void dc_left(DWORD now)
{
    for (int q = 0; q < 8; q++)
        if (dc_m[q].p && now - dc_m[q].t > 90000)
        {
            uint8_t* p = dc_m[q].p;
            dc_m[q].p = NULL;
            float* z = obj_alive(p) ? wa_loc(p) : NULL;
            if (z && z[0] > 40000)
                wa_put(p, dc_m[q].at[0], dc_m[q].at[1], dc_m[q].at[2]);
        }
}

static uint8_t* sl_us(void)
{
    static uint8_t *lib, *f, *u;
    if (u && obj_alive(u))
        return u;
    if (!lib)
        lib = de_object("Default__TWDGameUserSettings");
    if (lib && !f)
        f = de_method(lib, "GetTWDGameUserSettings");
    if (!f)
        return NULL;
    uint8_t p[32] = {0};
    o_PE(lib, f, p);
    u = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    return u && obj_alive(u) ? u : NULL;
}

static void tu_tick(DWORD now)
{
    static DWORD t;
    static int ok, was = -1;
    static uint8_t* pcw;
    if (now - t < 500)
        return;
    t = now;
    uint8_t* pc = gu_pc();
    uint8_t* us = sl_us();
    if (!pc || !us || !cb_is(pc, "TWDPlayerController"))
        return;
    if (!ok)
    {
        static const uint8_t b[6] = {0x88, 0x87, 0x2A, 0x31, 0x00, 0x00};
        ok = memcmp(g_base + 0x20AC1A3, b, 6) ? -1 : 1;
    }
    if (ok < 0)
        return;
    uint8_t p[16] = {0};
    if (!de_call(us, "IsSmoothTurningEnabled", p))
        return;
    int want = p[0] != 0, have = pc[0x312A] != 0;
    if (want != was)
    {
        if (was >= 0)
            plog("The turning setting was changed to %s", want ? "smooth" : "snap");
        was = want;
    }
    if (have != want)
    {
        {
            static int n;
            if (n++ < 20)
                plog("Turning was on %s but the setting says %s, put right", have ? "smooth" : "snap", want ? "smooth" : "snap");
        }
        pc[0x312A] = (uint8_t)want;
    }
    pcw = pc;
}
