// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    const char *map, *lvl, *name;
    int kind;
    float p[4], b[6], cp[4];
} GtE;

#define GT_METAL "/Game/Blueprints/Doors/BaseBlueprints/BP_UnlockableDoubleDoor_Metal.BP_UnlockableDoubleDoor_Metal_C"
#define GT_ONE "/Game/Blueprints/Doors/BaseBlueprints/BP_UnlockableMetalDoor.BP_UnlockableMetalDoor_C"

enum
{
    GT_CELLAR,
    GT_AMBUSH,
    GT_BOSS,
    GT_PENT,
    GT_N
};

static GtE gt[GT_N] = {{"FQ_Hotel",
                        "Mission6_Tunnel_Blockout",
                        "BP_UnlockableDoubleDoor_Metal_5",
                        0,
                        {-10012.9f, 305.1f, -953.8f, 0},
                        {-10140, -9680, 300, 840, -990, -560},
                        {-9890, 520, -863, -90}},
                       {"FQ_Hotel",
                        "AxemanTunnel_Mission4",
                        GT_METAL,
                        1,
                        {-14713, 1960, -1196, 0},
                        {-14760, -14170, 1530, 1975, -1280, -880},
                        {-14470, 1660, -1108, 90}},
                       {"BY_Industrial2",
                        "Industrial2_Gerik",
                        GT_ONE,
                        1,
                        {9382.1f, -8942.2f, 500, 90},
                        {9372, 10935, -9060, -8500, 470, 870},
                        {10000, -8700, 595, 180}},
                       {"DT_Tower",
                        "DT_Tower_TowerMission04",
                        "BP_UnlockableDoubleDoor_Penthoiuse_01_2",
                        0,
                        {-124.4f, -1228.6f, 16130, 0},
                        {-800, 800, -2150, -1215, 16100, 16520},
                        {0, -1650, 16221, 90}}};
static uint8_t *gt_w, *gt_o[GT_N];
static int gt_st[GT_N], gt_on[GT_N];
static DWORD gt_t[GT_N];

static void gt_pawn(uint8_t* p, const float* c, int i)
{
    static int o;
    if (!o)
        o = cb_prop(p, "RevivalTf");
    if (!o)
        return;
    float a = c[3] * .00872665f;
    static const float s[8][2] = {{0, 0}, {55, 0}, {-55, 0}, {0, 55}, {0, -55}, {55, 55}, {-55, -55}, {55, -55}};
    float t[12] = {0, 0, sinf(a), cosf(a), c[0] + s[i & 7][0], c[1] + s[i & 7][1], c[2] + 4, 0, 1, 1, 1, 0};
    memcpy(p + o, t, 48);
}

static void cp_set(const float* c, const char* why)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    for (int i = 0; i < k; i++)
        gt_pawn(l[i], c, i);
    int r = -1;
    if (g_hosting)
    {
        uint8_t* o = de_alive_of("BP_MPRules_C");
        r = o ? wa_put(o, c[0], c[1], c[2] + 6) : 0;
    };
}

static void cp_all(const float* c, const char* why)
{
    char m[120];
    snprintf(m, 120, "V|v|cp|%.0f|%.0f|%.0f|%.0f", c[0], c[1], c[2], c[3]);
    if (g_hosting)
        tk_post(m);
    cp_set(c, why);
}

static uint8_t* gt_inner(uint8_t* o)
{
    uint8_t* c = o && obj_alive(o) ? de_member(o, "BP_GripPhysicsDoor") : NULL;
    if (!c && o && obj_alive(o))
        c = de_member(o, "BP_DoubleDoor_Large");
    uint8_t* a = c && obj_alive(c) ? de_member(c, "ChildActor") : NULL;
    return a && obj_alive(a) ? a : NULL;
}

static void gt_lock(int i, int on)
{
    uint8_t* o = gt_o[i];
    if (!o || !obj_alive(o))
        return;
    uint8_t p[16] = {0};
    p[0] = (uint8_t)on;
    de_call(o, "SetDoorLocked", p);
    uint8_t* c = gt_inner(o);
    memset(p, 0, 16);
    p[0] = (uint8_t)on;
    if (c)
        de_call(c, "SetDoorLocked", p);
}

