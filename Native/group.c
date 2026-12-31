// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define GR_MAX 192

typedef struct
{
    uint8_t *f, *o, *trig;
    int kind, story, paired, in, quiet;
    float at[3];
    uint8_t* who[8];
    uint8_t* lw;
    DWORD lt, done;
    uint8_t* cls;
    uint64_t nm;
} GrE;

static GrE gr[GR_MAX];
static int gr_n, gr_go;
static uint8_t* gr_world;

static struct
{
    int on, have, need, said, idx;
    float at[3];
    DWORD t;
    char nm[200], first[40];
    uint8_t* host_f;
} gw;

static uint8_t* gr_lock[24];
static int gr_locks;

static int gr_name(uint8_t* o, char* out, int cap)
{
    out[0] = 0;
    if (!cb_names || !o)
        return 0;
    uint32_t ix = *(uint32_t*)(o + 0x18), num = *(uint32_t*)(o + 0x1C), bl = ix >> 16;
    if (bl >= 8192 || !cb_names[bl])
        return 0;
    uint8_t* e = cb_names[bl] + (ix & 0xFFFF) * 2;
    int l = *(uint16_t*)e >> 6;
    if ((e[0] & 1) || l > cap - 14)
        return 0;
    memcpy(out, e + 2, l);
    out[l] = 0;
    if (num)
        l += sprintf(out + l, "_%u", num - 1);
    return l;
}

static int gr_level(const char* n)
{
    static const char* k[] = {"RotR",          "ROTR",          "GerikMission04",    "Scenario_DLC",     "Tower1Mission",
                              "Tower2Mission", "TowerMission0", "M3_Wake",           "Scenario_Prelude", "FQ_Scenario_Tier2",
                              "AxemanTunnel",  "SC_Mission6",   "Industrial2_Gerik", "Reserve_PreTM3",   "Hub_Dissidents"};
    for (int i = 0; i < 15; i++)
        if (strstr(n, k[i]))
            return 1;
    return 0;
}

static int gr_mine(const char* n)
{
    static const char* k[] = {"Climb_Bar",           "Climbing",     "Mantle", "Tutorial", "Hint", "QuestionMar", "DebugBomb", "PlankFall",
                              "TeleportBalconyJump", "ScaleBuilding"};
    for (int i = 0; i < 10; i++)
        if (strstr(n, k[i]))
            return 1;
    return 0;
}

static int gr_story(const char* n)
{
    static const char* k[] = {"FatherCarterTrigger",     "Prelude_SetGM1Done",      "DesireeAnimTriggerVisit1", "SonnyDesireeAnimationInit",
                              "BattlefieldTaskComplete", "TaskComplete3",           "GetInside_Trigger",        "EndTrigger",
                              "KeyTaskTrigger",          "TriggerBox_Ambush",       "EnterWarehouse",           "Sable_Return_Convo",
                              "ROTRGraveyardEntrance",   "ROTRCombatStart",         "Tier2_Exile_TriggerBox4",  "Mission4_TriggerBox8",
                              "TM3_Pre_MeetingTrigger",  "DissidentsDialogueVolume"};
    for (int i = 0; i < (int)(sizeof k / sizeof *k); i++)
        if (strstr(n, k[i]))
            return 1;
    return 0;
}

static int gt_shut(const char* n);
static void en_bring(void);
static void cp_all(const float* c, const char* why);

static int gr_real(uint8_t* f, uint8_t* o, uint8_t* cls, uint64_t nm)
{
    return f && o && obj_alive(o) && *(uint8_t**)(o + 0x10) == cls && obj_alive(cls) && obj_alive(f) && *(uint64_t*)(f + 0x18) == nm &&
           *(uint8_t**)(f + 0x20) == cls;
}

static int gr_ok(int i)
{
    GrE* e = &gr[i];
    if (i < 0 || i >= gr_n || !e->f)
        return 0;
    if (gr_real(e->f, e->o, e->cls, e->nm))
        return 1;
    e->f = e->o = NULL;
    return 0;
}

static int gr_find(uint8_t* f, uint8_t* o)
{
    static uint8_t* skip[1024];
    static uint64_t skn[1024];
    int h = (int)(((uintptr_t)f >> 4) & 1023);
    if (skip[h] == f && skn[h] == *(uint64_t*)(f + 0x18))
        return -1;
    for (int i = 0; i < gr_n; i++)
        if (gr[i].f == f && gr[i].o == o && gr_ok(i))
            return i;
    char n[256], c[256];
    int l = gr_name(f, n, 256);
    uint8_t* cls = *(uint8_t**)(f + 0x20);
    if (l < 30 || strncmp(n, "BndEvt__", 8) || !strstr(n, "OverlapSignature") || !strstr(n, "_Actor") || !gr_name(cls, c, 256) ||
        !gr_level(c) || gr_mine(n) || *(uint8_t**)(o + 0x10) != cls)
    {
        skip[h] = f;
        skn[h] = *(uint64_t*)(f + 0x18);
        return -1;
    }
    int at = -1;
    for (int i = 0; i < gr_n && at < 0; i++)
        if (!gr[i].f && !(gw.on && gw.idx == i))
            at = i;
    if (at < 0)
    {
        if (gr_n >= GR_MAX)
            return -1;
        at = gr_n++;
    }
    GrE* e = &gr[at];
    memset(e, 0, sizeof *e);
    e->f = f;
    e->o = o;
    e->cls = cls;
    e->nm = *(uint64_t*)(f + 0x18);
    e->kind = strstr(n, "ActorEndOverlap") ? 2 : 1;
    e->story = e->kind == 1 && gr_story(n);
    e->quiet = e->kind != 1 ? 0 : strstr(n, "TriggerBox_ShutGate") ? 1 : strstr(n, "PreludeInventoryBoxTrigger") ? 11 : 0;
    char* p = strstr(n, "_K2Node_");
    int pl = p ? (int)(p - n) + 8 : l;
    char q[256];
    for (uint8_t* g = *(uint8_t**)(cls + 0x48); !CB_BAD(g); g = *(uint8_t**)(g + 0x28))
        if (g != f && gr_name(g, q, 256) && !strncmp(q, n, pl) && strstr(q, "OverlapSignature"))
            e->paired = 1;
    return at;
}

static int gr_twin(int i)
{
    char a[256], b[256];
    if (!gr_ok(i))
        return -1;
    gr_name(gr[i].f, a, 256);
    char* p = strstr(a, "_K2Node_");
    int pl = p ? (int)(p - a) + 8 : 0;
    for (int j = 0; j < gr_n && pl; j++)
        if (j != i && gr[j].o == gr[i].o && gr_ok(j))
        {
            gr_name(gr[j].f, b, 256);
            if (!strncmp(a, b, pl))
                return j;
        }
    return -1;
}

