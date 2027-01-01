// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#include "trial_data.h"
#include "trial_walkers.h"
#define TR_GM L"game=/Game/Blueprints/Player/BP_WaveMode_GameMode.BP_WaveMode_GameMode_C"
static void tr_endtext(const char* grade, int pts);
static void sc_string(uint8_t* text, char* out, int n);
static uint8_t* tr_world;
static uint8_t* tr_act[200];
static int tr_an, tr_step, tr_i, tr_gone;
static DWORD tr_t0;
static uint8_t* tr_in[8];
static int tr_rule = 1;
static void tr_rules(int rule);
static void tb_tick(void);
static void tb_back(void);
static DWORD tb_at;
static uint8_t* tb_w;
static int tb_st;

static const struct
{
    const TrA* a;
    int an;
    const float (*p)[4];
    int pn;
    const float (*r)[3];
    int rn;
    const float* s;
    float cx, cy, ex, ey;
} tr_m[3] = {{0},
             {tr_a_mafia, sizeof tr_a_mafia / sizeof tr_a_mafia[0], tr_p_mafia, sizeof tr_p_mafia / 16, tr_r_mafia, sizeof tr_r_mafia / 12,
              tr_s_mafia, 2990, 14731, 700, 900},
             {tr_a_mvp, sizeof tr_a_mvp / sizeof tr_a_mvp[0], tr_p_mvp, sizeof tr_p_mvp / 16, tr_r_mvp, sizeof tr_r_mvp / 12, tr_s_mvp,
              8017, -3531, 900, 600}};

static uint8_t* tr_gm(void)
{
    uint8_t* o = de_alive_of("BP_WaveMode_GameMode_C");
    return o && actor_world(o) == tr_world ? o : NULL;
}

static uint8_t* tr_spawn(uint8_t* cls, const float* t, int local)
{
    uint8_t* g = de_object("Default__GameplayStatics");
    uint8_t* f = de_method(g, "BeginDeferredActorSpawnFromClass");
    uint8_t* e = de_method(g, "FinishSpawningActor");
    uint8_t* me = gu_pawn();
    if (!f || !e || !me)
        return NULL;
    _Alignas(16) uint8_t p[256] = {0}, q[256] = {0};
    float a = t[3] * .0087266f, b = t[4] * .0087266f, c = t[5] * .0087266f, sp = sinf(a), cp = cosf(a), sy = sinf(b), cy = cosf(b),
          sr = sinf(c), cr2 = cosf(c);
    float x[12] = {cr2 * sp * sy - sr * cp * cy,
                   -cr2 * sp * cy - sr * cp * sy,
                   cr2 * cp * sy - sr * sp * cy,
                   cr2 * cp * cy + sr * sp * sy,
                   t[0],
                   t[1],
                   t[2],
                   0,
                   t[6],
                   t[7],
                   t[8],
                   0};
    *(uint8_t**)(p + ob_at(f, "WorldContextObject")) = me;
    *(uint8_t**)(p + ob_at(f, "ActorClass")) = cls;
    memcpy(p + ob_at(f, "SpawnTransform"), x, 48);
    p[ob_at(f, "CollisionHandlingOverride")] = 1;
    o_PE(g, f, p);
    uint8_t* o = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!o)
        return NULL;
    if (local)
    {
        uint8_t z[16] = {0};
        de_call(o, "SetReplicates", z);
    }
    if (tr_pre)
        tr_pre(o);
    *(uint8_t**)(q + ob_at(e, "Actor")) = o;
    memcpy(q + ob_at(e, "SpawnTransform"), x, 48);
    o_PE(g, e, q);
    return obj_alive(o) ? o : NULL;
}

static void tr_one(const TrA* a)
{
    uint8_t* o = NULL;
    if (a->bp)
    {
        uint8_t* c = de_load(a->path);
        o = c ? tr_spawn(c, a->t, 1) : NULL;
    }
    else
    {
        static uint8_t* sc;
        if (!sc || !obj_alive(sc))
            sc = de_object("StaticMeshActor");
        uint8_t* m = de_load_asset(a->path);
        if (sc && m)
        {
            o = tr_spawn(sc, a->t, 1);
            uint8_t* k = o ? de_member(o, "StaticMeshComponent") : NULL;
            if (k)
            {
                uint8_t q[32] = {0};
                q[0] = 2;
                de_call(k, "SetMobility", q);
                memset(q, 0, 32);
                *(uint8_t**)q = m;
                de_call(k, "SetStaticMesh", q);
                memset(q, 0, 32);
                uint64_t nm = gu_name("BlockAll");
                memcpy(q, &nm, 8);
                de_call(k, "SetCollisionProfileName", q);
            }
        }
    }
    if (!o)
    {
        return;
    }
    if (tr_an < 200)
        tr_act[tr_an++] = o;
}

static void tr_array(uint8_t* gm, const char* name, uint8_t** v, int n)
{
    int k = cb_prop(gm, name);
    if (!k)
    {
        return;
    }
    uint8_t* m = (uint8_t*)ck_malloc((size_t)(n > 0 ? n : 1) * 8);
    if (!m)
        return;
    memcpy(m, v, (size_t)n * 8);
    *(uint8_t**)(gm + k) = m;
    *(int32_t*)(gm + k + 8) = n;
    *(int32_t*)(gm + k + 12) = n;
}

static uint64_t tr_tag;
static uint8_t* tr_mgr;

static void tr_old(void)
{
    uint8_t* old = de_alive_of("BP_SpawnManager_C");
    if (!old || actor_world(old) != tr_world)
        return;
    uint8_t p[16] = {0};
    de_call(old, "K2_DestroyActor", p);
}

static void tr_walk_pre(uint8_t* o)
{
    int k = cb_prop(o, "SpawnTags");
    uint8_t* m = (uint8_t*)ck_malloc(8);
    if (!k || !m)
        return;
    memcpy(m, &tr_tag, 8);
    *(uint8_t**)(o + k) = m;
    *(int32_t*)(o + k + 8) = 1;
    *(int32_t*)(o + k + 12) = 1;
}

static int tr_walkers(int from, int n)
{
    static uint8_t* c;
    if (!c || !obj_alive(c))
        c = de_load("/Game/Blueprints/Characters/Spawners/BP_WalkerSpawner_Roamer.BP_WalkerSpawner_Roamer_C");
    tr_tag = gu_name("AI_Walker_Roam");
    int all = g_trial == 1 ? sizeof tr_w_mafia / 12 : sizeof tr_w_mvp / 12, ok = 0;
    if (!c)
        return 0;
    tr_pre = tr_walk_pre;
    for (int i = from; i < from + n && i < all; i++)
    {
        const float* q = g_trial == 1 ? tr_w_mafia[i] : tr_w_mvp[i];
        float t[9] = {q[0], q[1], q[2], 0, (float)(rand() % 360), 0, 1, 1, 1};
        if (tr_spawn(c, t, 1))
            ok++;
    }
    tr_pre = NULL;
    return ok;
}

static void tr_link(uint8_t* o)
{
    uint8_t* gm = tr_gm();
    uint8_t* d = gm ? de_member(gm, "GameDirector") : NULL;
    if (!d || !obj_alive(d))
    {
        return;
    }
    int a = cb_prop(d, "SpawnManager"), b = cb_prop(o, "GameDirector");
    uint8_t* was = a ? *(uint8_t**)(d + a) : NULL;
    if (a)
        *(uint8_t**)(d + a) = o;
    if (b)
        *(uint8_t**)(o + b) = d;
}

static void tr_mgr_pre(uint8_t* o)
{
    tr_link(o);
    int st = cb_prop(o, "MapInitStream");
    if (st)
    {
        int32_t v = (int32_t)(GetTickCount() & 0xFFFF) + 1;
        memcpy(o + st, &v, 4);
        memcpy(o + st + 4, &v, 4);
    }
    int k = cb_prop(o, "TimerCommands"), n = k ? *(int32_t*)(o + k + 8) : -1;
    char h[260] = "";
    if (n > 0)
    {
        uint8_t* e = *(uint8_t**)(o + k);
        for (int i = 0, c = 0; i < 80 && !IsBadReadPtr(e, 80); i++)
            c += snprintf(h + c, 260 - c, "%02X%s", e[i], i % 8 == 7 ? " " : "");
    };
}

static void tr_manager(void)
{
    tr_old();
    uint8_t* c = de_load("/Game/Blueprints/Player/BP_WaveMode_SpawnManager.BP_WaveMode_SpawnManager_C");
    if (!c)
    {
        return;
    }
    tr_tag = gu_name("AI_Walker_Roam");
    float t[9] = {tr_m[g_trial].s[0], tr_m[g_trial].s[1], tr_m[g_trial].s[2], 0, 0, 0, 1, 1, 1};
    tr_pre = tr_mgr_pre;
    tr_mgr = tr_spawn(c, t, 0);
    tr_pre = NULL;
    if (tr_mgr)
        tr_link(tr_mgr);
}

static void tr_state(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 5000 || !tr_mgr || !obj_alive(tr_mgr))
        return;
    t = now;
    int k = cb_prop(tr_mgr, "SpawnTagMap"), l = cb_prop(tr_mgr, "SpawnLimits"), q = cb_prop(tr_mgr, "CurrentSpawnLimit"),
        z = cb_prop(tr_mgr, "SpawnerQueue"), n = 0, sp = 0;
    for (int i = 0; i < g_skn[SK_WALKER]; i++)
    {
        uint8_t* o = g_sk[SK_WALKER][i];
        if (obj_alive(o) && actor_world(o) == tr_world && !tg_dead(o))
            n++;
    }
    uint8_t* gm = tr_gm();
    if (k && *(int32_t*)(tr_mgr + k + 8) > 0)
    {
        uint8_t* a = *(uint8_t**)(tr_mgr + k);
        if (a)
            sp = *(int32_t*)(a + 16);
    };
}

static int gr_puppet(uint8_t* o);

static int tr_helper(uint8_t* o)
{
    if (gr_puppet(o))
        return 1;
    char c[80];
    cb_name(*(uint8_t**)(o + 0x10), c);
    if (strcmp(c, "BP_DialogueCharacter_C") && strcmp(c, "BP_CharacterBase_Prologue_C"))
        return 0;
    int k = cb_prop(tr_world, "PersistentLevel");
    return k && *(uint8_t**)(o + 0x20) == *(uint8_t**)(tr_world + k);
}

static void tr_purge(int walkers)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 400)
        return;
    t = now;
    int n = 0;
    for (int k = walkers ? 0 : 1; k < 2; k++)
    {
        int kd = k ? SK_NPC : SK_WALKER;
        for (int i = 0; i < g_skn[kd]; i++)
        {
            uint8_t* o = g_sk[kd][i];
            if (!obj_alive(o) || actor_world(o) != tr_world || (k && tr_helper(o)))
                continue;
            uint8_t p[16] = {0};
            de_call(o, "K2_DestroyActor", p);
            n++;
        }
    }
}

static void tr_lists(void)
{
    uint8_t* gm = tr_gm();
    if (!gm)
        return;
    uint8_t* v[40];
    int n = 0;
    uint8_t* tp = de_object("TargetPoint");
    uint64_t tag = gu_name("PickupSpawnPoint");
    for (int i = 0; tp && i < tr_m[g_trial].pn && n < 40; i++)
    {
        const float* p = tr_m[g_trial].p[i];
        float t[9] = {p[0], p[1], p[2], 0, p[3], 0, 1, 1, 1};
        uint8_t* o = tr_spawn(tp, t, 1);
        if (!o)
            continue;
        int g = cb_prop(o, "Tags");
        if (g)
        {
            uint8_t* m = (uint8_t*)ck_malloc(8);
            if (m)
            {
                memcpy(m, &tag, 8);
                *(uint8_t**)(o + g) = m;
                *(int32_t*)(o + g + 8) = 1;
                *(int32_t*)(o + g + 12) = 1;
            }
        }
        v[n++] = o;
    }
    tr_array(gm, "Pickup Spawn Points", v, n);
    n = 0;
    for (int i = 0; i < tr_an && n < 8; i++)
        if (obj_alive(tr_act[i]) && cb_is(tr_act[i], "BP_WaveMode_EarlyStartButton_C"))
            v[n++] = tr_act[i];
    tr_array(gm, "Early Start Buttons", v, n);
}

static void tr_recipes(void)
{
    static const char* const r[13] = {"Found45",
                                      "FoundAxe2",
                                      "FoundBeignet",
                                      "FoundBow2",
                                      "FoundClaws",
                                      "FoundCleaver2",
                                      "FoundExplosiveArrows",
                                      "FoundGumbo",
                                      "FoundJambalaya",
                                      "FoundLeverAction",
                                      "FoundM416",
                                      "FoundStickyProximityMine",
                                      "FoundTimedNoiseMakerBomb"};
    int o[13];
    for (int i = 0; i < 13; i++)
        o[i] = i;
    for (int i = 0; i < 13; i++)
    {
        int j = rand() % 13, x = o[i];
        o[i] = o[j];
        o[j] = x;
    }
    int n = 0;
    for (int i = 0; i < tr_m[g_trial].rn && i < 13; i++)
    {
        char p[200];
        snprintf(p, 200, "/Game/Blueprints/Recipes/BP_%sRecipe_WaveMode.BP_%sRecipe_WaveMode_C", r[o[i]], r[o[i]]);
        uint8_t* c = de_load(p);
        const float* q = tr_m[g_trial].r[i];
        float t[9] = {q[0], q[1], q[2], 0, 0, 0, 1, 1, 1};
        if (c && tr_spawn(c, t, 0))
            n++;
    };
}

static void tr_menu(void)
{
    static const char* cn[] = {"WBP_FrontendMenu_C"};
    static uint8_t* o[1][4];
    static DWORD ft;
    DWORD now = GetTickCount();
    if (now - ft > 2500)
    {
        ft = now;
        sl_find(cn, 1, o);
    }
    static int vo;
    for (int i = 0; i < 4; i++)
    {
        uint8_t* fm = o[0][i];
        if (!fm || !obj_alive(fm))
            continue;
        uint8_t* b = de_member(fm, "BTNHorde");
        if (!b || !obj_alive(b))
            continue;
        if (!vo)
            vo = cb_prop(b, "Visibility");
        if (vo && b[vo] != 0)
        {
            uint8_t p[16] = {0};
            de_call(b, "SetVisibility", p);
        }
        uint8_t* w = de_member(fm, "WBP_WaveMode");
        uint8_t* g = w && obj_alive(w) ? de_member(w, "BTN_Map0") : NULL;
        if (g && obj_alive(g) && vo && g[vo] == 0)
        {
            uint8_t p[16] = {0};
            p[0] = 1;
            de_call(g, "SetVisibility", p);
        }
    }
}

static uint8_t* gx_next(int* i, CxF* f);

static void tr_map0(int page)
{
    static DWORD tt[2];
    static int runs;
    static uint8_t* w0;
    static int vo;
    DWORD now = GetTickCount();
    if (!cb_names || now - tt[page] < (page ? 200 : 1500))
        return;
    tt[page] = now;
    if (w0 != tr_world)
    {
        w0 = tr_world;
        runs = 0;
    }
    if (!page && runs++ > 5)
        return;
    uint64_t want = gu_name("BTN_Map0");
    if (!want)
        return;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || *(uint64_t*)(o + 0x18) != want || !cb_is(o, "Widget"))
            continue;
        if (!vo)
            vo = cb_prop(o, "Visibility");
        if (!vo || o[vo] == 1)
            continue;
        o[vo] = 1;
        if (obj_live(o))
        {
            o[vo] = 0;
            uint8_t p[16] = {0};
            p[0] = 1;
            de_call(o, "SetVisibility", p);
            o[vo] = 1;
        }
    }
}