static uint8_t* gt_find(int i)
{
    uint8_t* w = actor_world(gu_pawn());
    if (gt[i].kind == 1)
    {
        uint8_t* c = de_load(gt[i].name);
        float t[9] = {gt[i].p[0], gt[i].p[1], gt[i].p[2], 0, gt[i].p[3], 0, 1, 1, 1};
        return c ? tr_spawn(c, t, 1) : NULL;
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[100];
    for (int k = cx_at(CX("BP_UnlockableDoubleDoor_C|BP_UnlockableDoorBase_C", 1), 0); k < nn;
         k = cx_at(CX("BP_UnlockableDoubleDoor_C|BP_UnlockableDoorBase_C", 1), k + 1))
    {
        uint8_t* q = ch[k >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(k & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || (!cb_is(o, "BP_UnlockableDoubleDoor_C") && !cb_is(o, "BP_UnlockableDoorBase_C")) || actor_world(o) != w)
            continue;
        float* z = wa_loc(o);
        if (!strcmp(cb_name(o, a), gt[i].name) ||
            (z && fabsf(z[0] - gt[i].p[0]) < 30 && fabsf(z[1] - gt[i].p[1]) < 30 && fabsf(z[2] - gt[i].p[2]) < 60))
            return o;
    }
    return NULL;
}

static int gt_count(int i, int* need, int* mine)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0, c = 0;
    *need = k;
    *mine = 0;
    const float* b = gt[i].b;
    for (int j = 0; j < k; j++)
    {
        float* z = wa_loc(l[j]);
        if (!z || z[0] < b[0] || z[0] > b[1] || z[1] < b[2] || z[1] > b[3] || z[2] < b[4] || z[2] > b[5])
            continue;
        if (l[j] == me)
            *mine = 1;
        if (!tg_dead(l[j]))
            c++;
    }
    return c;
}

static void gt_fire(const char* part)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t* w = actor_world(gu_pawn());
    char n[256];
    for (int k = cx_at(CX("LevelScriptActor", 1), 0); k < nn; k = cx_at(CX("LevelScriptActor", 1), k + 1))
    {
        uint8_t* q = ch[k >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(k & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "LevelScriptActor") || actor_world(o) != w)
            continue;
        for (uint8_t* f = *(uint8_t**)(*(uint8_t**)(o + 0x10) + 0x48); !CB_BAD(f); f = *(uint8_t**)(f + 0x28))
        {
            if (!gr_name(f, n, 256) || !strstr(n, part))
                continue;
            int e = gr_find(f, o);
            if (e < 0)
            {
                return;
            }
            gr[e].done = GetTickCount();
            gr_fire(e);
            return;
        }
    };
}

static void gt_open(int i, const char* why)
{
    if (gt_st[i] == 2)
        return;
    if (g_client && !gt[i].kind && (!gt_o[i] || !obj_alive(gt_o[i])) && !(gt_o[i] = gt_find(i)))
        return;
    gt_st[i] = 2;
    uint8_t* o = gt_o[i];
    if (o && obj_alive(o))
    {
        uint8_t p[16] = {0};
        de_call(o, "UnlockBypass", p);
        gt_lock(i, 0);
    };
    cp_set(gt[i].cp, "gate");
    if (g_hosting && i == GT_AMBUSH)
        gt_fire("TriggerBoxStartAmbush_");
}

