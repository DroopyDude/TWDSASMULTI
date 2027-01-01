// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void hi_hear(char** f, int n);
static void hi_tick(void);
static void (*o_SkBegin)(uint8_t*);
static uint8_t* sf_cls;
static uint8_t* sf_ship;

static void h_SkBegin(uint8_t* o)
{
    static const int slots_on = 0;
    if (slots_on && cb_names && o && !g_solo && *(uint8_t**)(o + 0x528))
    {
        uint8_t* c = *(uint8_t**)(o + 0x520);
        char a[80] = "-";
        if (c && obj_alive(c))
            cb_name(c, a);
        else
        {
            c = de_load("/Game/Blueprints/LevelFeatures/TWDHub/BP_StashInventorySlot_Large.BP_StashInventorySlot_Large_C");
            if (c)
            {
                *(uint8_t**)(o + 0x520) = c;
                sf_cls = c;
            }
        }
        float* s = (float*)(o + 0x530);
        if (c)
            o[0x508] = 1;
    }
    {
        char k1[80] = "-", k2[80];
        if (cb_names && o)
            cb_name(*(uint8_t**)(o + 0x10), k1);
    }
    if (slots_on)
        sf_ship = o;
    o_SkBegin(o);
}

static uint8_t* sf_slot(int i)
{
    if (!sf_ship || !obj_alive(sf_ship))
        return NULL;
    uint8_t** d = *(uint8_t***)(sf_ship + 0x510);
    return d && *(int32_t*)(sf_ship + 0x518) > i && d[i] && obj_alive(d[i]) ? d[i] : NULL;
}

static uint8_t* sf_item(int i)
{
    uint8_t* s = sf_slot(i);
    uint8_t* c = s ? de_member(s, "CurrentInventory") : NULL;
    return c && obj_alive(c) ? c : NULL;
}

static void sf_set(int i, uint8_t* it)
{
    uint8_t* s = sf_slot(i);
    uint8_t* f = s ? de_method(s, "SetCurrentInventory") : NULL;
    if (!f || f[0xB4] < 1)
        return;
    uint8_t p[128] = {0};
    memcpy(p, &it, 8);
    o_PE(s, f, p);
}

static float sf_far(int i, const float* z)
{
    uint8_t* s = sf_slot(i);
    if (!s)
        return 1e9f;
    uint8_t lp[32] = {0};
    de_call(s, "K2_GetActorLocation", lp);
    float* c = (float*)lp;
    return sqrtf((c[0] - z[0]) * (c[0] - z[0]) + (c[1] - z[1]) * (c[1] - z[1]) + (c[2] - z[2]) * (c[2] - z[2]));
}

static void sf_hear(const char* who, int slot)
{
    if (!g_hosting || slot < 0 || slot > 1)
        return;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    uint8_t* p = NULL;
    char n[40];
    for (int i = 0; i < k; i++)
        if (l[i] != me && de_pawn_name(l[i], n) && !strcmp(n, who))
            p = l[i];
    if (!p)
        return;
    float* z = wa_loc(p);
    if (!z || sf_far(slot, z) > 600)
    {
        return;
    }
    uint8_t s2[32] = {0};
    uint8_t* s = sf_slot(slot);
    if (!s)
        return;
    de_call(s, "K2_GetActorLocation", s2);
    float* c = (float*)s2;
    if (sf_item(slot))
    {
        char m[80];
        snprintf(m, 80, "V|S|%s|%d|0", who, slot);
        tk_post(m);
        return;
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t* b = NULL;
    float bd = 120;
    uint8_t* w = actor_world(me);
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "SDIInventoryActor") || actor_world(o) != w)
            continue;
        uint8_t* h = cb_held_by(o);
        if (h && obj_alive(h))
            continue;
        uint8_t r[32] = {0};
        de_call(o, "IsInsideInventory", r);
        if (r[0])
            continue;
        uint8_t lp[32] = {0};
        de_call(o, "K2_GetActorLocation", lp);
        float* e = (float*)lp;
        float d = sqrtf((c[0] - e[0]) * (c[0] - e[0]) + (c[1] - e[1]) * (c[1] - e[1]) + (c[2] - e[2]) * (c[2] - e[2]));
        if (d < bd)
        {
            bd = d;
            b = o;
        }
    }
    if (!b)
    {
        return;
    }
    uint8_t v[32] = {0};
    uint8_t* f = de_method(s, "IsValidInventory");
    if (f)
    {
        memcpy(v, &b, 8);
        o_PE(s, f, v);
        if (!v[*(uint16_t*)(f + 0xB8)])
        {
            return;
        }
    }
    sf_set(slot, b);
}

static void sf_tick(void)
{
    static DWORD t;
    static uint8_t *had[2], *seen, *hold;
    DWORD now = GetTickCount();
    if (now - t < 120)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || !sf_ship || !obj_alive(sf_ship) || actor_world(sf_ship) != actor_world(me))
    {
        hold = NULL;
        return;
    }
    if (seen != sf_ship)
    {
        seen = sf_ship;
        hold = NULL;
        had[0] = had[1] = NULL;
        uint8_t* a = sf_slot(0);
    }
    if (!g_client)
    {
        for (int i = 0; i < 2; i++)
        {
            uint8_t* c = sf_item(i);
            if (c)
            {
                uint8_t* h = cb_held_by(c);
                if (h && obj_alive(h) && h != me)
                {
                    sf_set(i, NULL);
                    c = NULL;
                }
            }
            if (c != had[i])
            {
                had[i] = c;
            }
        }
        return;
    }
    for (int i = 0; i < 2; i++)
    {
        uint8_t* s = sf_slot(i);
        if (s && wa_bit(s, "bReplicates") != 1)
        {
            uint8_t q[16] = {0};
            de_call(s, "EnableSlot", q);
        }
    }
    int o = cb_prop(me, "CurrentHeldActors");
    uint8_t** d = o ? *(uint8_t***)(me + o) : NULL;
    int n = o ? *(int32_t*)(me + o + 8) : 0;
    uint8_t* h = NULL;
    for (int i = 0; d && i < n && i < 4; i++)
        if (d[i] && obj_alive(d[i]) && cb_held_by(d[i]) == me)
            h = d[i];
    if (h)
    {
        hold = h;
        return;
    }
    if (!hold)
        return;
    uint8_t* x = hold;
    hold = NULL;
    if (!obj_alive(x))
        return;
    uint8_t r[32] = {0}, lp[32] = {0};
    de_call(x, "IsInsideInventory", r);
    if (r[0])
        return;
    de_call(x, "K2_GetActorLocation", lp);
    int b = -1;
    float bd = 45;
    for (int i = 0; i < 2; i++)
    {
        float q = sf_far(i, (float*)lp);
        if (q < bd)
        {
            bd = q;
            b = i;
        }
    }
    if (b < 0)
        return;
    char me2[40] = "", m[80];
    de_pawn_name(me, me2);
    snprintf(m, 80, "V|S|%s|%d|1", me2, b);
    tk_post(m);
}

static void sf_hooks(void)
{
    static const uint8_t a[15] = {0x40, 0x55, 0x56, 0x48, 0x8D, 0x6C, 0x24, 0xB1, 0x48, 0x81, 0xEC, 0xF8, 0x00, 0x00, 0x00};
    hook_fn("SkiffSlots", 0x20EC410, a, 15, (void*)h_SkBegin, (void**)&o_SkBegin);
}

static uint8_t* ex_mm(void)
{
    uint8_t* gi = de_alive_of("TWDGameInstance");
    uint64_t r[4] = {0};
    if (!gi || !de_call(gi, "GetGameProgression", r) || !r[0])
        return NULL;
    uint8_t* gp = (uint8_t*)r[0];
    r[0] = 0;
    return de_call(gp, "GetMapManager", r) ? (uint8_t*)r[0] : NULL;
}

static void ex_go(int territory)
{
    uint8_t* m = ex_mm();
    uint8_t p[32] = {0};
    p[0] = (uint8_t)territory;
    if (!m)
        return;
    hi_take();
    g_go_now = 1;
    int r = de_call(m, "TravelToTerritory", p);
    g_go_now = 0;
    if (!r)
        hi_undo();
}

static int ex_level(const char* part)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t* w = gu_pawn() ? actor_world(gu_pawn()) : NULL;
    char a[80];
    for (int i = cx_at(CX("LevelScriptActor", 1), 0); w && i < nn; i = cx_at(CX("LevelScriptActor", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "LevelScriptActor") || actor_world(o) != w)
            continue;
        if (strstr(cb_name(*(uint8_t**)(o + 0x10), a), part))
            return 1;
    }
    return 0;
}

static const float tw_in[3] = {11277, 4417, 1390};
static const char* const tw_nm[3] = {"Ground floor", "Second floor", "Penthouse"};
static int tw_mode, tw_next, tw_first;

static struct
{
    char who[40];
    int to;
} tw_q[4];

static float tw_d(const float* a, const float* b)
{
    return fabsf(a[2] - b[2]) > 300 ? 1e9f : sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]));
}

static void rd_fetch(const char* who);

static void tw_hear(const char* who, int to)
{
    if (to == 9 && !g_client)
    {
        rd_fetch(who);
        return;
    }
    if (g_client || to < 0 || to > 2)
        return;
    for (int i = 0; i < 4; i++)
        if (!tw_q[i].who[0] || !strcmp(tw_q[i].who, who))
        {
            snprintf(tw_q[i].who, 40, "%s", who);
            tw_q[i].to = to;
            return;
        }
}

static uint8_t* tr_spawn(uint8_t* cls, const float* t, int local);
#include "ride.c"
#include "wall.c"

static void tw_note(const char* s)
{
    if (g_hosting)
    {
        char m[120];
        snprintf(m, 120, "V|M|%s", s);
        tk_post(m);
    }
    tg_say(s);
}

static uint8_t* el_mem(uint8_t* o, const char* name);

static void tw_way(uint8_t* w)
{
    static uint8_t* was;
    static int gate, amb;
    static DWORD t;
    DWORD now = GetTickCount();
    if (w != was)
    {
        was = w;
        gate = amb = 0;
    }
    if ((gate && amb) || now - t < 700)
        return;
    t = now;
    float z[3];
    if (!gate)
    {
        uint8_t* l = de_alive_of("Map_DT_Approach_TowerInterior_Partitions_ENV_C");
        uint8_t* g = l && actor_world(l) == w ? el_mem(l, "SM_DT_TowerInterior_Level01_Entrance_GateClosed2_ExecuteUbergraph_Map_DT_"
                                                          "Approach_TowerInterior_Partitions_ENV_RefProperty")
                                              : NULL;
        uint8_t* f = g && obj_alive(g) ? de_method(g, "K2_SetActorLocation") : NULL;
        float* q = f ? wa_loc(g) : NULL;
        if (q)
        {
            memcpy(z, q, 12);
            if (z[2] > 0)
            {
                uint8_t p[512] = {0};
                z[2] = -842;
                memcpy(p + ob_at(f, "NewLocation"), z, 12);
                int tp = ob_parm(f, "bTeleport");
                if (tp > 0)
                    p[tp] = 1;
                o_PE(g, f, p);
            }
            q = wa_loc(g);
            gate = q && q[2] < 0;
        }
    }
    if (!amb)
    {
        uint8_t* l = de_alive_of("Map_DT_Approach_NAV_DES_C");
        uint8_t* g =
            l && actor_world(l) == w ? el_mem(l, "AmbushGate_Elevator_ExecuteUbergraph_Map_DT_Approach_NAV_DES_RefProperty") : NULL;
        char a[120];
        if (g && !obj_alive(g))
            g = NULL;
        if (!g)
        {
            uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
            int nn = *(int32_t*)(g_base + 0x69D50A4);
            for (int i = cx_at(CX("Actor", 1), 0); i < nn && !g; i = cx_at(CX("Actor", 1), i + 1))
            {
                uint8_t* q = ch[i >> 16];
                uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
                if (!o || !obj_live(o) || strncmp(cb_name(o, a), "AmbushGate_Elevator", 19) || strstr(a, "RefProperty") ||
                    !cb_is(o, "Actor") || actor_world(o) != w)
                    continue;
                g = o;
            }
        }
        if (g)
        {
            rd_hide(g);
            amb = 1;
            cb_name(*(uint8_t**)(g + 0x10), a);
        }
    }
}

