// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

enum
{
    RM_PAWN,
    RM_SABLE,
    RM_BOOTH,
    RM_CARTER,
    RM_MUSIC,
    RM_BAR,
    RM_N
};

static const struct
{
    const char* map;
    float b[6];
} rm_b[RM_N] = {{"BY_Industrial1", {5390, 6480, 8430, 9180, -60, 330}}, {"Hub", {5250, 6450, -20500, -19650, -760, -380}},
                {"FQ_BourbonSt", {4150, 4800, 950, 1600, 960, 1330}},   {"FQ_Hotel", {-9150, -8150, 6150, 7150, 300, 720}},
                {"FQ_Hotel", {-9010, -7980, -8310, -7600, 60, 520}},    {"FQ_Hotel", {150, 1960, 930, 2570, -20, 720}}};

static int rm_ishere(int r)
{
    static uint8_t* w;
    static int ok[RM_N];
    uint8_t* me = gu_pawn();
    uint8_t* c = me ? actor_world(me) : NULL;
    if (!c)
        return 0;
    if (c != w)
    {
        w = c;
        char a[80];
        cb_name(c, a);
        for (int i = 0; i < RM_N; i++)
            ok[i] = strstr(a, rm_b[i].map) != NULL;
    }
    return ok[r];
}

static int rm_in(int r, const float* z)
{
    const float* b = rm_b[r].b;
    return z && z[0] > b[0] && z[0] < b[1] && z[1] > b[2] && z[1] < b[3] && z[2] > b[4] && z[2] < b[5];
}

static int rm_carter(const float* z)
{
    return rm_ishere(RM_CARTER) && rm_in(RM_CARTER, z);
}

static int rm_of(const float* z)
{
    for (int i = 0; i < RM_N; i++)
        if (rm_ishere(i) && rm_in(i, z))
            return i;
    return -1;
}

static int rm_count(int r, int* need, int* mine)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0, c = 0;
    *need = k;
    if (mine)
        *mine = 0;
    for (int i = 0; i < k; i++)
        if (rm_in(r, wa_loc(l[i])) && !tg_dead(l[i]))
        {
            c++;
            if (l[i] == me && mine)
                *mine = 1;
        }
    return c;
}

static int rm_exit;
static DWORD rm_long;
static int rm_hr = -1;
static int gt_skip(uint8_t* o, uint8_t* f);
static int gt_lifts(int* need);
static void gt_mark(int r);
static void rk_tick(DWORD now);
static void sw_tick(DWORD now);
static void iv_tick(uint8_t* me, DWORD now);
static float rm_wat[3];
static void gt_tick(uint8_t* me, DWORD now);
static void en_tick(uint8_t* me, DWORD now);

static int rm_hold(int r, uint8_t* o, const char* why)
{
    int need, c = rm_count(r, &need, NULL);
    if (need < 2)
        return 0;
    if (c >= need)
    {
        gt_mark(r);
        return 0;
    }
    rm_hr = r;
    rm_long = GetTickCount();
    static DWORD t;
    if (GetTickCount() - t > 1500)
    {
        t = GetTickCount();
    }
    (void)o;
    return 1;
}

static int rm_skip(uint8_t* o, uint8_t* f)
{
    if (!g_solo && (g_hosting || g_client) && gt_skip(o, f))
        return 1;
    if (rm_exit != 1)
        return 0;
    static uint32_t n[3];
    static const char* s[3] = {"NonVRGripPress", "OnGripPress", "Grab"};
    char a[80];
    uint32_t nm = *(uint32_t*)(f + 0x18);
    int hit = 0;
    for (int i = 0; i < 3; i++)
    {
        if (!n[i] && !strcmp(cb_name(f, a), s[i]))
            n[i] = nm;
        if (n[i] && n[i] == nm)
            hit = 1;
    }
    if (!hit)
        return 0;
    cb_name(*(uint8_t**)(o + 0x10), a);
    if (!strstr(a, "Backpack") && !cb_is(o, "TWDPlayerLootDrop"))
        return 0;
    static DWORD t;
    if (GetTickCount() - t > 1000)
    {
        t = GetTickCount();
    }
    return 1;
}