static void tr_long(const uint8_t* f, char* out, int n)
{
    out[0] = 0;
    uint32_t ix = *(const uint32_t*)f, bl = ix >> 16;
    if (bl >= 8192 || !cb_names[bl])
        return;
    uint8_t* e = (uint8_t*)cb_names[bl] + (size_t)(ix & 0xFFFF) * 2;
    uint16_t h = *(uint16_t*)e;
    int l = h >> 6;
    if (h & 1)
        return;
    if (l > n - 1)
        l = n - 1;
    memcpy(out, e + 2, l);
    out[l] = 0;
}

static struct
{
    int num, on, ready, given, coin, count, gone;
    DWORD t, dead;
    char who[8][40];
    int whon;
} tm;

static uint8_t* tm_cam(void)
{
    uint8_t* me = gu_pawn();
    for (int i = 0; me && i < g_skn[SK_CAM]; i++)
    {
        uint8_t* o = g_sk[SK_CAM][i];
        if (obj_alive(o) && actor_world(o) == actor_world(me) && de_member(o, "PlayerCharacter") == me)
            return o;
    }
    return NULL;
}

static uint8_t* tm_coin(void)
{
    static uint8_t* it;
    uint8_t* me = gu_pawn();
    if (it && obj_alive(it) && de_member(it, "Owner") == me)
        return it;
    it = NULL;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 700)
        return NULL;
    t = now;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char n[80];
    for (int i = cx_at(CX("WaveModeCurrency_C", 0), 0); me && i < nn; i = cx_at(CX("WaveModeCurrency_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || strcmp(cb_name(*(uint8_t**)(o + 0x10), n), "WaveModeCurrency_C") || de_member(o, "Owner") != me)
            continue;
        it = o;
        break;
    }
    return it;
}

static int tm_have(void)
{
    uint8_t* o = tm_coin();
    uint8_t g[16] = {0};
    return o && de_call(o, "GetCount", g) ? *(int32_t*)g : -1;
}

static void tm_add(int n)
{
    uint8_t* me = gu_pawn();
    uint8_t* c = de_load("/Game/Blueprints/LevelFeatures/TWDHub/InventoryActors/Ingredients/WaveModeCurrency.WaveModeCurrency_C");
    uint8_t* f = me ? iv_add(me) : NULL;
    if (!c || !f || n < 1)
    {
        return;
    }
    uint8_t p[64] = {0};
    memcpy(p, &c, 8);
    *(int32_t*)(p + 8) = n;
    o_PE(me, f, p);
}

static void tm_watch(float s)
{
    uint8_t* gs = de_alive_of("BP_VR3BaseGameState_C");
    if (gs)
    {
        uint8_t z[16] = {0};
        de_call(gs, "StopHordeTimer", z);
        uint8_t p[16] = {0};
        memcpy(p, &s, 4);
        de_call(gs, "K2_StartHordeTimer", p);
    }
    uint8_t* w = de_alive_of("BP_TimerWatch_C");
    int k = w ? cb_prop(w, "TimerLength") : 0;
    if (k)
        *(float*)(w + k) = s;
}

static int tm_want = -1;
static DWORD tm_want_t;

static uint8_t* tm_coin_of(uint8_t* p)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char n[80];
    for (int i = cx_at(CX("WaveModeCurrency_C", 0), 0); p && i < nn; i = cx_at(CX("WaveModeCurrency_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || strcmp(cb_name(*(uint8_t**)(o + 0x10), n), "WaveModeCurrency_C") || de_member(o, "Owner") != p)
            continue;
        return o;
    }
    return NULL;
}

static void tm_pay(const char* who, int n)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    uint8_t* c = de_load("/Game/Blueprints/LevelFeatures/TWDHub/InventoryActors/Ingredients/WaveModeCurrency.WaveModeCurrency_C");
    if (!c || n < 1)
        return;
    for (int i = 0; i < k; i++)
    {
        char nm[40] = "";
        if (l[i] == me || !de_pawn_name(l[i], nm) || (who && strcmp(who, nm)))
            continue;
        uint8_t* f = iv_add(l[i]);
        if (!f)
            continue;
        uint8_t p[64] = {0};
        memcpy(p, &c, 8);
        *(int32_t*)(p + 8) = n;
        o_PE(l[i], f, p);
        uint8_t* o = tm_coin_of(l[i]);
    }
}

static struct
{
    char who[40];
    int n;
    DWORD t;
} tm_c[8];

static void tm_know(const char* w, int n)
{
    int e = 0;
    for (int i = 0; i < 8; i++)
    {
        if (!strcmp(tm_c[i].who, w))
        {
            e = i;
            break;
        }
        if (tm_c[i].t < tm_c[e].t)
            e = i;
    }
    snprintf(tm_c[e].who, 40, "%s", w);
    tm_c[e].n = n;
    tm_c[e].t = GetTickCount();
}

static int tm_seen(const char* who)
{
    for (int i = 0; i < 8; i++)
        if (tm_c[i].who[0] && !strcmp(tm_c[i].who, who) && GetTickCount() - tm_c[i].t < 15000)
            return tm_c[i].n;
    return -1;
}

static void tm_send(DWORD now)
{
    static DWORD t;
    if (now - t < 1500)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    for (int i = 0; i < k; i++)
    {
        char nm[40] = "", m[120];
        if (!l[i] || !de_pawn_name(l[i], nm))
            continue;
        uint8_t* o = tm_coin_of(l[i]);
        if (!o)
            continue;
        tm_know(nm, sh_count(o));
        snprintf(m, 120, "V|T|w|%s|%d", nm, sh_count(o));
        tk_post(m);
    }
}

static void tm_mine(DWORD now)
{
    static DWORD t, moved;
    static int last = -1, rc, ro;
    if (now - t < 250)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me || tm_want < 0 || now - tm_want_t > 6000)
        return;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), ln = 0, low;
    char n[80];
    uint8_t *real = NULL, *all[5];
    for (int i = cx_at(CX("WaveModeCurrency_C", 0), 0); i < nn; i = cx_at(CX("WaveModeCurrency_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || strcmp(cb_name(*(uint8_t**)(o + 0x10), n), "WaveModeCurrency_C") || de_member(o, "Owner") != me)
            continue;
        if (!rc)
        {
            rc = cb_prop(o, "RepCount");
            ro = cb_prop(o, "Role");
            if (!rc || !ro)
                return;
        }
        if (o[ro] != 3)
            real = o;
        else if (ln < 4)
            all[ln++] = o;
    }
    if (!real)
        return;
    int have = *(int32_t*)(real + rc);
    low = have;
    for (int i = 0; i < ln; i++)
        if (last >= 0 && *(int32_t*)(all[i] + rc) != last)
            low = *(int32_t*)(all[i] + rc);
    if (last >= 0 && low != have)
    {
        sh_setc(real, low);
        have = low;
        *(int32_t*)(real + rc) = low;
    }
    if (last >= 0 && have != last)
    {
        last = have;
        moved = now;
        for (int i = 0; i < ln; i++)
            *(int32_t*)(all[i] + rc) = have;
        return;
    }
    if (now - moved < 2500 || (have == tm_want && last == tm_want))
        return;
    all[ln++] = real;
    for (int i = 0; i < ln; i++)
    {
        int was = *(int32_t*)(all[i] + rc);
        *(int32_t*)(all[i] + rc) = tm_want;
        uint8_t p[32] = {0};
        *(int32_t*)p = was;
        de_call(all[i], "OnRep_RepCount", p);
    };
    last = tm_want;
}

static struct
{
    char who[40];
    int kills, heads, shots;
} tm_t[8];

static int tm_slot(const char* who)
{
    int e = -1;
    for (int i = 0; i < 8; i++)
    {
        if (!strcmp(tm_t[i].who, who))
            return i;
        if (e < 0 && !tm_t[i].who[0])
            e = i;
    }
    if (e >= 0)
        snprintf(tm_t[e].who, 40, "%s", who);
    return e;
}

static int tm_reward(int i)
{
    if (i < 0)
        return 0;
    int s = tm_t[i].shots > tm_t[i].heads ? tm_t[i].shots : tm_t[i].heads;
    float a = s > 0 ? (float)tm_t[i].heads / s : 0;
    return (int)(tm_t[i].kills * (10.f + 5.f * a) + .5f);
}

static uint8_t* tm_who(uint8_t* c)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int n = me ? cb_players(me, l) : 0;
    if (!n && me)
    {
        l[0] = me;
        n = 1;
    }
    for (int d = 0; c && d < 4; d++)
    {
        if (IsBadReadPtr(c, 0x100) || !obj_live(c))
            return NULL;
        if (cb_in(l, n, c))
            return c;
        if (cb_is(c, "SDIHeldActor"))
        {
            uint8_t* h = cb_held_by(c);
            if (h && cb_in(l, n, h))
                return h;
        }
        uint8_t* in = *(uint8_t**)(c + 0xE8);
        if (in && cb_in(l, n, in))
            return in;
        if (cb_is(c, "Controller"))
        {
            uint8_t* p = de_member(c, "Pawn");
            return p && cb_in(l, n, p) ? p : NULL;
        }
        c = de_member(c, "Owner");
    }
    return NULL;
}

static int tm_stat(uint8_t* gm, int i)
{
    int k = cb_prop(gm, "Wave Kill Stats");
    int* d = k ? *(int**)(gm + k) : NULL;
    return d && i < *(int32_t*)(gm + k + 8) ? d[i] : 0;
}

static void tm_mineonly(uint8_t* gm);
static int tm_fix = -1, tm_low;
static DWORD tm_fixt;

static uint8_t* tm_up(uint8_t* c)
{
    for (int d = 0; c && d < 4; d++)
    {
        uint8_t* p = tm_who(c);
        if (p)
            return p;
        if (IsBadReadPtr(c, 0x100) || !obj_live(c) || !cb_is(c, "Actor"))
            return NULL;
        uint8_t q[16] = {0};
        c = de_call(c, "GetAttachParentActor", q) ? *(uint8_t**)q : NULL;
    }
    return NULL;
}

static void tm_trace(uint8_t* f, uint8_t* parms)
{
    int dc = ob_parm(f, "DamageCauser"), dt = ob_parm(f, "DamageTypeClass"), ch = ob_parm(f, "Character");
    if (dc < 0 || dt < 0 || ch < 0)
        return;
    uint8_t* c = *(uint8_t**)(parms + dc);
    uint8_t* y = *(uint8_t**)(parms + dt);
    uint8_t* v = *(uint8_t**)(parms + ch);
    char a[80] = "-", b[80] = "-";
    if (c && (IsBadReadPtr(c, 0x100) || !obj_live(c)))
        c = NULL;
    if (y)
        cb_name(y, b);
    if (c)
        cb_name(*(uint8_t**)(c + 0x10), a);
    uint8_t* in = c ? *(uint8_t**)(c + 0xE8) : NULL;
    if (c && cb_is(c, "TWDPlayerCharacter") || in && obj_live(in) && cb_is(in, "TWDPlayerCharacter"))
        return;
    uint8_t* p = c ? tm_up(c) : NULL;
    if (!p && v && obj_live(v) &&
        (strstr(b, "Melee") || strstr(b, "Chainsaw") || strstr(b, "Blunt") || strstr(a, "Chainsaw") || strstr(a, "SapGlove")))
    {
        uint8_t* me = gu_pawn();
        uint8_t* l[8];
        int n = me ? cb_players(me, l) : 0;
        float bd = 260;
        float* z = wa_loc(v);
        for (int i = 0; z && i < n; i++)
        {
            float* q = wa_loc(l[i]);
            float g = q && !tg_dead(l[i]) ? hn_gap(q, z) : 9999;
            if (g < bd)
            {
                bd = g;
                p = l[i];
            }
        }
    }
    if (p)
        memcpy(parms + dc, &p, 8);
}

static uint8_t* tm_rb;

static void tm_bells(void)
{
    static uint8_t* w;
    static int was;
    uint8_t* gm = tr_gm();
    uint8_t* gs = de_alive_of("BP_VR3BaseGameState_C");
    if (!gm || !gs || !obj_alive(gs))
        return;
    tm_rb = de_method(gs, "MulticastExecuteRingBellsDelegate");
    int ka = cb_prop(gm, "Wave Active");
    if (!ka)
        return;
    int on = gm[ka] != 0;
    if (w != tr_world)
    {
        w = tr_world;
        was = on;
        return;
    }
    if (on && !was)
    {
        uint8_t z[16] = {0};
        de_call(gs, "MulticastExecuteRingBellsDelegate", z);
    }
    was = on;
}

static int tm_pe(uint8_t* o, uint8_t* f, uint8_t* parms)
{
    if (tm_rb && f == tm_rb && !g_client)
    {
        return 1;
    }
    static uint8_t *fd, *ff, *cl;
    char n[80];
    uint8_t* c = *(uint8_t**)(o + 0x10);
    if (c != cl)
    {
        if (g_client)
        {
            if (f[0xB4] < 1 || f[0xB4] > 8)
                return 0;
            static uint8_t* seen[256];
            static uint8_t kind[256];
            unsigned h = (unsigned)((uintptr_t)f >> 5) & 255;
            if (seen[h] != f)
            {
                seen[h] = f;
                cb_name(f, n);
                kind[h] = !strcmp(n, "OnPlayerWeaponFired")      ? 1
                          : !strcmp(n, "OnCharacterWeaponFired") ? 2
                          : !strcmp(n, "OnFiredRound")           ? 3
                                                                 : 0;
            }
            if (kind[h])
            {
                static int lg;
                if (lg++ < 12)
                    cb_name(f, n), cb_name(o, (char[80]){0});
            }
            return 0;
        }
        if (f[0xB4] != 4 && f[0xB4] != 6)
            return 0;
        if (strcmp(cb_name(c, n), "BP_WaveMode_GameMode_C"))
            return 0;
        cl = c;
        fd = de_method(o, "OnCharacterDeath");
        ff = de_method(o, "OnFiringWeapon");
    }
    if (f == ff && !g_hosting && !g_client)
        return 0;
    if (f == ff)
    {
        uint8_t* p = *(uint8_t**)(parms + 8);
        char w[40];
        if (p && de_pawn_name(p, w))
        {
            int s = tm_slot(w);
            if (s >= 0 && tm.on)
            {
                tm_t[s].shots++;
            }
        }
        o_PE(o, f, parms);
        if (tm.on)
            tm_mineonly(o);
        return 1;
    }
    if (f != fd)
        return 0;
    tm_trace(f, parms);
    if (!g_hosting && !g_client)
    {
        o_PE(o, f, parms);
        return 1;
    }
    int k = cb_prop(o, "Wave Walkers Killed");
    int a = k ? *(int32_t*)(o + k) : 0, h = tm_stat(o, 4) + tm_stat(o, 5);
    o_PE(o, f, parms);
    if (!k || *(int32_t*)(o + k) <= a)
        return 1;
    static int dc = -1;
    if (dc < 0)
        dc = ob_parm(f, "DamageCauser");
    uint8_t* p = dc >= 0 ? tm_who(*(uint8_t**)(parms + dc)) : NULL;
    char w[40];
    if (!p || !de_pawn_name(p, w))
    {
        return 1;
    }
    int s = tm_slot(w);
    if (s < 0)
        return 1;
    tm_t[s].kills++;
    if (tm_stat(o, 4) + tm_stat(o, 5) > h)
        tm_t[s].heads++;
    if (tm.on)
        tm_mineonly(o);
    return 1;
}