static void rd_fetch(const char* who)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    int f = rd_visit == 1 && rd_st > 0 ? (rd_st == 3 && rd_did > 3 && rd_to ? rd_to : rd_fl) : rd_down ? 0 : -1;
    if (f < 0)
        return;
    for (int i = 0; i < k && i < 8; i++)
    {
        char n[40];
        if (l[i] == me || !de_pawn_name(l[i], n) || strcmp(n, who))
            continue;
        float a[3] = {i & 1 ? 45.f : -45.f, i & 2 ? 45.f : -45.f, 96}, v[3];
        rd_hop = GetTickCount();
        rd_at(rd_c[f], a, v);
        wa_put(l[i], v[0], v[1], v[2]);
    }
}

static float td_at[3] = {25850, -4284, 60};
static int td_have = 1, td_load;

static void td_put(uint8_t* p, int i)
{
    float z[3];
    memcpy(z, td_at, 12);
    z[0] += (float)(i % 3) * 70 - (i ? 70 : 0);
    z[1] += i > 2 ? 70 : 0;
    wa_put(p, z[0], z[1], z[2]);
}

static void td_tick(uint8_t* me, uint8_t* w, DWORD now)
{
    static uint8_t* world;

    static struct
    {
        uint8_t* p;
        int dead;
        DWORD t;
    } d[8];

    static DWORD came, t, seen;
    static int kind, saw;
    if (g_client)
        return;
    char n[80];
    if (w != world)
    {
        world = w;
        came = now;
        td_load = seen && now - seen < 120000;
        seen = 0;
        saw = 0;
        memset(d, 0, sizeof d);
        cb_name(w, n);
        kind = strstr(n, "DT_Approach") ? 1 : strstr(n, "DT_Tower") ? 2 : 0;
        if (!kind)
            td_load = 0;
    }
    if (!kind || now - t < 100)
        return;
    t = now;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    if (kind == 1 && !saw && now - came > 1500)
    {
        saw = 1;
        float* q = wa_loc(me);
        if (q && !rd_down && !td_load)
        {
            memcpy(td_at, q, 12);
            td_have = 1;
        }
    }
    if (td_load && now - came > 1200)
    {
        td_load = 0;
        if (ck_story(152) != 1 || ex_level("TowerMission0"))
            return;
        if (kind == 2)
        {
            rd_down = tw_next = 0;
            ex_go(13);
            return;
        }
        if (td_have)
            for (int i = 0; i < k; i++)
                td_put(l[i], i);
        return;
    }
    if (!tw_mode)
        return;
    int alive = 0, back = -1;
    for (int i = 0; i < k; i++)
    {
        int s = -1, e = -1;
        for (int j = 0; j < 8; j++)
        {
            if (d[j].p == l[i])
                s = j;
            else if (!d[j].p || !obj_alive(d[j].p))
                e = j;
        }
        if (s < 0)
        {
            if (e < 0)
                continue;
            s = e;
            d[s].p = l[i];
            d[s].dead = 0;
        }
        int x = tg_dead(l[i]);
        if (x)
        {
            seen = now;
            d[s].dead = 1;
            d[s].t = now;
        }
        else if (d[s].dead && now - d[s].t > 400)
        {
            d[s].dead = 0;
            back = i;
            if (kind == 1 && td_have)
                td_put(l[i], i);
        }
        else if (!d[s].dead)
            alive++;
    }
    if (back >= 0)
    {
        seen = 0;
        if (kind == 2 && !alive)
        {
            rd_down = tw_next = 0;
            ex_go(13);
        }
    }
}

static void tw_inside(uint8_t* me);

static void tw_tick(void)
{
    static DWORD t, t2, came, gate;
    static uint8_t* world;
    static uint8_t* put[8];
    static int opened, gto;
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    if (!cb_names || !me)
        return;
    uint8_t* w = actor_world(me);
    if (w != world)
    {
        world = w;
        came = now;
        t2 = now + 5000;
        tw_mode = 0;
        tw_first = -1;
        opened = 0;
        gate = 0;
        memset(put, 0, sizeof put);
        memset(tw_q, 0, sizeof tw_q);
        return;
    }
    rd_tick(me, w, now);
    wd_tick(me, w);
    tw_inside(me);
    td_tick(me, w, now);
    if (now - t < 15)
        return;
    t = now;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    if ((int)(now - t2) > 3000)
    {
        t2 = now;
        char n[80];
        cb_name(w, n);
        int ap = strstr(n, "DT_Approach") != NULL, in = !ap && strstr(n, "DT_Tower") != NULL, old = tw_mode;
        if (!ap && !in)
            tw_next = rd_down = 0;
        if (in && rd_st != 3)
            rd_down = 0;
        if (in && rd_visit == 1)
            tw_first = 1;
        if (ap || in)
        {
            int st = ck_story(152);
            if (tw_first < 0 && st >= 0)
            {
                tw_first = st == 1;
            }
        }
        tw_mode = (ap || in) && !gate && ck_story(152) == 1 && (g_client || tw_first == 1) && !ex_level("TowerMission0") ? ap ? 1 : 2 : 0;
    }
    if (!g_client && rd_down && now - came > 700 && now - came < 12000)
    {
        static DWORD pt;
        char wn[80];
        if (now - pt > 300 && strstr(cb_name(w, wn), "DT_Approach"))
        {
            pt = now;
            for (int i = 0; i < k && i < 8; i++)
            {
                float* q = wa_loc(l[i]);
                if (!q || tg_dead(l[i]) || rd_inside(rd_c[0], q) || opened)
                    continue;
                float a[3] = {i & 1 ? 45.f : -45.f, i & 2 ? 45.f : -45.f, 96}, v[3];
                if (k == 1)
                    a[0] = a[1] = 0;
                rd_at(rd_c[0], a, v);
                int r = wa_put(l[i], v[0], v[1], v[2]);
            }
        }
    }
    {
        static uint8_t* lw;
        if (rd_down && lw != w && now - came > 700 && now - came < 12000)
        {
            float* q = wa_loc(me);
            char wn[80];
            if (q && rd_inside(rd_c[0], q) && strstr(cb_name(w, wn), "DT_Approach"))
            {
                lw = w;
                rd_look(rd_c[0][3]);
            }
        }
    }
    {
        char wn[80];
        if (rd_down && now - came > 700 && now - came < 30000 && strstr(cb_name(w, wn), "DT_Approach"))
            rd_lost(me, rd_c[0], 0, now);
    }
    if (gate && !g_client && now - gate > 2600)
    {
        gate = 0;
        tw_next = gto;
        ex_go(14);
        return;
    }
    {
        static DWORD gc;
        if (tw_mode == 1 && gc != came)
        {
            gc = came;
            rd_gold(rd_c[0]);
        }
    }
    if (tw_mode == 1)
        tw_way(w);
    float* z = wa_loc(me);
    if (!tw_mode || !z)
        return;
    if (tw_mode == 1 && !opened && !g_client)
        for (int i = 0; i < k; i++)
        {
            float* q = wa_loc(l[i]);
            if (q && tw_d(q, tw_in) < 2000)
            {
                opened = 1;
                if (g_hosting)
                    tk_post("V|Z|0|3");
                rd_ground(1);
                break;
            }
        }
    if (rd_visit == 1)
        return;
    int pr = rd_push(me, rd_inside(rd_c[0], z) ? rd_c[0] : NULL);
    if (pr > 0)
    {
        char m2[40] = "me";
        de_pawn_name(me, m2);
        rd_ear = 0;
        rd_sound("Button", 0);
        if (g_client)
        {
            char m[80];
            snprintf(m, 80, "V|N|%s|%d", m2, pr);
            tk_post(m);
        }
        else
            tw_hear(m2, pr);
    }
    if (g_client || gate)
        return;
    for (int i = 0; i < 4; i++)
        if (tw_q[i].who[0])
        {
            int to = tw_q[i].to;
            tw_q[i].who[0] = 0;
            if (ck_story(152) != 1 || tw_first != 1 || ex_level("TowerMission0"))
            {
                continue;
            }
            if (to < 1)
                continue;
            int in, al = rd_everyone(me, rd_c[0], &in);
            if (in < al)
            {
                char m[90];
                snprintf(m, 90, "All players must be in the elevator: %d/%d", in, al);
                tw_note(m);
                continue;
            }
            gate = now;
            gto = to;
            rd_ground(0);
            if (g_hosting)
                tk_post("V|Z|0|2");
        }
}

static void tw_inside(uint8_t* me)
{
    if (rd_visit != 1 || rd_st < 2)
        return;
    float* z = wa_loc(me);
    if (!z)
        return;
    int c = rd_car(z), fl = fabsf(z[2] - 13200) < 350 ? 1 : fabsf(z[2] - 16230) < 350 ? 2 : 0, to = -1, in = 0;
    int p = rd_push(me, c ? rd_c[c] : NULL);
    if (p >= 0 && c && p != (rd_st == 3 ? rd_to : rd_fl))
    {
        to = p;
        in = 1;
    }
    if (!c && fl && fl != (rd_st == 3 ? rd_to : rd_fl) && rd_ring(me, fl))
        to = fl;
    if (to >= 0)
    {
        char m2[40] = "me";
        de_pawn_name(me, m2);
        int e = rd_ear;
        rd_ear = c ? c : fl ? fl : rd_ear;
        rd_sound("Button", 0);
        rd_ear = e;
        if (g_client)
        {
            char m[80];
            snprintf(m, 80, "V|N|%s|%d", m2, to);
            tk_post(m);
        }
        else
            rd_ask(to, in);
    }
    if (g_client)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    for (int i = 0; i < 4; i++)
        if (tw_q[i].who[0])
        {
            int in2 = 0;
            for (int j = 0; j < k; j++)
            {
                char n[40];
                if (de_pawn_name(l[j], n) && !strcmp(n, tw_q[i].who))
                    in2 = rd_car(wa_loc(l[j])) != 0;
            }
            rd_ask(tw_q[i].to, in2);
            tw_q[i].who[0] = 0;
        }
}