static int mi_is(uint8_t* o)
{
    static uint8_t* c[64];
    static int8_t y[64];
    uint8_t* k = *(uint8_t**)(o + 0x10);
    int h = (int)(((uintptr_t)k >> 6) & 63);
    if (c[h] == k)
        return y[h];
    char a[80];
    cb_name(k, a);
    static const char* s[] = {"BP_Cartridge_TM1",     "Mission_FlierStack",  "Mission_BoltCutters",
                              "Carter_to_Sonny_Note", "HenriSlimDogg_Photo", "Mission4b_GL_Part",
                              "Mission1_Blueprints",  "TM1_Guard",           "Crucifix",
                              "DLC2_Dissident_Note",  "Walkie-Talkie_TM1"};
    int v = 0;
    for (int i = 0; i < 11; i++)
        if (strstr(a, s[i]))
            v = 1;
    c[h] = k;
    y[h] = (int8_t)v;
    return v;
}

static struct
{
    uint8_t *o, *by;
    DWORD free;
    int done;
} mi[24];

static int qi_paper(uint8_t* o, uint8_t* who);
static int qi_wait(uint8_t* o, DWORD now);
static void qi_floor(uint8_t* o, uint8_t* me, DWORD now);

static void mi_tick(DWORD now)
{
    static DWORD t, st;
    static uint8_t* w;
    if (!g_hosting || now - t < 150)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    if (actor_world(me) != w)
    {
        w = actor_world(me);
        memset(mi, 0, sizeof mi);
        return;
    }
    if (now - st > 1500)
    {
        st = now;
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        for (int i = cx_at(CX("SDIHeldActor", 1), 0); i < nn; i = cx_at(CX("SDIHeldActor", 1), i + 1))
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !mi_is(o) || !cb_is(o, "SDIHeldActor") || actor_world(o) != w)
                continue;
            int at = -1, fr = -1;
            for (int j = 0; j < 24; j++)
            {
                if (mi[j].o == o)
                    at = j;
                if (!mi[j].o && fr < 0)
                    fr = j;
            }
            if (at < 0 && fr >= 0)
            {
                memset(&mi[fr], 0, sizeof mi[fr]);
                mi[fr].o = o;
            }
        }
    }
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 2)
        return;
    for (int j = 0; j < 24; j++)
    {
        uint8_t* o = mi[j].o;
        if (!o)
            continue;
        if (!obj_alive(o) || !mi_is(o) || actor_world(o) != w)
        {
            mi[j].o = NULL;
            continue;
        }
        if (qi_wait(o, now) || qi_paper(o, me) >= 0)
        {
            mi[j].by = NULL;
            continue;
        }
        uint8_t* h = cb_held_by(o);
        if (h && obj_alive(h) && cb_in(l, k, h))
        {
            mi[j].by = h;
            mi[j].free = 0;
            continue;
        }
        uint8_t* ow = wk_owner(o);
        if (ow == me)
        {
            mi[j].by = NULL;
            continue;
        }
        if (!mi[j].by && !(ow && cb_in(l, k, ow)))
            continue;
        if (!mi[j].free)
        {
            mi[j].free = now;
            continue;
        }
        if (now - mi[j].free < 700)
            continue;
        char a[80], nm[40] = "-";
        uint8_t* p = mi[j].by ? mi[j].by : ow;
        if (p && obj_alive(p))
            de_pawn_name(p, nm);
        int r = wk_put(o, me);
        mi[j].by = NULL;
        mi[j].free = 0;
        if (!r)
            qi_floor(o, me, now);
    }
}