static void gr_run(uint8_t* o, uint8_t* f, uint8_t* trig)
{
    uint8_t* me = gu_pawn();
    if (!me || !obj_alive(o) || !obj_alive(f))
        return;
    if (trig && !obj_alive(trig))
        trig = NULL;
    uint8_t p[64] = {0};
    memcpy(p, &trig, 8);
    memcpy(p + 8, &me, 8);
    gr_go = 1;
    o_PE(o, f, p);
    gr_go = 0;
}

static void gr_trap(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 60000)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    static const float s[6][2] = {{0, 0}, {48, 0}, {-48, 0}, {0, 52}, {0, -52}, {48, 48}};
    for (int i = 0; i < k; i++)
    {
        if (!wa_loc(l[i]) || tg_dead(l[i]))
            continue;
        int r = wa_put(l[i], -9920 + s[i % 6][0], 1130 + s[i % 6][1], -2345);
    }
}

static void gr_fire(int i)
{
    char n[256], m[300];
    if (!gr_ok(i))
    {
        return;
    }
    gr_name(gr[i].f, n, 256);
    if (strstr(n, "TunnelUpperTrapDoorTrigger"))
        gr_trap();
    if (strstr(n, "FinaleIntentionality"))
    {
        if (en_on)
            return;
        en_bring();
    }
    snprintf(m, sizeof m, "V|F|%s", n);
    tk_post(m);
    gr_run(gr[i].o, gr[i].f, gr[i].trig);
}

static int rm_of(const float* z);
static int rm_in(int r, const float* z);
static int rm_exit;

static int gr_near(const float* a, uint8_t* p)
{
    float* z = wa_loc(p);
    if (!z)
        return 0;
    int rr = rm_of(a);
    if (rr >= 0)
        return rm_in(rr, z);
    return sqrtf((a[0] - z[0]) * (a[0] - z[0]) + (a[1] - z[1]) * (a[1] - z[1])) < 1200 && fabsf(a[2] - z[2]) < 500;
}

static void gr_state(int on)
{
    char m[400];
    snprintf(m, sizeof m, "V|W|%d,%d,%d,%.0f,%.0f,%.0f|%s", on, gw.have, gw.need, gw.at[0], gw.at[1], gw.at[2], gw.first);
    tk_post(m);
}

static void gr_enter(int i, uint8_t* who)
{
    uint8_t* l[8];
    int k = cb_players(gu_pawn(), l);
    GrE* e = &gr[i];
    DWORD now = GetTickCount();
    if (e->lw == who && now - e->lt < 2500)
        return;
    e->lw = who;
    e->lt = now;
    if (e->paired)
    {
        int b = e->kind == 1 ? i : gr_twin(i);
        GrE* z = b >= 0 ? &gr[b] : e;
        int c = 0, at = -1;
        for (int j = 0; j < 8; j++)
        {
            if (z->who[j] && !cb_in(l, k, z->who[j]))
                z->who[j] = NULL;
            if (z->who[j] == who)
                at = j;
            if (z->who[j])
                c++;
        }
        if (e->kind == 1)
        {
            if (at >= 0)
                return;
            for (int j = 0; j < 8; j++)
                if (!z->who[j])
                {
                    z->who[j] = who;
                    break;
                }
            if (c)
                return;
        }
        else
        {
            if (at < 0)
                return;
            z->who[at] = NULL;
            if (c > 1)
                return;
        }
    }
    {
        char fn[256];
        if (gr_name(e->f, fn, 256) && gt_shut(fn))
            return;
    }
    if (e->quiet == 12)
        return;
    if (e->quiet == 11 && !e->done && k > 1)
    {
        e->quiet = 12;
        rm_exit = 1;
        return;
    }
    if (e->quiet == 2)
        return;
    if (e->quiet == 1 && !e->done && k > 1)
    {
        float* z = wa_loc(who);
        if (z)
        {
            memcpy(e->at, z, 12);
            e->quiet = 2;
        }
        return;
    }
    if (e->story && e->done && now - e->done < 20000)
        return;
    if (!e->story || e->done || k < 2)
    {
        gr_fire(i);
        return;
    }
    if (gw.on)
        return;
    float* z = wa_loc(who);
    if (!z)
        return;
    memset(&gw, 0, sizeof gw);
    memcpy(gw.at, z, 12);
    gw.on = 1;
    gw.idx = i;
    de_pawn_name(who, gw.first);
}

static int gr_event(uint8_t* o, uint8_t* f, uint8_t* parms)
{
    if (gr_go || g_solo || !cb_names || f[0xB4] != 2)
        return 0;
    int i = gr_find(f, o);
    if (i < 0)
        return 0;
    uint8_t* me = gu_pawn();
    if (!me)
        return 0;
    uint8_t* who = *(uint8_t**)(parms + 8);
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (!cb_in(l, k, who))
        return 0;
    gr[i].trig = *(uint8_t**)parms;
    if (g_client)
    {
        if (who == me)
        {
            char n[256], nm[40] = "", m[360];
            gr_name(f, n, 256);
            de_pawn_name(me, nm);
            snprintf(m, sizeof m, "V|B|%s|%s", nm, n);
            tk_post(m);
        }
        return 1;
    }
    gr_enter(i, who);
    return 1;
}