static const char* const pe_cls[2] = {"/Game/Blueprints/Characters/BP_TWD_EnemySurvivor_Beggar.BP_TWD_EnemySurvivor_Beggar_C",
                                      "/Game/Blueprints/Characters/BP_TWD_EnemySurvivor_Shakedown.BP_TWD_EnemySurvivor_Shakedown_C"};

static int pe_ask(uint8_t* o, const char* fn)
{
    uint8_t* f = o ? de_method(o, fn) : NULL;
    if (!f)
        return -9;
    _Alignas(16) uint8_t p[256] = {0};
    o_PE(o, f, p);
    return p[*(uint16_t*)(f + 0xB8)];
}

static uint8_t* pe_mind(uint8_t* o)
{
    uint8_t p[32] = {0};
    return de_call(o, "GetPersonality", p) ? *(uint8_t**)p : NULL;
}

static uint8_t* pe_make(int kind, const float* at, float yaw)
{
    uint8_t* sm = de_alive_of("TWDSpawnManager");
    uint8_t* c = de_load(pe_cls[kind]);
    uint8_t* f = sm ? de_method(sm, "RequestActor") : NULL;
    if (!c || !f)
    {
        return NULL;
    }
    _Alignas(16) uint8_t p[256] = {0};
    float h = yaw * .0087266f, x[12] = {0, 0, sinf(h), cosf(h), at[0], at[1], at[2] + 20, 0, 1, 1, 1, 0};
    *(uint8_t**)(p + ob_at(f, "SpawnClass")) = c;
    memcpy(p + ob_at(f, "SpawnTransform"), x, 48);
    o_PE(sm, f, p);
    uint8_t* o = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    if (!o)
    {
        o = gu_spawn(gu_pawn(), c);
        if (o)
            wa_put(o, at[0], at[1], at[2] + 20);
    }
    if (o && obj_alive(o) && !de_member(o, "Controller"))
    {
        uint8_t q[16] = {0};
        de_call(o, "SpawnDefaultController", q);
    }
    return o;
}

static uint8_t* pe_one(int kind, const float* at, float yaw)
{
    uint8_t* o = NULL;
    for (int i = 0; i < 12; i++)
    {
        o = pe_make(kind, at, yaw);
        if (!o || !kind || !obj_alive(o))
            return o;
        if (pe_ask(o, "DoesRequireInventory") == 1)
        {
            return o;
        }
        if (i < 11)
        {
            uint8_t q[16] = {0};
            de_call(o, "K2_DestroyActor", q);
        }
    }
    uint8_t q[16] = {0};
    de_call(o, "K2_DestroyActor", q);
    return NULL;
}

static struct
{
    uint8_t* m;
    DWORD t;
} pe_fl[8];

static void pe_stay(uint8_t* m, uint8_t* f, uint8_t* parms)
{
    uint8_t* r = parms + *(uint16_t*)(f + 0xB8);
    if (!*r || !cb_is(m, "BP_Personality_Beggar_C") || wa_bit(m, "bBegIntroBarkDone") == 1 || pe_ask(m, "TookDamage") == 1 ||
        pe_ask(m, "IsTargetPlayer") != 1)
        return;
    int s = -1;
    DWORD now = GetTickCount();
    for (int i = 0; i < 8; i++)
        if (pe_fl[i].m == m)
            s = i;
    for (int i = 0; i < 8 && s < 0; i++)
        if (!pe_fl[i].m || now - pe_fl[i].t > 60000)
        {
            s = i;
            pe_fl[i].m = m;
            pe_fl[i].t = now;
        }
    if (s >= 0 && now - pe_fl[s].t < 25000)
        *r = 0;
}

static int pe_count(int kind)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), c = 0;
    uint8_t* w = actor_world(gu_pawn());
    for (int i = cx_at(cx_f(kind ? "BP_TWD_EnemySurvivor_Shakedown_C" : "BP_TWD_EnemySurvivor_Beggar_C", 1), 0); i < nn;
         i = cx_at(cx_f(kind ? "BP_TWD_EnemySurvivor_Shakedown_C" : "BP_TWD_EnemySurvivor_Beggar_C", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && obj_live(o) && cb_is(o, kind ? "BP_TWD_EnemySurvivor_Shakedown_C" : "BP_TWD_EnemySurvivor_Beggar_C") &&
            actor_world(o) == w && wa_bit(o, "bHidden") != 1)
            c++;
    }
    return c;
}

static int pe_spot(float* out)
{
    uint8_t* base = de_object("SDIActorSpawner");
    uint8_t* me = gu_pawn();
    if (!base || !me)
        return 0;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), got = 0;
    char a[80];
    uint8_t* w = actor_world(me);
    for (int i = cx_at(CX("SDIActorSpawner", 1), 0); i < nn; i = cx_at(CX("SDIActorSpawner", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !sc_isspot(o, base) || actor_world(o) != w)
            continue;
        uint8_t** tg;
        int nt = sc_arr(o, "SpawnTags", &tg), ai = 0;
        for (int j = 0; j < nt && j < 6; j++)
            if (!strncmp(cb_name((uint8_t*)tg + j * 8 - 0x18, a), "AI", 2))
                ai = 1;
        if (!ai)
            continue;
        float* z = wa_loc(o);
        if (!z)
            continue;
        float md = 1e9f;
        int bad = 0;
        for (int j = 0; j < k; j++)
        {
            float* c = wa_loc(l[j]);
            if (!c)
                continue;
            float d = sqrtf((c[0] - z[0]) * (c[0] - z[0]) + (c[1] - z[1]) * (c[1] - z[1]));
            if (d < md)
                md = d;
            if (d < 2800)
                bad = 1;
        }
        if (bad || md > 9000)
            continue;
        if (rand() % ++got == 0)
            memcpy(out, z, 12);
    }
    return got;
}

static void pe_link(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 2000)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_client)
        return;
    int i = 0;
    uint8_t* o;
    char c[80];
    g_pe_flee = NULL;
    while ((o = gx_next(&i, cx_f("BP_TWD_EnemySurvivor_Beggar_C", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != actor_world(me) || !cb_is(o, "BP_TWD_EnemySurvivor_Beggar_C"))
            continue;
        uint8_t* m = pe_mind(o);
        if (!m || !obj_alive(m) || strcmp(cb_name(*(uint8_t**)(m + 0x10), c), "BP_Personality_Beggar_C"))
            continue;
        g_pe_flee = de_method(m, "ShouldFlee");
        return;
    }
}

static void pe_tick(void)
{
    pe_link();
    static DWORD t, from;
    static uint8_t* world;
    static int done, want[2];
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_client || g_solo)
        return;
    uint8_t* w = actor_world(me);
    if (w != world)
    {
        world = w;
        from = t = now;
        done = 0;
        want[0] = rand() % 100 < 55;
        want[1] = rand() % 100 < 40;
        char mn[80];
        cb_name(w, mn);
        if (strstr(mn, "Map_Master") && !strstr(mn, "Tower") && !strstr(mn, "Hub") && !strstr(mn, "FQ_Hotel") && !strstr(mn, "Prologue") &&
            !strstr(mn, "WaveMode"))
            for (int i = 0; i < 2; i++)
            {
                uint8_t* c = de_load(pe_cls[i]);
                if (c)
                {
                    int32_t ix = *(int32_t*)(c + 0xC);
                    InterlockedOr((volatile LONG*)((*(uint8_t***)(g_base + 0x69D5090))[ix >> 16] + (size_t)(ix & 0xFFFF) * 0x18 + 8),
                                  1 << 30);
                }
            }
        return;
    }
    if (done)
        return;
    int early = now - from < 5000;
    if (early ? now - from < 700 || now - t < 300 : now - from < 25000)
        return;
    t = now;
    char n[80];
    cb_name(w, n);
    done = !early;
    if (!strstr(n, "Map_Master") || strstr(n, "Tower") || strstr(n, "Hub") || strstr(n, "WaveMode") || strstr(n, "FQ_Hotel") ||
        strstr(n, "Prologue") || strstr(n, "Prelude") || strstr(n, "Tutorial"))
        return;
    if (!sc_here(me))
    {
        done = 0;
        return;
    }
    int m = 100, b = pe_count(0), s = pe_count(1);
    float at[3];
    (void)m;
    if (b)
        want[0] = 0;
    if (s)
        want[1] = 0;
    if (want[0] && pe_spot(at))
    {
        want[0] = 0;
        pe_one(0, at, (float)(rand() % 360));
    }
    if (want[1] && pe_spot(at))
    {
        want[1] = 0;
        pe_one(1, at, (float)(rand() % 360));
    }
    if (!want[0] && !want[1])
        done = 1;
}

static int my_war(uint8_t* w), my_calm;
static void my_fight(uint8_t* w, int calm);

static uint8_t* ec_lv(uint8_t* me)
{
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("CH2_Hub_Dissidents_C", 0))))
        if (obj_alive(o) && actor_world(o) == actor_world(me))
            return o;
    return NULL;
}

static uint8_t* ec_get(uint8_t* lv, const char* n)
{
    char b[160];
    snprintf(b, 160, "%s_ExecuteUbergraph_CH2_Hub_Dissidents_RefProperty", n);
    uint8_t* o = de_member(lv, b);
    return o && obj_alive(o) ? o : NULL;
}


static uint8_t* ec_anim(uint8_t* e)
{
    uint8_t* m = de_member(e, "Mesh");
    uint64_t r[4] = {0};
    uint8_t* an = m && de_call(m, "GetAnimInstance", r) ? (uint8_t*)r[0] : NULL;
    return an && obj_alive(an) ? an : NULL;
}

static int ec_on(uint8_t* an, uint8_t* mon)
{
    uint8_t* f = an && mon ? de_method(an, "Montage_IsPlaying") : NULL;
    if (!f)
        return 0;
    uint8_t p[64] = {0};
    memcpy(p, &mon, 8);
    o_PE(an, f, p);
    return p[*(uint16_t*)(f + 0xB8)] & 1;
}

static void ec_free(uint8_t* lv)
{
    static const char* const n[3] = {"FixEchosLocTimer1", "FixEchosLocTimer2", "FixBarnesLocTimer1"};
    uint8_t* k = de_object("Default__KismetSystemLibrary");
    uint8_t* f = k ? de_method(k, "K2_ClearTimerHandle") : NULL;
    if (!f)
        return;
    for (int i = 0; i < 3; i++)
    {
        int o = cb_prop(lv, n[i]);
        if (!o || !*(uint64_t*)(lv + o))
            continue;
        uint8_t p[64] = {0};
        memcpy(p + ob_at(f, "WorldContextObject"), &lv, 8);
        memcpy(p + ob_at(f, "Handle"), lv + o, 8);
        o_PE(k, f, p);
        memset(lv + o, 0, 8);
    }
}

static uint8_t* ec_still[2];

static void ec_lock(uint8_t* e, int k, int on)
{
    uint8_t* mv = de_member(e, "CharacterMovement");
    int mo = mv ? cb_prop(mv, "MovementMode") : 0;
    if (!mo)
        return;
    if (on)
    {
        if (mv[mo] != 0)
        {
            uint8_t q[16] = {0};
            de_call(mv, "DisableMovement", q);
            de_call(mv, "StopMovementImmediately", q);
        }
        ec_still[k] = e;
    }
    else if (ec_still[k] == e)
    {
        ec_still[k] = NULL;
        if (mv[mo] == 0)
        {
            uint8_t q[16] = {0};
            q[0] = 1;
            de_call(mv, "SetMovementMode", q);
        }
    }
}