static void tm_mineonly(uint8_t* gm)
{
    int kp = cb_prop(gm, "Wave Points"), kb = cb_prop(gm, "Best Kill Combo Streak"), ka = cb_prop(gm, "Cur Ammo Spent"),
        kc = cb_prop(gm, "Cur Kill Combo Streak");
    if (!kp || !kb || !ka || !kc)
        return;
    char me[40];
    if (!gu_pawn() || !de_pawn_name(gu_pawn(), me))
        return;
    int b = tm_stat(gm, 22), am = *(int32_t*)(gm + ka), acc = 0;
    if (b > 0)
    {
        float x = am > 0 ? (float)b / am : 1;
        if (x > 1)
            x = 1;
        acc = (int)floorf(x * 10 + .5f);
    }
    *(int32_t*)(gm + kb) = 0;
    *(int32_t*)(gm + kp) = tm_reward(tm_slot(me)) - acc;
}

static float tm_f(uint8_t* gm, const char* n)
{
    int k = cb_prop(gm, n);
    return k ? *(float*)(gm + k) : 0;
}

typedef struct
{
    char path[180];
    int n;
} TvItem;

typedef struct
{
    char who[40];
    int coins, on, k, want;
    DWORD from, give, thin;
    uint8_t* pawn;
    TvItem it[120];
} TvBag;

static TvBag tv_b[8];

static TvBag* tv_bag(const char* who, int make)
{
    TvBag* e = NULL;
    for (int i = 0; i < 8; i++)
    {
        if (!strcmp(tv_b[i].who, who))
            return &tv_b[i];
        if (!e && !tv_b[i].who[0])
            e = &tv_b[i];
    }
    if (!make || !e)
        return NULL;
    memset(e, 0, sizeof *e);
    snprintf(e->who, 40, "%s", who);
    e->want = -1;
    return e;
}

static int tv_mine(uint8_t* o, uint8_t* p)
{
    if (cb_held_by(o) == p)
        return 1;
    for (int d = 0; o && d < 4; d++)
    {
        o = de_member(o, "Owner");
        if (!o || IsBadReadPtr(o, 0x100) || !obj_live(o))
            return 0;
        if (o == p)
            return 1;
    }
    return 0;
}

static int tv_list(uint8_t* p, TvItem* it, int max)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), k = 0;
    char c[100], pk[120], s[180];
    for (int i = cx_at(CX("SDIInventoryActor", 1), 0); i < nn; i = cx_at(CX("SDIInventoryActor", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "SDIInventoryActor") || actor_world(o) != tr_world || !tv_mine(o, p))
            continue;
        uint8_t* cl = *(uint8_t**)(o + 0x10);
        tr_long(cl + 0x18, c, 100);
        uint8_t* ou = *(uint8_t**)(cl + 0x20);
        if (!ou)
            continue;
        tr_long(ou + 0x18, pk, 120);
        if (pk[0] != '/' || !strcmp(c, "WaveModeCurrency_C"))
            continue;
        snprintf(s, 180, "%s.%s", pk, c);
        int n = sh_count(o);
        if (!n)
            continue;
        if (n < 0)
            n = 1;
        int f = -1;
        for (int j = 0; j < k; j++)
            if (!strcmp(it[j].path, s))
                f = j;
        if (f < 0)
        {
            if (k >= max)
                continue;
            f = k++;
            snprintf(it[f].path, 180, "%s", s);
            it[f].n = 0;
        }
        it[f].n += n;
    }
    return k;
}

static void tv_tick(DWORD now)
{
    static DWORD t;
    if (now - t < 2000 || !g_hosting)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    static TvItem cur[120];
    for (int i = 0; i < k; i++)
    {
        char nm[40];
        if (!l[i] || l[i] == me || !obj_alive(l[i]) || !de_pawn_name(l[i], nm))
            continue;
        TvBag* b = tv_bag(nm, 0);
        if (!b || !b->from || b->pawn != l[i])
            continue;
        if (b->give)
        {
            if (now < b->give)
                continue;
            int have = tv_list(l[i], cur, 120), put = 0;
            uint8_t* f = iv_add(l[i]);
            for (int r = 0; f && r < 2; r++)
            {
                if (r)
                    have = tv_list(l[i], cur, 120);
                for (int j = 0; j < b->k; j++)
                {
                    if ((strstr(b->it[j].path, "Ammo") != NULL) != r)
                        continue;
                    int h = 0;
                    for (int q = 0; q < have; q++)
                        if (!strcmp(cur[q].path, b->it[j].path))
                            h = cur[q].n;
                    int n = b->it[j].n - h;
                    uint8_t* c = n > 0 ? de_load(b->it[j].path) : NULL;
                    if (!c)
                        continue;
                    uint8_t p[64] = {0};
                    memcpy(p, &c, 8);
                    *(int32_t*)(p + 8) = n;
                    o_PE(l[i], f, p);
                    put++;
                }
            };
            b->give = 0;
            b->from = now + 6000;
            continue;
        }
        if ((int)(now - b->from) < 0)
            continue;
        int in = 0;
        lb_init();
        EnterCriticalSection(&g_lb_cs);
        for (int j = 0; j < g_lb_n; j++)
        {
            char dn[28];
            lb_disp(j, dn, sizeof dn);
            if (!strcmp(dn, nm))
                in = 1;
        }
        LeaveCriticalSection(&g_lb_cs);
        if (!in || !de_member(l[i], "Controller"))
            continue;
        int have = tv_list(l[i], cur, 120);
        if (have + 2 < b->k)
        {
            if (!b->thin)
            {
                b->thin = now;
                continue;
            }
            if (now - b->thin < 5000)
                continue;
        }
        b->thin = 0;
        memcpy(b->it, cur, sizeof cur);
        b->k = have;
        uint8_t* o = tm_coin_of(l[i]);
        int c = o ? sh_count(o) : 0;
        if (c < 0)
            c = 0;
        if (c > b->coins || c == b->want)
            b->coins = c;
        b->want = c;
        b->on = 1;
    }
}

static int tm_paid(const char* who)
{
    static struct
    {
        char who[40];
        uint8_t *pawn, *w;
        uint64_t id;
        int asked;
    } s[8];

    uint8_t* l[8];
    uint8_t* p = NULL;
    int k = gu_pawn() ? cb_players(gu_pawn(), l) : 0, e = -1;
    char o[40];
    for (int i = 0; i < k; i++)
        if (l[i] && de_pawn_name(l[i], o) && !strcmp(o, who))
            p = l[i];
    for (int i = 0; i < 8 && e < 0; i++)
        if (!strcmp(s[i].who, who))
            e = i;
    for (int i = 0; i < 8 && e < 0; i++)
        if (!s[i].who[0] || s[i].w != tr_world)
            e = i;
    if (e < 0)
        return 2;
    if (s[e].w != tr_world || strcmp(s[e].who, who))
    {
        memset(&s[e], 0, sizeof s[e]);
        snprintf(s[e].who, 40, "%s", who);
    }
    s[e].w = tr_world;
    if (!p)
        return ++s[e].asked < 5 ? 2 : 0;
    s[e].asked = 0;
    uint64_t id = *(uint64_t*)(p + 0x18);
    if (s[e].pawn == p && s[e].id == id)
        return 1;
    s[e].pawn = p;
    s[e].id = id;
    return 0;
}

static void tm_hear(char** f, int n)
{
    char k = f[2][0];
    char s[80];
    if (k == 'm' && n >= 5)
    {
        int m = atoi(f[3]);
        tr_rule = atoi(f[4]);
        if (g_client && m >= 1 && m <= 2 && g_trial != m)
        {
            g_trial = m;
            tr_world = NULL;
        }
        return;
    }
    if (k == 'r' && g_hosting && n >= 4)
    {
        int had = tm_paid(f[3]);
        if (had == 2)
            return;
        int c = 0;
        for (int i = 0; i < tm.whon; i++)
            if (!strcmp(tm.who[i], f[3]))
                c = 1;
        if (!c && tm.whon < 8)
            snprintf(tm.who[tm.whon++], 40, "%s", f[3]);
        uint8_t* gm = tr_gm();
        int d = gm && cb_prop(gm, "Total Bitecoins Earned") ? *(int32_t*)(gm + cb_prop(gm, "Total Bitecoins Earned")) : 75;
        if (d < 75)
            d = 75;
        if (d > 2000)
            d = 2000;
        char m[120];
        snprintf(m, 120, "V|T|s|%s|%d", f[3], d);
        tk_post(m);
        if (had)
            return;
        TvBag* b = tv_bag(f[3], 1);
        DWORD nw = GetTickCount();
        if (b && b->on)
        {
            d = b->coins;
            b->give = nw + 1500;
        };
        if (b)
        {
            b->from = nw + 8000;
            b->pawn = NULL;
            uint8_t* l[8];
            int q = gu_pawn() ? cb_players(gu_pawn(), l) : 0;
            for (int i = 0; i < q; i++)
            {
                char o[40];
                if (l[i] && de_pawn_name(l[i], o) && !strcmp(o, f[3]))
                    b->pawn = l[i];
            }
        }
        if (d > 0)
            tm_pay(f[3], d);
        return;
    }
    if (!g_client || !g_trial)
        return;
    if (k == 'f' && n >= 5)
    {
        tr_endtext(f[3], atoi(f[4]));
        return;
    }
    if (k == 's' && n >= 5)
    {
        char me[40];
        if (!gu_pawn() || !de_pawn_name(gu_pawn(), me) || strcmp(me, f[3]) || tm.given)
            return;
        tm.given = 1;
        return;
    }
    if (k == 'w' && n >= 5)
    {
        char me[40];
        tm_know(f[3], atoi(f[4]));
        if (gu_pawn() && de_pawn_name(gu_pawn(), me) && !strcmp(me, f[3]))
        {
            tm_want = atoi(f[4]);
            tm_want_t = GetTickCount();
        }
        return;
    }
    if (!tm.given)
        return;
    if (k == 'b' && n >= 5)
    {
        int w = atoi(f[3]);
        tm.num = w;
        tm.on = 1;
        if (w >= 20)
            snprintf(s, 80, "FINAL WAVE BEGIN");
        else
            snprintf(s, 80, "WAVE %d BEGIN", w);
        {
            uint8_t* c = tm_cam();
            uint8_t q[32] = {0};
            *(int32_t*)q = w;
            if (!c || !de_call(c, "Add New Wave Notofication", q))
                tg_say(s);
        }
        tm_watch((float)atof(f[4]));
        return;
    }
    if (k == 'p' && n >= 6)
    {
        char me[40];
        uint8_t* c = tm_cam();
        int32_t q[4] = {atoi(f[4]), atoi(f[5]), 0, 0};
        if (c && gu_pawn() && de_pawn_name(gu_pawn(), me) && !strcmp(me, f[3]))
            de_call(c, "Add Bitecoin Notofication", q);
        return;
    }
    if (k == 'e' && n >= 5)
    {
        int w = atoi(f[3]);
        tm.on = 0;
        snprintf(s, 80, "WAVE %d END", w);
        if (!tm_cam())
            tg_say(s);
        tm_watch((float)atof(f[4]));
        return;
    }
}

static void tm_tick(DWORD now)
{
    if (!g_hosting && !g_client)
        return;
    if (now - tm.t < 250)
        return;
    tm.t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    char m[160], nm[40];
    if (g_client)
    {
        tm_mine(now);
        if (tr_step >= 2 && !tm.given && now - tm.dead > 3000 && de_pawn_name(me, nm))
        {
            tm.dead = now;
            snprintf(m, 160, "V|T|r|%s", nm);
            tk_post(m);
        }
        return;
    }
    static DWORD mt;
    if (now - mt > 2000)
    {
        mt = now;
        snprintf(m, 160, "V|T|m|%d|%d", g_trial, tr_rule);
        tk_post(m);
    }
    uint8_t* gm = tr_gm();
    if (!gm || tr_step != 3)
        return;
    int kn = cb_prop(gm, "Wave Num"), ka = cb_prop(gm, "Wave Active");
    if (!kn || !ka)
        return;
    int num = *(int32_t*)(gm + kn), on = gm[ka] != 0;
    if (on)
        tm_mineonly(gm);
    if (on != tm.on)
    {
        tm.on = on;
        if (on && tm.coin >= 0)
        {
            int g = tm_have() - tm.coin;
            if (g > 0 && g <= 400)
            {
                tm_pay(NULL, g);
            }
        }
        char tn[40];
        snprintf(tn, 40, "BP_WaveMode_Round%dTime", num > 0 && num < 11 ? num : 10);
        if (on)
            snprintf(m, 160, "V|T|b|%d|%.1f", num, tm_f(gm, tn));
        else
        {
            snprintf(m, 160, "V|T|e|%d|%.1f", num, tm_f(gm, "BP_WaveMode_DownTime"));
            uint8_t* pl[8];
            int pn = cb_players(me, pl);
            if (pn < 1)
            {
                pl[0] = me;
                pn = 1;
            }
            char mn[40] = "";
            de_pawn_name(me, mn);
            for (int i = 0; i < pn; i++)
            {
                char w[40];
                if (!pl[i] || !de_pawn_name(pl[i], w))
                    continue;
                int s = tm_slot(w), v = tm_reward(s);
                if (strcmp(w, mn))
                {
                    if (v > 0)
                        tm_pay(w, v);
                }
                else
                {
                    tm_fix = v;
                    tm_fixt = now;
                    tm_low = tm.coin >= 0 ? tm.coin : tm_have();
                }
                char z[120];
                snprintf(z, 120, "V|T|p|%s|%d|%d", w, v, s >= 0 ? tm_t[s].kills : 0);
                tk_post(z);
            }
            memset(tm_t, 0, sizeof tm_t);
        }
        tk_post(m);
    }
    {
        int have = tm_have();
        uint8_t* co = tm_coin();
        if (tm_fix >= 0 && have >= 0 && co)
        {
            int up = have - tm_low, late = now - tm_fixt > 5000 || on;
            if (up > 0 || late)
            {
                if (up < 0)
                    up = 0;
                if (up != tm_fix && !(on && up > 0))
                    sh_setc(co, have - up + tm_fix);
                tm_fix = -1;
                tm.coin = tm_have();
            }
            else
            {
                tm_low = have;
                tm.coin = have;
            }
        }
        else if (have >= 0)
        {
            tm.coin = have;
        }
    }
    tm_send(now);
}

static int tr_light(void)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), n = 0;
    char a[80], b[400];
    const char* want = g_trial == 1 ? "_SunsetPink" : "_SunnyCloud";
    for (int i = 0; ch && i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || strncmp(cb_name(*(uint8_t**)(o + 0x10), a), "LevelStreaming", 14))
            continue;
        int k = cb_prop(o, "WorldAsset");
        if (!k || !*(int32_t*)(o + k + 0x10) || *(uint8_t**)(o + 0x20) != actor_world(gu_pawn()))
            continue;
        tr_long(o + k + 0x10, b, 400);
        if (!strstr(b, "_LS") || !strstr(b, want))
            continue;
        uint8_t p[16] = {1};
        int x = de_call(o, "SetShouldBeLoaded", p), y = de_call(o, "SetShouldBeVisible", p);
        n++;
    }
    return n;
}

static uint8_t* tb_gone[256];
static int tb_gn;
static uint8_t* tb_gw;