static uint8_t* gr_owner(uint64_t fn, uint8_t** out)
{
    for (int i = 0; i < gr_n; i++)
        if (gr[i].nm == fn && gr_ok(i))
        {
            *out = gr[i].f;
            return gr[i].o;
        }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t* w = gu_pawn() ? actor_world(gu_pawn()) : NULL;
    char c[256];
    for (int i = cx_at(CX("LevelScriptActor", 1), 0); i < nn; i = cx_at(CX("LevelScriptActor", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        uint8_t* cls = *(uint8_t**)(o + 0x10);
        if (!cls || !gr_name(cls, c, 256) || !gr_level(c) || !cb_is(o, "LevelScriptActor") || actor_world(o) != w)
            continue;
        for (uint8_t* g = *(uint8_t**)(cls + 0x48); !CB_BAD(g); g = *(uint8_t**)(g + 0x28))
            if (*(uint64_t*)(g + 0x18) == fn && g[0xB4] == 2 && *(uint16_t*)(g + 0xB6) == 16)
            {
                *out = g;
                return o;
            }
    }
    return NULL;
}

static void xe_hear(char** f, int n);
static void rcp_hear(const char* key, const char* path);
static void up_hear(const char* c, int lvl);
static void ge_hear(const char* name);
static void ge_run(void);
static int ex_do(char k, char** f, int n);
static void ck_away(uint8_t* c);
static void sv_hear(char** f, int n);

static void gr_do(char** f, int n)
{
    if (n < 3)
        return;
    char k = f[1][0];
    if (k == 's')
    {
        sv_hear(f, n);
        return;
    }
    if (ex_do(k, f, n))
        return;
    if (k == 'E')
    {
        ge_hear(f[2]);
        return;
    }
    if (k == 'P')
    {
        if (g_hosting)
        {
            if (f[2][0] == '2')
                ck_away(NULL);
            else
                ck_taken();
        }
        return;
    }
    if (k == 'K')
    {
        g_kept_told = 1;
        g_kept_t = GetTickCount();
        return;
    }
    if (k == 'X' || k == 'Y')
    {
        xe_hear(f, n);
        return;
    }
    if (k == 'L' && n >= 4)
    {
        rcp_hear(f[2], f[3]);
        return;
    }
    if (k == 'U' && n >= 4)
    {
        up_hear(f[2], atoi(f[3]));
        return;
    }
    if (k == 'B' && g_hosting && n >= 4)
    {
        uint8_t *me = gu_pawn(), *l[8];
        int c = me ? cb_players(me, l) : 0;
        char nm[40];
        for (int i = 0; i < c; i++)
            if (l[i] != me && de_pawn_name(l[i], nm) && !strcmp(nm, f[2]))
            {
                uint8_t* fn = NULL;
                uint8_t* o = gr_owner(gu_name(f[3]), &fn);
                int e = o ? gr_find(fn, o) : -1;
                if (e >= 0)
                    gr_enter(e, l[i]);
                return;
            }
        return;
    }
    if (k == 'F' && g_client)
    {
        uint8_t* fn = NULL;
        uint8_t* o = gr_owner(gu_name(f[2]), &fn);
        int e = o ? gr_find(fn, o) : -1;
        if (o)
            gr_run(o, fn, e >= 0 ? gr[e].trig : NULL);
        return;
    }
    if (k == 'W' && g_client && n >= 4)
    {
        int on = 0, h = 0, q = 0;
        float a[3] = {0};
        if (sscanf(f[2], "%d,%d,%d,%f,%f,%f", &on, &h, &q, &a[0], &a[1], &a[2]) != 6)
            return;
        if (on && !gw.on)
        {
            memset(&gw, 0, sizeof gw);
        }
        gw.on = on;
        gw.have = h;
        gw.need = q;
        memcpy(gw.at, a, 12);
        snprintf(gw.first, 40, "%.39s", f[3]);
        gw.t = GetTickCount();
    }
}

static void gr_doors(int want)
{
    if (!want)
    {
        for (int i = 0; i < gr_locks; i++)
            if (obj_alive(gr_lock[i]))
            {
                uint8_t p[16] = {0};
                de_call(gr_lock[i], "SetDoorLocked", p);
            }
        gr_locks = 0;
        return;
    }
    if (gr_locks)
        return;
    uint8_t* me = gu_pawn();
    uint8_t* w = actor_world(me);
    uint8_t* l[8];
    int k = cb_players(me, l);
    uint8_t* far1 = NULL;
    for (int i = 0; i < k; i++)
        if (!gr_near(gw.at, l[i]) && !tg_dead(l[i]))
            far1 = l[i];
    float* m = far1 ? wa_loc(far1) : NULL;
    if (!m)
        return;
    float dt = sqrtf((m[0] - gw.at[0]) * (m[0] - gw.at[0]) + (m[1] - gw.at[1]) * (m[1] - gw.at[1]));
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    int all = 0;
    static int sh, lk;
    for (int i = cx_at(CX("TWDGripPhysicsDoor", 1), 0); i < nn && gr_locks < 24; i = cx_at(CX("TWDGripPhysicsDoor", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "TWDGripPhysicsDoor") || actor_world(o) != w)
            continue;
        float* z = wa_loc(o);
        if (!z)
            continue;
        float d = sqrtf((z[0] - gw.at[0]) * (z[0] - gw.at[0]) + (z[1] - gw.at[1]) * (z[1] - gw.at[1]));
        if (d > 2500 || fabsf(z[2] - gw.at[2]) > 600)
            continue;
        all++;
        if (!sh)
        {
            sh = cb_prop(o, "bIsShut");
            lk = cb_prop(o, "bIsLocked");
        }
        if (!sh || !o[sh] || o[lk])
            continue;
        float e = sqrtf((z[0] - m[0]) * (z[0] - m[0]) + (z[1] - m[1]) * (z[1] - m[1]));
        if (e < dt)
            continue;
        uint8_t p[16] = {1};
        if (de_call(o, "SetDoorLocked", p))
            gr_lock[gr_locks++] = o;
    }
}

static void gr_clean(void);
static void gk_tick(void);

static struct
{
    int on, say;
    DWORD t;
    char tx[80];
} rm;

static int rm_show(uint8_t* me, char* tx, int n);
static float rm_ahead(const float* b, const float* e);

static void gr_sign(uint8_t* me, const char* tx, int say, int want)
{
    static float la[3], yaw;
    static int set, live;
    float at[3];
    if (want)
    {
        uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
        float r[4] = {0}, cl[4] = {0};
        if (!cm)
            return;
        de_call(cm, "GetCameraRotation", r);
        de_call(cm, "GetCameraLocation", cl);
        float dy = r[1] - yaw;
        while (dy > 180)
            dy -= 360;
        while (dy < -180)
            dy += 360;
        if (!set || dy > 40 || dy < -40)
        {
            yaw = r[1];
            set = 1;
        }
        static DWORD tt;
        static float ds = 92;
        if (GetTickCount() - tt > 90)
        {
            tt = GetTickCount();
            float mn = 1e9f;
            for (int i = -1; i < 2; i++)
            {
                float q = (yaw + i * 14) * .01745f, b[3] = {cl[0], cl[1], cl[2] - 6},
                      e[3] = {cl[0] + cosf(q) * 110, cl[1] + sinf(q) * 110, cl[2] - 8};
                float h = rm_ahead(b, e);
                if (h < mn)
                    mn = h;
            }
            float w = mn > 106 ? 92 : mn * .82f;
            if (w < 26)
                w = 26;
            ds = w < ds ? w : ds + (w - ds) * .35f;
        }
        bs_d = ds / 92;
        la[0] = cl[0] + cosf(yaw * .01745f) * ds;
        la[1] = cl[1] + sinf(yaw * .01745f) * ds;
        la[2] = cl[2] - 8 * bs_d;
        live = 1;
    }
    else
        set = 0;
    if (!live)
        return;
    memcpy(at, la, 12);
    bs_run(2, me, at, tx, want ? say : bs[2].say, want);
}

static void gr_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 200)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || (!g_hosting && !g_client) || !me)
    {
        if (gw.on)
            gw.on = 0;
        if (gr_locks)
            gr_doors(0);
        return;
    }
    uint8_t* w = actor_world(me);
    if (w != gr_world)
    {
        gr_world = w;
        gr_n = 0;
        memset(&gw, 0, sizeof gw);
        gr_locks = 0;
        memset(&bs[2], 0, sizeof bs[2]);
        return;
    }
    if (g_solo)
        return;
    gr_clean();
    ge_run();
    gk_tick();
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (g_hosting)
        for (int i = 0; i < gr_n; i++)
            if (gr[i].quiet == 12 && gr_ok(i))
            {
                int in = 0;
                for (int j = 0; j < k; j++)
                    if (!tg_dead(l[j]) && rm_in(3, wa_loc(l[j])))
                        in++;
                if (!in)
                {
                    gr[i].quiet = 11;
                    gr[i].done = now ? now : 1;
                    rm_exit = 2;
                    tk_post("V|A|2");
                    gr_fire(i);
                }
            }
    if (g_hosting)
        for (int i = 0; i < gr_n; i++)
            if (gr[i].quiet == 2 && gr_ok(i))
            {
                int in = 1;
                for (int j = 0; j < k; j++)
                {
                    float* z = wa_loc(l[j]);
                    if (!z || (!tg_dead(l[j]) &&
                               sqrtf((z[0] - gr[i].at[0]) * (z[0] - gr[i].at[0]) + (z[1] - gr[i].at[1]) * (z[1] - gr[i].at[1])) > 2600))
                        in = 0;
                }
                if (in)
                {
                    gr[i].quiet = 1;
                    gr[i].done = now ? now : 1;
                    gr_fire(i);
                }
            }
    if (g_hosting && gw.on)
    {
        int need = 0, have = 0;
        for (int i = 0; i < k; i++)
        {
            need++;
            if (!tg_dead(l[i]) && gr_near(gw.at, l[i]))
                have++;
        }
        int ch = have != gw.have || need != gw.need;
        gw.have = have;
        gw.need = need;
        if (!have)
        {
            gw.on = 0;
            gr_state(0);
        }
        else if (have >= need)
        {
            int i = gw.idx;
            gw.on = 0;
            gr_state(0);
            gr_doors(0);
            gr[i].done = now ? now : 1;
            {
                float c[4] = {gw.at[0], gw.at[1], gw.at[2], 0};
                cp_all(c, "group");
            }
            gr_fire(i);
        }
        else if (ch || now - gw.t > 1000)
        {
            gw.t = now;
            gr_state(1);
        }
    }
    if (g_client && gw.on && now - gw.t > 5000)
        gw.on = 0;
    int here = gw.on && gr_near(gw.at, me);
    gr_doors(here && gw.need > 1);
    static int far_c = -1;
    static DWORD far_t;
    if (!gw.on)
        far_c = -1;
    else if (far_c != gw.have * 10 + gw.need)
    {
        far_c = gw.have * 10 + gw.need;
        far_t = now;
    }
    int show = gw.on && gw.need > 1 && (here || now - far_t < 7000);
    static char tx[120];
    if (show)
        snprintf(tx, 120, "Waiting for All Players\nto Arrive\n%d/%d", gw.have, gw.need);
    if (!show && rm_show(me, tx, 120))
    {
        gr_sign(me, tx, 1000 + rm.say, 1);
        return;
    }
    gr_sign(me, tx, gw.have * 10 + gw.need, show);
}