static uint8_t* ec_now(uint8_t* e)
{
    char a[80];
    uint8_t q[32] = {0};
    uint8_t* m = de_call(e, "GetCurrentMontage", q) ? *(uint8_t**)q : NULL;
    return m && obj_alive(m) && cb_is(m, "AnimMontage") && strncmp(cb_name(m, a), "ADD_", 4) ? m : NULL;
}

static float ec_far(uint8_t* a, uint8_t* b)
{
    HiTf x, y;
    return a && b && hi_tf(a, "GetTransform", &x) && hi_tf(b, "GetTransform", &y)
               ? hypotf(x.p[0] - y.p[0], x.p[1] - y.p[1]) + (fabsf(x.p[2] - y.p[2]) > 130 ? 1e6f : 0)
               : 1e9f;
}

static void ec_keep(uint8_t* me)
{
    static const struct
    {
        const char *who, *mark, *go;
        int k;
    } v[4] = {{"DLC2_NPC_Echo", "DLC2_Echo_Visit_1A_Mark_2", "EchoPlacesVisit2A", 0},
              {"DLC2_NPC_Echo", "DLC2_Echo_Visit_1A_Mark_3", "DissidentOnlyEcho", 0},
              {"DLC2_NPC_Barnes", "DLC2_Barnes_Visit_1A_Mark_2", "BarnesPlacesVisit2A", 1},
              {"DLC2_NPC_Barnes", "DLC2_Barnes_Visit_1A_Mark_01", "BarnesPlacesVisit1A", 1}};

    static const char* const who3[3] = {"DLC2_NPC_Echo", "DLC2_NPC_Barnes", "DLC2_NPC_Sable"};
    static DWORD t, look, off[4], asked[4];
    static uint8_t *lv, *fight, *exp[4];
    static int said, was[2] = {-1, -1};
    DWORD now = GetTickCount();
    if (!me || now - t < 200)
        return;
    t = now;
    char a[80];
    if (!strstr(cb_name(actor_world(me), a), "Hub"))
    {
        lv = NULL;
        return;
    }
    if (!lv || !obj_alive(lv) || actor_world(lv) != actor_world(me))
    {
        lv = NULL;
        if (now - look < 1500)
            return;
        look = now;
        lv = ec_lv(me);
        memset(off, 0, sizeof off);
        memset(asked, 0, sizeof asked);
        memset(exp, 0, sizeof exp);
        was[0] = was[1] = -1;
        fight = NULL;
        if (!lv)
            return;
    }
    if (g_client)
        ec_free(lv);
    int fj = fight == lv;
    if (fight == lv)
    {
        int c = 0;
        for (int i = 0; i < 3; i++)
        {
            uint8_t* e = ec_get(lv, who3[i]);
            if (!e || tg_dead(e))
                continue;
            uint8_t* cur = ec_now(e);
            if (!g_client)
            {
                if (cur)
                    c |= 1 << i;
            }
            else if (cur && !(my_calm & 1 << i))
            {
                char p9[460];
                uint8_t q[32] = {0};
                uint8_t* pk = *(uint8_t**)(cur + 0x20);
                if (pk && gr_name(pk, p9, 460) && strstr(p9, "_Scenes/"))
                    de_call(e, "StopAnimMontage", q);
            }
        }
        my_fight(actor_world(me), c);
        if (!g_client || !my_calm)
            return;
    }
    if (g_client && fight != lv && my_war(actor_world(me)))
    {
        fight = lv;
        return;
    }
    for (int i = 0; i < 3 && !g_client; i++)
    {
        uint8_t* e = ec_get(lv, who3[i]);
        uint8_t* m = e ? pe_mind(e) : NULL;
        if (e && (tg_dead(e) || (m && obj_alive(m) && (pe_ask(m, "TookDamage") == 1 || pe_ask(m, "GetCharacterReaction") == 1))))
            fight = lv;
    }
    if (fight == lv && !fj)
    {
        for (int i = 0; i < 2 && !g_client; i++)
        {
            uint8_t* e = ec_get(lv, who3[i]);
            if (e && !tg_dead(e))
                ec_lock(e, i, 0);
        };
        return;
    }
    for (int k = 0; k < 2; k++)
    {
        if (fight == lv && !(my_calm & 1 << k))
            continue;
        uint8_t* e = ec_get(lv, who3[k]);
        if (!e || wa_bit(e, "bHidden") == 1 || tg_dead(e))
            continue;
        int s = -1;
        float bd = 72;
        for (int i = 0; i < 4; i++)
            if (v[i].k == k)
            {
                float d = ec_far(e, ec_get(lv, v[i].mark));
                if (d < bd)
                {
                    bd = d;
                    s = i;
                }
            }
        if (!k && s != 1)
        {
            float one = ec_far(e, ec_get(lv, "DLC2_Echo_Visit_1A_Mark_01"));
            if (g_client ? one < bd : ec_far(ec_get(lv, "DLC2_EchoChair"), ec_get(lv, "DLC2_EchoChair_Mark_2")) > 10)
                s = -1;
            else if (!g_client && bd < 72)
                s = 0;
        }
        if (s < 0)
        {
            was[k] = -1;
            continue;
        }
        uint8_t* mk = ec_get(lv, v[s].mark);
        if (!g_client)
        {
            ec_lock(e, k, 1);
            if (bd > 3)
            {
                HiTf x, y;
                uint8_t* f = de_method(e, "K2_SetActorTransform");
                if (f && hi_tf(e, "GetTransform", &x) && hi_tf(mk, "GetTransform", &y))
                {
                    _Alignas(16) uint8_t q[512] = {0};
                    memcpy(y.s, x.s, 12);
                    memcpy(q + ob_at(f, "NewTransform"), &y, 48);
                    q[ob_at(f, "bTeleport")] = 1;
                    o_PE(e, f, q);
                }
            }
        }
        uint8_t* an = ec_anim(e);
        uint8_t* cur = ec_now(e);
        if (!an)
            continue;
        if (was[k] != s)
        {
            was[k] = s;
            off[s] = 0;
            exp[s] = NULL;
            asked[s] = 0;
        }
        if (exp[s] && !obj_alive(exp[s]))
            exp[s] = NULL;
        if (!exp[s])
        {
            if (g_client && !asked[s])
            {
                asked[s] = now;
                uint8_t w[64] = {0};
                de_call(lv, v[s].go, w);
                ec_free(lv);
            }
            else if (cur && (!g_client || now - asked[s] > 250))
                exp[s] = cur;
            continue;
        }
        if (ec_on(an, exp[s]) || cur)
        {
            off[s] = 0;
            continue;
        }
        if (!off[s])
        {
            off[s] = now;
            continue;
        }
        if (now - off[s] < 700)
            continue;
        off[s] = 0;
        uint8_t w[64] = {0};
        de_call(lv, v[s].go, w);
        if (g_client)
            ec_free(lv);
    }
}

static const char* const ht_n[2] = {"BP_AlterHat_C", "BP_FisherMansHat_C"};
static const char* const ht_p[2] = {"/Game/HVS_Content/Blueprints/Interactables/BP_AlterHat.BP_AlterHat_C",
                                    "/Game/HVS_Content/Blueprints/Interactables/BP_FisherMansHat.BP_FisherMansHat_C"};
static float ht_up = 9.f, ht_fw = 0, ht_yaw = 0;

static struct
{
    char who[40];
    int hat;
    uint8_t *act, *pawn;
    DWORD t;
} ht[8];

static uint8_t* ht_world;

static int ht_kind(uint8_t* o)
{
    for (int i = 0; i < 2; i++)
        if (cb_is(o, ht_n[i]))
            return i + 1;
    return 0;
}

static void ht_file(const char* who, wchar_t* p)
{
    wchar_t d[MAX_PATH];
    players_dir(g_slot, d);
    char s[80];
    int k = 0;
    for (const char* q = who; *q && k < 40; q++)
        if (isalnum((unsigned char)*q))
            s[k++] = *q;
    s[k] = 0;
    _snwprintf(p, MAX_PATH, L"%ls\\hat_%hs.txt", d, s);
}

static void ht_save(const char* who, int hat)
{
    if (!g_hosting || g_slot < 1 || g_slot > 3)
        return;
    wchar_t p[MAX_PATH], d[MAX_PATH];
    players_dir(g_slot, d);
    mk_dirs(d);
    ht_file(who, p);
    char b[4] = {(char)('0' + hat), 0};
    write_all(p, (const uint8_t*)b, 1);
}

static int ht_load(const char* who)
{
    wchar_t p[MAX_PATH];
    ht_file(who, p);
    size_t n = 0;
    uint8_t* b = read_all(p, &n);
    int h = b && n ? b[0] - '0' : 0;
    free(b);
    return h == 1 || h == 2 ? h : 0;
}

static uint8_t* ht_near(int kind, uint8_t* pawn, float max)
{
    float* z = wa_loc(pawn);
    uint8_t* b = NULL;
    if (!z)
        return NULL;
    for (int i = 0; i < g_skn[SK_HAT]; i++)
    {
        uint8_t* o = g_sk[SK_HAT][i];
        if (!obj_alive(o) || actor_world(o) != actor_world(pawn) || ht_kind(o) != kind)
            continue;
        int used = 0;
        for (int j = 0; j < 8; j++)
            if (ht[j].act == o)
                used = 1;
        uint8_t* h = cb_held_by(o);
        if (used || (h && obj_alive(h)))
            continue;
        uint8_t r[32] = {0};
        de_call(o, "IsInsideInventory", r);
        if (r[0])
            continue;
        float* c = wa_loc(o);
        if (!c)
            continue;
        float d = sqrtf((c[0] - z[0]) * (c[0] - z[0]) + (c[1] - z[1]) * (c[1] - z[1]) + (c[2] - z[2]) * (c[2] - z[2]));
        if (d < max)
        {
            max = d;
            b = o;
        }
    }
    return b;
}

static void ht_still(uint8_t* o, int on, int mine);

static int ht_full(void)
{
    static const char* const c[17] = {"te1", "te2", "te3", "te4",      "tg1",  "tg2",    "tg3",   "tg4",  "re1",
                                      "re2", "re3", "re4", "whistles", "echo", "axeman", "casey", "henri"};
    int i = av_find(g_me.npc);
    if (i < 0 || (g_av_eff[0] && strcmp(g_av_eff, k_av[i].name)))
        return 0;
    for (int k = 0; k < 17; k++)
        if (!strcmp(c[k], k_av[i].id))
            return 1;
    return 0;
}

static void cl_gone(uint8_t* a);

static void ht_set(const char* who, int hat)
{
    int f = -1;
    for (int i = 0; i < 8; i++)
        if (!strcmp(ht[i].who, who))
            f = i;
    if (f < 0 && !hat)
        return;
    for (int i = 0; i < 8 && f < 0; i++)
        if (!ht[i].who[0] || (!ht[i].hat && !ht[i].act))
            f = i;
    if (f < 0 || (ht[f].hat == hat && !strcmp(ht[f].who, who)))
        return;
    if (ht[f].act && obj_alive(ht[f].act) && !strcmp(ht[f].who, who))
        ht_still(ht[f].act, 0, 0);
    memset(&ht[f], 0, sizeof ht[f]);
    snprintf(ht[f].who, 40, "%s", who);
    ht[f].hat = hat;
}