static void tb_off(uint8_t* o)
{
    if (tb_gw != tr_world)
    {
        tb_gw = tr_world;
        tb_gn = 0;
    }
    uint8_t z[16] = {1};
    de_call(o, "SetActorHiddenInGame", z);
    z[0] = 0;
    de_call(o, "SetActorEnableCollision", z);
    for (int i = 0; i < tb_gn; i++)
        if (tb_gone[i] == o)
            return;
    if (tb_gn < 256)
        tb_gone[tb_gn++] = o;
}

static void tb_again(void)
{
    static DWORD t;
    static int hb;
    DWORD now = GetTickCount();
    if (now - t < 500 || tb_gw != tr_world)
        return;
    t = now;
    int n = 0;
    for (int i = 0; i < tb_gn; i++)
    {
        uint8_t* o = tb_gone[i];
        if (!obj_alive(o) || actor_world(o) != tr_world)
            continue;
        if (!hb)
            hb = ob_byte(o, "bHidden");
        if (hb > 0 && !ob_bool(o, hb))
        {
            tb_off(o);
            n++;
        }
    }
}

static int tb_inside(int hide);
static void tb_cards(void);
static void tb_near(void);
static void tc_do(const char* a);

static void tc_auto(const char* a)
{
    static int to, side, lastw = -1, kills, fast;
    static DWORD t, off, wt;
    if (a)
    {
        fast = a[0] == 'f';
        to = atoi(a + fast);
        off = 0;
        return;
    }
    if (!to || !g_hosting && g_client)
        return;
    DWORD now = GetTickCount();
    if (now - t < 450)
        return;
    t = now;
    uint8_t* gm = tr_gm();
    if (!gm || tr_step != 3)
        return;
    int num = *(int32_t*)(gm + cb_prop(gm, "Wave Num")), on = gm[cb_prop(gm, "Wave Active")];
    if (num != lastw)
    {
        uint8_t* l[8];
        cb_players(gu_pawn(), l);
        lastw = num;
        wt = now;
    }
    if (num >= to && !on)
    {
        to = 0;
        return;
    }
    if (!on)
    {
        if (!off)
            off = now;
        if (now - off > 5000)
        {
            off = now;
            tc_do("s");
        }
        return;
    }
    off = 0;
    if (fast && now - wt > 14000)
    {
        tc_do("q");
        return;
    }
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = cb_players(me, l);
    side++;
    uint8_t* p = me;
    for (int i = 0; i < k; i++)
        if ((side & 1) && l[i] != me)
            p = l[i];
    uint8_t* ff = de_method(gm, "OnFiringWeapon");
    if (ff)
    {
        uint8_t q[128] = {0};
        memcpy(q + 8, &p, 8);
        h_PE(gm, ff, q);
    }
    if (side % 3 == 0)
        return;
    kills++;
    tc_do((side & 1) ? "k1" : "k0");
}

static uint8_t* gx_next(int* i, CxF* f);
static int gx_count(uint8_t* p, const char* cls);
static int wk_put(uint8_t* o, uint8_t* pawn);

static void tb_lights(int off)
{
    int i = 0, n = 0, sh = 0, mv = 0, nia = 0, cas = 0;
    uint8_t* o;
    char a[80], b[80];
    uint8_t* me = gu_pawn();
    float* z = me ? wa_loc(me) : NULL;
    if (!z)
        return;
    while ((o = gx_next(&i, CX("LocalLightComponent", 1))))
    {
        uint8_t* u = *(uint8_t**)(o + 0x20);
        if (!u || actor_world(u) != tr_world && actor_world(u) != actor_world(me))
            continue;
        static int m, vi;
        if (!m)
        {
            m = cb_prop(o, "Mobility");
            vi = cb_prop(o, "Intensity");
        }
        n++;
        int c = wa_bit(o, "CastShadows"), v = wa_bit(o, "bVisible"), af = wa_bit(o, "bAffectsWorld");
        if (o[m] != 2 || !v || !af)
            continue;
        mv++;
        if (!c || wa_bit(o, "CastDynamicShadow") != 1)
            continue;
        sh++;
        uint8_t lp[32] = {0};
        de_call(o, "K2_GetComponentLocation", lp);
        float* q = (float*)lp;
        float d = sqrtf((q[0] - z[0]) * (q[0] - z[0]) + (q[1] - z[1]) * (q[1] - z[1]) + (q[2] - z[2]) * (q[2] - z[2]));
        static int rd;
        if (!rd)
            rd = cb_prop(o, "AttenuationRadius");
        if (sh < 60)
            cb_name(o, a), cb_name(u, b);
        if (off)
        {
            uint8_t p[8] = {0};
            de_call(o, "SetCastShadows", p);
        }
    }
    i = 0;
    while ((o = gx_next(&i, CX("NiagaraComponent", 1))))
        if (wa_bit(o, "bIsActive") == 1)
            nia++;
    i = 0;
    while ((o = gx_next(&i, CX("ParticleSystemComponent", 1))))
        if (wa_bit(o, "bIsActive") == 1)
            cas++;
}

static void tb_doors(void)
{
    int i = 0, n = 0;
    uint8_t* o;
    char a[80], b[80];
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    while ((o = gx_next(&i, CX("Door|LootCache", 2))))
    {
        if (!cb_is(o, "Actor") || actor_world(o) != actor_world(me))
            continue;
        float* z = wa_loc(o);
        if (!z)
            continue;
        static const char* const p[] = {"bIsLocked", "Locked", "bLocked", "IsLocked", "UnlockBypass"};
        char s[120] = "";
        for (int k = 0; k < 5; k++)
        {
            int v = wa_bit(o, p[k]);
            if (v >= 0 && cb_prop(o, p[k]))
                sprintf(s + strlen(s), " %s %d", p[k], v);
        }
        if (n++ < 160)
            cb_name(o, a);
    }
}

static uint8_t* sf_slot(int i);
static uint8_t* sf_item(int i);
static void sf_set(int i, uint8_t* it);

static void tb_skiff(const char* a)
{
    int i = a[1] == '1';
    uint8_t* s = sf_slot(i);
    if (!s)
    {
        return;
    }
    if (a[0] == 'w')
    {
        char b[80] = "-";
        uint8_t* c = sf_item(i);
        if (c)
            cb_name(c, b);
        return;
    }
    if (a[0] == 'z')
    {
        char me2[40] = "", m[80];
        de_pawn_name(gu_pawn(), me2);
        snprintf(m, 80, "V|S|%s|%d|1", me2, i);
        tk_post(m);
        return;
    }
    uint8_t lp[32] = {0};
    de_call(s, "K2_GetActorLocation", lp);
    float* c = (float*)lp;
    float t9[9] = {c[0], c[1], c[2] + 5, 0, 0, 0, 1, 1, 1};
    uint8_t* k = de_load("/Game/Blueprints/Interactables/Weapons/Melee/BP_Melee_FireAxe.BP_Melee_FireAxe_C");
    if (!k)
        k = de_load("/Game/Blueprints/Interactables/Weapons/Melee/BP_Melee_Chainsaw.BP_Melee_Chainsaw_C");
    uint8_t* o = k ? tr_spawn(k, t9, 0) : NULL;
    if (a[0] == 'x' && o)
        sf_set(i, o);
}

static void tb_type(uint8_t* p, char* out, int n)
{
    char a[80] = "-", b[80] = "-", c[80] = "-";
    uint8_t* fc = *(uint8_t**)(p + 8);
    cb_name(fc - 0x18, a);
    if (!strcmp(a, "ArrayProperty"))
    {
        uint8_t* i = *(uint8_t**)(p + 0x78);
        if (i)
        {
            char x[200];
            tb_type(i, x, 200);
            snprintf(out, n, "Array of %s", x);
            return;
        }
    }
    if (!strcmp(a, "MapProperty"))
    {
        char x[200], y[200];
        tb_type(*(uint8_t**)(p + 0x78), x, 200);
        tb_type(*(uint8_t**)(p + 0x80), y, 200);
        snprintf(out, n, "Map %s to %s", x, y);
        return;
    }
    if (!strcmp(a, "StructProperty") || !strcmp(a, "ObjectProperty") || !strcmp(a, "ClassProperty") || !strcmp(a, "SoftClassProperty") ||
        !strcmp(a, "EnumProperty"))
    {
        uint8_t* s = *(uint8_t**)(p + 0x78);
        if (s && !IsBadReadPtr(s, 0x60))
            cb_name(s, b);
        if (!strcmp(a, "StructProperty") && s)
            sprintf(c, "%d", *(int*)(s + 0x58));
    }
    snprintf(out, n, "%s %s %s", a, b, c);
}

static void tb_struct(const char* name)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[80], b[80], x[500];
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o)
            continue;
        cb_name(*(uint8_t**)(o + 0x10), b);
        if (strcmp(b, "ScriptStruct") && strcmp(b, "Class") && strcmp(b, "Function"))
            continue;
        if (strcmp(cb_name(o, a), name))
            continue;
        for (uint8_t* p = *(uint8_t**)(o + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        {
            tb_type(p, x, 500);
            cb_name(p + 0x10, a);
        }
        return;
    }
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o)
            continue;
        cb_name(*(uint8_t**)(o + 0x10), b);
        if (strcmp(b, "ScriptStruct") && strcmp(b, "Class"))
            continue;
        for (uint8_t* p = *(uint8_t**)(o + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!strcmp(cb_name(p + 0x10, a), name))
            {
                tb_type(p, x, 500);
            }
    }
}

static void tb_boat(const char* a)
{
    uint8_t* me = gu_pawn();
    uint8_t* b[8];
    int n = me ? sk_find(actor_world(me), wa_loc(me), b, 8) : 0;
    HiTf s;
    if (!n || !hi_tf(b[0], "K2_GetComponentToWorld", &s))
    {
        return;
    }
    float l[3] = {0, 110, 105}, v[3];
    hi_turn(s.q, l, 0, v);
    int r = wa_put(me, s.p[0] + v[0], s.p[1] + v[1], s.p[2] + v[2]);
    float w[3] = {0, -40, 70}, u[3];
    hi_turn(s.q, w, 0, u);
    float yaw = atan2f(u[1] - v[1], u[0] - v[0]) * 57.29578f;
    uint8_t p[64] = {0};
    float cr[3] = {-40, yaw, 0};
    memcpy(p, cr, 12);
    de_call(gu_pc(), "SetControlRotation", p);
    uint8_t* c = a[0] ? de_load(a) : NULL;
    if (c)
    {
        float t9[9] = {s.p[0] + u[0], s.p[1] + u[1], s.p[2] + u[2], 0, 30, 90, 1, 1, 1};
        tr_spawn(c, t9, 0);
    };
}

static void tb_grid(void)
{
    uint8_t* me = gu_pawn();
    uint8_t* b[8];
    int n = me ? sk_find(actor_world(me), wa_loc(me), b, 8) : 0;
    HiTf s;
    if (!n || !hi_tf(b[0], "K2_GetComponentToWorld", &s))
        return;
    for (int y = -180; y <= 180; y += 15)
    {
        char m[400];
        int c = 0;
        for (int x = -120; x <= 120; x += 15)
        {
            float u[3] = {x, y, 170}, v[3] = {x, y, -60}, a[3], e[3];
            hi_turn(s.q, u, 0, a);
            hi_turn(s.q, v, 0, e);
            for (int i = 0; i < 3; i++)
            {
                a[i] += s.p[i];
                e[i] += s.p[i];
            }
            float d = rm_ahead(a, e);
            c += snprintf(m + c, 400 - c, "%4.0f", d > 300 ? -99.f : 170 - d);
        };
    }
    for (int y = -40; y <= 60; y += 20)
    {
        char m[500];
        int c = 0;
        for (int x = -80; x <= 80; x += 3)
        {
            if (x > -40 && x < 25)
                continue;
            float u[3] = {x, y, 170}, v[3] = {x, y, -60}, a[3], e[3];
            hi_turn(s.q, u, 0, a);
            hi_turn(s.q, v, 0, e);
            for (int i = 0; i < 3; i++)
            {
                a[i] += s.p[i];
                e[i] += s.p[i];
            }
            float d = rm_ahead(a, e);
            c += snprintf(m + c, 500 - c, "%d:%.0f ", x, d > 300 ? -99.f : 170 - d);
        };
    }
    uint8_t* o = de_object("SlotMesh_GEN_VARIABLE");
    uint8_t* k = o ? de_member(o, "StaticMesh") : NULL;
    char q[200] = "-", w[80] = "-";
    if (k)
    {
        gr_name(*(uint8_t**)(k + 0x20), q, 200);
    };
}

static void tb_types(void)
{
    int i = 0;
    uint8_t* o;
    char n[80];
    while ((o = gx_next(&i, CX("Class", 0))))
    {
        cb_name(o, n);
        if (strncmp(n, "BP_Melee", 8))
            continue;
        uint8_t* d = *(uint8_t**)(o + 0x118);
        int a = d && !IsBadReadPtr(d, 0x100) ? cb_prop(d, "TWDInventoryData") : 0;
    }
    static const char* const w[] = {"Melee/BP_Melee_FireAxe",
                                    "Melee/BP_Melee_ShortAxe",
                                    "Melee/BP_Melee_Chainsaw",
                                    "Melee/BP_Melee_CrowBar",
                                    "Melee/BP_Melee_KitchenKnife",
                                    "Melee/BP_WoodPlank_A_1",
                                    "Melee/BP_Melee_LeeFireAxe",
                                    "M416/BP_M416",
                                    "BoltActionRifle/BP_BoltActionRifle",
                                    "DoubleBarrelShotgun/BP_DoubleBarrelShotgun",
                                    "45Revolver/BP_45Revolver"};
    uint8_t* me = gu_pawn();
    float* z = me ? wa_loc(me) : NULL;
    for (int k = 0; z && k < 11; k++)
    {
        char q[260];
        const char* s = strrchr(w[k], '/') + 1;
        snprintf(q, 260, "/Game/Blueprints/Interactables/Weapons/%s.%s_C", w[k], s);
        uint8_t* c = de_load(q);
        float t9[9] = {z[0] + 300, z[1] + k * 60, z[2] + 60, 0, 0, 0, 1, 1, 1};
        uint8_t* x = c ? tr_spawn(c, t9, 0) : NULL;
        int a = x ? cb_prop(x, "TWDInventoryData") : 0;
        if (x)
        {
            uint8_t p[16] = {0};
            de_call(x, "K2_DestroyActor", p);
        }
    }
}