static int gr_puppet(uint8_t* o)
{
    float* z = wa_loc(o);
    if (z && z[2] < -2500)
        return 1;
    int g = cb_prop(o, "Tags");
    if (!g)
        return 0;
    uint8_t* d = *(uint8_t**)(o + g);
    int n = *(int32_t*)(o + g + 8);
    char a[80];
    for (int i = 0; d && i < n && i < 16; i++)
        if (!strncmp(cb_name(d + i * 8 - 0x18, a), "TWDMP", 5))
            return 1;
    return 0;
}

static void gr_clean(void)
{
    static DWORD t;

    static struct
    {
        uint8_t* o;
        DWORD t;
    } sn[64];

    DWORD now = GetTickCount();
    if (now - t < 250)
        return;
    t = now;
    if (!g_client || g_solo || !cb_names)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    static int ro;
    for (int k = 0; k < 2; k++)
    {
        int kd = k ? SK_NPC : SK_WALKER;
        for (int i = 0; i < g_skn[kd]; i++)
        {
            uint8_t* o = g_sk[kd][i];
            if (!obj_alive(o) || o == me || actor_world(o) != w || !cb_is(o, "TWDCharacter"))
                continue;
            if (!ro)
                ro = cb_prop(o, "Role");
            if (!ro || o[ro] != 3 || (*(uint32_t*)(o + 8) & 0x00480000) || wa_bit(o, "bReplicates") != 1 || wa_bit(o, "bNetStartup") == 1 ||
                gr_puppet(o))
                continue;
            int f = -1, e = 0;
            for (int j = 0; j < 64; j++)
            {
                if (sn[j].o == o)
                    f = j;
                if (now - sn[j].t > 20000 || !sn[j].o)
                    e = j;
            }
            if (f < 0)
            {
                sn[e].o = o;
                sn[e].t = now;
                continue;
            }
            if (now - sn[f].t < 1200)
                continue;
            sn[f].o = NULL;
            uint8_t p[16] = {0};
            de_call(o, "K2_DestroyActor", p);
        }
    }
}

static struct
{
    DWORD at;
    int who;
    char s[300];
} dq[64];

static void dq_add(const char* a)
{
    float s = 0;
    int w = 1, n = 0;
    if (sscanf(a, "%f %d %n", &s, &w, &n) < 2)
        return;
    for (int i = 0; i < 64; i++)
        if (!dq[i].at)
        {
            dq[i].at = GetTickCount() + (DWORD)(s * 1000) + 1;
            dq[i].who = w;
            snprintf(dq[i].s, sizeof dq[i].s, "%s", a + n);
            return;
        }
}

static void tc_auto(const char* a);
static uint8_t* up_o[12];
static int up_on;
static void up_apply(uint8_t* o, int lvl);
static int xe_list(uint8_t** out, int cap);
static uint8_t* xe_mgr(void);
static void up_key(uint8_t* o, char* out);
static void dq_add(const char* a);
static int gk_at;
static void gm_begin(const char* a);
static void gk_start(void);
static void gk_tick(void);