static int ht_on(const char* who)
{
    for (int i = 0; i < 8; i++)
        if (ht[i].hat && ht[i].act && !strcmp(ht[i].who, who))
            return 1;
    return 0;
}

static void ht_say(const char* who, int hat)
{
    char m[80];
    snprintf(m, 80, "V|H|%s|%d", who, hat);
    tk_post(m);
}

static void ht_lost(const char* who, int hat)
{
    for (int i = 0; i < 8; i++)
        if (ht[i].act && !strcmp(ht[i].who, who))
        {
            if (!g_client && obj_alive(ht[i].act))
                cl_gone(ht[i].act);
            ht[i].act = NULL;
        }
    ht_set(who, 0);
    ht_save(who, hat + 2);
}

static void ht_bag(uint8_t* pawn)
{
    char n[40];
    if (!g_hosting || !pawn || !de_pawn_name(pawn, n))
        return;
    wchar_t w[MAX_PATH];
    ht_file(n, w);
    size_t z = 0;
    uint8_t* b = read_all(w, &z);
    int h = b && z ? b[0] - '2' : 0;
    free(b);
    if (h != 1 && h != 2)
        return;
    uint8_t* c = de_load(ht_p[h - 1]);
    uint8_t* o = c ? gu_spawn(pawn, c) : NULL;
    if (o)
        ht_save(n, 0);
}

static void ht_hear(const char* who, int hat)
{
    if (hat < 0 || hat > 4 || strlen(who) > 39)
        return;
    if (hat > 2)
    {
        if (!g_hosting)
            return;
        ht_lost(who, hat - 2);
        ht_say(who, 0);
        return;
    }
    ht_set(who, hat);
    if (g_hosting)
    {
        ht_save(who, hat);
        ht_say(who, hat);
    }
}

static float ht_o[2][6] = {{6.3f, 2.2f, 5, 90, 17, 1.15f}, {6.2f, 1.6f, -4, 90, 13, 1.21f}};

static int ht_skull(uint8_t* pawn, float* at, float* up, float* fw)
{
    static uint64_t hd;
    if (!hd)
        hd = gu_name("head");
    uint8_t *av = NULL, *sy = NULL;
    for (int j = 0; j < g_skn[SK_SYNC] && !av; j++)
    {
        uint8_t* y = g_sk[SK_SYNC][j];
        if (obj_alive(y) && de_member(y, "OwnerChar") == pawn)
        {
            sy = y;
            av = de_member(y, "Avatar");
        }
    }
    if (!av || !obj_alive(av))
        return 0;
    ObSec* e0 = NULL;
    for (int j = 0; j < g_obn; j++)
    {
        ObSec* e = g_ob[j];
        if (!e->own && e->ok == 1 && e->p && obj_alive(e->p) && wa_bit(e->p, "bVisible") == 1 && wa_bit(e->p, "bHiddenInGame") != 1 &&
            (e->f == av || e->leader == av || e->act == sy) && ob_index(e->p, hd) >= 0)
        {
            av = e->p;
            e0 = e;
            break;
        }
    }
    ObT h;
    if (!ob_sock_w(av, hd, &h) || fabsf(h.t[0]) + fabsf(h.t[1]) < 1)
        return 0;
    memcpy(at, h.t, 12);
    float r[4] = {0};
    if (!sc_vec(pawn, "K2_GetActorRotation", r))
        return 0;
    float f[3] = {cosf(r[1] * .0174533f), sinf(r[1] * .0174533f), 0};
    if (e0)
    {
        int k = ob_index(e0->p, hd);
        float q[4];
        if (k >= 0 && k < e0->n)
        {
            memcpy(q, e0->ref[k].q, 16);
            int g = 0;
            for (int j = e0->par[k]; j >= 0 && j < e0->n && g++ < 40; j = e0->par[j])
            {
                float w[4];
                q_mul(e0->ref[j].q, q, w);
                memcpy(q, w, 16);
            }
            float iv[4], dl[4], z[3] = {0, 0, 1}, best = -2;
            static int side = 2;
            q_inv(q, iv);
            q_mul(h.q, iv, dl);
            q_rot(dl, z, up);
            if (up[2] > .75f)
                for (int j = 0; j < 4; j++)
                {
                    float c[3] = {j == 0 ? 1.f : j == 1 ? -1.f : 0, j == 2 ? 1.f : j == 3 ? -1.f : 0, 0}, v[3];
                    q_rot(dl, c, v);
                    float d = v[0] * f[0] + v[1] * f[1];
                    if (d > best)
                    {
                        best = d;
                        if (d > .8f)
                            side = j;
                    }
                }
            float c[3] = {side == 0 ? 1.f : side == 1 ? -1.f : 0, side == 2 ? 1.f : side == 3 ? -1.f : 0, 0};
            q_rot(dl, c, fw);
            if (v_len(up) > .9f && v_len(fw) > .9f)
                return 1;
        }
    }
    up[0] = up[1] = 0;
    up[2] = 1;
    memcpy(fw, f, 12);
    return 1;
}

static void ht_axes(const float* x, const float* z, float* r)
{
    r[0] = atan2f(x[2], sqrtf(x[0] * x[0] + x[1] * x[1])) * 57.29578f;
    r[1] = atan2f(x[1], x[0]) * 57.29578f;
    float y[3] = {z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]}, a = r[1] * .0174533f,
          s0[3] = {-sinf(a), cosf(a), 0}, p = r[0] * .0174533f, u0[3] = {-sinf(p) * cosf(a), -sinf(p) * sinf(a), cosf(p)};
    r[2] = atan2f(-v_dot(y, u0), v_dot(y, s0)) * 57.29578f;
    r[2] = -r[2];
    r[2] = -r[2];
}

static void ht_place(int i, uint8_t* me, const float* cam, const float* crt)
{
    uint8_t* o = ht[i].act;
    const float* k = ht_o[ht[i].hat == 2];
    float at[3], up[3] = {0, 0, 1}, fw[3], rot[3];
    if (ht[i].pawn == me)
    {
        memcpy(at, cam, 12);
        at[2] -= 8;
        float a = crt[1] * .0174533f;
        fw[0] = cosf(a);
        fw[1] = sinf(a);
        fw[2] = 0;
    }
    else if (!ht_skull(ht[i].pawn, at, up, fw))
        return;
    float sd[3] = {up[1] * fw[2] - up[2] * fw[1], up[2] * fw[0] - up[0] * fw[2], up[0] * fw[1] - up[1] * fw[0]};
    for (int c = 0; c < 3; c++)
        at[c] += up[c] * k[0] + fw[c] * k[1];
    {
        float cr2 = cosf(k[2] * .0174533f), sr = sinf(k[2] * .0174533f);
        for (int c = 0; c < 3; c++)
        {
            float u = up[c], d = sd[c];
            up[c] = u * cr2 + d * sr;
            sd[c] = d * cr2 - u * sr;
        }
    }
    float ca = cosf(k[3] * .0174533f), sa = sinf(k[3] * .0174533f), cp = cosf(k[4] * .0174533f), sp = sinf(k[4] * .0174533f), x[3], z[3];
    for (int c = 0; c < 3; c++)
    {
        float f = fw[c] * cp + up[c] * sp;
        z[c] = up[c] * cp - fw[c] * sp;
        x[c] = f * ca + sd[c] * sa;
    }
    ht_axes(x, z, rot);
    uint8_t* f = de_method(o, "K2_SetActorLocationAndRotation");
    if (!f)
        return;
    uint8_t p[512] = {0};
    memcpy(p + ob_at(f, "NewLocation"), at, 12);
    memcpy(p + ob_at(f, "NewRotation"), rot, 12);
    int tp = ob_parm(f, "bTeleport");
    if (tp > 0)
        p[tp] = 1;
    o_PE(o, f, p);
    static DWORD sz[8];
    DWORD nw = GetTickCount();
    if (nw - sz[i] > 500)
    {
        sz[i] = nw;
        float sc[4] = {k[5], k[5], k[5]};
        de_call(o, "SetActorScale3D", sc);
    }
}

typedef struct
{
    uint8_t *o, *c;
    uint8_t en, r[32];
} HtSolid;

static HtSolid ht_s[24];

static void ht_solid(uint8_t* o, int on, int mine)
{
    if (!on)
    {
        for (int i = 0; i < 24; i++)
        {
            HtSolid* e = &ht_s[i];
            if (e->o != o)
                continue;
            if (e->c && obj_alive(e->c))
            {
                uint8_t p[16] = {0};
                p[0] = e->en;
                de_call(e->c, "SetCollisionEnabled", p);
                uint8_t* f = de_method(e->c, "SetCollisionResponseToChannel");
                for (int k = 0; f && k < 32; k++)
                {
                    memset(p, 0, 16);
                    p[0] = (uint8_t)k;
                    p[1] = e->r[k];
                    o_PE(e->c, f, p);
                }
            }
            memset(e, 0, sizeof *e);
        }
        return;
    }
    for (int i = 0; i < 24; i++)
    {
        if (ht_s[i].o && !obj_alive(ht_s[i].o))
            memset(&ht_s[i], 0, sizeof ht_s[i]);
        if (ht_s[i].o == o)
            return;
    }
    int k = 0, n = 0;
    uint8_t* c;
    while ((c = gx_next(&k, CX("PrimitiveComponent", 1))))
    {
        if (*(uint8_t**)(c + 0x20) != o || !obj_alive(c))
            continue;
        uint8_t *g = de_method(c, "GetCollisionEnabled"), *q = de_method(c, "GetCollisionResponseToChannel"), p[16] = {0};
        if (!g || !q)
            continue;
        o_PE(c, g, p);
        if (!p[0])
            continue;
        HtSolid* e = NULL;
        for (int i = 0; i < 24 && !e; i++)
            if (!ht_s[i].o)
                e = &ht_s[i];
        if (!e)
            return;
        e->o = o;
        e->c = c;
        e->en = p[0];
        for (int h = 0; h < 32; h++)
        {
            memset(p, 0, 16);
            p[0] = (uint8_t)h;
            o_PE(c, q, p);
            e->r[h] = p[1];
        }
        memset(p, 0, 16);
        p[0] = mine != 0;
        de_call(c, "SetCollisionEnabled", p);
        uint8_t* f = de_method(c, "SetCollisionResponseToChannel");
        for (int h = 0; f && h < 32; h++)
            if (e->r[h] == 2)
            {
                memset(p, 0, 16);
                p[0] = (uint8_t)h;
                p[1] = 1;
                o_PE(c, f, p);
            }
        n++;
    }
}