static void rm_booth(uint8_t* me)
{
    static uint8_t *w, *con;
    static DWORD st;
    static int last = -1;
    DWORD now = GetTickCount();
    if (actor_world(me) != w)
    {
        w = actor_world(me);
        con = NULL;
        last = -1;
    }
    if (!rm_ishere(RM_BOOTH))
        return;
    if (!con || !obj_alive(con))
    {
        if (now - st < 3000)
            return;
        st = now;
        con = de_alive_of("BP_CartridgeConsole_C");
        last = -1;
        if (!con)
            return;
    }
    int o = cb_prop(con, "bIsCartridgeInserted");
    {
        static uint8_t* sc;
        static int sv;
        if (sc != con || sv != (o ? con[o] : -1))
        {
            sc = con;
            sv = o ? con[o] : -1;
        }
    }
    if (!o || con[o] || !ex_level("Tower1Mission"))
    {
        last = -1;
        return;
    }
    int need, mine, c = rm_count(RM_BOOTH, &need, &mine), ok = need < 2 || c >= need;
    if (ok != last)
    {
        last = ok;
        uint8_t* b = de_member(con, "BoxVolume_CartridgeDetector");
        uint8_t p[16] = {0};
        p[0] = ok ? 1 : 0;
        if (b && obj_alive(b))
            de_call(b, "SetCollisionEnabled", p);
        if (ok && need > 1)
            gt_mark(RM_BOOTH);
    }
    if (mine && !ok)
    {
        char s[80];
        snprintf(s, 80, "Waiting for All Players\nto Arrive\n%d/%d", c, need);
        rm_say(s, 40 + c);
    }
}

static void rm_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 100)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || (!g_hosting && !g_client))
    {
        rm_exit = 0;
        return;
    }
    mi_tick(now);
    rm_booth(me);
    gt_tick(me, now);
    en_tick(me, now);
    iv_tick(me, now);
    rk_tick(now);
    sw_tick(now);
    if (rm_hr >= 0 && now - rm_long < 4000)
    {
        int need, c = rm_hr == RM_N ? gt_lifts(&need) : rm_count(rm_hr, &need, NULL);
        if (c < need)
        {
            char s[80];
            snprintf(s, 80, "Waiting for All Players\nto Arrive\n%d/%d", c, need);
            rm_say(s, 60 + rm_hr * 10 + c);
        }
        else
            rm_hr = -1;
    }
    if (rm_exit)
    {
        if (!rm_ishere(RM_CARTER))
        {
            rm_exit = 0;
            return;
        }
        int need, mine, c = rm_count(RM_CARTER, &need, &mine);
        if (g_hosting)
        {
            static DWORD s;
            if (now - s > 1500)
            {
                s = now;
                tk_post(rm_exit == 1 ? "V|A|1" : "V|A|2");
            }
        }
        float* z = wa_loc(me);
        if (rm_exit == 1 && c && z && z[0] < -7900 && z[0] > -9500 && z[1] > 5300 && z[1] < 7300)
            rm_say("All players must\nexit the room.", 90);
    }
}

static struct
{
    uint8_t* npc;
    float r;
    DWORD t;
    int have, need;
} rt;

static DWORD rt_since;

static int rt_far(uint8_t* p)
{
    float* z = wa_loc(p);
    return z && rm_ishere(RM_CARTER) && rt_since && GetTickCount() - rt_since > 30000 &&
           (z[0] + 4190.8f) * (z[0] + 4190.8f) + (z[1] + 669.9f) * (z[1] + 669.9f) < 400.f * 400.f;
}