static void gr_test(const char* a)
{
    if (a[0] == 'y')
    {
        gm_begin(a + 1);
        return;
    }
    if (a[0] == 'z')
    {
        gk_start();
        gk_at = atoi(a + 1);
        return;
    }
    int who = 0;
    char sub[80] = "";
    if (a[0] == 'l')
    {
        return;
    }
    if (!strncmp(a, "open ", 5))
    {
        uint8_t* g = de_object("Default__GameplayStatics");
        uint8_t* f = g ? de_method(g, "LoadStreamLevel") : NULL;
        uint8_t* me = gu_pawn();
        if (!f || !me)
            return;
        uint8_t p[128] = {0};
        uint64_t n = gu_name(a + 5);
        memcpy(p + ob_at(f, "WorldContextObject"), &me, 8);
        memcpy(p + ob_at(f, "LevelName"), &n, 8);
        p[ob_at(f, "bMakeVisibleAfterLoad")] = 1;
        int li = ob_parm(f, "LatentInfo");
        *(int32_t*)(p + li) = -1;
        static int uu = 77123;
        *(int32_t*)(p + li + 4) = uu++;
        memcpy(p + li + 16, &me, 8);
        o_PE(g, f, p);
        return;
    }
    if (a[0] == 'n')
    {
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        uint8_t* w = gu_pawn() ? actor_world(gu_pawn()) : NULL;
        static int ro;
        char c[80];
        int cnt = 0;
        for (int i = 0; i < nn && cnt < 220; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !cb_is(o, "TWDCharacter") || actor_world(o) != w)
                continue;
            cb_name(*(uint8_t**)(o + 0x10), c);
            if (strstr(c, "Walker"))
                continue;
            if (!ro)
                ro = cb_prop(o, "Role");
            float* z = wa_loc(o);
            cnt++;
            {
                char lv[256] = "";
                uint8_t* ou = *(uint8_t**)(o + 0x20);
                ou = ou ? *(uint8_t**)(ou + 0x20) : NULL;
                if (ou && obj_live(ou))
                    gr_name(ou, lv, 256);
            };
        };
        return;
    }
    if (a[0] == 'w')
    {
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char n[256], c[256], ou[256];
        for (int i = 0; i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !cb_is(o, "TWDWorldEvent"))
                continue;
            gr_name(o, n, 256);
            if (!strncmp(n, "Default__", 9))
                continue;
            gr_name(*(uint8_t**)(o + 0x10), c, 256);
            gr_name(*(uint8_t**)(o + 0x20), ou, 256);
            int dc = cb_prop(o, "bDeliveryComplete"), rc = cb_prop(o, "bRewardClaimed");
            uint8_t* as = dc ? de_member(o, "AssignedOrderClass") : NULL;
            char an[256] = "";
            if (as)
                gr_name(as, an, 256);
        }
        return;
    }
    if (a[0] == 'x')
    {
        uint8_t* l2[48];
        int q2 = xe_list(l2, 48);
        for (int i = 0; i < q2; i++)
        {
            int dc = cb_prop(l2[i], "bDeliveryComplete");
            if (dc)
            {
                l2[i][dc] = 1;
                break;
            }
        }
        return;
    }
    if (a[0] == 'k')
    {
        char k[64] = "", p2[220] = "";
        if (sscanf(a + 2, "%63s %219s", k, p2) == 2)
        {
            for (int i = 0; i < up_on; i++)
            {
                char kk[64];
                up_key(up_o[i], kk);
                if (strcmp(k, kk))
                    continue;
                uint8_t p[128] = {0};
                uint64_t n = gu_name(p2);
                *(int32_t*)p = -1;
                memcpy(p + 0x10, &n, 8);
                uint8_t* f = de_method(up_o[i], "TrySpecificUnlock");
                o_PE(up_o[i], f, p);
            }
        }
        return;
    }
    if (a[0] == 'p')
    {
        uint8_t* me = gu_pawn();
        float* z = me ? wa_loc(me) : NULL;
        if (!z)
            return;
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char n[256];
        uint8_t* best = NULL;
        float bd2 = 1e12f;
        for (int i = 0; i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !cb_is(o, "SDIHeldActor") || actor_world(o) != actor_world(me) || !gr_name(o, n, 256))
                continue;
            if (a[2] == '@')
            {
                float t3[3] = {0};
                sscanf(a + 3, "%f,%f,%f", &t3[0], &t3[1], &t3[2]);
                uint8_t lp[32] = {0}, r[32] = {0};
                de_call(o, "IsInsideInventory", r);
                if (r[0])
                    continue;
                de_call(o, "K2_GetActorLocation", lp);
                float* c = (float*)lp;
                char cn[80];
                if (strcmp(cb_name(*(uint8_t**)(o + 0x10), cn), strchr(a, ';') ? strchr(a, ';') + 1 : ""))
                    continue;
                float d = (c[0] - t3[0]) * (c[0] - t3[0]) + (c[1] - t3[1]) * (c[1] - t3[1]) + (c[2] - t3[2]) * (c[2] - t3[2]);
                if (d < bd2)
                {
                    bd2 = d;
                    best = o;
                }
                continue;
            }
            if (a[2] != '*')
            {
                if (!strcmp(n, a + 2))
                {
                    best = o;
                    break;
                }
                continue;
            }
            uint8_t r[32] = {0};
            de_call(o, "IsInsideInventory", r);
            uint8_t* ow = de_member(o, "Owner");
            if (r[0] || ow || strstr(n, "Flask") || strstr(n, "BP_Map") || strstr(n, "Flashlight") ||
                (!strstr(n, "Melee") && !strstr(n, "Firearm") && !strstr(n, "Food") && !strstr(n, "Prop") && !strstr(n, "Junk") &&
                 !strstr(n, "Weapon") && !strstr(n, "Medicine")) ||
                !cb_is(o, "SDIInventoryActor"))
                continue;
            uint8_t lp[32] = {0};
            de_call(o, "K2_GetActorLocation", lp);
            float* c = (float*)lp;
            float d = (c[0] - z[0]) * (c[0] - z[0]) + (c[1] - z[1]) * (c[1] - z[1]) + (c[2] - z[2]) * (c[2] - z[2]);
            if (d < bd2)
            {
                bd2 = d;
                best = o;
            }
        }
        if (!best)
        {
            return;
        }
        gr_name(best, n, 256);
        uint8_t lp[32] = {0};
        de_call(best, "K2_GetActorLocation", lp);
        float* c = (float*)lp;
        uint8_t* h0 = cb_held_by(best);
        uint8_t cs[80];
        int r9 = 0;
        for (int t = 0; t < 8 && !r9; t++)
            r9 = wa_put(me, c[0] + cosf(t * .785f) * 75, c[1] + sinf(t * .785f) * 75, c[2] + 95);
        uint8_t* hf = de_method(me, "GetPlayerHand");
        uint8_t* gf = de_method(best, "GrabWithHand");
        if (hf && gf)
        {
            uint8_t q[64] = {0}, p[64] = {0};
            q[0] = 1;
            o_PE(me, hf, q);
            uint8_t* hd = *(uint8_t**)(q + *(uint16_t*)(hf + 0xB8));
            memcpy(p, &hd, 8);
            p[8] = 1;
            o_PE(best, gf, p);
        }
        uint8_t* h1 = cb_held_by(best);
        cb_name(*(uint8_t**)(best + 0x10), (char*)cs);
        if (a[2] == '*' && h1 == me)
        {
            char m[300];
            de_call(best, "K2_GetActorLocation", lp);
            snprintf(m, 300, "4 2 gr p @%.0f,%.0f,%.0f;%s", c[0], c[1], c[2], cb_name(*(uint8_t**)(best + 0x10), (char*)cs));
            dq_add(m);
            dq_add("7 1 gr h");
            dq_add("7 2 gr h");
            snprintf(m, 300, "9 1 gr q %s", n);
            dq_add(m);
            snprintf(m, 300, "12 2 gr p @%.0f,%.0f,%.0f;%s", c[0], c[1], c[2], (char*)cs);
            dq_add(m);
            snprintf(m, 300, "15 1 gr p %s", n);
            dq_add(m);
            dq_add("18 1 gr h");
            dq_add("18 2 gr h");
        }
        return;
    }
    if (a[0] == 'e')
    {
        float rad = (float)atof(a + 1);
        uint8_t* me = gu_pawn();
        float* z = me ? wa_loc(me) : NULL;
        if (!z)
            return;
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char n[256];
        for (int i = 0; i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) ||
                (!cb_is(o, "SDIHeldActor") && !cb_is(o, "TriggerBase") && !cb_is(o, "TWDGripPhysicsDoor") && !cb_is(o, "StaticMeshActor") &&
                 !cb_is(o, "TWDCharacter")) ||
                actor_world(o) != actor_world(me) || !gr_name(o, n, 256))
                continue;
            if (cb_is(o, "StaticMeshActor") && !strstr(n, "ox"))
                continue;
            uint8_t lp[32] = {0}, r[32] = {0};
            de_call(o, "K2_GetActorLocation", lp);
            float* c = (float*)lp;
            float d = sqrtf((c[0] - z[0]) * (c[0] - z[0]) + (c[1] - z[1]) * (c[1] - z[1]) + (c[2] - z[2]) * (c[2] - z[2]));
            if (d > rad)
                continue;
            de_call(o, "IsInsideInventory", r);
            if (r[0])
                continue;
            char cn[80];
            cb_name(*(uint8_t**)(o + 0x10), cn);
        }
        return;
    }
    if (a[0] == 'q')
    {
        uint8_t* me = gu_pawn();
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char n[256];
        for (int i = 0; me && i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !cb_is(o, "SDIHeldActor") || !gr_name(o, n, 256) || strcmp(n, a + 2))
                continue;
            uint8_t z[16] = {0};
            int r = de_call(o, "Drop", z);
            return;
        }
        return;
    }
    if (a[0] == 'h')
    {
        uint8_t* me = gu_pawn();
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char n[256], nm[40];
        for (int i = 0; me && i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !cb_is(o, "SDIHeldActor") || actor_world(o) != actor_world(me))
                continue;
            uint8_t* h = cb_held_by(o);
            if (!h || !obj_alive(h))
                continue;
            gr_name(o, n, 256);
            nm[0] = 0;
            de_pawn_name(h, nm);
            uint8_t r[32] = {0};
            de_call(o, "IsInsideInventory", r);
        }
        return;
    }
    if (a[0] == 'r')
    {
        uint8_t* mg = xe_mgr();
        uint8_t* l2[48];
        int q2 = xe_list(l2, 48);
        if (mg && q2 > 2)
        {
            uint8_t z[32] = {0};
            memcpy(z, &l2[2], 8);
            de_call(mg, "RemoveActiveEvent", z);
        }
        return;
    }
    if (a[0] == 't')
    {
        int who = atoi(a + 2);
        for (int i = 0; i < up_on; i++)
            if (i == who)
            {
                up_apply(up_o[i], *(int32_t*)(up_o[i] + cb_prop(up_o[i], "CurrentLevel")) + 1);
            }
        return;
    }
    if (a[0] == 'c')
    {
        uint8_t* w = gu_pawn();
        char c[48] = "";
        int d = 0;
        sscanf(a + 1, "%47s %d", c, &d);
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char n[80];
        for (int i = 0; w && i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || strcmp(cb_name(*(uint8_t**)(o + 0x10), n), c) || de_member(o, "Owner") != w)
                continue;
            uint8_t p[16] = {0};
            *(int32_t*)p = d;
            int r = de_call(o, "ApplyCountDelta", p);
            uint8_t g[16] = {0};
            de_call(o, "GetCount", g);
        }
        return;
    }
    if (a[0] == 'i')
    {
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        uint8_t* w = gu_pawn() ? actor_world(gu_pawn()) : NULL;
        static int ro;
        char c[80], d[80];
        for (int i = 0; i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) ||
                (!cb_is(o, "TWDIngredient") && !cb_is(o, "TWDStash") && !cb_is(o, "TWDExileOrderBox") && !cb_is(o, "TWDStashBox") &&
                 !cb_is(o, "TWDExileOrderDeliveryBox")) ||
                actor_world(o) != w)
                continue;
            if (!ro)
                ro = cb_prop(o, "Role");
            uint8_t r[32] = {0};
            int g = de_call(o, "GetCount", r);
            uint8_t* own = de_member(o, "Owner");
            uint8_t* ins = de_member(o, "Instigator");
            cb_name(*(uint8_t**)(o + 0x10), c);
            if (own)
                cb_name(*(uint8_t**)(own + 0x10), d);
        }
        return;
    }
    if (a[0] == 'f')
    {
        uint8_t* k = de_object(a + 2);
        char n[256];
        for (uint8_t* s2 = k; !CB_BAD(s2); s2 = *(uint8_t**)(s2 + 0x40))
        {
            gr_name(s2, n, 256);
            if (!strcmp(n, "Actor") || !strcmp(n, "Object") || !strcmp(n, "Character"))
                break;
            for (uint8_t* f = *(uint8_t**)(s2 + 0x48); !CB_BAD(f); f = *(uint8_t**)(f + 0x28))
            {
                char l[700];
                int at = 0;
                gr_name(f, n, 256);
                at += snprintf(l, 300, "%s(", n);
                for (uint8_t* p = *(uint8_t**)(f + 0x50); p && at < 560; p = *(uint8_t**)(p + 0x20))
                {
                    char pn[80];
                    cb_name(p + 0x10, pn);
                    at += snprintf(l + at, 90, "%s@%X ", pn, *(int32_t*)(p + 0x4C));
                };
            }
        }
        return;
    }
    if (a[0] == 'b')
    {
        uint8_t* me = gu_pawn();
        uint8_t* o = de_alive_of("BP_Skiff_C");
        uint8_t lp[32] = {0};
        if (!o || !me)
            return;
        de_call(o, "K2_GetActorLocation", lp);
        float* c = (float*)lp;
        uint8_t* l[8];
        int k = cb_players(me, l);
        for (int i = 0; i < k; i++)
            wa_put(l[i], c[0] + i * 60 - 30, c[1], c[2] + 110);
        return;
    }
    if (sscanf(a, "%d %79s", &who, sub) < 2)
        return;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    uint8_t* p = who ? NULL : me;
    for (int i = 0; i < k && who; i++)
        if (l[i] != me)
            p = l[i];
    if (!p)
        return;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char n[256];
    uint8_t* w = actor_world(me);
    int done = 0;
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || (!cb_is(o, "TriggerBase") && !cb_is(o, "TriggerVolume")) || !gr_name(o, n, 256) || !strstr(n, sub) ||
            actor_world(o) != w)
            continue;
        uint8_t lp[32] = {0};
        de_call(o, "K2_GetActorLocation", lp);
        float* c = (float*)lp;
        if (!done)
        {
            done = 1;
            int r = wa_put(p, c[0], c[1], c[2]);
        }
    }
}