static void ht_still(uint8_t* o, int on, int mine)
{
    ht_solid(o, on, mine);
    if (!on)
    {
        float sc[4] = {1, 1, 1};
        de_call(o, "SetActorScale3D", sc);
    }
    uint8_t* m = de_member(o, "BP_Mesh");
    if (!m || !obj_alive(m))
        m = *(uint8_t**)(o + 0x138);
    if (!m)
        return;
    uint8_t p[64] = {0};
    {
        uint8_t* h = cb_held_by(o);
        p[0] = !on && !(h && obj_alive(h));
    }
    de_call(m, "SetSimulatePhysics", p);
    memset(p, 0, 64);
    p[0] = !(on && mine);
    p[1] = 1;
    de_call(m, "SetVisibility", p);
    if (on && !mine && wa_bit(m, "bHiddenInGame") == 1)
        sm_show(o);
    if (!g_client)
    {
        memset(p, 0, 64);
        p[0] = !on;
        de_call(o, "SetReplicateMovement", p);
    }
}

static void ht_tick(void)
{
    static DWORD t, st;
    static uint8_t* held;
    static int hk;
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || now == t)
        return;
    t = now;
    uint8_t* w = actor_world(me);
    static DWORD from;
    if (w != ht_world)
    {
        ht_world = w;
        from = now;
        held = NULL;
        for (int i = 0; i < 8; i++)
        {
            ht[i].act = NULL;
            ht[i].pawn = NULL;
        }
        return;
    }
    if (now - from < 6000)
        return;
    uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
    if (!cm || !obj_alive(cm))
        return;
    float cam[4] = {0}, crt[4] = {0};
    de_call(cm, "GetCameraLocation", cam);
    de_call(cm, "GetCameraRotation", crt);
    char mine[40] = "me";
    de_pawn_name(me, mine);
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    uint8_t* h2 = NULL;
    for (int i = 0; i < g_skn[SK_HAT]; i++)
    {
        uint8_t* o = g_sk[SK_HAT][i];
        if (obj_alive(o) && cb_held_by(o) == me)
            h2 = o;
    }
    if (h2)
    {
        held = h2;
        hk = ht_kind(h2);
        for (int i = 0; i < 8; i++)
            if (ht[i].act == h2 && strcmp(ht[i].who, mine))
            {
                char ow[40];
                snprintf(ow, 40, "%s", ht[i].who);
                ht_still(h2, 0, 0);
                ht_set(ow, 0);
                ht_say(ow, 0);
                if (!g_client)
                    ht_save(ow, 0);
            }
        for (int i = 0; i < 8; i++)
            if (ht[i].act == h2 && !strcmp(ht[i].who, mine))
            {
                ht_still(h2, 0, 1);
                ht_set(mine, 0);
                if (g_client)
                    ht_say(mine, 0);
                else
                {
                    ht_save(mine, 0);
                    if (g_hosting)
                        ht_say(mine, 0);
                }
            }
    }
    else if (held)
    {
        uint8_t* o = held;
        held = NULL;
        float* c = obj_alive(o) ? wa_loc(o) : NULL;
        uint8_t r[32] = {0};
        if (c)
            de_call(o, "IsInsideInventory", r);
        float d = c ? sqrtf((c[0] - cam[0]) * (c[0] - cam[0]) + (c[1] - cam[1]) * (c[1] - cam[1]) + (c[2] - cam[2]) * (c[2] - cam[2]))
                    : 1e9f,
              p = crt[0] > 180 ? crt[0] - 360 : crt[0];
        int on = 0;
        for (int i = 0; i < 8; i++)
            if (!strcmp(ht[i].who, mine) && ht[i].hat)
                on = 1;
        int at_head = c && !r[0] && (g_is_flat ? p > 40 : d < 32);
        if (at_head && on)
            tg_say("Take off the hat you are wearing first.");
        else if (at_head && ht_full())
            tg_say("Your avatar already has something on its head.");
        else if (at_head)
        {
            ht_set(mine, hk);
            for (int i = 0; i < 8; i++)
                if (!strcmp(ht[i].who, mine))
                {
                    ht[i].act = o;
                    ht[i].pawn = me;
                    ht_still(o, 1, 1);
                }
            if (g_client)
                ht_say(mine, hk);
            else
            {
                ht_save(mine, hk);
                if (g_hosting)
                    ht_say(mine, hk);
            }
        }
    }
    int slow = now - st > 1000;
    if (slow)
        st = now;
    int mi = -1;
    for (int i = 0; i < 8; i++)
        if (ht[i].hat && !strcmp(ht[i].who, mine))
            mi = i;
    if (mi >= 0 && g_dead_me)
    {
        int h = ht[mi].hat;
        if (g_client)
        {
            ht_say(mine, h + 2);
            ht[mi].act = NULL;
            ht_set(mine, 0);
        }
        else
        {
            ht_lost(mine, h);
            if (g_hosting)
                ht_say(mine, 0);
        }
        mi = -1;
    }
    if (slow && mi >= 0 && ht[mi].act && ht_full())
    {
        ht_set(mine, 0);
        if (g_client)
            ht_say(mine, 0);
        else
        {
            ht_save(mine, 0);
            if (g_hosting)
                ht_say(mine, 0);
        }
        tg_say("Your avatar already has something on its head.");
        mi = -1;
    }
    if (g_is_flat && mi >= 0 && ht[mi].act && !h2)
    {
        static int was;
        int up2 = crt[0] < 180 ? crt[0] : crt[0] - 360, dn = up2 > 55 && (GetAsyncKeyState('E') & 0x8000) != 0;
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        if (pid != GetCurrentProcessId())
            dn = 0;
        if (dn && !was)
        {
            uint8_t *hh = hi_hand(me, 1), *f = de_method(ht[mi].act, "GrabWithHand");
            uint8_t p[256] = {0};
            memcpy(p, &hh, 8);
            p[8] = 1;
            if (f && hh && !hn_item(me, 1))
            {
                o_PE(ht[mi].act, f, p);
            }
        }
        was = dn;
    }
    for (int i = 0; i < 8; i++)
    {
        if (!ht[i].who[0] || !ht[i].hat)
        {
            if (ht[i].act)
            {
                if (obj_alive(ht[i].act))
                    ht_still(ht[i].act, 0, 0);
                ht[i].act = NULL;
            }
            continue;
        }
        if (slow && (!ht[i].pawn || !obj_alive(ht[i].pawn)))
        {
            ht[i].pawn = NULL;
            if (!strcmp(ht[i].who, mine))
                ht[i].pawn = me;
            else
                for (int j = 0; j < k; j++)
                {
                    char n[40];
                    if (l[j] != me && de_pawn_name(l[j], n) && !strcmp(n, ht[i].who))
                        ht[i].pawn = l[j];
                }
        }
        if (!ht[i].pawn || !obj_alive(ht[i].pawn))
            continue;
        if (ht[i].act && !obj_alive(ht[i].act))
            ht[i].act = NULL;
        if (!ht[i].act && slow)
        {
            uint8_t* o = ht_near(ht[i].hat, ht[i].pawn, g_client ? 3000 : 350);
            if (!o && !g_client && now - ht[i].t > 5000)
            {
                ht[i].t = now;
                uint8_t* c = de_load(ht_p[ht[i].hat - 1]);
                o = c ? gu_spawn(ht[i].pawn, c) : NULL;
            }
            if (o)
            {
                ht[i].act = o;
                ht_still(o, 1, ht[i].pawn == me);
            }
        }
        if (ht[i].act && slow)
            ht_still(ht[i].act, 1, ht[i].pawn == me);
        if (ht[i].act && (!g_client || ht[i].pawn == me || !wa_bit(ht[i].act, "bReplicateMovement")))
            ht_place(i, me, cam, crt);
        else if (ht[i].act)
            ht_place(i, me, cam, crt);
    }
    static DWORD rt;
    if (!g_client && now - rt > 9000)
    {
        rt = now;
        for (int j = 0; j < k; j++)
        {
            char n[40] = "me";
            if (l[j] == me)
                snprintf(n, 40, "%s", mine);
            else if (!de_pawn_name(l[j], n))
                continue;
            int f = -1;
            for (int i = 0; i < 8; i++)
                if (!strcmp(ht[i].who, n))
                    f = i;
            if (f < 0)
            {
                int h = ht_load(n);
                ht_set(n, h);
            }
            else if (g_hosting && k > 1)
                ht_say(n, ht[f].hat);
        }
    }
}

static const char* const ca_ho[3] = {"Map_FQ_Hotel_Event_FoodCache", "Map_FQ_Hotel_Event_MedicalCache", "Map_FQ_Hotel_Event_WeaponCache"};
static const char* const ca_nm[3] = {"CH2_Map_GD_OldTown_Event_FoodCache", "CH2_Map_GD_OldTown_Event_MedicalCache",
                                     "CH2_Map_GD_OldTown_Event_WeaponsCache"};
static int ca_pick;
static uint8_t* ca_in;

static void ca_open(int k)
{
    uint8_t* me = gu_pawn();
    if (k < 1 || k > 3 || !me || ca_in == actor_world(me))
        return;
    ca_in = actor_world(me);
    char m[90], a[80];
    const char* s = strstr(cb_name(ca_in, a), "FQ_Hotel") ? ca_ho[k - 1] : ca_nm[k - 1];
    snprintf(m, 90, "open %s", s);
    gr_test(m);
}

static void ca_tick(void)
{
    static DWORD t, from;
    static uint8_t* world;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || g_client)
        return;
    uint8_t* w = actor_world(me);
    if (w != world)
    {
        world = w;
        from = now;
        ca_pick = 0;
        return;
    }
    if (now - from < 9000)
        return;
    char a[80];
    cb_name(w, a);
    if (!strstr(a, "GD_OldTown") && !strstr(a, "FQ_Hotel"))
        return;
    if (!ca_pick)
        ca_pick = rand() % 4 ? 1 + rand() % 3 : -1;
    if (ca_pick < 1)
        return;
    ca_open(ca_pick);
    static DWORD st;
    if (g_hosting && now - st > 8000)
    {
        st = now;
        char m[20];
        snprintf(m, 20, "V|C|%d", ca_pick);
        tk_post(m);
    }
}

static void ct_tick(void)
{
    static DWORD t, from;
    static uint8_t *world, *done;
    DWORD now = GetTickCount();
    if (now - t < 400)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || (!g_solo && !g_hosting && !g_client))
        return;
    uint8_t* w = actor_world(me);
    if (w != world)
    {
        world = w;
        from = now;
        done = NULL;
    }
    if (done == w || now - from > 60000)
        return;
    char a[80];
    cb_name(w, a);
    if (!strstr(a, "FQ_Hotel"))
    {
        done = w;
        return;
    }
    uint8_t* o = de_alive_of("Map_FQ_Scenario_Prelude_C");
    if (!o || actor_world(o) != w)
        return;
    uint8_t* f = de_method(o, "RemovePlayerInventory");
    if (!f)
    {
        done = w;
        return;
    }
    uint8_t* sc = *(uint8_t**)(f + 0x60);
    int n = *(int32_t*)(f + 0x68);
    if (!sc || n < 12 || n > 64 || IsBadReadPtr(sc, n))
    {
        done = w;
        return;
    }
    if (sc[0] == 0x04 && sc[1] == 0x0B)
    {
        done = w;
        return;
    }
    if (sc[0] != 0x46 && sc[0] != 0x1C && sc[0] != 0x45 && sc[0] != 0x1B)
    {
        done = w;
        return;
    }
    sc[0] = 0x04;
    sc[1] = 0x0B;
    done = w;
}