static void tc_do(const char* a)
{
    if (a[0] == 'w' && (a[1] > '1' || a[2]))
    {
        tc_auto(a + 1);
        return;
    }
    if (a[0] == 'd')
    {
        uint8_t* me = gu_pawn();
        uint8_t* l[8];
        int k = cb_players(me, l);
        uint8_t* p = me;
        for (int i = 0; i < k; i++)
            if (a[1] == '1' && l[i] != me)
                p = l[i];
        uint8_t* g = de_object("Default__GameplayStatics");
        uint8_t* f = de_method(g, "ApplyDamage");
        uint8_t* ty = de_load("/Game/Blueprints/Player/DamageTypes/BP_Bullet_DamageType.BP_Bullet_DamageType_C");
        uint8_t q[128] = {0};
        float d = 9999;
        if (!f || !p)
            return;
        memcpy(q + ob_at(f, "DamagedActor"), &p, 8);
        memcpy(q + ob_at(f, "BaseDamage"), &d, 4);
        memcpy(q + ob_at(f, "DamageTypeClass"), &ty, 8);
        o_PE(g, f, q);
        return;
    }
    if (a[0] == 'n')
    {
        uint8_t* gm = tr_gm();
        if (gm)
            *(int32_t*)(gm + cb_prop(gm, "Wave Num")) = atoi(a + 1);
        return;
    }
    if (a[0] == 'q')
    {
        uint8_t* gm = tr_gm();
        uint8_t z[16] = {0};
        if (gm)
            de_call(gm, "CE_DebugSkipWave", z);
        return;
    }
    if (a[0] == 'g')
    {
        uint8_t* me = gu_pawn();
        uint8_t* c = de_load(a + 1);
        float* z = me ? wa_loc(me) : NULL;
        if (!c || !z)
        {
            return;
        }
        int k = 0;
        for (int i = 0; i < 5; i++)
        {
            float t9[9] = {z[0] + 30, z[1], z[2] + 40, 0, 0, 0, 1, 1, 1};
            uint8_t* o = tr_spawn(c, t9, 0);
            if (o && wk_put(o, me))
                k++;
        };
        return;
    }
    if (a[0] == 'p')
    {
        uint8_t* me = gu_pawn();
        uint8_t* c = de_load(a + 1);
        float* z = me ? wa_loc(me) : NULL;
        float r[4] = {0};
        if (!c || !z)
        {
            return;
        }
        de_call(me, "GetControlRotation", r);
        float y = r[1] * .0174533f, t9[9] = {z[0] + cosf(y) * 90, z[1] + sinf(y) * 90, z[2] + 60, 0, r[1], 0, 1, 1, 1};
        uint8_t* o = tr_spawn(c, t9, 0);
        return;
    }
    if (a[0] == 'r')
    {
        uint8_t* l[8];
        int k = cb_players(gu_pawn(), l);
        static TvItem c[120];
        for (int i = 0; i < k; i++)
        {
            char nm[40] = "";
            de_pawn_name(l[i], nm);
            int h = tv_list(l[i], c, 120);
        }
        return;
    }
    if (a[0] == 'j')
    {
        tb_cards();
        return;
    }
    if (a[0] == 'l')
    {
        tb_near();
        return;
    }
    if (a[0] == 'u')
    {
        tb_doors();
        return;
    }
    if (a[0] == 'S')
    {
        tb_struct(a + 1);
        return;
    }
    if (a[0] == 'K' && a[1] == 't')
    {
        tb_types();
        return;
    }
    if (a[0] == 'Q')
    {
        uint8_t* me = gu_pawn();
        int i = 0;
        uint8_t* o;
        char n[80];
        while (me && (o = gx_next(&i, CX("SDIHeldActor", 1))))
            if (cb_held_by(o) == me && !hi_skip(cb_name(*(uint8_t**)(o + 0x10), n)))
            {
                uint8_t z[16] = {0};
                de_call(o, "Drop", z);
            }
        return;
    }
    if (a[0] == 'B')
    {
        tb_boat(a + 1);
        return;
    }
    if (a[0] == 'G' && a[1] == 'r')
    {
        tb_grid();
        return;
    }
    if (a[0] == 'x' || a[0] == 'y' || a[0] == 'z' || a[0] == 'w' && a[1] < '2' && !a[2])
    {
        tb_skiff(a);
        return;
    }
    if (a[0] == 'o')
    {
        tb_lights(a[1] == '1');
        return;
    }
    if (a[0] == 'i')
    {
        return;
    }
    if (a[0] == 'v')
    {
        g_me.arms = a[1] == '1';
        return;
    }
    if (a[0] == '$')
    {
        tm_add(atoi(a + 1));
        return;
    }
    char n[80];
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    if (a[0] == 'k')
    {
        uint8_t* me = gu_pawn();
        uint8_t* l[8];
        int k = cb_players(me, l), w = atoi(a + 1);
        uint8_t* g = de_object("Default__GameplayStatics");
        uint8_t* f = de_method(g, "ApplyDamage");
        uint8_t* p = me;
        for (int i = 0; i < k; i++)
            if (w && l[i] != me)
                p = l[i];
        for (int i = 0; f && i < g_skn[SK_WALKER]; i++)
        {
            uint8_t* o = g_sk[SK_WALKER][i];
            if (!obj_alive(o) || actor_world(o) != actor_world(me))
                continue;
            float h = vt_f(o, "GetHealthValue");
            if (tg_dead(o))
                continue;
            uint8_t* gm = tr_gm();
            uint8_t* df = gm ? de_method(gm, "OnCharacterDeath") : NULL;
            uint8_t q[128] = {0};
            float d = 1;
            uint8_t* ty = de_load("/Game/Blueprints/Player/DamageTypes/BP_Bullet_DamageType.BP_Bullet_DamageType_C");
            (void)g;
            (void)h;
            if (!df)
                return;
            memcpy(q, &o, 8);
            memcpy(q + 8, &d, 4);
            memcpy(q + 16, &ty, 8);
            memcpy(q + 24, &p, 8);
            memset(q, 0, 128);
            memcpy(q + ob_at(df, "Character"), &o, 8);
            memcpy(q + ob_at(df, "DamageTypeClass"), &ty, 8);
            memcpy(q + ob_at(df, "DamageCauser"), &p, 8);
            h_PE(gm, df, q);
            uint8_t z[16] = {0};
            de_call(o, "K2_DestroyActor", z);
            return;
        };
        return;
    }
    if (a[0] == 'f')
    {
        uint8_t* me = gu_pawn();
        for (int i = 0; i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !cb_is(o, "SDIWeaponFirearm") || actor_world(o) != actor_world(me) || cb_held_by(o) != me)
                continue;
            static const char* fn[] = {"WeaponFireSingleShot", "WeaponStartFire", "FireWeapon", "OnFire"};
            uint8_t z[128] = {0};
            int r[4];
            for (int j = 0; j < 4; j++)
                r[j] = de_method(o, fn[j]) != NULL;
            int d = 0;
            for (int j = 0; j < 4 && !d; j++)
                if (r[j])
                {
                    d = de_call(o, fn[j], z);
                    cb_name(o, n);
                }
            if (!d)
                cb_name(o, n);
            return;
        };
        return;
    }
    if (a[0] == 'e' || a[0] == 's')
    {
        uint8_t* gm = tr_gm();
        uint8_t z[64] = {0};
        if (gm)
            de_call(gm, a[0] == 'e' ? "CE_StopWave" : "Wave Early Start", z);
        return;
    }
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* r = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!r || !obj_live(r) || !cb_is(r, "BP_Recipe_C") || actor_world(r) != actor_world(gu_pawn()))
            continue;
        uint8_t* c = de_member(r, "RecipeType");
        if (!c || !strstr(cb_name(c, n), a + 1))
            continue;
        uint8_t p[64] = {0};
        int co = cb_prop(r, "Cost"), had = tm_have();
        de_call(r, "CanBuildRecipe", p);
        uint8_t* wb = de_member(r, "WeaponToBuild");
        char m[80] = "-";
        if (wb)
            cb_name(wb, m);
        if (a[0] == 'b')
        {
            memset(p, 0, 64);
            de_call(r, "SpawnGhostWeapon", p);
            memset(p, 0, 64);
            int b = de_call(r, "BuildWeapon", p);
        }
        return;
    }
}

static uint8_t *by_c, *by_p;

static void by_pre(uint8_t* o)
{
    uint8_t p[16] = {0};
    memcpy(p, &by_c, 8);
    de_call(o, "SetOwner", p);
    int k = cb_prop(o, "OwnerChar");
    if (k)
        *(uint8_t**)(o + k) = by_p;
}