typedef struct
{
    uint8_t *f, *o;
    DWORD ran, sent, due, win;
    int calls, bad, known;
    uint8_t* cls;
    uint64_t nm;
} GeE;

static GeE ge[320];
static int ge_n;
static uint8_t* ge_world;
static int ge_go;

static int ge_class(uint8_t* c)
{
    static uint8_t* kc[2048];
    static uint8_t kv[2048];
    int h = (int)(((uintptr_t)c >> 4) & 2047);
    if (kc[h] == c)
        return kv[h];
    char n[256];
    int v = gr_name(c, n, 256) && gr_level(n) && !strstr(n, "WalkerSpawn");
    if (v)
    {
        v = 0;
        for (uint8_t* s = c; !CB_BAD(s); s = *(uint8_t**)(s + 0x40))
            if (gr_name(s, n, 256) && !strcmp(n, "LevelScriptActor"))
                v = 1;
    }
    kc[h] = c;
    kv[h] = (uint8_t)v;
    return v;
}

static int ge_skip(const char* n)
{
    static const char* k[] = {"Receive",
                              "UserConstruction",
                              "OnCompleted",
                              "OnNotify",
                              "OnInterrupted",
                              "OnBlendOut",
                              "ExecuteUbergraph",
                              "Tutorial",
                              "Hint",
                              "Debug",
                              "QuestionMar",
                              "Timer",
                              "Tick",
                              "Loop",
                              "Update",
                              "Bark",
                              "Audio",
                              "Music",
                              "BGM",
                              "Horde",
                              "__Finished",
                              "Moan"};
    for (int i = 0; i < 22; i++)
        if (strstr(n, k[i]))
            return 1;
    return 0;
}