static uint8_t *el_world, *el_tl, *el_lv;
static int el_go, el_ready, el_need, el_n, el_end, el_late;
static DWORD el_from, el_went;

static uint8_t* el_mem(uint8_t* o, const char* name)
{
    uint64_t n = gu_name(name);
    if (!o || !n)
        return NULL;
    for (uint8_t* c = *(uint8_t**)(o + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (*(uint64_t*)(p + 0x28) == n)
                return *(uint8_t**)(o + *(int32_t*)(p + 0x4C));
    return NULL;
}

static void el_hear(const char* what)
{
    if (!strcmp(what, "ready"))
    {
        if (g_hosting)
        {
            el_ready++;
            if (el_went || el_end > 1)
                el_late = 1;
        }
    }
    else if (!strcmp(what, "go") && g_client)
        el_go = 1;
    else if (!strcmp(what, "late") && g_client && el_tl && !el_went)
        el_late = 2;
}

static void el_safe(int on)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    if (k < 1 && me)
    {
        l[0] = me;
        k = 1;
    }
    for (int i = 0; i < k; i++)
    {
        uint8_t p[16] = {0};
        p[0] = !on;
        de_call(l[i], "SetCanBeDamaged", p);
    }
}

static void lf_state(void);

static void el_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 15)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || !(g_hosting || g_client))
        return;
    uint8_t* w = actor_world(me);
    if (w != el_world)
    {
        el_world = w;
        el_tl = el_lv = NULL;
        el_go = el_ready = el_end = el_late = 0;
        el_from = now;
        el_went = 0;
        el_need = el_n;
        char n[80];
        cb_name(w, n);
        if (!strstr(n, "Master_DT_Tower"))
            el_end = 9;
    }
    {
        static DWORD c, hi;
        if (now - c > 2000)
        {
            c = now;
            uint8_t* l[8];
            int k = cb_players(me, l);
            if (k >= el_n)
            {
                el_n = k;
                hi = now;
            }
            else if (k > 0 && now - hi > 25000)
            {
                el_n = k;
                hi = now;
            }
        }
    }
    if (el_end == 9)
        return;
    if (rd_visit == 1 && el_end < 2)
    {
        el_end = 2;
        el_go = 1;
        el_went = now;
        if (!g_client)
            el_safe(0);
        return;
    }
    if (el_late == 2 && el_tl && obj_alive(el_tl))
    {
        el_late = 0;
        el_end = 2;
        uint8_t* f = de_method(el_tl, "SetPlaybackPosition");
        uint8_t p[32] = {0};
        *(float*)p = 60;
        {
            uint8_t q[16] = {0};
            de_call(el_tl, "GetTimelineLength", q);
            if (*(float*)q > 1)
                *(float*)p = *(float*)q;
        }
        p[5] = 1;
        if (f)
            o_PE(el_tl, f, p);
        {
            uint8_t q[32] = {0};
            uint8_t* u = de_method(el_lv, "Timeline_2__FinishedFunc");
            if (u)
                o_PE(el_lv, u, q);
        };
        return;
    }
    if (el_late == 1 && el_end > 1 && g_hosting)
    {
        static DWORD lt;
        static int ls;
        if (!ls)
        {
            ls = 1;
            lt = now;
            tk_post("V|R|late");
            lf_state();
        }
        if (now - lt > 1500)
        {
            ls = 0;
            el_late = 0;
            uint8_t* l[8];
            int k = cb_players(me, l);
            for (int i = 0; i < k; i++)
            {
                float* q = wa_loc(l[i]);
                if (l[i] != me && q && q[2] < 12800)
                {
                    int r = wa_put(l[i], 245 + (i & 1 ? 45.f : -45.f), -340 + (i & 2 ? 45.f : -45.f), 13275);
                }
            }
        }
    }
    if (el_end > 1)
        return;
    if (!el_tl)
    {
        static DWORD c;
        if (now - c < 60)
            return;
        c = now;
        if (now - el_from > 60000)
        {
            el_end = 2;
            return;
        }
        el_lv = de_alive_of("Map_DT_Tower_Interior_DES_C");
        el_tl = el_lv ? el_mem(el_lv, "Timeline_2") : NULL;
        if (!el_tl)
            return;
        if (g_client)
            tk_post("V|R|ready");
        el_safe(1);
    }
    if (!obj_alive(el_tl))
    {
        el_end = 2;
        if (!g_client)
            el_safe(0);
        return;
    }
    if (!el_go)
    {
        uint8_t p[32] = {0};
        de_call(el_tl, "Stop", p);
        memset(p, 0, 32);
        uint8_t* f = de_method(el_tl, "SetPlaybackPosition");
        if (f)
            o_PE(el_tl, f, p);
        if (f)
        {
            uint8_t q[32] = {0};
            uint8_t* u = de_method(el_lv, "Timeline_2__UpdateFunc");
            if (u)
                o_PE(el_lv, u, q);
        }
        static DWORD sc;
        if (now - sc > 1000)
        {
            sc = now;
            el_safe(1);
        }
        if (!g_client && now - el_from > 5000 && (el_ready >= el_need - 1 || now - el_from > 60000))
        {
            el_go = 1;
            if (g_hosting)
                tk_post("V|R|go");
        }
        if (g_client && now - el_from > 90000)
            el_go = 1;
        if (!el_go)
            return;
    }
    if (!el_went)
    {
        el_went = now;
        uint8_t p[32] = {0};
        de_call(el_tl, "PlayFromStart", p);
        return;
    }
    if (!g_client)
    {
        static DWORD c;
        if (now - c > 250)
        {
            c = now;
            el_safe(1);
            uint8_t* car = NULL;
            char pn[160];
            snprintf(pn, 160, "SM_DT_TowerInterior_Elevator_Car_Floor_2_ExecuteUbergraph_Map_DT_Tower_Interior_DES_RefProperty");
            car = el_mem(el_lv, pn);
            float* z = car && obj_alive(car) ? wa_loc(car) : NULL;
            uint8_t* l[8];
            int k = cb_players(me, l);
            for (int i = 0; z && i < k; i++)
            {
                float* q = wa_loc(l[i]);
                if (q &&
                    (q[2] < z[2] - 60 || (now - el_went < 20000 && q[2] < 12800 && (fabsf(q[0] - z[0]) > 400 || fabsf(q[1] - z[1]) > 400))))
                {
                    int r = wa_put(l[i], z[0] + (i & 1 ? 45.f : -45.f), z[1] + (i & 2 ? 45.f : -45.f), z[2] + 100);
                }
            }
        }
    }
    if (now - el_went > 18500)
    {
        el_end = 2;
        if (!g_client)
            el_safe(0);
    }
}

#include "lift.c"
#include "lamp.c"
#include "crew.c"
#include "under.c"
#include "trial.c"
#include "levels.c"
#include "rooms.c"
#include "carter.c"
#include "gates.c"
#include "ending.c"
#include "flare.c"
#include "bodies.c"
#include "actions.c"
#include "limbs.c"
#include "sunlight.c"
static int vw_n;
static DWORD vw_at;
static void vw_tick(void);
static int ja_on, ja_n;

static void ja_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (!ja_on || now - t < 1500)
        return;
    t = now;
    if (!g_tk.listen || !tk_mine())
        return;
    uint8_t* n = g_tk.npc;
    int o = n && obj_alive(n) ? cb_prop(n, "ResponseOptions") : 0, c = o ? *(int32_t*)(n + o + 8) : 0;
    if (c < 1)
        return;
    char a[8];
    snprintf(a, 8, "%d", ja_n++ % c);
    tk_test(a);
}

static void cf_hear(char** f);
static void ab_hear(char** f, int n);
static void ab_tick(void);
static void npm_hear(char** f, int n);
static void ns_hear(char** f, int n);
static void wj_hear(char** f, int n);
static void sg_hear(char** f, int n);
static void sg_tick(void);
static void pr_hear(char** f, int n);
static void pr_tick(void);
static void ns_tick(void);
static void dr_hear(char** f, int n);
static void dr_tick(void);
static void np_low(char** f);
static void gf_hear(char** f, int n);

static int ex_do(char k, char** f, int n)
{
    if (k == 'D' && n >= 6)
    {
        dl_hear(f, n);
        return 1;
    }
    if (k == 'h' && n >= 3)
    {
        hi_hear(f, n);
        return 1;
    }
    if (k == 'e' && n >= 6)
    {
        npm_hear(f, n);
        return 1;
    }
    if (k == 'T' && n >= 3)
    {
        if (f[2][0] == 'g')
            gs_hear(f, n);
        else
            tm_hear(f, n);
        return 1;
    }
    if (k == 'a' && n >= 3)
    {
        ab_hear(f, n);
        return 1;
    }
    if (k == 'n' && n >= 7)
    {
        ns_hear(f, n);
        return 1;
    }
    if (k == 'K' && n >= 11)
    {
        wj_hear(f, n);
        return 1;
    }
    if (k == 'g' && n >= 4)
    {
        sg_hear(f, n);
        return 1;
    }
    if (k == 'd' && n >= 8)
    {
        dr_hear(f, n);
        return 1;
    }
    if ((k == 'j' || k == 'y') && n >= 6)
    {
        pr_hear(f, n);
        return 1;
    }
    if (k == 'c' && n >= 9)
    {
        cf_hear(f);
        return 1;
    }
    if (k == 'w' && n >= 4)
    {
        sh_hear(f, n);
        return 1;
    }
    if (k == 'f' && n >= 4)
    {
        lu_hear(f);
        return 1;
    }
    if (k == 'l' && n >= 9)
    {
        fz_hear(f);
        return 1;
    }
    if (k == 'x' && n >= 3)
    {
        my_hear(f, n);
        return 1;
    }
    if (k == 'q' && n >= 6)
    {
        lz_hear(f, n);
        return 1;
    }
    if (k == 'b' && n >= 5)
    {
        np_low(f);
        return 1;
    }
    if (k == 'm' && n >= 13)
    {
        gf_hear(f, n);
        return 1;
    }
    if (k == 'G' && n >= 10)
    {
        lm_hear(f);
        return 1;
    }
    if (k == 'Q' && n >= 4 && g_client)
    {
        float r[4] = {(float)atof(f[3]), (float)atof(f[2]), 0};
        uint8_t p[64] = {0};
        memcpy(p, r, 12);
        de_call(gu_pc(), "SetControlRotation", p);
        return 1;
    }
    if (k == 'J' && n >= 4)
    {
        lf_hear(f[2], f[3]);
        return 1;
    }
    if (k == 'S' && n >= 5)
    {
        if (g_hosting && f[4][0] == '1')
            sf_hear(f[2], atoi(f[3]));
        else if (g_client)
        {
            char me2[40];
            if (gu_pawn() && de_pawn_name(gu_pawn(), me2) && !strcmp(me2, f[2]))
                tg_say("That slot is already taken.");
        }
        return 1;
    }
    if (k == 'R' && n >= 3)
    {
        el_hear(f[2]);
        return 1;
    }
    if (k == 'N' && n >= 4)
    {
        tw_hear(f[2], atoi(f[3]));
        return 1;
    }
    if (k == 'v' && n >= 4)
    {
        gt_hear(f, n);
        return 1;
    }
    if (k == 'I' && n >= 4)
    {
        ct_hear(f, n);
        return 1;
    }
    if (k == 'A' && n >= 3)
    {
        rm_hear(atoi(f[2]));
        return 1;
    }
    if (k == 'O' && n >= 3)
    {
        if (g_client)
            ls_hear(f[2]);
        return 1;
    }
    if (k == 'Z' && n >= 4)
    {
        rd_hear(atoi(f[2]), atoi(f[3]));
        return 1;
    }
    if (k == 'M' && g_client && n >= 3)
    {
        char s[100];
        snprintf(s, 100, "%.90s", f[2]);
        tg_say(s);
        return 1;
    }
    if (k == 'C' && g_client && n >= 3)
    {
        uint8_t* me = gu_pawn();
        char a[80];
        if (me && (strstr(cb_name(actor_world(me), a), "GD_OldTown") || strstr(a, "FQ_Hotel")))
            ca_open(atoi(f[2]));
        return 1;
    }
    if (k == 'H' && n >= 4)
    {
        ht_hear(f[2], atoi(f[3]));
        return 1;
    }
    return 0;
}