static void by_tick(void)
{
    static DWORD t, from;
    static uint8_t* w;
    DWORD now = GetTickCount();
    if (now - t < 1500 || !g_hosting || !g_trial || tr_step < 2)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    if (actor_world(me) != w)
    {
        w = actor_world(me);
        from = now;
    }
    if (now - from < 5000)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    uint8_t* c = de_load("/Game/TWDMP/BP_MPPlayerSync.BP_MPPlayerSync_C");
    if (!c)
        return;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    static uint8_t* have[32];
    int hn = 0, k = 0;
    for (int i = cx_at(CX("BP_MPPlayerSync_C", 0), 0); i < nn && hn < 32; i = cx_at(CX("BP_MPPlayerSync_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && *(uint8_t**)(o + 0x10) == c && obj_live(o) && actor_world(o) == w)
            have[hn++] = o;
    }
    if (hn)
        k = cb_prop(have[0], "OwnerChar");
    for (int i = 0; i < n; i++)
    {
        if (!l[i])
            continue;
        int ok = 0;
        for (int j = 0; j < hn; j++)
            if (*(uint8_t**)(have[j] + k) == l[i])
                ok = 1;
        if (ok)
            continue;
        by_p = l[i];
        by_c = de_member(l[i], "Controller");
        if (!by_c)
            continue;
        float* z = wa_loc(l[i]);
        float s[9] = {z ? z[0] : 0, z ? z[1] : 0, z ? z[2] : 0, 0, 0, 0, 1, 1, 1};
        tr_pre = by_pre;
        uint8_t* o = tr_spawn(c, s, 0);
        tr_pre = NULL;
        char m[40] = "";
        de_pawn_name(l[i], m);
        int ok2 = o ? cb_prop(o, "OwnerChar") : 0;
    }
}

static struct
{
    DWORD at;
    int step;
    char a[3][80];
} te;

static void tr_endtext(const char* grade, int pts)
{
    snprintf(te.a[0], 80, "YOU SURVIVED ALL 20 WAVES!");
    snprintf(te.a[1], 80, "Grade %s, %d points.", grade[0] ? grade : "-", pts);
    snprintf(te.a[2], 80, "Open the pause menu to play again or leave.");
    te.at = GetTickCount() + 3500;
    te.step = 0;
}

static void tr_endtick(DWORD now)
{
    static uint8_t* told;
    if (te.at && (int)(now - te.at) >= 0)
    {
        tg_say(te.a[te.step++]);
        te.at = te.step < 3 ? now + 6500 : 0;
    }
    if (g_client || tr_step != 3)
        return;
    uint8_t* gm = tr_gm();
    if (!gm || told == gm)
        return;
    int ks = cb_prop(gm, "Show Summary"), kn = cb_prop(gm, "Wave Num"), kp = cb_prop(gm, "Total Points"), kg = cb_prop(gm, "Final Grade");
    if (!ks || !kn || !gm[ks] || *(int32_t*)(gm + kn) < 20)
        return;
    told = gm;
    char g[24] = "";
    if (kg)
        sc_string(gm + kg, g, sizeof g);
    int pts = kp ? *(int32_t*)(gm + kp) : 0;
    tr_endtext(g, pts);
    if (g_hosting)
    {
        char m[120];
        snprintf(m, 120, "V|T|f|%s|%d", g, pts);
        tk_post(m);
    }
}

static void tr_early(void)
{
    static uint8_t* g;
    static int was;
    uint8_t* gm = tr_gm();
    if (!gm)
        return;
    int ka = cb_prop(gm, "Wave Active"), kt = cb_prop(gm, "Down Time Timer");
    if (!ka || !kt)
        return;
    int on = gm[ka];
    if (g != gm)
    {
        g = gm;
        was = on;
        return;
    }
    if (on == was)
        return;
    was = on;
    if (!on)
        return;
    uint8_t* s = de_object("Default__KismetSystemLibrary");
    uint8_t* f = s ? de_method(s, "K2_ClearTimerHandle") : NULL;
    if (!f)
        return;
    uint8_t p[64] = {0};
    memcpy(p, &gm, 8);
    memcpy(p + 8, gm + kt, 8);
    o_PE(s, f, p);
}

static void tr_back(uint8_t* me)
{
    static int dead;
    static DWORD at;
    static uint8_t* w;
    if (w != tr_world)
    {
        w = tr_world;
        dead = 0;
        at = 0;
    }
    if (g_hosting || g_client || tr_step != 3)
        return;
    if (tg_dead(me))
    {
        dead = 1;
        at = 0;
        return;
    }
    if (!dead)
        return;
    DWORD now = GetTickCount();
    if (!at)
    {
        at = now + 700;
        return;
    }
    if ((int)(now - at) < 0)
        return;
    dead = 0;
    at = 0;
    const float* s = tr_m[g_trial].s;
    float* z = wa_loc(me);
    if (!z || (z[0] - s[0]) * (z[0] - s[0]) + (z[1] - s[1]) * (z[1] - s[1]) < 90000)
        return;
    int r = wa_put(me, s[0], s[1], s[2]);
    uint8_t q[32] = {0};
    ((float*)q)[1] = s[3];
    uint8_t* pc = gu_pc();
    if (pc)
        de_call(pc, "SetControlRotation", q);
}

static void (*o_Trip)(uint8_t*, uint64_t);
static DWORD gs_away;

static void h_Trip(uint8_t* gi, uint64_t name)
{
    if (g_client && g_trial && !g_solo && cb_names)
    {
        char n[200];
        tr_long((uint8_t*)&name, n, 200);
        if (n[0] && !strstr(n, "Startup") && !strstr(n, "FrontEnd"))
        {
            plog("Only the host can change the map");
            tg_say("Only the host can change the map.");
            return;
        }
    }
    gs_away = GetTickCount() | 1;
    o_Trip(gi, name);
}

static void tr_trip(void)
{
    static const uint8_t b[16] = {0x40, 0x55, 0x53, 0x56, 0x48, 0x8D, 0x6C, 0x24, 0xB9, 0x48, 0x81, 0xEC, 0xF0, 0x00, 0x00, 0x00};
    hook_fn("MapChange", 0x2020940, b, 16, (void*)h_Trip, (void**)&o_Trip);
}

static uint8_t* tr_sub(uint8_t* o, const char* st, const char* n, int* mask)
{
    char a[80];
    for (uint8_t* c = *(uint8_t**)(o + 0x10); c; c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        {
            if (strcmp(cb_name(p + 0x10, a), st))
                continue;
            uint8_t* s = *(uint8_t**)(p + 0x78);
            for (uint8_t* q = CB_BAD(s) ? NULL : *(uint8_t**)(s + 0x50); !CB_BAD(q); q = *(uint8_t**)(q + 0x20))
                if (!strcmp(cb_name(q + 0x10, a), n))
                {
                    if (mask)
                    {
                        *mask = q[0x7A];
                        return o + *(int32_t*)(p + 0x4C) + *(int32_t*)(q + 0x4C) + q[0x79];
                    }
                    return o + *(int32_t*)(p + 0x4C) + *(int32_t*)(q + 0x4C);
                }
            return NULL;
        }
    return NULL;
}

static void tr_glare(uint8_t* me, int dead)
{
    static uint8_t *cam, *v[2], *b[2];
    static int m[2], on, was[2];
    static float old[2];
    static DWORD t;
    DWORD now = GetTickCount();
    if (dead)
        t = now;
    int want = dead || now - t < 1500;
    uint8_t* c = de_member(me, "CameraComponent");
    if (!c || !obj_alive(c))
    {
        on = 0;
        cam = NULL;
        return;
    }
    if (c != cam)
    {
        cam = c;
        on = 0;
        static const char* const n[2] = {"AutoExposureSpeedUp", "AutoExposureSpeedDown"};
        for (int i = 0; i < 2; i++)
        {
            char w[60];
            snprintf(w, 60, "bOverride_%s", n[i]);
            v[i] = tr_sub(c, "PostProcessSettings", n[i], NULL);
            b[i] = tr_sub(c, "PostProcessSettings", w, &m[i]);
        };
    }
    if (!v[0] || !v[1] || !b[0] || !b[1] || want == on || !t)
        return;
    on = want;
    for (int i = 0; i < 2; i++)
    {
        if (want)
        {
            old[i] = *(float*)v[i];
            was[i] = (*b[i] & m[i]) != 0;
            *(float*)v[i] = 0;
            *b[i] |= (uint8_t)m[i];
        }
        else
        {
            *(float*)v[i] = old[i];
            if (!was[i])
                *b[i] &= (uint8_t)~m[i];
        }
    }
}

static int gs_over, gs_pick;
static int gs_on(void);
static void gs_menu(uint8_t* d, int dead);
static void gs_maps(uint8_t* w);
static void gs_open(void);
static void gs_tick(void);
static void gs_hear(char** f, int n);

static void tr_page(uint8_t* me)
{
    static DWORD t, s;
    static uint8_t* pg[4];
    static int n;
    DWORD now = GetTickCount();
    if (now - t < 60 || g_solo || (!g_client && !g_hosting))
        return;
    t = now;
    int dead = tg_dead(me) || gs_over;
    tr_glare(me, dead);
    gs_open();
    if (!g_client && !dead)
        return;
    if (now - s > (dead ? 100u : 700u))
    {
        s = now;
        n = 0;
        int i = 0;
        uint8_t* o;
        char a[80];
        while (n < 4 && (o = gx_next(&i, CX("WBP_PauseMenu_C", 0))))
            if (obj_alive(o) && strncmp(cb_name(o, a), "Default__", 9))
                pg[n++] = o;
    }
    int open = 0;
    for (int i = 0; i < n; i++)
    {
        uint8_t* o = pg[i];
        if (!obj_alive(o))
            continue;
        uint8_t *sw = de_member(o, "WidgetSwitcher_Root"), *w = de_member(o, "WBP_WaveMode"), *d = de_member(o, "WBP_DeathMenu"),
                *b = de_member(o, "BTNMapSelect");
        uint8_t q[32] = {0};
        if (g_client && b && obj_alive(b))
        {
            static int vo;
            if (!vo)
                vo = cb_prop(b, "Visibility");
            if (vo && b[vo] == 0)
            {
                q[0] = 1;
                de_call(b, "SetVisibility", q);
                memset(q, 0, 32);
            }
        }
        if (!sw || !w || !obj_alive(sw))
            continue;
        if (d && obj_alive(d))
            gs_menu(d, dead);
        if (!de_call(sw, "GetActiveWidget", q))
            continue;
        uint8_t* act = *(uint8_t**)q;
        if (gs_over && !g_client && gs_pick)
        {
            if (gs_pick == 1)
            {
                uint8_t z[32] = {0};
                memcpy(z, &w, 8);
                de_call(sw, "SetActiveWidget", z);
                uint8_t *in2 = de_member(w, "WaveModeSwitcher"), *mp = de_member(w, "HBOX_MapSelect");
                if (in2 && mp && obj_alive(in2))
                {
                    memset(z, 0, 32);
                    memcpy(z, &mp, 8);
                    de_call(in2, "SetActiveWidget", z);
                }
                open = 1;
                gs_maps(w);
                continue;
            }
            if (act == w)
            {
                open = 1;
                continue;
            }
        }
        if (gs_over ? act == d : act != w)
            continue;
        uint8_t* to = dead ? d : NULL;
        if (to && obj_alive(to))
        {
            memset(q, 0, 32);
            memcpy(q, &to, 8);
            de_call(sw, "SetActiveWidget", q);
            uint8_t* in = de_member(to, "WidgetSwitcher_Root");
            memset(q, 0, 32);
            if (in && obj_alive(in))
                de_call(in, "SetActiveWidgetIndex", q);
            de_menu(to);
        }
        else
        {
            memset(q, 0, 32);
            de_call(sw, "SetActiveWidgetIndex", q);
        }
    }
    if (gs_pick)
        gs_pick = open ? 2 : 0;
}

static void trial_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 50)
        return;
    t = now;
    cb_find_once();
    if (!cb_names)
        return;
    if (!g_trial)
    {
        tb_back();
        static DWORD mt;
        if (now - mt > 700)
        {
            mt = now;
            tr_menu();
        }
        return;
    }
    tr_map0(0);
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    tr_page(me);
    gs_tick();
    if (w != tr_world)
    {
        tr_world = w;
        tr_t0 = now;
        tr_step = 0;
        tr_i = 0;
        tr_an = 0;
        tr_gone = 0;
        tm_want = -1;
        memset(tr_in, 0, sizeof tr_in);
        memset(&tm, 0, sizeof tm);
        memset(tv_b, 0, sizeof tv_b);
        tm.coin = -1;
        return;
    }
    if (g_trial > 2 || now - tr_t0 < 300)
        return;
    {
        static uint8_t* lw;
        if (lw != w)
        {
            lw = w;
            tr_light();
        }
    }
    if (tr_step == 0 && g_client && tb_w != w)
    {
        char mn[80];
        if (!strstr(cb_name(w, mn), "Map_Master"))
            return;
        tb_w = w;
        tr_rules(tr_rule);
    }
    tb_tick();
    tb_again();
    if (tr_step == 0)
    {
        if (!g_client && !tr_gm())
        {
            if (now - tr_t0 > 8000)
            {
                tr_step = 99;
            }
            return;
        }
        const float* s = tr_m[g_trial].s;
        int r = wa_put(me, s[0] + (g_client ? 90 + rand() % 60 : 0), s[1] + (g_client ? rand() % 160 - 80 : 0), s[2]);
        uint8_t q[32] = {0};
        ((float*)q)[1] = s[3];
        uint8_t* pc = gu_pc();
        if (pc)
            de_call(pc, "SetControlRotation", q);
        if (!g_client)
            tr_old();
        tr_step = 1;
        return;
    }
    if (!g_client)
    {
        tr_state();
        if (tr_step == 3)
            tr_early();
        tr_back(me);
        if (!tr_gone && tr_step == 3)
        {
            uint8_t* gm = tr_gm();
            int kn = gm ? cb_prop(gm, "Wave Num") : 0, ka = gm ? cb_prop(gm, "Wave Active") : 0;
            if (kn && ka && (*(int32_t*)(gm + kn) > 0 || gm[ka]))
            {
                tr_gone = 1;
            }
        }
        if (!tr_gone || now - tr_t0 < 9000)
            tr_purge(!tr_gone);
        else
            tr_purge(0);
    }
    if (tr_step == 1)
    {
        for (int k = 0; k < 3 && tr_i < tr_m[g_trial].an; k++)
            tr_one(&tr_m[g_trial].a[tr_i++]);
        if (tr_i >= tr_m[g_trial].an)
        {
            tr_step = 2;
        }
        return;
    }
    by_tick();
    tm_tick(now);
    tr_endtick(now);
    if (g_client)
        return;
    {
        static DWORD bt;
        if (tr_step == 3 && now - bt > 100)
        {
            bt = now;
            tm_bells();
        }
    }
    tv_tick(now);
    if (tr_step == 2)
    {
        tr_i = 0;
        tr_lists();
        tr_manager();
        tr_recipes();
        tr_step = 5;
        return;
    }
    if (tr_step == 5)
    {
        static int ok;
        if (!tr_i)
            ok = 0;
        int all = g_trial == 1 ? sizeof tr_w_mafia / 12 : sizeof tr_w_mvp / 12;
        ok += tr_walkers(tr_i, 16);
        tr_i += 16;
        if (tr_i >= all)
        {
            tr_step = 3;
        }
        return;
    }
    if (tr_step == 3 && !tr_gone && now - tr_t0 > 9000)
    {
        uint8_t* l[8];
        int k = cb_players(me, l);
        if (k < 1)
        {
            l[0] = me;
            k = 1;
        }
        for (int i = 0; i < k; i++)
        {
            float* z = wa_loc(l[i]);
            if (!z || (fabsf(z[0] - tr_m[g_trial].cx) < tr_m[g_trial].ex + 40 && fabsf(z[1] - tr_m[g_trial].cy) < tr_m[g_trial].ey + 40))
            {
                if (z)
                    tr_in[i] = l[i];
                continue;
            }
            if (tr_in[i] != l[i])
                continue;
            tr_gone = 1;
            uint8_t* gm = tr_gm();
            uint8_t p[16] = {0};
            if (gm)
                de_call(gm, "Wave Early Start", p);
            break;
        }
    }
}

static void tr_day(void)
{
    uint8_t* gi = de_alive_of("TWDGameInstance");
    uint64_t r[4] = {0};
    if (!gi || !de_call(gi, "GetGameProgression", r) || !r[0])
    {
        return;
    }
    uint8_t* gp = (uint8_t*)r[0];
    r[0] = 0;
    if (!de_call(gp, "GetMapManager", r) || !r[0])
        return;
    uint8_t t[16] = {1};
    de_call((uint8_t*)r[0], "SetTimeOfDay", t);
}

static void tr_rules(int rule)
{
    tr_rule = rule;
    uint8_t* gi = de_alive_of("TWDGameInstance");
    uint64_t r[4] = {0};
    if (!gi || !de_call(gi, "GetGameProgression", r) || !r[0])
    {
        return;
    }
    uint8_t* gp = (uint8_t*)r[0];
    uint8_t z[16] = {0};
    int c = de_call(gp, "ClearProgressionData", z);
    uint8_t p[16] = {0};
    *(int32_t*)p = rule;
    {
        uint8_t mq[16] = {1};
        de_call(gp, "SetProgressionMode", mq);
    }
    de_call(gp, "SetWaveModeRulesIndex", p);
}

static struct
{
    uint8_t* d;
    uint8_t was[0x100];
    int at[8], sz[8], n;
} tb_c[64];

static int tb_n;

static struct
{
    uint8_t g[16];
    int n;
} tb_p[64];

static uint8_t tb_cg[16];

static int tb_price(const uint8_t* g, uint8_t* coin)
{
    for (int i = 0; i < tb_n; i++)
        if (!memcmp(tb_p[i].g, g, 16))
        {
            memcpy(coin, tb_cg, 16);
            return tb_p[i].n;
        }
    return 0;
}

static void tb_keep(int i, int at, int sz)
{
    if (at <= 0 || tb_c[i].n >= 8)
        return;
    int o = 0;
    for (int k = 0; k < tb_c[i].n; k++)
        o += tb_c[i].sz[k];
    if (o + sz > 0x100)
        return;
    memcpy(tb_c[i].was + o, tb_c[i].d + at, (size_t)sz);
    tb_c[i].at[tb_c[i].n] = at;
    tb_c[i].sz[tb_c[i].n++] = sz;
}

static void tb_back(void)
{
    if (!tb_n)
        return;
    for (int i = 0; i < tb_n; i++)
    {
        int o = 0;
        for (int k = 0; k < tb_c[i].n; k++)
        {
            memcpy(tb_c[i].d + tb_c[i].at[k], tb_c[i].was + o, (size_t)tb_c[i].sz[k]);
            o += tb_c[i].sz[k];
        }
    }
    {
        uint8_t* pr = sl_prog();
        uint8_t mq[16] = {0};
        if (pr)
            de_call(pr, "SetProgressionMode", mq);
    };
    tb_n = 0;
    tb_st = 0;
}

static void tb_hold(uint8_t* o)
{
    if (!o)
        return;
    int32_t ix = *(int32_t*)(o + 0xC);
    uint8_t* it = (*(uint8_t***)(g_base + 0x69D5090))[ix >> 16] + (size_t)(ix & 0xFFFF) * 0x18;
    InterlockedOr((volatile LONG*)(it + 8), 1 << 30);
}

static uint8_t* tb_cdo(uint8_t* c)
{
    return c && obj_live(c) ? *(uint8_t**)(c + 0x118) : NULL;
}

static int tb_coins(uint8_t* c, int price)
{
    static uint8_t coin[16];
    static int got;
    if (!got)
    {
        uint8_t* k = tb_cdo(de_load("/Game/Blueprints/Recipes/Shiv2Recipe_WaveMode.Shiv2Recipe_WaveMode_C"));
        int a = k ? cb_prop(k, "InputInfo") : 0;
        uint8_t* v = a ? *(uint8_t**)(k + a) : NULL;
        if (!v || *(int32_t*)(k + a + 8) != 1)
        {
            return 0;
        }
        memcpy(coin, v, 16);
        got = 1;
    }
    uint8_t* d = tb_cdo(c);
    int a = d ? cb_prop(d, "InputInfo") : 0;
    if (!a || tb_n >= 64)
        return 0;
    for (int i = 0; i < tb_n; i++)
        if (tb_c[i].d == d)
            return tb_p[i].n;
    uint8_t* v = *(uint8_t**)(d + a);
    int n = *(int32_t*)(d + a + 8), sum = 0;
    if (n < 0 || n > 16 || (n && !v))
        return 0;
    if (n == 1 && !memcmp(v, coin, 16))
        return *(int32_t*)(v + 16);
    for (int i = 0; i < n; i++)
        sum += *(int32_t*)(v + i * 0x14 + 16);
    if (price <= 0)
    {
        price = (int)(sum * 4.2f / 5.f + .5f) * 5;
        char cn[80];
        if (price < 90 && strstr(cb_name(c, cn), "Armor"))
            price = 90;
        if (price < 15)
            price = 15;
        if (price > 350)
            price = 350;
    }
    memset(&tb_c[tb_n], 0, sizeof tb_c[0]);
    tb_hold(c);
    tb_hold(d);
    tb_c[tb_n].d = d;
    int ex = cb_prop(d, "ExportData");
    memset(&tb_p[tb_n], 0, sizeof tb_p[0]);
    if (ex)
    {
        memcpy(tb_p[tb_n].g, d + ex, 16);
        tb_p[tb_n].n = price;
        memcpy(tb_cg, coin, 16);
    }
    tb_n++;
    return price;
}

#define TB_CARD "/Game/Blueprints/Recipes/NationalGuardKnifeRecipe.NationalGuardKnifeRecipe_C"

static void tb_knife(uint8_t* o)
{
    uint8_t* c = de_load(TB_CARD);
    uint8_t* d = tb_cdo(c);
    if (!d || !ck_ok)
    {
        return;
    }
    int price = tb_coins(c, 120), i = tb_n - 1;
    if (!price || tb_c[i].d != d)
        return;
    int ou = cb_prop(d, "OutputInfo"), nm = cb_prop(d, "RecipeName"), ds = cb_prop(d, "RecipeUIDescription"),
        im = cb_prop(d, "RecipeUIImage");
    if (!ou || !nm || !ds || !im)
        return;
    tb_keep(i, ou, 16);
    tb_keep(i, nm, 24);
    tb_keep(i, ds, 24);
    tb_keep(i, im, 8);
    uint8_t* m = (uint8_t*)ck_malloc(0x14);
    if (!m)
        return;
    memcpy(m, ck_out, 16);
    *(int32_t*)(m + 16) = 1;
    *(uint8_t**)(d + ou) = m;
    *(int32_t*)(d + ou + 8) = 1;
    *(int32_t*)(d + ou + 12) = 1;
    ck_text(d + nm, sn_now + 40);
    ck_text(d + ds, sn_now + 64);
    memcpy(d + im, sn_now + 88, 8);
    uint64_t n = gu_name(TB_CARD);
    uint8_t p[0x28];
    int32_t id = -1;
    ck_soft(p, n);
    ((void* (*)(void*, int32_t*, void*))(g_base + 0x2009FF0))(o + 0x68, &id, p);
}

static void tb_table(uint8_t* o)
{
    char k[64], a[220];
    up_key(o, k);
    int two = !strcmp(k, "BP_CH2ProgressStation_02_C");
    if (!two && strcmp(k, "BP_CH2ProgressStation_01_C"))
        return;
    int lv = cb_prop(o, "CraftingTableLevels"), cl = cb_prop(o, "CurrentLevel");
    if (lv && cl)
    {
        int n = *(int32_t*)(o + lv + 8);
        if (n > 0 && n < 20)
            *(int32_t*)(o + cl) = n - 1;
    }
    if (!two)
        tb_knife(o);
    uint8_t p[0x80] = {0};
    if (!de_call(o, "GetAllRecipes", p))
        return;
    uint8_t* d = *(uint8_t**)p;
    int n = *(int32_t*)(p + 8), ok = 0;
    for (int i = 0; d && i < n && i < 60; i++)
    {
        uint64_t nm = *(uint64_t*)(d + i * 0x30 + 0x10);
        if (!nm)
            continue;
        gr_name((uint8_t*)&nm - 0x18, a, 220);
        uint8_t* c = de_load(a);
        int pr = tb_coins(c, 0);
        if (!pr)
        {
            continue;
        }
        ok++;
        char* q = strrchr(a, '.');
    };
}

static fnExec o_TbFind;
static uint8_t* tb_any[24];
static char tb_anyk[24][64];
static int tb_anyn;
static DWORD tb_scant;

static void tb_scan(void)
{
    tb_anyn = 0;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    for (int i = cx_at(CX("TWDCraftingTableProgression", 0), 0); i < nn && tb_anyn < 24;
         i = cx_at(CX("TWDCraftingTableProgression", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || strcmp(cb_name(*(uint8_t**)(o + 0x10), a), "TWDCraftingTableProgression"))
            continue;
        char k[64], b[80], c[80];
        up_key(o, k);
        if (!k[0])
            continue;
        uint8_t* u = *(uint8_t**)(o + 0x20);
        int lv = cb_prop(o, "CraftingTableLevels");
        (void)b;
        (void)lv;
        if (!u || !strstr(cb_name(u, c), "WaveMode_GameMode"))
            continue;
        tb_any[tb_anyn] = o;
        snprintf(tb_anyk[tb_anyn++], 64, "%s", k);
    }
}

static void h_TbFind(void* o, void* st, void* res)
{
    o_TbFind(o, st, res);
    if (!g_trial || !res || (*(uint8_t**)res && !g_client))
        return;
    uint8_t* c = *(uint8_t**)((uint8_t*)st + 0x18);
    char a[80], k[64];
    if (!c || !obj_live(c))
        return;
    cb_name(*(uint8_t**)(c + 0x10), a);
    if (!strcmp(a, "BP_Recipe_C"))
    {
        uint8_t* s = de_member(c, "StationClassReference");
        if (!s)
            return;
        cb_name(s, a);
    }
    if (g_client && !strstr(a, "BP_CH2ProgressStation_0"))
    {
        DWORD now = GetTickCount();
        if ((!tb_anyn || !obj_live(tb_any[0])) && now - tb_scant > 500)
        {
            tb_scant = now;
            tb_scan();
        }
        for (int i = 0; i < tb_anyn; i++)
            if (!strcmp(tb_anyk[i], a) && obj_live(tb_any[i]))
            {
                *(uint8_t**)res = tb_any[i];
                return;
            }
        return;
    }
    if (*(uint8_t**)res || !strstr(a, "BP_CH2ProgressStation_0"))
        return;
    if (!up_on || !obj_alive(up_o[0]))
        up_scan();
    for (int i = 0; i < up_on; i++)
        if (obj_alive(up_o[i]))
        {
            up_key(up_o[i], k);
            if (!strcmp(k, a))
            {
                *(uint8_t**)res = up_o[i];
                return;
            }
        }
}

static fnExec o_TbOpen;

static void h_TbOpen(void* o, void* st, void* res)
{
    o_TbOpen(o, st, res);
    if (!g_trial || !res || *(uint8_t*)res || !o)
        return;
    char k[64];
    up_key((uint8_t*)o, k);
    if (!strncmp(k, "BP_CH2ProgressStation_0", 23))
        *(uint8_t*)res = 1;
}

static void tb_look(void)
{
    uint8_t* pr = sl_prog();
    uint8_t m[16] = {0};
    if (pr)
        de_call(pr, "GetProgressionMode", m);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    for (int i = cx_at(CX("BP_GearStation_C", 1), 0); i < nn; i = cx_at(CX("BP_GearStation_C", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !strstr(cb_name(*(uint8_t**)(o + 0x10), a), "ProgressStation") || actor_world(o) != tr_world ||
            !cb_is(o, "BP_GearStation_C"))
            continue;
        char b[80];
        if (!strncmp(cb_name(o, b), "Default__", 9))
            continue;
        int x = cb_prop(o, "RecipeTypes"), y = cb_prop(o, "Recipes"), z = cb_prop(o, "RecipesLeftToLoad");
    }
    for (int i = 0; i < up_on; i++)
        if (obj_alive(up_o[i]))
        {
            char k[64];
            up_key(up_o[i], k);
            int lv = cb_prop(up_o[i], "CraftingTableLevels"), cl = cb_prop(up_o[i], "CurrentLevel");
        }
}

static void tb_board(uint8_t* o, int i)
{
    static const float b[2][9] = {{-2.329f, -32.355f, 152.557f, 80.065f, -85.89f, 4.f, 1.f, 1.05f, 1.f},
                                  {-6.077f, -27.867f, 152.148f, 0, 179.999f, 190.71f, 1.4f, 1.3f, 1.25f}};
    uint8_t* c = de_member(o, "StaticMesh");
    if (!c || !obj_alive(c))
    {
        return;
    }
    uint8_t p[32] = {0};
    p[0] = 2;
    de_call(c, "SetMobility", p);
    uint8_t* f = de_method(c, "K2_SetRelativeLocationAndRotation");
    if (f)
    {
        uint8_t q[512] = {0};
        memcpy(q + ob_at(f, "NewLocation"), b[i], 12);
        memcpy(q + ob_at(f, "NewRotation"), b[i] + 3, 12);
        o_PE(c, f, q);
    }
    memset(p, 0, 32);
    memcpy(p, b[i] + 6, 12);
    de_call(c, "SetRelativeScale3D", p);
}

static uint64_t tb_pre[90];
static int tb_pn, tb_pi;

static void tb_gather(void)
{
    tb_pn = tb_pi = 0;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !cb_is(o, "AssetDatabase_AutoGenerated_C"))
            continue;
        int a = cb_prop(o, "Assets");
        if (!a)
            continue;
        uint8_t* m = o + a;
        uint8_t* d = *(uint8_t**)m;
        int n = *(int32_t*)(m + 8);
        if (!d || n < 100 || n > 60000 || IsBadReadPtr(d, (size_t)n * 0x230))
            continue;
        for (int k = 0; k < tb_n; k++)
        {
            uint8_t* c = tb_c[k].d;
            int ou = cb_prop(c, "OutputInfo");
            uint8_t* v = ou ? *(uint8_t**)(c + ou) : NULL;
            int vn = ou ? *(int32_t*)(c + ou + 8) : 0;
            for (int j = 0; v && j < vn && j < 4; j++)
                for (int e = 0; e < n; e++)
                    if (!memcmp(d + (size_t)e * 0x230, v + j * 0x14, 16))
                    {
                        uint64_t nm = *(uint64_t*)(d + (size_t)e * 0x230 + 72 + 0x10);
                        if (nm && tb_pn < 90)
                            tb_pre[tb_pn++] = nm;
                        break;
                    }
        }
        if (tb_pn)
            break;
    }
}

static int tb_box(uint8_t* o, float* c, float* e)
{
    uint8_t p[64] = {0};
    uint8_t* k = de_object("Default__KismetSystemLibrary");
    static uint8_t* f;
    if (!f)
        f = de_method(k, "GetComponentBounds");
    if (!f)
        return 0;
    memcpy(p + ob_at(f, "Component"), &o, 8);
    o_PE(k, f, p);
    memcpy(c, p + ob_at(f, "Origin"), 12);
    memcpy(e, p + ob_at(f, "BoxExtent"), 12);
    return 1;
}

static float tb_nb[3];

static void tb_nav_pre(uint8_t* o)
{
    uint8_t* c = de_member(o, "CollisionComponent");
    if (!c)
        return;
    int e = cb_prop(c, "BoxExtent"), a = cb_prop(c, "AreaClass");
    if (e)
        memcpy(c + e, tb_nb, 12);
    uint8_t* n = de_object("NavArea_Null");
    if (a && n)
        *(uint8_t**)(c + a) = n;
    lm_flag(c, "bDynamicObstacle", 1);
    lm_flag(c, "bCanEverAffectNavigation", 1);
}

static int tb_nav(const float* c, float w, float d, float h, float yaw)
{
    uint8_t* k = de_object("TriggerBox");
    if (!k || w < 10 || d < 10)
        return 0;
    tb_nb[0] = w;
    tb_nb[1] = d;
    tb_nb[2] = h;
    float t[9] = {c[0], c[1], c[2], 0, yaw, 0, 1, 1, 1};
    tr_pre = tb_nav_pre;
    uint8_t* o = tr_spawn(k, t, 1);
    tr_pre = NULL;
    uint8_t* b = o ? de_member(o, "CollisionComponent") : NULL;
    if (!b)
        return 0;
    if (tr_an < 200)
        tr_act[tr_an++] = o;
    uint8_t q[32] = {0};
    uint64_t nm = gu_name("InvisibleWallDynamic");
    memcpy(q, &nm, 8);
    de_call(b, "SetCollisionProfileName", q);
    memset(q, 0, 32);
    memcpy(q, tb_nb, 12);
    q[12] = 1;
    de_call(b, "SetBoxExtent", q);
    memset(q, 0, 32);
    de_call(b, "SetCanEverAffectNavigation", q);
    q[0] = 1;
    de_call(b, "SetCanEverAffectNavigation", q);
    return 1;
}

static int tb_inside(int hide)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), hits = 0, tn = 0;
    char a[80], b[80], m1[80];

    static struct
    {
        float c[3], e[3], ca, sa, w, d;
        char n[80];
    } t[40];

    float cx = tr_m[g_trial].cx, cy = tr_m[g_trial].cy, ex = tr_m[g_trial].ex + 300, ey = tr_m[g_trial].ey + 300;
    static uint8_t* list[6000];
    int ln = 0;
    for (int i = cx_at(CX("StaticMeshComponent", 1), 0); i < nn; i = cx_at(CX("StaticMeshComponent", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        uint8_t* ow = *(uint8_t**)(o + 0x20);
        if (!ow || !obj_live(ow) || !cb_is(ow, "Actor") || !strncmp(cb_name(ow, b), "Default__", 9) || actor_world(ow) != tr_world)
            continue;
        uint8_t* m = de_member(o, "StaticMesh");
        if (!m || !obj_alive(m))
            continue;
        float c[3], e[3];
        if (!tb_box(o, c, e) || fabsf(c[0] - cx) > ex + e[0] || fabsf(c[1] - cy) > ey + e[1])
            continue;
        cb_name(m, m1);
        int bench = cb_is(ow, "BP_GearStation_C");
        if ((bench || strstr(m1, "FoldableTable")) && tn < 40)
        {
            uint8_t r0[16] = {0};
            de_call(o, "K2_GetComponentRotation", r0);
            float r = ((float*)r0)[1] * .0174533f, x = fabsf(cosf(r)), y = fabsf(sinf(r)), dt = x * x - y * y;
            memcpy(t[tn].c, c, 12);
            memcpy(t[tn].e, e, 12);
            t[tn].ca = cosf(r);
            t[tn].sa = sinf(r);
            if (fabsf(dt) > .15f)
            {
                t[tn].w = (e[0] * x - e[1] * y) / dt;
                t[tn].d = (e[1] * x - e[0] * y) / dt;
            }
            else
                t[tn].w = t[tn].d = 0;
            snprintf(t[tn].n, 80, "%s", m1);
            if (!hide)
                cb_name(*(uint8_t**)(ow + 0x10), a);
            if (strstr(m1, "Table") || e[2] > 20)
                tn++;
            continue;
        }
        if (ln < 6000)
            list[ln++] = o;
    }
    if (hide && !g_client)
    {
        int nb = 0;
        for (int k = 0; k < tn; k++)
            if (t[k].e[2] > 20 && t[k].w > 0 && t[k].d > 0)
                nb += tb_nav(t[k].c, t[k].w, t[k].d, t[k].e[2], atan2f(t[k].sa, t[k].ca) * 57.29578f);
    }
    for (int i = 0; i < ln; i++)
    {
        uint8_t* o = list[i];
        uint8_t* ow = *(uint8_t**)(o + 0x20);
        float c[3], e[3];
        if (!tb_box(o, c, e) || e[0] + e[1] + e[2] < 3)
            continue;
        cb_name(de_member(o, "StaticMesh"), m1);
        if (cb_is(ow, "BP_Recipe_C") || cb_is(ow, "Pawn"))
            continue;
        for (int k = 0; k < tn; k++)
        {
            float dx = c[0] - t[k].c[0], dy = c[1] - t[k].c[1], la = fabsf(dx * t[k].ca + dy * t[k].sa),
                  ld = fabsf(-dx * t[k].sa + dy * t[k].ca), ra = fabsf(e[0] * t[k].ca) + fabsf(e[1] * t[k].sa),
                  rd = fabsf(e[0] * t[k].sa) + fabsf(e[1] * t[k].ca);
            float oa = t[k].w + ra - la, od = t[k].d + rd - ld, oz = t[k].e[2] + e[2] - fabsf(c[2] - t[k].c[2]);
            if (oa < 6 || od < 6 || oz < 6)
                continue;
            int mine = 0;
            for (int j = 0; j < tr_an; j++)
                if (tr_act[j] == ow)
                    mine = 1;
            if (hide)
            {
                char cn[80];
                cb_name(*(uint8_t**)(ow + 0x10), cn);
                if (mine || e[0] > 75 || e[1] > 75 || e[2] > 110 || !strstr(t[k].n, "FoldableTable") || strstr(cn, "Spawner") ||
                    strstr(cb_name(*(uint8_t**)(o + 0x10), a), "Instanced") || wa_bit(ow, "bHidden") == 1)
                    continue;
                tb_off(ow);
                hits++;
                break;
            }
            hits++;
            cb_name(ow, b), cb_name(*(uint8_t**)(o + 0x10), a);
        }
    }
    return hits;
}

static int tb_ray(uint8_t* w, const float* s, const float* e, float* hit, float* nrm, uint8_t** comp)
{
    static uint8_t* f;
    static int a[7];
    uint8_t* k = de_object("Default__KismetSystemLibrary");
    if (!f)
    {
        f = de_method(k, "LineTraceSingle");
        if (!f)
            return 0;
        a[0] = ob_at(f, "WorldContextObject");
        a[1] = ob_at(f, "Start");
        a[2] = ob_at(f, "End");
        a[3] = ob_at(f, "bTraceComplex");
        a[4] = ob_at(f, "OutHit");
        a[5] = ob_at(f, "ReturnValue");
        a[6] = ob_at(f, "TraceChannel");
    }
    uint8_t p[512] = {0};
    memcpy(p + a[0], &w, 8);
    memcpy(p + a[1], s, 12);
    memcpy(p + a[2], e, 12);
    p[a[3]] = 1;
    p[a[6]] = 0;
    o_PE(k, f, p);
    if (!p[a[5]])
        return 0;
    uint8_t* h = p + a[4];
    memcpy(hit, h + 0x18, 12);
    memcpy(nrm, h + 0x30, 12);
    int32_t* wk = (int32_t*)(h + 0x70);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    *comp = NULL;
    if (wk[0] >= 0 && wk[0] < *(int32_t*)(g_base + 0x69D50A4))
        *comp = *(uint8_t**)(ch[wk[0] >> 16] + (size_t)(wk[0] & 0xFFFF) * 0x18);
    return 1;
}

static void tb_cards(void)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[80], b[80];
    static float st[8][4];
    static uint8_t* so[8];
    int sn = 0;
    for (int i = cx_at(CX("BP_GearStation_C", 1), 0); i < nn && sn < 8; i = cx_at(CX("BP_GearStation_C", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "BP_GearStation_C") || !strncmp(cb_name(o, b), "Default__", 9) || actor_world(o) != tr_world)
            continue;
        float r[4] = {0};
        de_call(o, "K2_GetActorRotation", r);
        float* z = wa_loc(o);
        if (!z)
            continue;
        memcpy(st[sn], z, 12);
        st[sn][3] = r[1];
        so[sn++] = o;
    }
    for (int i = cx_at(CX("BP_Recipe_C", 1), 0); i < nn; i = cx_at(CX("BP_Recipe_C", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "BP_Recipe_C") || !strncmp(cb_name(o, b), "Default__", 9) || actor_world(o) != tr_world)
            continue;
        float* z = wa_loc(o);
        if (!z || z[2] < -900)
            continue;
        float r[4] = {0};
        de_call(o, "K2_GetActorRotation", r);
        int s = -1;
        float bd = 1e9f;
        for (int k = 0; k < sn; k++)
        {
            float d = (st[k][0] - z[0]) * (st[k][0] - z[0]) + (st[k][1] - z[1]) * (st[k][1] - z[1]);
            uint8_t* c = de_member(o, "StationClassReference");
            if (c && c != *(uint8_t**)(so[k] + 0x10))
                d += 1e6f;
            if (d < bd)
            {
                bd = d;
                s = k;
            }
        }
        if (s < 0)
            continue;
        float y = (st[s][3] + 90) * .0174533f, nx = cosf(y), ny = sinf(y);
        float dx = z[0] - st[s][0], dy = z[1] - st[s][1];
        uint8_t* rt = de_member(o, "RecipeType");
        float g[5], h[3], n[3] = {0};
        uint8_t* hc = NULL;
        float tx = -ny, ty = nx;
        for (int k = 0; k < 5; k++)
        {
            static const float ox[5] = {0, -8, 8, -8, 8}, oz[5] = {0, 11, 11, -11, -11};
            g[k] = 99;
            float back = -6;
            for (int u = 0; u < 8; u++)
            {
                float e1[3] = {z[0] + tx * ox[k] - nx * back, z[1] + ty * ox[k] - ny * back, z[2] + oz[k]},
                      e2[3] = {e1[0] - nx * 60, e1[1] - ny * 60, e1[2]};
                uint8_t* c1 = NULL;
                if (!tb_ray(tr_world, e1, e2, h, n, &c1))
                    break;
                float d = (z[0] + tx * ox[k] - h[0]) * nx + (z[1] + ty * ox[k] - h[1]) * ny;
                uint8_t* m = c1 && obj_live(c1) ? de_member(c1, "StaticMesh") : NULL;
                if (m && strstr(cb_name(m, b), "Recipes_Empty"))
                {
                    back = d + .15f;
                    continue;
                }
                g[k] = d - oz[k] * .17f;
                if (!k || !hc)
                    hc = c1;
                break;
            }
        }
        uint8_t* hm = hc && obj_live(hc) ? de_member(hc, "StaticMesh") : NULL;
        if (rt)
            cb_name(rt, a);
        if (hm)
            cb_name(hm, b);
        else if (hc)
            cb_name(hc, b);
    }
}