static int rt_count(int* need)
{
    uint8_t* me = gu_pawn();
    float* c = rt.npc && obj_alive(rt.npc) ? wa_loc(rt.npc) : NULL;
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0, n = 0;
    *need = k;
    if (!c)
        return k;
    int rr = rm_of(c);
    for (int i = 0; i < k; i++)
    {
        float* z = wa_loc(l[i]);
        if (rr == RM_CARTER && rt_far(l[i]))
        {
            --*need;
            continue;
        }
        if (!z || tg_dead(l[i]))
            continue;
        if (rr == RM_PAWN || rr == RM_SABLE || rr == RM_CARTER)
        {
            n += rm_in(rr, z);
            continue;
        }
        float dx = z[0] - c[0], dy = z[1] - c[1];
        if (dx * dx + dy * dy < rt.r * rt.r && fabsf(z[2] - c[2]) < 260)
            n++;
    }
    return n;
}

static int rm_talk(uint8_t* npc, uint8_t* cls)
{
    static const struct
    {
        const char* s;
        float r;
    } w[] = {{"Whistles", 900}, {"Sonny_Visit", 900}, {"Desiree_Visit", 900}, {"Carter_HWBD", 1000}, {"FatherCarter", 1000}};

    if (!npc || !obj_alive(npc))
        return 0;
    char a[100];
    cb_name(cls, a);
    if (strstr(a, "Radio"))
        return 0;
    float* c = wa_loc(npc);
    int rr = c ? rm_of(c) : -1;
    float rad = 0;
    for (int i = 0; i < (int)(sizeof w / sizeof *w); i++)
        if (strstr(a, w[i].s))
            rad = w[i].r;
    if (rr == RM_PAWN || rr == RM_SABLE)
        rad = 1;
    if (sn_wait && !rad)
        rad = 900;
    if (!rad)
        return 0;
    rt.npc = npc;
    rt.r = rad;
    int need, n = rt_count(&need);
    {
        uint8_t* l[8];
        int k = cb_players(npc, l);
        uint8_t* b = NULL;
        float bd = (rad < 300 ? 900 : rad) * (rad < 300 ? 900 : rad);
        int still = 0;
        for (int i = 0; i < k; i++)
        {
            float* z = l[i] && obj_alive(l[i]) && !tg_dead(l[i]) ? wa_loc(l[i]) : NULL;
            if (!z)
                continue;
            float d = (z[0] - c[0]) * (z[0] - c[0]) + (z[1] - c[1]) * (z[1] - c[1]);
            if (d < bd)
            {
                if (l[i] == rt_first)
                    still = 1;
                if (!b || d < (wa_loc(b)[0] - c[0]) * (wa_loc(b)[0] - c[0]) + (wa_loc(b)[1] - c[1]) * (wa_loc(b)[1] - c[1]))
                    b = l[i];
            }
        }
        if (rt_fnpc != npc || !still)
        {
            rt_fnpc = npc;
            rt_first = b;
            char w1[40] = "-";
            if (b)
                de_pawn_name(b, w1);
        }
    }
    DWORD now = GetTickCount();
    if (!rt_since || (rt.t && now - rt.t > 20000))
        rt_since = now;
    if (need < 2)
        return 0;
    if (n >= need)
    {
        rt_since = 0;
        float p[4] = {c[0], c[1], c[2], 0};
        uint8_t* me = gu_pawn();
        float* z = me ? wa_loc(me) : NULL;
        if (z)
            memcpy(p, z, 12);
        cp_all(p, "talk");
        rt.t = 0;
        return 0;
    }
    static DWORD s;
    if (!rt.t || now - s > 2000)
    {
        s = now;
    }
    rt.t = now;
    return 1;
}