static DWORD vw_at;

static void vw_tick(void)
{
    if (!vw_at || (int)(GetTickCount() - vw_at) < 0)
        return;
    if (!vw_n)
    {
        static const float d[4] = {5.f, 4.f, 3.f, 6.f};
        uint8_t* me0 = gu_pawn();
        uint8_t* l0[8];
        int k0 = me0 ? cb_players(me0, l0) : 0;
        uint8_t* o0 = NULL;
        for (int i = 0; i < k0; i++)
            if (l0[i] != me0)
                o0 = l0[i];
        for (int i = 0; i < 4 && o0; i++)
        {
            wa_by(d[i], 0);
            float *a = wa_loc(me0), *b = wa_loc(o0);
            if (a && b && fabsf(a[0] - b[0]) + fabsf(a[1] - b[1]) < 1500 && fabsf(a[2] - b[2]) < 220)
                break;
        }
    }
    vw_at = vw_n < 3 ? GetTickCount() + 700 : 0;
    vw_n = vw_n < 3 ? vw_n + 1 : 0;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    for (int i = 0; i < k; i++)
        if (l[i] != me)
        {
            float *a = wa_loc(me), *b = wa_loc(l[i]);
            if (!a || !b)
                return;
            float y = atan2f(a[1] - b[1], a[0] - b[0]) * 57.2958f, d = sqrtf(powf(a[0] - b[0], 2) + powf(a[1] - b[1], 2));
            char m[60];
            snprintf(m, 60, "V|Q|%.1f|%.1f", y, atan2f(a[2] - b[2], d) * 57.2958f);
            tk_post(m);
            return;
        }
}

static HWND ph_wnd;
static uint8_t *nb_page, *nb_chk;
static int nw_on;

static void nw_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (!nw_on || now - t < 500)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    float z[3];
    if (!fz_at(me, z))
        return;
    for (int kd = 0; kd < 2; kd++)
        for (int i = 0; i < g_skn[kd ? SK_WALKER : SK_NPC]; i++)
        {
            uint8_t* o = g_sk[kd ? SK_WALKER : SK_NPC][i];
            HiTf v;
            char n[80], c[80] = "-", g[80] = "-";
            if (!obj_alive(o) || actor_world(o) != actor_world(me) || cb_is(o, "TWDPlayerCharacter") || !hi_tf(o, "GetTransform", &v) ||
                hn_gap(v.p, z) > 4000)
                continue;
            float e[3];
            hi_euler(v.q, e);
            uint8_t* cur = my_now(o);
            if (cur)
                cb_name(cur, c);
            uint8_t q[16] = {0};
            {
                uint8_t* gw = NULL;
                uint8_t* ac = NULL;
                for (int z9 = 0; z9 < 2 && !gw; z9++)
                {
                    gw = hn_ptr(o, z9 ? "GetWeapon" : "GetEquippedWeapon", 0);
                    (void)ac;
                }
                if (gw && obj_alive(gw))
                    cb_name(*(uint8_t**)(gw + 0x10), g);
                (void)q;
            }
            int fy[3] = {999, 999, 999};
            {
                uint8_t* ms = de_member(o, "Mesh");
                static const char* const bn[3][2] = {{"thigh_l", "thigh_r"}, {"upperarm_l", "upperarm_r"}, {"foot_l", "foot_r"}};
                ObT x1, x2;
                for (int b = 0; ms && b < 2; b++)
                    if (ob_sock_w(ms, gu_name(bn[b][0]), &x1) && ob_sock_w(ms, gu_name(bn[b][1]), &x2))
                        fy[b] = (int)(atan2f(x2.t[1] - x1.t[1], x2.t[0] - x1.t[0]) * 57.2958f);
                uint8_t q9[64] = {0};
                float r9[3] = {0};
                if (ms)
                    sc_vec(ms, "K2_GetComponentRotation", r9);
                fy[2] = (int)r9[1];
                (void)q9;
            }
            float vl[3] = {0};
            sc_vec(o, "GetVelocity", vl);
        }
}

#define HD_STEP 84.f
static int g_pg_now;

static void hd_tick(void)
{
    static DWORD t, ft;
    static uint8_t* o[3][4];
    DWORD now = GetTickCount();
    if (!cb_names || (now - t < 250 && !g_pg_now))
        return;
    t = now;
    if (now - ft > 1500 || g_pg_now)
    {
        ft = now;
        static const char* cn[] = {"WBP_MPFront_C", "WBP_MPMenu_C", "WBP_MPPause_C"};
        sl_find(cn, 3, o);
    }

    static const struct
    {
        int c, row;
        const char* n;
    } h[5] = {{0, 1, "ChkTagsHB"}, {2, 1, "ChkTags"}, {2, 1, "ChkBars"}, {2, 0, "LblTags"}, {2, 0, "LblBars"}};

    static int vo;
    static uint8_t* er;
    static DWORD et;
    if (o[0][0] && obj_alive(o[0][0]) && (er != o[0][0] || now - et > 3000))
    {
        er = o[0][0];
        et = now;
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char a[80];
        for (int i = cx_at(CX("TextBlock", 1), 0); i < nn; i = cx_at(CX("TextBlock", 1), i + 1))
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* x = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (x && obj_live(x) && !strcmp(cb_name(x, a), "AvT_tg4"))
                hm_text(x, "Eradicator");
        }
    }
    static const char* up[] = {"LblTagDist", "SldTagDist", "ValTagDist", "LblNotify", "ChkNotify", "LblStreamer", "ChkStreamer"};
    static uint8_t* moved[4];
    for (int j = 0; j < 4; j++)
    {
        uint8_t* w = o[2][j];
        if (!w || !obj_alive(w) || moved[j] == w || !de_member(w, "LblTags"))
            continue;
        moved[j] = w;
        for (int i = 0; i < 7; i++)
        {
            uint8_t* b = de_member(w, up[i]);
            if (!b || !obj_alive(b))
                continue;
            uint8_t p[16] = {0};
            float v[2] = {0, -2 * HD_STEP};
            memcpy(p, v, 8);
            de_call(b, "SetRenderTranslation", p);
        }
    }
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 4; j++)
        {
            uint8_t* w = o[h[i].c][j];
            uint8_t* b = w && obj_alive(w) ? de_member(w, h[i].n) : NULL;
            if (!b || !obj_alive(b))
                continue;
            if (h[i].row)
            {
                uint8_t r[16] = {0};
                if (!de_call(b, "GetParent", r))
                    continue;
                uint8_t* p = *(uint8_t**)r;
                if (!p || !obj_alive(p) || !cb_is(p, "HorizontalBox"))
                {
                    static int no;
                    if (no++ < 4)
                    {
                        char a[80];
                        if (p)
                            cb_name(*(uint8_t**)(p + 0x10), a);
                    }
                    p = b;
                }
                b = p;
            }
            if (!vo)
                vo = cb_prop(b, "Visibility");
            if (vo && b[vo] != 1)
            {
                uint8_t p[16] = {0};
                p[0] = 1;
                de_call(b, "SetVisibility", p);
            }
        }
}

static void pg_solo(void)
{
    if (!cb_names || !gu_pawn())
        return;
    cx_fresh();
    g_page_t = GetTickCount() - 100;
    g_pg_now = 1;
    hd_tick();
    g_pg_now = 0;
    tg_page();
    tg_tabs();
}

static double xt_v[39];
static int xt_f;
#define XT(k, ...)                                                                                                                         \
    {                                                                                                                                      \
        LARGE_INTEGER x0, x1;                                                                                                              \
        QueryPerformanceCounter(&x0);                                                                                                      \
        __VA_ARGS__ QueryPerformanceCounter(&x1);                                                                                          \
        xt_v[k] += (double)(x1.QuadPart - x0.QuadPart);                                                                                    \
    }

static void xt_text(char* b, size_t cap)
{
    LARGE_INTEGER q;
    QueryPerformanceFrequency(&q);
    int c = 0;
    b[0] = 0;
    for (int r = 0; r < 5 && xt_f; r++)
    {
        int m = 0;
        for (int i = 1; i < 39; i++)
            if (xt_v[i] > xt_v[m])
                m = i;
        c += snprintf(b + c, cap - c, "%s%d (%.2f ms)", r ? ", " : "", m + 1, xt_v[m] * 1000 / q.QuadPart / xt_f);
        xt_v[m] = -1;
    }
    memset(xt_v, 0, sizeof xt_v);
    xt_f = 0;
}

static void ab_known(void);

static void ex_tick(void)
{
    xt_f++;
    XT(0, nw_tick();)
    if (cb_names)
        XT(1, ab_known();)
        if (cb_names) XT(36, ec_keep(gu_pawn());) XT(2, hd_tick();) XT(3, gx_tick();) XT(4, hi_tick();) XT(5, ic_tick();) XT(6, wk_paint();)
            XT(7, trial_tick();) XT(8, dl_tick();) XT(9, cr_tick();) XT(10, uw_tick();) XT(11, lf_tick();) XT(12, lm_tick();)
                XT(13, fz_tick();) XT(14, dy_tick();) XT(15, my_rate();) XT(16, my_tick();) XT(17, lz_tick();)
                    XT(18, my_rest();) if (cb_names && gu_pawn()) XT(37, my_ghost(gu_pawn());) XT(19, vw_tick();) XT(20, ja_tick();)
                        XT(21, ls_tick();) XT(22, rm_tick();) XT(23, ct2_tick();) static int sd;
    if (!sd)
    {
        sd = 1;
        srand(GetTickCount() ^ GetCurrentProcessId());
    }
    {
        static DWORD pt;
        if (GetTickCount() - pt > 500)
        {
            pt = GetTickCount();
            XT(38, ps_note();)
        }
    }
    if (!g_trial)
    {
        XT(24, ct_tick();) XT(25, ca_tick();)
    }
    if (g_hosting || g_client || gu_pawn())
    {
        XT(26, sg_tick();) XT(27, pr_tick();) XT(28, dr_tick();) XT(29, ns_tick();) if (!g_trial)
        {
            XT(30, ab_tick();) XT(31, el_tick();) XT(32, sf_tick();) XT(33, tw_tick();) XT(34, pe_tick();)
        }
        XT(35, ht_tick();)
    }
}