static void gt_noise(uint8_t* me, DWORD now)
{
    static DWORD nx;
    static int left;
    if (!gt_on[GT_AMBUSH] || gt_st[GT_AMBUSH] != 1 || now < nx)
        return;
    float* z = wa_loc(me);
    if (!z || fabsf(z[0] + 14600) > 2600 || fabsf(z[1] - 1700) > 2600 || fabsf(z[2] + 1100) > 700)
    {
        nx = now + 1000;
        return;
    }
    static const char* s[3] = {"M416/AKe_Play_Wpn_NPC_M416_Fire", "45Revolver/AKe_Play_Wpn_Plyr_45Revolver_Fire_NPC",
                               "BenelliSupernovaShotgun/AKe_Play_Wpn_Shotgun_Fire"};
    static uint8_t* e[3];
    static int k;
    if (left <= 0)
    {
        int r = rand() % 10;
        k = r < 6 ? 0 : r < 9 ? 1 : 2;
        left = k == 0 ? 3 + rand() % 6 : k == 1 ? 1 + rand() % 4 : 1;
    }
    if (!e[k] || !obj_alive(e[k]))
    {
        char p[260];
        const char* b = strrchr(s[k], '/') + 1;
        snprintf(p, 260, "/Game/WwiseAudio/Events/Combat/Ranged/%s.%s", s[k], b);
        e[k] = de_load_asset(p);
        if (!e[k])
        {
            left = 0;
            nx = now + 5000;
            return;
        }
    }
    uint8_t* g = de_object("Default__AkGameplayStatics");
    uint8_t* f = g ? de_method(g, "PostEventAtLocation") : NULL;
    if (!f)
        return;
    _Alignas(16) uint8_t q[256] = {0};
    float v[3] = {-14600.f + rand() % 500 - 250, 2450.f + rand() % 500, -1080};
    *(uint8_t**)(q + ob_at(f, "WorldContextObject")) = me;
    *(uint8_t**)(q + ob_at(f, "AkEvent")) = e[k];
    memcpy(q + ob_at(f, "Location"), v, 12);
    o_PE(g, f, q);
    left--;
    nx = now + (left > 0 ? k == 0 ? 105 : 420 : 700 + rand() % 2600);
}

static int gt_shut(const char* n)
{
    return gt_on[GT_AMBUSH] && gt_st[GT_AMBUSH] == 1 && strstr(n, "TriggerBoxStartAmbush_") != NULL;
}

static void gt_tick(uint8_t* me, DWORD now)
{
    gt_noise(me, now);
    static DWORD t, lt, st;
    if (now - t < 200)
        return;
    t = now;
    uint8_t* w = actor_world(me);
    if (w != gt_w)
    {
        gt_w = w;
        memset(gt_o, 0, sizeof gt_o);
        memset(gt_st, 0, sizeof gt_st);
        memset(gt_on, 0, sizeof gt_on);
        lt = 0;
    }
    if (now - lt > 2000)
    {
        lt = now;
        char a[80];
        cb_name(w, a);
        for (int i = 0; i < GT_N; i++)
            gt_on[i] = gt[i].kind != 2 && strstr(a, gt[i].map) && ex_level(gt[i].lvl);
    }
    int say = now - st > 4000;
    if (say)
        st = now;
    for (int i = 0; i < GT_N; i++)
    {
        if (!gt_on[i])
            continue;
        if (gt_st[i] == 2)
        {
            if (g_hosting && say)
            {
                char m[20];
                snprintf(m, 20, "V|v|o|%d", i);
                tk_post(m);
            }
            continue;
        }
        int need, mine, c = gt_count(i, &need, &mine);
        if (need < 2)
        {
            if (gt_st[i] == 1 && g_hosting)
                gt_open(i, "nobody else is here");
            continue;
        }
        if (!gt_o[i] || !obj_alive(gt_o[i]))
        {
            if (now - gt_t[i] < 1500)
                continue;
            gt_t[i] = now;
            gt_o[i] = gt_find(i);
            if (!gt_o[i])
            {
                continue;
            }
            gt_st[i] = 1;
            {
                uint8_t* q = gt_inner(gt_o[i]);
                float *a = wa_loc(gt_o[i]), *b = q ? wa_loc(q) : NULL;
            }
        }
        static DWORD kt[GT_N];
        if (now - kt[i] > 700)
        {
            kt[i] = now;
            gt_lock(i, 1);
        }
        if (mine && c < need)
        {
            char s[80];
            snprintf(s, 80, "Waiting for All Players\nto Arrive\n%d/%d", c, need);
            rm_say(s, 200 + i * 10 + c);
        }
        if (g_hosting && c >= need)
        {
            char m[20];
            snprintf(m, 20, "V|v|o|%d", i);
            tk_post(m);
            gt_open(i, "everybody is here");
        }
    }
}