static GeE* ge_get(uint8_t* f, uint8_t* o)
{
    uint64_t nm = *(uint64_t*)(f + 0x18);
    uint8_t* cls = *(uint8_t**)(o + 0x10);
    int at = -1;
    for (int i = 0; i < ge_n; i++)
    {
        if (ge[i].f == f && ge[i].o == o && ge[i].nm == nm && ge[i].cls == cls)
            return &ge[i];
        if (at < 0 && (!ge[i].f || (ge[i].f == f && ge[i].o == o)))
            at = i;
    }
    if (at < 0)
    {
        if (ge_n >= 320)
            return NULL;
        at = ge_n++;
    }
    GeE* e = &ge[at];
    memset(e, 0, sizeof *e);
    e->f = f;
    e->o = o;
    e->cls = cls;
    e->nm = nm;
    char n[256];
    e->bad = !gr_name(f, n, 256) || ge_skip(n) || gr_mine(n);
    return e;
}

static void ge_event(uint8_t* o, uint8_t* f)
{
    if (g_solo || !cb_names || (f[0xB4] != 0) || !ge_class(*(uint8_t**)(o + 0x10)))
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    GeE* e = ge_get(f, o);
    if (!e || e->bad)
        return;
    DWORD now = GetTickCount();
    if (now - e->win > 10000)
    {
        e->win = now;
        e->calls = 0;
    }
    if (++e->calls > 4)
    {
        e->bad = 1;
        char n[256];
        gr_name(f, n, 256);
        return;
    }
    e->ran = now;
    e->due = 0;
    if (ge_go || (e->sent && now - e->sent < 15000))
        return;
    e->sent = now;
    char n[256], m[300];
    gr_name(f, n, 256);
    snprintf(m, sizeof m, "V|E|%s", n);
    tk_post(m);
}

static void ge_hear(const char* name)
{
    static const char* ok[] = {"BellInspected", "MapInspected", "FoundBlueprint"};
    int y = 0;
    for (int i = 0; i < 3; i++)
        if (!strcmp(name, ok[i]))
            y = 1;
    if (!y)
        return;
    uint8_t* fn = NULL;
    uint8_t* o = NULL;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(CX("LevelScriptActor", 1), 0); i < nn && !o; i = cx_at(CX("LevelScriptActor", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* x = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!x || !obj_live(x) || !cb_is(x, "LevelScriptActor") || actor_world(x) != w)
            continue;
        uint8_t* f = de_method(x, name);
        if (f && f[0xB4] == 0)
        {
            o = x;
            fn = f;
        }
    }
    if (!o)
        return;
    GeE* e = ge_get(fn, o);
    if (!e || e->bad)
        return;
    DWORD now = GetTickCount();
    if ((e->ran && now - e->ran < 15000) || e->due)
        return;
    e->due = now + 2500;
}

static void ge_run(void)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    if (w != ge_world)
    {
        ge_world = w;
        ge_n = 0;
        return;
    }
    DWORD now = GetTickCount();
    for (int i = 0; i < ge_n; i++)
        if (ge[i].due && (int)(now - ge[i].due) >= 0)
        {
            ge[i].due = 0;
            if (!obj_alive(ge[i].o) || *(uint8_t**)(ge[i].o + 0x10) != ge[i].cls || !obj_alive(ge[i].f) ||
                *(uint64_t*)(ge[i].f + 0x18) != ge[i].nm)
            {
                ge[i].f = NULL;
                continue;
            }
            char n[256], m[300];
            gr_name(ge[i].f, n, 256);
            ge[i].ran = ge[i].sent = now;
            uint8_t z[64] = {0};
            ge_go = 1;
            o_PE(ge[i].o, ge[i].f, z);
            ge_go = 0;
            if (g_hosting)
            {
                snprintf(m, sizeof m, "V|E|%s", n);
                tk_post(m);
            }
        }
}