static void tb_gaps(const float* z, float nx, float ny, float* g, float from)
{
    static const float ox[5] = {0, -8, 8, -8, 8}, oz[5] = {0, 11, 11, -11, -11};
    char b[80];
    float h[3], n[3];
    for (int k = 0; k < 5; k++)
    {
        g[k] = 99;
        float back = from;
        for (int u = 0; u < 8; u++)
        {
            float e1[3] = {z[0] - ny * ox[k] - nx * back, z[1] + nx * ox[k] - ny * back, z[2] + oz[k]},
                  e2[3] = {e1[0] - nx * 80, e1[1] - ny * 80, e1[2]};
            uint8_t* c = NULL;
            if (!tb_ray(tr_world, e1, e2, h, n, &c))
                break;
            float d = (z[0] - ny * ox[k] - h[0]) * nx + (z[1] + nx * ox[k] - h[1]) * ny;
            uint8_t* m = c && obj_live(c) ? de_member(c, "StaticMesh") : NULL;
            const char* s = m ? cb_name(m, b) : "";
            if (!strstr(s, "Board") && !strstr(s, "GunStation") && !strstr(s, "Painting"))
            {
                back = d + .15f;
                continue;
            }
            g[k] = d - oz[k] * .17f;
            break;
        }
    }
}