static void gt_hear(char** f, int n)
{
    if (g_hosting && n >= 4 && !strcmp(f[2], "m"))
    {
        gt_mark(atoi(f[3]));
        return;
    }
    if (!g_client || n < 4)
        return;
    if (!strcmp(f[2], "o"))
    {
        int i = atoi(f[3]);
        if (i >= 0 && i < GT_N && gt_on[i])
            gt_open(i, "the host says so");
        return;
    }
    if (!strcmp(f[2], "w") && n >= 8)
    {
        rt_hear(atoi(f[3]), atoi(f[4]), (float)atof(f[5]), (float)atof(f[6]), (float)atof(f[7]));
        return;
    }
    if (!strcmp(f[2], "cp") && n >= 7)
    {
        float c[4];
        for (int i = 0; i < 4; i++)
            c[i] = (float)atof(f[3 + i]);
        if (fabsf(c[0]) < 200000 && fabsf(c[1]) < 200000 && fabsf(c[2]) < 60000)
            cp_set(c, "the host says so");
    }
}

static void gt_mark(int r)
{
    static const float c[RM_N + 1][4] = {[RM_BOOTH] = {4500, 1300, 1000, 180},
                                         [RM_MUSIC] = {-8450, -8000, 184, 180},
                                         [RM_BAR] = {1000, 1800, 121, 90},
                                         [RM_N] = {-9950, 3400, -863, 90}};
    static DWORD t;
    static int lr = -1;
    if (r < 0 || r > RM_N || !c[r][0] || (lr == r && GetTickCount() - t < 5000))
        return;
    lr = r;
    t = GetTickCount();
    if (g_hosting)
        cp_all(c[r], "room");
    else
    {
        char m[20];
        snprintf(m, 20, "V|v|m|%d", r);
        tk_post(m);
    }
}

static int gt_lifts(int* need)
{
    uint8_t* me = gu_pawn();
    float* m = me ? wa_loc(me) : NULL;
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0, c = 0;
    *need = k;
    if (!m)
        return k;
    for (int i = 0; i < k; i++)
    {
        float* z = wa_loc(l[i]);
        if (z && !tg_dead(l[i]) && fabsf(z[0] + 9950) < 190 && fabsf(z[1] - 3795) < 190 && fabsf(z[2] - m[2]) < 260)
            c++;
    }
    return c;
}

static int gt_lift(void)
{
    int need, c = gt_lifts(&need);
    return need < 2 || c >= need;
}

static int gt_skip(uint8_t* o, uint8_t* f)
{
    static uint32_t n[6];
    static const char* s[6] = {"Grab", "OnGripPress", "NonVRGripPress", "ElevatorDownButtonPressed", "UnlockEvent", "UnlockBypass"};
    uint32_t nm = *(uint32_t*)(f + 0x18);
    int h = -1;
    char a[80];
    for (int i = 0; i < 6; i++)
    {
        if (!n[i])
        {
            if (strcmp(cb_name(f, a), s[i]))
                continue;
            n[i] = nm;
        }
        if (n[i] == nm)
            h = i;
    }
    if (h < 0)
        return 0;
    if (h == 3)
    {
        if (gt_lift())
        {
            uint8_t* me = gu_pawn();
            float* z = me ? wa_loc(me) : NULL;
            if (z)
                gt_mark(RM_N);
            return 0;
        }
        rm_hr = RM_N;
        rm_long = GetTickCount();
        return 1;
    }
    if (h >= 4)
    {
        for (int i = 0; i < GT_N; i++)
            if (gt_st[i] == 1 && gt_o[i] == o)
                return 1;
        return 0;
    }
    cb_name(*(uint8_t**)(o + 0x10), a);
    if (strstr(a, "RecordQuest_GoalItem"))
        return rm_hold(RM_MUSIC, o, "the battery");
    if (strstr(a, "Whiskeyquest_MusicDevice") && strstr(cb_name(o, a), "MainBreaker"))
        return rm_hold(RM_BAR, o, "the power");
    return 0;
}