static void sw_tick(DWORD now)
{
    static DWORD t;
    if (now - t < 2500)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    uint8_t *keep = NULL, *x[8];
    int n = 0;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    static uint8_t* c;
    char a[80];
    static int ro;
    if (c && !obj_alive(c))
        c = NULL;
    for (int i = cx_at(CX("SDIHeldActor", 1), 0); i < nn; i = cx_at(CX("SDIHeldActor", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        uint8_t* k = *(uint8_t**)(o + 0x10);
        if (k != c)
        {
            if (c)
                continue;
            if (!cb_is(o, "SDIHeldActor") || !strstr(cb_name(k, a), "Walkie-Talkie_TM1"))
                continue;
            c = k;
        }
        if (!strncmp(cb_name(o, a), "Default__", 9) || !obj_alive(o) || actor_world(o) != w)
            continue;
        if (g_hosting && !keep && wk_owner(o) == me)
        {
            keep = o;
            continue;
        }
        if (n < 8)
            x[n++] = o;
    }
    if (g_hosting)
    {
        int i0 = keep ? 0 : 1;
        for (int i = i0; i < n; i++)
        {
            uint8_t* h = cb_held_by(x[i]);
            if (h && obj_alive(h))
                continue;
            uint8_t p[16] = {0};
            de_call(x[i], "K2_DestroyActor", p);
        }
        return;
    }
    for (int i = 0; i < n; i++)
    {
        if (!ro)
            ro = cb_prop(x[i], "Role");
        if (!ro || x[i][ro] != 3)
            continue;
        uint8_t p[16] = {0};
        de_call(x[i], "K2_DestroyActor", p);
    }
}

static void rk_tick(DWORD now)
{
    static DWORD s;
    if (g_hosting && rt.t && now - rt.t < 4000)
    {
        rt.have = rt_count(&rt.need);
        if (now - s > 500)
        {
            s = now;
            float* c = rt.npc && obj_alive(rt.npc) ? wa_loc(rt.npc) : NULL;
            char m[90];
            if (c)
            {
                snprintf(m, 90, "V|v|w|%d|%d|%.0f|%.0f|%.0f", rt.have, rt.need, c[0], c[1], c[2]);
                tk_post(m);
            }
        }
    }
    static float at[3];
    if (g_hosting && rt.npc && obj_alive(rt.npc))
    {
        float* c = wa_loc(rt.npc);
        if (c)
            memcpy(at, c, 12);
    }
    if (g_client)
        memcpy(at, rm_wat, 12);
    if (!rt.t || now - rt.t > 4000 || rt.have >= rt.need)
        return;
    uint8_t* me = gu_pawn();
    float* z = me ? wa_loc(me) : NULL;
    if (!z || fabsf(z[2] - at[2]) > 400 || (z[0] - at[0]) * (z[0] - at[0]) + (z[1] - at[1]) * (z[1] - at[1]) > 1500.f * 1500.f)
        return;
    char q[80];
    snprintf(q, 80, "Waiting for All Players\nto Arrive\n%d/%d", rt.have, rt.need);
    rm_say(q, 400 + rt.have);
}

static void rt_hear(int h, int n, float x, float y, float z)
{
    if (!g_client)
        return;
    rt.have = h;
    rt.need = n;
    rt.t = GetTickCount();
    rm_wat[0] = x;
    rm_wat[1] = y;
    rm_wat[2] = z;
}

static void rm_hear(int v)
{
    if (g_client)
        rm_exit = v;
}

static float rm_ahead(const float* b, const float* e)
{
    static uint8_t *k, *f;
    static int a[6];
    uint8_t* me = gu_pawn();
    if (!k)
    {
        k = de_object("Default__KismetSystemLibrary");
        f = k ? de_method(k, "LineTraceSingle") : NULL;
        if (f)
        {
            static const char* n[] = {"WorldContextObject", "Start", "End", "bIgnoreSelf", "ReturnValue", "OutHit"};
            for (int i = 0; i < 6; i++)
                a[i] = ob_at(f, n[i]);
        }
    }
    if (!f || !me)
        return 1e9f;
    _Alignas(16) uint8_t p[512] = {0};
    *(uint8_t**)(p + a[0]) = me;
    memcpy(p + a[1], b, 12);
    memcpy(p + a[2], e, 12);
    p[a[3]] = 1;
    o_PE(k, f, p);
    return p[a[4]] ? *(float*)(p + a[5] + 8) : 1e9f;
}