static struct
{
    uint8_t* t[120];
    char n[120][90];
    int n_, i, step, on, bad;
    DWORD at;
} gk;

static void gk_god(void)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    for (int i = 0; i < k; i++)
    {
        uint8_t p[16] = {0};
        de_call(l[i], "SetCanBeDamaged", p);
    }
}

static void gk_start(void)
{
    memset(&gk, 0, sizeof gk);
    uint8_t* me = gu_pawn();
    if (!me || !g_hosting)
        return;
    uint8_t* w = actor_world(me);
    uint8_t* lv[12];
    int ln = 0;
    char c[256], n[256];
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = 0; i < nn && ln < 12; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        uint8_t* cl = *(uint8_t**)(o + 0x10);
        if (!cl || !gr_name(cl, c, 256) || !gr_level(c) || !cb_is(o, "LevelScriptActor") || actor_world(o) != w)
            continue;
        lv[ln++] = *(uint8_t**)(o + 0x20);
    }
    for (int i = 0; i < nn && gk.n_ < 120; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || (!cb_is(o, "TriggerBase") && !cb_is(o, "TriggerVolume")) || !cb_in(lv, ln, *(uint8_t**)(o + 0x20)))
            continue;
        gr_name(o, n, 256);
        if (strstr(n, "Debug") || strstr(n, "LOAD_") || strstr(n, "CombatVol") || strstr(n, "TEMPTravel") || strstr(n, "PlankFall") ||
            strstr(n, "ScaleBuilding") || strstr(n, "ClimbWindow") || strstr(n, "Climbing_"))
            continue;
        snprintf(gk.n[gk.n_], 90, "%.89s", n);
        gk.t[gk.n_++] = o;
    }
    gk.on = 1;
}

static void gk_tick(void)
{
    if (!gk.on)
        return;
    if (gk_at)
    {
        gk.i = gk_at;
        gk_at = 0;
    }
    DWORD now = GetTickCount();
    if (now - gk.at < 1800)
        return;
    gk.at = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    gk_god();
    if (gk.i >= gk.n_)
    {
        gk.on = 0;
        dq_add("1 1 gr n");
        dq_add("1 2 gr n");
        return;
    }
    uint8_t* o = gk.t[gk.i];
    if (!obj_alive(o))
    {
        gk.i++;
        gk.step = 0;
        return;
    }
    uint8_t* l[8];
    int k = cb_players(me, l);
    uint8_t* p = gk.step ? NULL : me;
    for (int i = 0; i < k && gk.step; i++)
        if (l[i] != me)
            p = l[i];
    if (p)
    {
        uint8_t lp[32] = {0};
        de_call(o, "K2_GetActorLocation", lp);
        float* c = (float*)lp;
        {
            uint8_t bb[40] = {0};
            if (de_call(o, "GetActorBounds", bb))
            {
                float* e = (float*)(bb + 16);
                float* mz = wa_loc(me);
                if (e[2] > 250 && mz)
                {
                    static float gz;
                    if (!gk.i && !gk.step)
                        gz = mz[2];
                    float lo = c[2] - e[2], hi = c[2] + e[2];
                    c[2] = gz < lo ? lo + 100 : gz > hi ? hi - 100 : gz;
                }
            }
        }
        int r = wa_put(p, c[0] + (gk.step ? 60 : 0), c[1], c[2] + 20);
    }
    if (gk.step++)
    {
        gk.step = 0;
        gk.i++;
    }
}

static const char* gm_t[][3] = {
    {"Map_Master_FQ_BourbonSt", "Map_FQ_BourbonSt_Tower1Mission_DES", "Map_FQ_BourbonSt_LS_DayCloud"},
    {"CH2_Map_Master_GD_BougieMafia", "CH2_Map_GD_BougieMafia_Scenario_M3_Wake", "CH2_Map_GD_BougieMafia_LS_SunnyCloud"},
    {"CH2_Map_Master_BY_School1", "CH2_Map_BY_School1_Scenario_DLC_GerikMission04", "CH2_Map_BY_School1_LS_SunnyCloud"},
    {"Map_Master_FQ_BourbonSt", "MAP_FQ_BourbonSt_Tower2Mission_DES", ""},
    {"Map_Master_DT_Approach", "Map_DT_Approach_TowerMission02_DES", ""},
    {"Map_Master_DT_Approach", "Map_DT_Approach_TowerMission03_DES", ""},
    {"Map_Master_DT_Approach", "Map_DT_Approach_TowerMission04_DES", ""},
    {"Map_Master_DT_Tower", "Map_DT_Tower_TowerMission04_DES", ""},
    {"CH2_Map_Master_GD_Duplex", "CH2_Map_GD_Duplex_Scenario_ROTR4", ""},
    {"CH2_Map_Master_GD_MVP", "CH2_Map_GD_MVP_Scenario_RotR", ""},
    {"CH2_Map_Master_GD_OldTown", "CH2_Map_GD_OldTown_RotRMission6", ""},
    {"CH2_Map_Master_BY_Industrial2", "CH2_Map_BY_Industrial2_Scenario_RotR", ""},
    {"CH2_Map_Master_GD_BougieMafia", "CH2_Map_GD_BougieMafia_RotRMission7", ""},
    {"CH2_Hub_MASTER", "CH2_Hub_ROTRMission7_DES", ""},
    {"CH2_Map_Master_BY_Industrial1", "CH2_Map_BY_Industrial1_Scenario_DLCFinale", ""}};
static int gm_on, gm_i, gm_last, gm_s;
static DWORD gm_at;

static void gm_begin(const char* a)
{
    gm_i = 0;
    gm_last = 14;
    sscanf(a, "%d %d", &gm_i, &gm_last);
    gm_on = 1;
    gm_s = 0;
    gm_at = 0;
}

static int rm_show(uint8_t* me, char* tx, int n)
{
    if (!rm.on || GetTickCount() - rm.t > 1500)
    {
        rm.on = 0;
        return 0;
    }
    snprintf(tx, n, "%s", rm.tx);
    return 1;
}

static void rm_say(const char* s, int say)
{
    snprintf(rm.tx, 80, "%s", s);
    rm.on = 1;
    rm.say = say;
    rm.t = GetTickCount();
}