static int tb_nopin;

static void tb_pin(void)
{
    if (tb_nopin)
        return;

    static struct
    {
        uint8_t* o;
        float a[3];
        int tries;
    } l[160];

    static uint8_t* w;
    static int ln, said;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 120)
        return;
    t = now;
    if (w != tr_world)
    {
        w = tr_world;
        ln = said = 0;
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), did = 0;
    char a[80];
    for (int i = cx_at(CX("BP_Recipe_C", 1), 0); i < nn && did < 8; i = cx_at(CX("BP_Recipe_C", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "BP_Recipe_C") || actor_world(o) != tr_world)
            continue;
        float* z = wa_loc(o);
        if (!z || z[2] < -900 || cb_held_by(o))
            continue;
        int e = 0;
        while (e < ln && l[e].o != o)
            e++;
        if (e == ln)
        {
            if (ln >= 160)
                continue;
            ln++;
            l[e].o = o;
            l[e].tries = 0;
        }
        else if (l[e].tries > 5 || fabsf(z[0] - l[e].a[0]) + fabsf(z[1] - l[e].a[1]) + fabsf(z[2] - l[e].a[2]) > .3f)
            continue;
        memcpy(l[e].a, z, 12);
        uint8_t* s = de_member(o, "BP_OwningStation");
        float r[4] = {0}, v[4] = {0}, g[5];
        if (!s || !obj_live(s))
        {
            l[e].tries++;
            continue;
        }
        float* sz = wa_loc(s);
        if (!sz || fabsf(z[0] - sz[0]) + fabsf(z[1] - sz[1]) > 200)
            continue;
        de_call(s, "K2_GetActorRotation", r);
        float y = (r[1] + 90) * .0174533f, nx = cosf(y), ny = sinf(y);
        memcpy(v, z, 12);
        if (!strncmp(cb_name(*(uint8_t**)(s + 0x10), a), "BP_BonusProgressStation", 23))
        {
            static const float mv[3][2] = {{0, 0}, {-8, 30}, {9, 20}};
            v[0] += ny * mv[g_trial][0] - nx * mv[g_trial][1] * .2f;
            v[1] -= nx * mv[g_trial][0] + ny * mv[g_trial][1] * .2f;
            v[2] += mv[g_trial][1];
        }
        did++;
        float m = 99;
        for (float from = -6; from > -31 && m > 40; from -= 12)
        {
            tb_gaps(v, nx, ny, g, from);
            for (int k = 0; k < 5; k++)
                if (g[k] < m)
                    m = g[k];
        }
        if (m > 40)
        {
            l[e].tries++;
            continue;
        }
        v[0] -= nx * (m - 2.3f);
        v[1] -= ny * (m - 2.3f);
        uint8_t* f = de_method(o, "K2_SetActorLocation");
        if (!f)
            return;
        uint8_t p[512] = {0};
        memcpy(p + ob_at(f, "NewLocation"), v, 12);
        int tp = ob_parm(f, "bTeleport");
        if (tp > 0)
            p[tp] = 1;
        o_PE(o, f, p);
        said++;
        {
            int st = cb_prop(o, "StartingTransform");
            HiTf now2;
            if (st && hi_tf(o, "GetTransform", &now2))
                memcpy(o + st, &now2, sizeof now2);
        }
    }
    if (!did && said > 0)
    {
        said = 0;
    }
}

static void tb_near(void)
{
    uint8_t* me = gu_pawn();
    float* z = me ? wa_loc(me) : NULL;
    if (!z)
        return;
    {
        float h[3], n[3];
        uint8_t* hc;
        for (int ix = -3; ix <= 3; ix++)
            for (int iy = -3; iy <= 3; iy++)
            {
                float s1[3] = {z[0] + ix * 40.f, z[1] + iy * 40.f, z[2] + 60}, s2[3] = {s1[0], s1[1], z[2] - 300};
                if (tb_ray(actor_world(me), s1, s2, h, n, &hc) && hc && obj_live(hc))
                {
                    uint8_t* m = de_member(hc, "StaticMesh");
                    if (!m)
                        m = de_member(hc, "SkeletalMesh");
                    uint8_t* u = *(uint8_t**)(hc + 0x20);
                }
            }
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[80], b[80], d[80], m1[80];
    for (int i = cx_at(CX("StaticMeshComponent", 1), 0); i < nn; i = cx_at(CX("StaticMeshComponent", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "StaticMeshComponent"))
            continue;
        uint8_t* u = *(uint8_t**)(o + 0x20);
        if (!u || actor_world(u) != actor_world(me))
            continue;
        float c[3], e[3];
        if (!tb_box(o, c, e) || e[0] > 400 || e[1] > 400 || fabsf(c[0] - z[0]) > e[0] + 60 || fabsf(c[1] - z[1]) > e[1] + 60)
            continue;
        uint8_t* m = de_member(o, "StaticMesh");
        uint8_t s[32] = {0};
        de_call(o, "GetMaterial", s);
        uint8_t* mt = *(uint8_t**)(s + 8);
    }
}

static int tb_sail(void)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), n = 0;
    char a[80];
    for (int i = cx_at(CX("BP_Map_C|BP_Map_UI_C|BP_Sleep_Flask_C", 0), 0); i < nn;
         i = cx_at(CX("BP_Map_C|BP_Map_UI_C|BP_Sleep_Flask_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !strncmp(cb_name(o, a), "Default__", 9) || !cb_is(o, "Actor") || actor_world(o) != tr_world)
            continue;
        tb_off(o);
        n++;
    };
    return n;
}

static int tb_way(void)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), n = 0;
    char a[80], b[80];
    float cx = tr_m[g_trial].cx, cy = tr_m[g_trial].cy, ex = tr_m[g_trial].ex, ey = tr_m[g_trial].ey;
    for (int i = cx_at(CX("Dumpster|StaticMeshActor", 2), 0); i < nn; i = cx_at(CX("Dumpster|StaticMeshActor", 2), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        cb_name(*(uint8_t**)(o + 0x10), a);
        int d = strstr(a, "Dumpster") != NULL;
        if (!d && strcmp(a, "StaticMeshActor"))
            continue;
        if (!strncmp(cb_name(o, b), "Default__", 9) || actor_world(o) != tr_world)
            continue;
        int mine = 0;
        for (int k = 0; k < tr_an; k++)
            if (tr_act[k] == o)
                mine = 1;
        if (mine)
            continue;
        float p[4] = {0};
        de_call(o, "K2_GetActorLocation", p);
        if (fabsf(p[0] - cx) > ex + 60 || fabsf(p[1] - cy) > ey + 60)
            continue;
        b[0] = 0;
        if (!d)
        {
            uint8_t* c = de_member(o, "StaticMeshComponent");
            uint8_t* m = c ? de_member(c, "StaticMesh") : NULL;
            if (m)
                cb_name(m, b);
            d = strstr(b, "umpster") != NULL || strstr(b, "Trash") != NULL;
        }
        if (!d)
            continue;
        tb_off(o);
        n++;
    }
    tb_sail();
    return n + tb_inside(1);
}

static void tb_tick(void)
{
    static uint8_t *w, *st[2];
    DWORD now = GetTickCount();
    if (w != tr_world)
    {
        w = tr_world;
        tb_st = 0;
        tb_at = now;
        st[0] = st[1] = NULL;
    }
    if (!o_TbFind)
    {
        uint8_t* f = de_find("GetCraftingTableProgression", "TWDGameProgression");
        if (f)
        {
            o_TbFind = *(fnExec*)(f + 0xD8);
            *(fnExec*)(f + 0xD8) = h_TbFind;
        }
    }
    if (!o_TbOpen)
    {
        uint8_t* f = de_find("IsRecipeUnlocked", "TWDCraftingTableProgression");
        if (!f)
            f = de_find("IsRecipeUnlocked", "SDICraftingTableProgression");
        if (f)
        {
            o_TbOpen = *(fnExec*)(f + 0xD8);
            *(fnExec*)(f + 0xD8) = h_TbOpen;
        }
    }
    if (tb_st == 0 && tr_step >= 2 && now - tb_at > 1500)
    {
        up_scan();
        tb_st = 1;
        tb_at = now;
        for (int i = 0; i < up_on; i++)
            if (obj_alive(up_o[i]))
            {
                tb_table(up_o[i]);
            }
        return;
    }
    if (tb_st == 1)
    {
        if (!tb_pn)
            tb_gather();
        if (tb_pi < tb_pn)
        {
            char a[260];
            gr_name((uint8_t*)&tb_pre[tb_pi++] - 0x18, a, 260);
            uint8_t* c = de_load(a);
            tb_hold(c);
            return;
        }
        tb_pn = 0;
        tb_st = 6;
        tb_at = now;
        return;
    }
    if (tb_st == 6 && now - tb_at > 300)
    {
        static const float at[3][2][4] = {
            {{0}}, {{2560, 14650, -26, -90}, {3440, 14600, -26, 90}}, {{7480, -3500, 0, -90}, {8560, -3560, 0, 90}}};
        static const char* cn[2] = {
            "/Game/Blueprints/LevelFeatures/TWDHub/GearStation/BP_CH2ProgressStation_01.BP_CH2ProgressStation_01_C",
            "/Game/Blueprints/LevelFeatures/TWDHub/GearStation/BP_CH2ProgressStation_02.BP_CH2ProgressStation_02_C"};
        for (int i = 0; i < 2; i++)
        {
            const float* q = at[g_trial][i];
            float t[9] = {q[0], q[1], q[2], 0, q[3], 0, 1, 1, 1};
            uint8_t* c = de_load(cn[i]);
            st[i] = c ? tr_spawn(c, t, 1) : NULL;
            if (st[i])
                tb_board(st[i], i);
            float s = sinf(q[3] * .0174533f), k = cosf(q[3] * .0174533f);
            static TrA ta[2];
            ta[i].bp = 0;
            ta[i].path = "/Game/Environment/z_Test/Cemetery/Quest/SM_FoldableTable_01_QST.SM_FoldableTable_01_QST";
            float v[9] = {q[0] + 3.2f * s, q[1] - 3.2f * k, q[2] - 2.9f, 0, q[3] + 180, 0, 1, 1, 1};
            memcpy((void*)ta[i].t, v, 36);
            tr_one(&ta[i]);
        }
        tb_st = 2;
        tb_at = now;
        tb_way();
        return;
    }
    if (tb_st >= 3 && tb_st != 6)
        tb_pin();
    if (tb_st == 3 && now - tb_at > 9000)
    {
        tb_st = 4;
        tb_look();
    }
    if (tb_st == 2 && now - tb_at > 2500)
    {
        tb_st = 3;
        tb_look();
        for (int i = 0; i < 2; i++)
        {
            uint8_t* u = st[i] && obj_alive(st[i]) ? de_member(st[i], "StationUpgradeRecipe") : NULL;
            uint8_t p[16] = {0};
            if (u && obj_alive(u))
                de_call(u, "K2_DestroyActor", p);
        }
    }
}
