// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int wa_bit(uint8_t* o, const char* n);
static int tg_dead(uint8_t* c);

static int sc_auto(int players, int item)
{
    int n = players < 2 ? 2 : players > 5 ? 5 : players;
    return item ? 100 + 25 * (n - 1) : 100 + 50 * (n - 1);
}

static int sc_slot(void)
{
    return g_slot >= 1 && g_slot <= 6 ? g_slot : 0;
}

static int sc_walkers(int players)
{
    int v = g_ss[sc_slot()].mw;
    return v ? v : sc_auto(players, 0);
}

static int sc_items(int players)
{
    int v = g_ss[sc_slot()].mi;
    return v ? v : sc_auto(players, 1);
}

static int sc_people(void)
{
    int v = g_ss[sc_slot()].mn;
    return v ? v : 100;
}

static struct
{
    uint8_t* at;
    int wrote, base;
} sc_s[32];

static int sc_scale(uint8_t* at, int pct, const char* what, int i)
{
    int v = *(int32_t*)at;
    int s = -1;
    for (int j = 0; j < 32; j++)
        if (sc_s[j].at == at)
            s = j;
    for (int j = 0; j < 32 && s < 0; j++)
        if (!sc_s[j].at)
        {
            s = j;
            sc_s[j].at = at;
            sc_s[j].wrote = -1;
        }
    if (s < 0)
        return 0;
    if (v != sc_s[s].wrote)
        sc_s[s].base = v;
    int w = sc_s[s].base <= 0 ? sc_s[s].base : (sc_s[s].base * pct + 50) / 100;
    if (w > 200)
        w = 200;
    if (w == v)
    {
        sc_s[s].wrote = v;
        return 0;
    }
    *(int32_t*)at = w;
    sc_s[s].wrote = w;
    static int said, lb, lw;
    if ((sc_s[s].base != lb || w != lw) && said++ < 60)
    {
        lb = sc_s[s].base;
        lw = w;
    }
    return 1;
}

static uint8_t* sc_sm;
static int sc_o1, sc_o2;

static void sc_apply(void)
{
    uint8_t* me = gu_pawn();
    if (!sc_sm || !me)
        return;
    uint8_t* l[8];
    int pct = sc_walkers(cb_players(me, l));
    if (sc_o1)
    {
        uint8_t* d = *(uint8_t**)(sc_sm + sc_o1);
        int n = *(int32_t*)(sc_sm + sc_o1 + 8);
        for (int i = 0; d && i < n && i < 12; i++)
            sc_scale(d + i * 0x58 + 0x30, pct, "at once", i);
    }
    if (sc_o2)
    {
        uint8_t* d = *(uint8_t**)(sc_sm + sc_o2);
        int n = *(int32_t*)(sc_sm + sc_o2 + 8);
        for (int i = 0; d && i < n && i < 12; i++)
            sc_scale(d + i * 0x68 + 0x18, pct, "each wave", i);
    }
}

static fnExec o_Limit, o_Timer;

static void h_Limit(void* ctx, void* stack, void* res)
{
    o_Limit(ctx, stack, res);
    if (sc_sm && ctx == sc_sm && g_hosting && !g_solo)
        sc_apply();
}

static void h_Timer(void* ctx, void* stack, void* res)
{
    o_Timer(ctx, stack, res);
    if (sc_sm && ctx == sc_sm && g_hosting && !g_solo)
        sc_apply();
}

static void sc_link(const char* fn, fnExec h, fnExec* o)
{
    uint8_t* f = de_find(fn, "TWDSpawnManager");
    if (!f || *(fnExec*)(f + 0xD8) == h)
        return;
    *o = *(fnExec*)(f + 0xD8);
    *(fnExec*)(f + 0xD8) = h;
}

static uint8_t* sc_here(uint8_t* me)
{
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    uint8_t* w = actor_world(me);
    for (int i = cx_at(CX("TWDSpawnManager", 1), 0); chunks && w && i < n; i = cx_at(CX("TWDSpawnManager", 1), i + 1))
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && obj_live(o) && cb_is(o, "TWDSpawnManager") && strncmp(cb_name(o, a), "Default__", 9) && actor_world(o) == w)
            return o;
    }
    return NULL;
}

static void sc_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1000)
        return;
    t = now;
    if (!cb_names || !g_hosting || !de_session() || g_solo)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    static DWORD look;
    if (!sc_sm || !obj_alive(sc_sm) || actor_world(sc_sm) != actor_world(me))
    {
        sc_sm = NULL;
        if (now - look < 3000)
            return;
        look = now;
        memset(sc_s, 0, sizeof sc_s);
        uint8_t* sm = sc_here(me);
        if (!sm)
            return;
        sc_link("ModifySpawnLimit", h_Limit, &o_Limit);
        sc_link("ModifyTimerCommand", h_Timer, &o_Timer);
        int a = cb_prop(sm, "MaxSignificanceAICharacters"), b = cb_prop(sm, "MaxSignificanceHuman");
        sc_o1 = cb_prop(sm, "SpawnLimits");
        sc_o2 = cb_prop(sm, "TimerCommands");
        sc_sm = sm;
    }
    sc_apply();
}

static void sc_mouse(int on)
{
    uint8_t* pc = gu_pc();
    if (!pc)
        return;
    de_vr_check(pc);
    if (!g_is_flat)
        return;
    uint8_t* k = de_object("Default__WidgetBlueprintLibrary");
    uint8_t* f = k ? de_method(k, on ? "SetInputMode_GameAndUIEx" : "SetInputMode_GameOnly") : NULL;
    if (f)
    {
        uint8_t p[64] = {0};
        *(uint8_t**)(p + gu_at(f, "PlayerController")) = pc;
        o_PE(k, f, p);
    }
    de_bit(pc, "bShowMouseCursor", on);
    de_bit(pc, "bEnableClickEvents", on);
    de_bit(pc, "bEnableMouseOverEvents", on);
}

static int sc_late;

static void sc_show(void)
{
    uint8_t* w = de_alive_of("WBP_MPMenu_C");
    if (!w)
    {
        sc_late = 1;
        return;
    }
    sc_late = 0;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int np = me ? cb_players(me, l) : 2;
    int s = sc_slot();
    const char* n[3] = {"SlWalkers", "SlItems", "SlNPCs"};
    int v[3] = {sc_walkers(np), sc_items(np), sc_people()}, ok = 0;
    for (int i = 0; i < 3; i++)
    {
        uint8_t* a = de_member(w, n[i]);
        uint8_t* b = a ? de_member(a, "Slider_Generic") : NULL;
        float x = (float)v[i] / 100.f;
        uint8_t p[32] = {0};
        memcpy(p, &x, 4);
        if (b)
            ok += de_call(b, "SetValue", p);
    }
    const char* c[2] = {"CbFF", "CbTags"};
    int cv[2] = {g_ss[s].ff, g_ss[s].walls};
    for (int i = 0; i < 2; i++)
    {
        uint8_t* a = de_member(w, c[i]);
        uint8_t* b = a ? de_member(a, "CheckBox") : NULL;
        uint8_t p[32] = {0};
        p[0] = (uint8_t)cv[i];
        if (b)
            ok += de_call(b, "SetIsChecked", p);
    };
    sc_mouse(1);
}

static void sc_set(const wchar_t* a)
{
    float w = 0, i = 0, n = 0;
    wchar_t ff[8] = {0}, tg[8] = {0};
    if ((!g_hosting && !(g_solo && g_solo_host)) || !sc_slot() || swscanf(a, L"W %f I %f N %f FF %7ls TAGS %7ls", &w, &i, &n, ff, tg) != 5)
    {
        return;
    }
    int s = sc_slot();
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int np = me ? cb_players(me, l) : 2;
    int x = (int)(w * 4 + .5f) * 25, y = (int)(i * 4 + .5f) * 25, z = (int)(n * 4 + .5f) * 25;
    ss_load(s);
    g_ss[s].mw = x == sc_auto(np, 0) ? 0 : ss_pct(x);
    g_ss[s].mi = y == sc_auto(np, 1) ? 0 : ss_pct(y);
    g_ss[s].mn = z == 100 ? 0 : ss_pct(z);
    g_ss[s].ff = !_wcsicmp(ff, L"true");
    g_ss[s].walls = !_wcsicmp(tg, L"true");
    ss_save(s);
    uint8_t* m = de_alive_of("WBP_MPMenu_C");
    const char* sn[3] = {"SlWalkers", "SlItems", "SlNPCs"};
    int sv[3] = {sc_walkers(np), sc_items(np), sc_people()};
    for (int k = 0; m && k < 3; k++)
    {
        uint8_t* q = de_member(m, sn[k]);
        uint8_t* b = q ? de_member(q, "Slider_Generic") : NULL;
        float f = (float)sv[k] / 100.f;
        uint8_t p[32] = {0};
        memcpy(p, &f, 4);
        if (b)
            de_call(b, "SetValue", p);
    }
}

static uint8_t* sc_wic;
static uint8_t* sc_panel;

static void sc_key(uint8_t* w, const char* fn)
{
    uint8_t p[64] = {0};
    uint64_t nm = gu_name("LeftMouseButton");
    memcpy(p, &nm, 8);
    de_call(w, fn, p);
}

static int ob_at(uint8_t* f, const char* n);
static int ob_parm(uint8_t* f, const char* n);
static uint8_t *sc_pan, *sc_skin;
static int sc_tip_on;
static float sc_tip_at[3];

static int sc_vec(uint8_t* o, const char* fn, float* v)
{
    uint8_t p[64] = {0};
    if (!de_call(o, fn, p))
        return 0;
    memcpy(v, p, 12);
    return 1;
}

static int sc_sock(uint8_t* o, const char* n, float* v)
{
    uint8_t* f = de_method(o, "GetSocketLocation");
    if (!f)
        return 0;
    uint8_t p[64] = {0};
    uint64_t nm = gu_name(n);
    memcpy(p, &nm, 8);
    o_PE(o, f, p);
    memcpy(v, p + *(uint16_t*)(f + 0xB8), 12);
    return 1;
}

static int sc_has(uint8_t* o, const char* n)
{
    uint8_t* f = de_method(o, "DoesSocketExist");
    if (!f)
        return 0;
    uint8_t p[64] = {0};
    uint64_t nm = gu_name(n);
    memcpy(p, &nm, 8);
    o_PE(o, f, p);
    return p[*(uint16_t*)(f + 0xB8)];
}

static uint8_t* sc_hand(int i)
{
    uint8_t* me = gu_pawn();
    uint8_t* f = me ? de_method(me, "GetPlayerHand") : NULL;
    if (!f)
        return NULL;
    uint8_t q[64] = {0};
    q[0] = (uint8_t)i;
    o_PE(me, f, q);
    uint8_t* h = *(uint8_t**)(q + *(uint16_t*)(f + 0xB8));
    return h && obj_alive(h) ? h : NULL;
}

static uint8_t* sc_rig(int right)
{
    uint8_t* h = sc_hand(right);
    uint8_t q[16] = {0};
    if (!h)
        return NULL;
    uint8_t* m = de_call(h, "GetVisualHandMesh", q) ? *(uint8_t**)q : NULL;
    return m && obj_alive(m) && sc_has(m, right ? "R_Index_03" : "L_Index_03") ? m : NULL;
}

static int hv_tip(int right, float* v)
{
    static uint8_t *own[2], *rig[2];
    static DWORD t[2];
    DWORD now = GetTickCount();
    uint8_t* h = sc_hand(right);
    if (!h)
        return 0;
    if (own[right] != h || !rig[right] || !obj_alive(rig[right]))
    {
        if (now - t[right] > 500 || own[right] != h)
        {
            t[right] = now;
            rig[right] = sc_rig(right);
        }
        own[right] = h;
    }
    const char *a = right ? "R_Index_04" : "L_Index_04", *b = right ? "R_Index_03" : "L_Index_03";
    if (rig[right])
    {
        if (sc_has(rig[right], a) && sc_sock(rig[right], a, v))
            return 1;
        if (sc_sock(rig[right], b, v))
            return 1;
    }
    uint8_t q[16] = {0};
    uint8_t* m = de_call(h, "GetMotionController", q) ? *(uint8_t**)q : NULL;
    return m && obj_alive(m) && sc_vec(m, "K2_GetComponentLocation", v);
}

static int sc_game_rig;
static int vb_fingertip(float* v);
static float g_push[3];
#define SC_BIG 1.6f

static struct
{
    uint8_t* c;
    float rel[3], push[3];
    int on;
} sc_pu;

static void sc_push_at(uint8_t* c, const char* fn, const float* at)
{
    uint8_t* f = de_method(c, fn);
    if (!f)
        return;
    uint8_t p[512] = {0};
    memcpy(p + ob_at(f, "NewLocation"), at, 12);
    p[ob_at(f, "bTeleport")] = 1;
    o_PE(c, f, p);
}

static void sc_pushed(const float* v)
{
    float z[3], rel[3], t[3];
    int any = v && (v[0] != 0 || v[1] != 0 || v[2] != 0);
    int av = vb_fingertip(t);
    if (av || !any)
    {
        for (int i = 0; i < 3; i++)
            g_push[i] = av && any ? v[i] : 0;
    }
    if (av && !sc_pu.on)
        return;
    uint8_t* c = sc_pu.on ? sc_pu.c : sc_rig(1);
    int o = 0;
    if (!c || !obj_alive(c) || !(o = cb_prop(c, "RelativeLocation")))
    {
        sc_pu.on = 0;
        return;
    }
    if (!any && !sc_pu.on)
        return;
    if (!sc_vec(c, "K2_GetComponentLocation", z))
        return;
    memcpy(rel, c + o, 12);
    if (sc_pu.on && !memcmp(rel, sc_pu.rel, 12))
        for (int i = 0; i < 3; i++)
            z[i] -= sc_pu.push[i];
    if (any && !av)
        for (int i = 0; i < 3; i++)
            z[i] += v[i];
    sc_push_at(c, "K2_SetWorldLocation", z);
    sc_pu.on = any && !av;
    sc_pu.c = c;
    memcpy(sc_pu.rel, c + o, 12);
    if (any)
        memcpy(sc_pu.push, v, 12);
}

static uint8_t* sc_find_skin(void)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return NULL;
    uint8_t* vis = sc_rig(1);
    if (vis)
    {
        sc_game_rig = 1;
        return vis;
    }
    uint8_t* f = de_method(me, "GetPlayerHand");
    uint8_t* hand = NULL;
    if (f)
    {
        uint8_t q[64] = {0};
        q[0] = 1;
        o_PE(me, f, q);
        hand = *(uint8_t**)(q + *(uint16_t*)(f + 0xB8));
    }
    uint8_t* body = NULL;
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = 0; chunks && i < n; i++)
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o)
            continue;
        uint8_t* own = *(uint8_t**)(o + 0x20);
        if (!own || (own != hand && own != me) || !obj_live(o) || !cb_is(o, "SkeletalMeshComponent"))
            continue;
        int g = sc_has(o, "R_Index_03");
        if (!g && !sc_has(o, "index_03_r"))
            continue;
        if (own == hand && g)
        {
            sc_game_rig = 1;
            return o;
        }
        if (!body)
        {
            body = o;
            sc_game_rig = g;
        }
    }
    return body;
}

static int sc_tip_rig(float* v);
static float sc_gl[6];
static DWORD sc_gt;

static int sc_tip(float* v)
{
    if (sc_tip_on)
    {
        memcpy(v, sc_tip_at, 12);
        return 1;
    }
    if (vb_fingertip(v))
    {
        for (int i = 0; i < 3; i++)
            v[i] -= g_push[i];
        return 1;
    }
    if (sc_tip_rig(v))
    {
        if (sc_pu.on && sc_pu.c && obj_alive(sc_pu.c))
        {
            int o = cb_prop(sc_pu.c, "RelativeLocation");
            if (o && !memcmp(sc_pu.c + o, sc_pu.rel, 12))
                for (int i = 0; i < 3; i++)
                    v[i] -= sc_pu.push[i];
        }
        return 1;
    }
    return 0;
}

static int sc_tip_rig(float* v)
{
    if (!sc_skin || !obj_alive(sc_skin))
    {
        static DWORD t;
        DWORD now = GetTickCount();
        if (now - t < 1000)
            return 0;
        t = now;
        sc_skin = sc_find_skin();
        if (!sc_skin)
            return 0;
    }
    float a[3], b[3];
    if (sc_game_rig && sc_has(sc_skin, "R_Index_04") && sc_sock(sc_skin, "R_Index_04", v))
        return 1;
    if (!sc_sock(sc_skin, sc_game_rig ? "R_Index_02" : "index_02_r", a) || !sc_sock(sc_skin, sc_game_rig ? "R_Index_03" : "index_03_r", b))
        return 0;
    float d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (l < .1f)
        return 0;
    for (int i = 0; i < 3; i++)
        v[i] = b[i] + d[i] / l * 2.2f;
    return 1;
}

static int sc_lock;
static uint8_t *sc_left, *sc_lskin, *sc_right;
static DWORD sc_left_t;
static int sc_point_on, sc_pinch = -1, sc_push = -1;

static int sc_pose_id(uint8_t* hand, const char* name)
{
    char a[80];
    uint8_t* f = de_method(hand, "SetHandPose");
    uint8_t* pr = NULL;
    for (uint8_t* p = f ? *(uint8_t**)(f + 0x50) : NULL; !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        if (!_stricmp(cb_name(p + 0x10, a), "NewPose"))
            pr = p;
    uint8_t* e = pr ? *(uint8_t**)(pr + 0x78) : NULL;
    if (!e || _stricmp(cb_name(e, a), "ESDIHandPose"))
        e = pr ? *(uint8_t**)(pr + 0x80) : NULL;
    if (!e || _stricmp(cb_name(e, a), "ESDIHandPose"))
        return -1;
    uint8_t* d = *(uint8_t**)(e + 0x40);
    int n = *(int32_t*)(e + 0x48);
    for (int i = 0; d && i < n && i < 300; i++)
    {
        const char* s = cb_name(d + i * 16 - 0x18, a);
        const char* c = strstr(s, "::");
        if (!strcmp(c ? c + 2 : s, name))
            return (int)*(int64_t*)(d + i * 16 + 8);
    }
    return -1;
}

static int sc_pose_now(uint8_t* hand)
{
    uint8_t q[16] = {0};
    return de_call(hand, "GetHandPose", q) ? q[0] : -1;
}

static int sc_pose(uint8_t* hand, int id)
{
    if (id < 0)
        return 0;
    if (sc_pose_now(hand) == id)
        return 1;
    uint8_t p[16] = {0};
    p[0] = (uint8_t)id;
    *(float*)(p + 4) = 12.f;
    de_call(hand, "SetHandPose", p);
    return sc_pose_now(hand) == id;
}

static void sc_unpose(uint8_t* hand, int id)
{
    if (sc_pose_now(hand) != id)
        return;
    uint8_t p[16] = {0};
    *(float*)p = 12.f;
    de_call(hand, "ClearHandPoseInfo", p);
}

static int sc_grip_off(uint8_t* hand)
{
    uint8_t p[16] = {0};
    return de_call(hand, "IsGripDisabled", p) && p[0];
}

static int sc_locked(uint8_t* hand)
{
    uint8_t p[16] = {0};
    return de_call(hand, "IsGripLocked", p) && p[0];
}

static uint8_t *sc_mine, *sc_freed;
static int sc_was;
static DWORD sc_freed_t;

static void sc_lockto(uint8_t* hand, int on)
{
    uint8_t p[16] = {0};
    p[0] = (uint8_t)on;
    de_call(hand, "SetGripLocked", p);
}

static void sc_grip(uint8_t* hand, int off)
{
    uint8_t p[16] = {0};
    if (off)
    {
        if (sc_mine != hand)
        {
            sc_mine = hand;
            sc_was = sc_locked(hand);
        }
        p[0] = p[1] = 1;
        de_call(hand, "SetGripDisabled", p);
        return;
    }
    de_call(hand, "SetGripDisabled", p);
    if (sc_mine == hand && !sc_was && sc_locked(hand))
        sc_lockto(hand, 0);
    sc_mine = NULL;
    sc_freed = hand;
    sc_freed_t = GetTickCount();
}

static void sc_guard(void)
{
    static DWORD t, bad;
    DWORD now = GetTickCount();
    if (!sc_freed || sc_left || now - t < 500)
        return;
    t = now;
    if (!obj_alive(sc_freed))
    {
        sc_freed = NULL;
        return;
    }
    if (now - sc_freed_t < 1000)
        return;
    uint8_t q[16] = {0};
    uint8_t* me = gu_pawn();
    int idle = me && !tg_dead(me) && *(int32_t*)(me + 0x31A8) == 0 && de_call(sc_freed, "GetGripActor", q) && !*(uint8_t**)q,
        stuck = idle && (sc_grip_off(sc_freed) || sc_locked(sc_freed));
    if (!stuck)
    {
        bad = 0;
        if (now - sc_freed_t > 20000)
            sc_freed = NULL;
        return;
    }
    if (!bad)
    {
        bad = now;
        return;
    }
    if (now - bad < 1500)
        return;
    bad = 0;
    memset(q, 0, 16);
    de_call(sc_freed, "SetGripDisabled", q);
    sc_lockto(sc_freed, 0);
}

static void sc_drop(void)
{
    sc_lock = 0;
    sc_pushed(NULL);
    if (sc_right)
    {
        if (obj_alive(sc_right) && sc_point_on)
            sc_unpose(sc_right, sc_push);
        sc_right = NULL;
        sc_point_on = 0;
    }
    if (!sc_left)
        return;
    if (obj_alive(sc_left))
    {
        sc_grip(sc_left, 0);
        sc_unpose(sc_left, sc_pinch);
    }
    sc_left = NULL;
    sc_lskin = NULL;
}

static uint8_t* sc_mesh_of(uint8_t* own, const char* bone)
{
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(CX("SkeletalMeshComponent", 1), 0); i < n; i = cx_at(CX("SkeletalMeshComponent", 1), i + 1))
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && *(uint8_t**)(o + 0x20) == own && obj_live(o) && cb_is(o, "SkeletalMeshComponent") && sc_has(o, bone))
            return o;
    }
    return NULL;
}

static void sq_of(const float* r, float* q)
{
    float p = r[0] * .00872665f, y = r[1] * .00872665f, l = r[2] * .00872665f, sp = sinf(p), cp = cosf(p), sy = sinf(y), cy = cosf(y),
          sr = sinf(l), cr = cosf(l);
    q[0] = cr * sp * sy - sr * cp * cy;
    q[1] = -cr * sp * cy - sr * cp * sy;
    q[2] = cr * cp * sy - sr * sp * cy;
    q[3] = cr * cp * cy + sr * sp * sy;
}

static void sq_rot(const float* q, float* r)
{
    float s = q[2] * q[0] - q[3] * q[1];
    if (s > .4999f)
        s = .4999f;
    if (s < -.4999f)
        s = -.4999f;
    r[0] = asinf(2 * s) * 57.29578f;
    r[1] = atan2f(2 * (q[3] * q[2] + q[0] * q[1]), 1 - 2 * (q[1] * q[1] + q[2] * q[2])) * 57.29578f;
    r[2] = atan2f(-2 * (q[3] * q[0] + q[1] * q[2]), 1 - 2 * (q[0] * q[0] + q[1] * q[1])) * 57.29578f;
}

static void q_mul(const float* a, const float* b, float* o);
static void q_between(const float* a, const float* b, float* o);

static float sc_face(uint8_t* menu, int fresh)
{
    uint8_t* cm = gu_pc() ? de_member(gu_pc(), "PlayerCameraManager") : NULL;
    float h[4] = {0}, v[4] = {0}, at[4] = {0}, a[4], b[4], o[4], q[4];
    uint8_t w[64] = {0};
    if (!cm || !obj_alive(cm) || !de_call(cm, "GetCameraLocation", h) || !de_call(cm, "GetCameraRotation", v) ||
        !sc_vec(sc_pan, "K2_GetComponentLocation", at) || !de_call(menu, "K2_GetActorRotation", w))
        return -1;
    float d[3] = {at[0] - h[0], at[1] - h[1], at[2] - h[2]};
    if (fabsf(d[0]) + fabsf(d[1]) + fabsf(d[2]) < 5)
        return -1;
    v[2] = 0;
    float cp = cosf(v[0] * .0174533f), f[3] = {cp * cosf(v[1] * .0174533f), cp * sinf(v[1] * .0174533f), sinf(v[0] * .0174533f)};
    sq_of(v, q);
    q_between(f, d, o);
    q_mul(o, q, b);
    sq_of((float*)w, a);
    float c = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    if (c < 0)
    {
        c = -c;
        for (int i = 0; i < 4; i++)
            b[i] = -b[i];
    }
    if (c > 1)
        c = 1;
    float g = acosf(c) * 114.59156f, k = fresh ? 1 : g > 30 ? (g - 30) / g : 0;
    if (k <= 0 || g < .5f)
        return g;
    float n = 0;
    for (int i = 0; i < 4; i++)
    {
        o[i] = a[i] + (b[i] - a[i]) * k;
        n += o[i] * o[i];
    }
    n = sqrtf(n);
    if (n < .01f)
        return g;
    for (int i = 0; i < 4; i++)
        o[i] /= n;
    uint8_t p[256] = {0};
    float r[3];
    sq_rot(o, r);
    uint8_t* m = de_method(menu, "K2_SetActorRotation");
    if (!m)
        return g;
    memcpy(p + ob_at(m, "NewRotation"), r, 12);
    p[ob_at(m, "bTeleportPhysics")] = 1;
    o_PE(menu, m, p);
    return g;
}

static void sc_bind(uint8_t* menu)
{
    if (g_is_flat && !sc_tip_on)
        return;
    uint8_t q[16] = {0};
    uint8_t* c = sc_lskin;
    if (!c || !obj_alive(c))
        c = de_call(sc_left, "GetMotionController", q) ? *(uint8_t**)q : NULL;
    uint8_t* f = de_method(menu, "K2_AttachToComponent");
    if (!c || !f)
    {
        return;
    }
    uint8_t p[128] = {0};
    memcpy(p + ob_at(f, "Parent"), &c, 8);
    uint64_t bn = c == sc_lskin ? gu_name("L_Hand") : 0;
    memcpy(p + ob_at(f, "SocketName"), &bn, 8);
    p[ob_at(f, "LocationRule")] = 2;
    p[ob_at(f, "RotationRule")] = 2;
    p[ob_at(f, "ScaleRule")] = 1;
    o_PE(menu, f, p);
    char a[80];
    static int said;
    if (said++ < 12)
        cb_name(c, a);
}

static void sc_stay(uint8_t* menu)
{
    sc_lock = 1;
}

static void sc_free(uint8_t* menu)
{
    sc_lock = 0;
}

static int sc_seen;

static void sc_hide(uint8_t* menu, int on)
{
    uint8_t p[16] = {0};
    p[0] = (uint8_t)on;
    de_call(menu, "SetActorHiddenInGame", p);
    sc_seen = !on;
}

static void sc_pin(uint8_t* menu)
{
    float kb = !g_is_flat || sc_tip_on ? SC_BIG : 1, a[3], b[3], at[3], r[3], u[3], z[3], l = 0;
    if (!sc_lskin || !obj_alive(sc_lskin) || !sc_pan || !obj_alive(sc_pan) || !sc_sock(sc_lskin, "L_Index_03", a) ||
        !sc_sock(sc_lskin, "L_Thumb_03", b) || !sc_vec(sc_pan, "K2_GetComponentLocation", at) || !sc_vec(sc_pan, "GetRightVector", r) ||
        !sc_vec(sc_pan, "GetUpVector", u) || !sc_vec(menu, "K2_GetActorLocation", z))
        return;
    for (int i = 0; i < 3; i++)
    {
        float g = (a[i] + b[i]) * .5f - (at[i] + r[i] * 9.6f * kb - u[i] * 5.8f * kb);
        l += g * g;
        z[i] += g;
    }
    l = sqrtf(l);
    static int far_said;
    if (l < .02f || l > 2000)
        return;
    uint8_t* f = de_method(menu, "K2_SetActorLocation");
    if (!f)
        return;
    uint8_t p[512] = {0};
    memcpy(p + ob_at(f, "NewLocation"), z, 12);
    p[ob_at(f, "bTeleport")] = 1;
    o_PE(menu, f, p);
}

static void sc_last(void)
{
    if (g_menu_open && sc_left && obj_alive(sc_left) && sc_panel && obj_alive(sc_panel) && GetTickCount() - sc_left_t > 350 &&
        (!g_is_flat || sc_tip_on))
        sc_pin(sc_panel);
}

static void sc_hold(uint8_t* menu)
{
    DWORD now = GetTickCount();
    if (!sc_left)
    {
        sc_left = sc_hand(0);
        if (!sc_left)
            return;
        sc_left_t = now;
        sc_grip(sc_left, 1);
        sc_pinch = sc_pose_id(sc_left, "HP_Match");
        int ok = sc_pose(sc_left, sc_pinch);
        uint8_t* v = NULL;
        uint8_t q[16] = {0};
        if (de_call(sc_left, "GetVisualHandMesh", q))
            v = *(uint8_t**)q;
        sc_lskin = v && obj_alive(v) && sc_has(v, "L_Index_03") ? v : sc_mesh_of(sc_left, "L_Index_03");
        sc_bind(menu);
    }
    if (!obj_alive(sc_left))
    {
        sc_left = NULL;
        sc_lskin = NULL;
        return;
    }
    sc_pose(sc_left, sc_pinch);
    if (!sc_grip_off(sc_left))
        sc_grip(sc_left, 1);
    if (now - sc_left_t < 350 || !sc_lskin || !obj_alive(sc_lskin) || !sc_pan || !obj_alive(sc_pan))
        return;
    if (!sc_lock && (!g_is_flat || sc_tip_on))
    {
        float g = sc_face(menu, now - sc_left_t < 700);
    }
    sc_pin(menu);
    if (!sc_seen && now - sc_left_t > 430)
        sc_hide(menu, 0);
}

static void st_spot(uint8_t* world, int low)
{
    static uint8_t *lw, *wc;
    static int is;
    if (world != lw)
    {
        lw = world;
        wc = NULL;
        is = 0;
    }
    if (is == low && !(low && !wc))
        return;
    char a[80];
    if (!wc || !obj_alive(wc))
    {
        wc = NULL;
        uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
        int n = *(int32_t*)(g_base + 0x69D50A4);
        for (int i = cx_at(CX("WidgetComponent", 0), 0); i < n && !wc; i = cx_at(CX("WidgetComponent", 0), i + 1))
        {
            uint8_t* k = chunks[i >> 16];
            uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || _stricmp(cb_name(*(uint8_t**)(o + 0x10), a), "WidgetComponent"))
                continue;
            uint8_t* own = *(uint8_t**)(o + 0x20);
            if (own && obj_live(own) && !_stricmp(cb_name(*(uint8_t**)(own + 0x10), a), "BP_MPStoryText_C") &&
                strncmp(cb_name(own, a), "Default__", 9) && actor_world(own) == world)
                wc = o;
        }
        if (!wc)
            return;
    }
    uint8_t q[16] = {0};
    de_call(wc, "GetAttachParent", q);
    uint8_t* f = de_method(wc, "K2_SetRelativeLocation");
    int ok = *(uint8_t**)q != NULL;
    is = low;
    if (!f || !ok)
        return;
    float z[4] = {0, 0, low ? -585.f : 0, 0}, s[4] = {low ? .6f : 1.f, low ? .6f : 1.f, low ? .6f : 1.f, 0};
    uint8_t p[512] = {0};
    memcpy(p + ob_at(f, "NewLocation"), z, 12);
    p[ob_at(f, "bTeleport")] = 1;
    o_PE(wc, f, p);
    memset(p, 0, 64);
    memcpy(p, s, 12);
    de_call(wc, "SetRelativeScale3D", p);
}

static void sc_aim(int near_it)
{
    if (near_it == sc_point_on)
    {
        if (near_it && sc_right && obj_alive(sc_right))
            sc_pose(sc_right, sc_push);
        return;
    }
    if (!near_it)
    {
        if (sc_right && obj_alive(sc_right))
            sc_unpose(sc_right, sc_push);
        sc_right = NULL;
        sc_point_on = 0;
        return;
    }
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 200)
        return;
    t = now;
    uint8_t* h = sc_hand(1);
    if (!h)
        return;
    uint8_t q[16] = {0};
    if (de_call(h, "GetGripActor", q) && *(uint8_t**)q)
        return;
    sc_right = h;
    sc_point_on = 1;
    sc_push = sc_pose_id(h, "HP_FingerPoke");
    sc_pose(h, sc_push);
}

static int sc_in(uint8_t* o, uint8_t* top)
{
    for (int i = 0; o && i < 12; i++, o = *(uint8_t**)(o + 0x20))
        if (o == top)
            return 1;
    return 0;
}

#define SC_FLIP 1.f
static uint8_t* gx_next(int* i, CxF* f);

static struct
{
    uint8_t* w;
    int slide;
} sc_it[96];

static int sc_itn;

static void sc_quick(void)
{
    static DWORD t;
    static uint8_t* pan;
    DWORD now = GetTickCount();
    if (!sc_pan || (pan == sc_pan && now - t < 1500))
        return;
    pan = sc_pan;
    t = now;
    sc_itn = 0;
    uint8_t q[16] = {0};
    if (!de_call(sc_pan, "GetUserWidgetObject", q) || !*(uint8_t**)q)
        return;
    uint8_t* top = *(uint8_t**)q;
    uint8_t* o;
    int i = 0;
    while (sc_itn < 96 && (o = gx_next(&i, CX("Button|CheckBox|Slider", 1))))
        if (obj_alive(o) && sc_in(o, top))
        {
            sc_it[sc_itn].w = o;
            sc_it[sc_itn++].slide = cb_is(o, "Slider");
        }
}

static int sc_over(void)
{
    for (int i = 0; i < sc_itn; i++)
    {
        uint8_t q[16] = {0};
        if (obj_alive(sc_it[i].w) && de_call(sc_it[i].w, "IsHovered", q) && q[0])
            return i;
    }
    return -1;
}

static int sc_slide(uint8_t* w, float x, float y)
{
    static uint8_t *lib, *fa, *fs, *ft;
    if (!lib)
    {
        lib = de_object("Default__SlateBlueprintLibrary");
        if (lib)
        {
            fa = de_method(lib, "LocalToAbsolute");
            fs = de_method(lib, "GetLocalSize");
        }
    }
    if (!w || !obj_alive(w) || !lib || !fa || !fs)
        return 0;
    ft = de_method(w, "GetCachedGeometry");
    if (!ft)
        return 0;
    _Alignas(16) uint8_t g[256] = {0}, p[512];
    o_PE(w, ft, g);
    int gs = *(uint16_t*)(ft + 0xB6);
    if (gs < 16 || gs > 200)
        return 0;
    float sz[2], a[2], b[2];
    memset(p, 0, 512);
    memcpy(p, g, gs);
    o_PE(lib, fs, p);
    memcpy(sz, p + ob_at(fs, "ReturnValue"), 8);
    for (int i = 0; i < 2; i++)
    {
        memset(p, 0, 512);
        memcpy(p, g, gs);
        float lc[2] = {i ? sz[0] : 0, sz[1] * .5f};
        memcpy(p + ob_at(fa, "LocalCoordinate"), lc, 8);
        o_PE(lib, fa, p);
        memcpy(i ? b : a, p + ob_at(fa, "ReturnValue"), 8);
    }
    float ds[2] = {0}, cs[3] = {0};
    uint8_t q[32] = {0};
    de_call(sc_pan, "GetDrawSize", q);
    memcpy(ds, q, 8);
    sc_vec(sc_pan, "K2_GetComponentScale", cs);
    if (ds[0] < 10 || cs[1] == 0 || b[0] - a[0] < 10)
        return 0;
    float px = ds[0] * .5f - x / cs[1] * SC_FLIP, fr = (px - a[0]) / (b[0] - a[0]);
    (void)y;
    float mn = 0, mx = 1;
    int m0 = cb_prop(w, "MinValue"), m1 = cb_prop(w, "MaxValue");
    if (m0 && m1)
    {
        mn = *(float*)(w + m0);
        mx = *(float*)(w + m1);
    }
    fr = fr < 0 ? 0 : fr > 1 ? 1 : fr;
    float v = floorf((mn + (mx - mn) * fr) * 4 + .5f) * .25f;
    if (v < mn)
        v = mn;
    if (v > mx)
        v = mx;
    memset(q, 0, 32);
    de_call(w, "GetValue", q);
    float was = *(float*)q;
    if (fabsf(was - v) > .001f)
    {
        memset(q, 0, 32);
        memcpy(q, &v, 4);
        de_call(w, "SetValue", q);
    }
    return 1;
}

static void sc_poke(uint8_t* menu)
{
    static int down, held;
    static DWORD at0, tap;
    static uint8_t *was, *last, *hit;
    static int pk = -1;
    if (was != sc_wic)
    {
        was = sc_wic;
        pk = -1;
        down = held = 0;
        last = hit = NULL;
    }
    float tip[3], at[3], n[3], r[3], u[3], none[3] = {0};
    if (!sc_pan || !obj_alive(sc_pan) || !sc_tip(tip) || !sc_vec(sc_pan, "K2_GetComponentLocation", at) ||
        !sc_vec(sc_pan, "GetForwardVector", n) || !sc_vec(sc_pan, "GetRightVector", r) || !sc_vec(sc_pan, "GetUpVector", u))
    {
        sc_pushed(NULL);
        return;
    }
    float o[3] = {tip[0] - at[0], tip[1] - at[1], tip[2] - at[2]}, d = o[0] * n[0] + o[1] * n[1] + o[2] * n[2],
          x = o[0] * r[0] + o[1] * r[1] + o[2] * r[2], y = o[0] * u[0] + o[1] * u[1] + o[2] * u[2], hx = 10.9f * SC_BIG, hy = 7.2f * SC_BIG;
    int face = fabsf(x) < hx && fabsf(y) < hy, near_it = d < 12 && d > (down ? -14 : -4) && face;

    static struct
    {
        int on, seen, n;
        DWORD t, pt;
        float s[3], b[3], x, y;
    } pe;

    static const float nb[7][2] = {{0, 0}, {0, -.8f}, {0, .8f}, {-.8f, 0}, {.8f, 0}, {0, -1.5f}, {0, 1.5f}};
    static float od = 99;
    static int ok0;
    int went = ok0 && !down && od > .4f && od < 45 && d <= .4f && d > -30 && face;
    if (went)
        near_it = 1;
    od = d;
    ok0 = 1;
    sc_aim(near_it);
    sc_quick();
    if (near_it && d < 3)
        sc_stay(menu);
    else if (!near_it || d > 5)
        sc_free(menu);
    float pen = near_it && d < .1f ? .1f - d : 0, pv[3] = {n[0] * pen, n[1] * pen, n[2] * pen};
    sc_pushed(pen > 0 ? pv : none);
    float s[3];
    for (int i = 0; i < 3; i++)
        s[i] = tip[i] + n[i] * ((near_it ? .3f : 40.f) - d);
    float rot[3] = {atan2f(-n[2], sqrtf(n[0] * n[0] + n[1] * n[1])) * 57.29578f, atan2f(-n[1], -n[0]) * 57.29578f, 0};
    uint8_t* mv = de_method(sc_wic, "K2_SetWorldLocationAndRotation");
    if (!mv)
        return;
    uint8_t p[512] = {0};
    memcpy(p + ob_at(mv, "NewLocation"), s, 12);
    memcpy(p + ob_at(mv, "NewRotation"), rot, 12);
    p[ob_at(mv, "bTeleport")] = 1;
    o_PE(sc_wic, mv, p);
    if (pe.on)
    {
        memcpy(s, pe.s, 12);
        memset(p, 0, 512);
        memcpy(p + ob_at(mv, "NewLocation"), s, 12);
        memcpy(p + ob_at(mv, "NewRotation"), rot, 12);
        p[ob_at(mv, "bTeleport")] = 1;
        o_PE(sc_wic, mv, p);
    }
    int dn = near_it && d < (down ? 1.f : .4f);
    DWORD now = GetTickCount();
    static int said;
    if (dn != down)
    {
        down = dn;
        at0 = now;
        if (dn && !pe.on && !held)
        {
            pe.on = 1;
            pe.seen = pe.n = 0;
            pe.t = pe.pt = now;
            pe.x = x;
            pe.y = y;
            memcpy(pe.s, s, 12);
            memcpy(pe.b, s, 12);
            pk = -1;
        }
        if (!dn && held == 3)
            held = 0;
    }
    if (held == 3)
    {
        sc_slide(last, x, y);
        return;
    }
    if (held == 1)
    {
        if (now - tap > 45)
        {
            sc_key(sc_wic, "ReleasePointerKey");
            held = 0;
            pe.on = 0;
        }
        return;
    }
    if (!pe.on)
        return;
    int k = sc_over();
    if (k < 0 || k != pk)
    {
        if (k < 0 && now - pe.pt > 45 && pe.n < 6)
        {
            pe.n++;
            pe.pt = now;
            for (int i = 0; i < 3; i++)
                pe.s[i] = pe.b[i] + r[i] * nb[pe.n][0] + u[i] * nb[pe.n][1];
        }
        pk = k;
        if (now - pe.t > 450)
        {
            pe.on = 0;
        }
        return;
    }
    if (++pe.seen < 2)
        return;
    uint8_t* w = sc_it[k].w;
    if (w == hit && now - tap < 200)
    {
        pe.on = 0;
        return;
    }
    last = hit = w;
    tap = now;
    if (sc_it[k].slide)
    {
        pe.on = 0;
        if (down)
            held = 3;
        sc_slide(w, down ? x : pe.x, down ? y : pe.y);
        return;
    }
    held = 1;
    sc_key(sc_wic, "PressPointerKey");
    if (said++ < 40)
    {
    }
}

static DWORD sc_shown_t;

static void sc_steps(void)
{
    for (int i = 0; i < sc_itn; i++)
    {
        uint8_t* b = sc_it[i].w;
        if (!sc_it[i].slide || !obj_alive(b))
            continue;
        uint8_t p[32] = {0};
        if (!de_call(b, "GetValue", p))
            continue;
        float v = *(float*)p, k = floorf(v * 4 + .5f) * .25f;
        if (fabsf(v - k) < .001f)
            continue;
        memset(p, 0, 32);
        memcpy(p, &k, 4);
        de_call(b, "SetValue", p);
    }
}

static void sc_mold(void)
{
    static DWORD t;
    static uint8_t* done;
    DWORD now = GetTickCount();
    if (now - t < 700)
        return;
    t = now;
    if (done && obj_alive(done))
        return;
    int i = 0;
    uint8_t* o;
    char a[80];
    done = NULL;
    while ((o = gx_next(&i, CX("Slider", 1))))
    {
        uint8_t* tr = *(uint8_t**)(o + 0x20);
        uint8_t* w = tr && obj_alive(tr) ? *(uint8_t**)(tr + 0x20) : NULL;
        if (!w || !obj_alive(w) || strcmp(cb_name(w, a), "WBP_GenericSlider_C"))
            continue;
        int m = cb_prop(o, "MouseUsesStep");
        if (!m)
            return;
        done = o;
        if (!o[m])
        {
            o[m] = 1;
        }
        return;
    }
}

static void sc_point(void)
{
    sc_mold();
    if (sc_pan && obj_alive(sc_pan))
        sc_quick();
    uint8_t* menu = sc_panel && obj_alive(sc_panel) ? sc_panel : NULL;
    {
        static DWORD st;
        if (sc_late && g_menu_open && GetTickCount() - st > 200)
        {
            st = GetTickCount();
            sc_show();
        }
    }
    if (!g_menu_open)
    {
        sc_late = 0;
        sc_drop();
        sc_guard();
        sc_wic = NULL;
        sc_panel = NULL;
        sc_pan = NULL;
        return;
    }
    int fin = !g_is_flat || sc_tip_on;
    if (!menu)
    {
        static DWORD t;
        DWORD now = GetTickCount();
        if (now - t < 60)
            return;
        t = now;
        menu = de_alive_of("BP_MPMenu_C");
        if (!menu)
            return;
        sc_panel = menu;
        sc_wic = NULL;
        sc_shown_t = now;
        sc_seen = 1;
        if (fin)
            sc_hide(menu, 1);
        uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
        int n = *(int32_t*)(g_base + 0x69D50A4), done = 0;
        for (int i = cx_at(CX("WidgetComponent", 1), 0); i < n; i = cx_at(CX("WidgetComponent", 1), i + 1))
        {
            uint8_t* k = chunks[i >> 16];
            uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || *(uint8_t**)(o + 0x20) != menu || !obj_live(o) || !cb_is(o, "WidgetComponent"))
                continue;
            uint8_t q[64] = {0};
            q[0] = 1;
            de_call(o, "SetCollisionEnabled", q);
            uint8_t r[64] = {0};
            de_call(o, "SetCollisionResponseToAllChannels", r);
            done++;
            sc_pan = o;
        }
        uint8_t* c = de_object("WidgetInteractionComponent");
        uint8_t* f = de_method(menu, "AddComponentByClass");
        if (c && f)
        {
            _Alignas(16) uint8_t p[256] = {0};
            float x[12] = {0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 0};
            *(uint8_t**)(p + gu_at(f, "Class")) = c;
            memcpy(p + gu_at(f, "RelativeTransform"), x, 48);
            o_PE(menu, f, p);
            sc_wic = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
        }
        if (sc_wic)
        {
            int a = cb_prop(sc_wic, "InteractionSource"), b = cb_prop(sc_wic, "InteractionDistance"),
                v = cb_prop(sc_wic, "VirtualUserIndex");
            if (a)
                sc_wic[a] = fin ? 0 : 1;
            if (b)
                *(float*)(sc_wic + b) = fin ? 3.f : 1000.f;
            if (v)
                *(int32_t*)(sc_wic + v) = 5;
            int tc = cb_prop(sc_wic, "TraceChannel");
            if (tc && sc_pan)
            {
                uint8_t r[64] = {0};
                r[0] = sc_wic[tc];
                r[1] = 2;
                de_call(sc_pan, "SetCollisionResponseToChannel", r);
            }
        }
        if (fin)
        {
            uint8_t p[32] = {0};
            float now3[3] = {0}, big[3];
            sc_vec(menu, "GetActorScale3D", now3);
            for (int i = 0; i < 3; i++)
                big[i] = (g_is_flat ? 1 : now3[i]) * SC_BIG;
            memcpy(p, big, 12);
            de_call(menu, "SetActorScale3D", p);
            float ds[3] = {0}, cs[3] = {0};
            if (sc_pan)
            {
                uint8_t q[32] = {0};
                de_call(sc_pan, "GetDrawSize", q);
                memcpy(ds, q, 8);
                sc_vec(sc_pan, "K2_GetComponentScale", cs);
            };
        }
    }
    if (!sc_wic || !obj_alive(sc_wic))
        return;
    sc_steps();
    if (fin)
    {
        sc_hold(menu);
        if (!sc_seen && GetTickCount() - sc_shown_t > 1200)
            sc_hide(menu, 0);
        sc_poke(menu);
        return;
    }
    static int was, over = -1;
    uint8_t q[16] = {0};
    de_call(sc_wic, "IsOverInteractableWidget", q);
    uint8_t h[16] = {0};
    de_call(sc_wic, "GetHoveredWidgetComponent", h);
    int ov = (*(uint8_t**)h != NULL) + 2 * (q[0] != 0);
    if (ov != over)
    {
        over = ov;
    }
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    SHORT ks = GetAsyncKeyState(VK_LBUTTON);
    int dn = pid == GetCurrentProcessId() && ((ks & 0x8000) || (!was && (ks & 1)));
    if (dn != was)
    {
        was = dn;
        sc_key(sc_wic, dn ? "PressPointerKey" : "ReleasePointerKey");
    }
}

static int sc_kind(uint8_t* c)
{
    char nm[80];
    for (int i = 0; !CB_BAD(c) && i < 40; i++, c = *(uint8_t**)(c + 0x40))
    {
        cb_name(c, nm);
        if (!strcmp(nm, "TWDWalkerAICharacter"))
            return 1;
        if (!strcmp(nm, "TWDCharacter"))
            return 2;
    }
    return 3;
}

static struct
{
    uint8_t* o;
    DWORD seen;
    int idx, done;
} sc_n[800];

static int sc_arr(uint8_t* o, const char* n, uint8_t*** d)
{
    int a = cb_prop(o, n);
    *d = a ? *(uint8_t***)(o + a) : NULL;
    return a && *d ? *(int32_t*)(o + a + 8) : 0;
}

static void sc_net(int s, int look)
{
    uint8_t* o = sc_n[s].o;
    uint8_t** all;
    uint8_t** act;
    uint8_t** got;
    int na = sc_arr(o, "ConnectedSpawners", &all), nf = sc_arr(o, "ActiveConnectedSpawners", &act),
        ng = sc_arr(o, "AllSpawnedActors", &got);
    int e = cb_prop(o, "OnBeginPlayEvent");
    uint8_t* ev = e ? o + e : NULL;
    int live = 0, kind = 0;
    char cn[80] = "-", nn[80];
    for (int i = 0; i < ng; i++)
        if (got[i] && obj_alive(got[i]))
        {
            live++;
            if (!kind)
            {
                kind = sc_kind(*(uint8_t**)(got[i] + 0x10));
            }
        }
    static int said;
    if (look || !ev || !ev[0] || !ng || !kind)
        return;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int np = me ? cb_players(me, l) : 2;
    int pct = kind == 3 ? sc_items(np) : kind == 1 ? sc_walkers(np) : sc_people();
    if (kind != 3 || pct == 100)
        return;
    int extra;
    if (pct > 100)
    {
        float x = (float)ng * (float)(pct - 100) / 100.f;
        extra = (int)x;
        if ((float)(rand() % 1000) / 1000.f < x - (float)extra)
            extra++;
    }
    else
        extra = 0;
    if (extra > 0)
    {
        uint8_t* f = de_method(o, "SpawnSeveral");
        if (!f)
            return;
        uint8_t p[128] = {0};
        *(int32_t*)(p + gu_at(f, "Count")) = extra;
        *(int32_t*)(p + gu_at(f, "Index")) = -1;
        o_PE(o, f, p);
        uint8_t** g2;
        int n2 = sc_arr(o, "AllSpawnedActors", &g2), l2 = 0;
        for (int i = 0; i < n2; i++)
            if (g2[i] && obj_alive(g2[i]))
                l2++;
    }
}

static void sc_loot(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 3000)
        return;
    t = now;
    if (!sc_sm || !g_hosting || g_solo || !cb_names || !gu_pawn())
        return;
    static uint8_t* sm;
    static int total;
    if (sm != sc_sm)
    {
        sm = sc_sm;
        memset(sc_n, 0, sizeof sc_n);
        total = 0;
    }
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    static uint8_t* base;
    if (!base || !obj_alive(base))
        base = de_object("SDIActorSpawnerNetwork");
    if (!base)
        return;
    for (int i = cx_at(CX("SDIActorSpawnerNetwork", 1), 0); chunks && i < n; i = cx_at(CX("SDIActorSpawnerNetwork", 1), i + 1))
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        int hit = 0;
        uint8_t* c = *(uint8_t**)(o + 0x10);
        for (int j = 0; c && j < 8; j++, c = *(uint8_t**)(c + 0x40))
            if (c == base)
            {
                hit = 1;
                break;
            }
        if (!hit || !strncmp(cb_name(o, a), "Default__", 9))
            continue;
        int s = -1;
        for (int j = 0; j < total; j++)
            if (sc_n[j].o == o)
            {
                s = j;
                break;
            }
        if (s < 0)
        {
            if (total >= 800)
                continue;
            s = total++;
            sc_n[s].o = o;
            sc_n[s].seen = now;
            continue;
        }
        if (!sc_n[s].done && now - sc_n[s].seen > 5000)
        {
            sc_n[s].done = 1;
            sc_net(s, 0);
        }
    }
    static int last;
    if (total != last)
    {
        last = total;
    }
}

static struct
{
    uint8_t* at;
    int32_t tag;
    int base, wrote;
    DWORD use;
} sc_r[600];

static int sc_rn;

static int sc_tagkind(uint8_t* sm, int32_t tag, char* first)
{
    uint8_t* t = de_member(sm, "ProjectTagTable");
    if (!t || !obj_alive(t))
        return 0;
    uint8_t* d = *(uint8_t**)(t + 0x30);
    int n = *(int32_t*)(t + 0x38);
    if (!d || n < 1 || n > 3000 || IsBadReadPtr(d, (size_t)n * 0x18))
        return 0;
    for (int i = 0; i < n; i++)
    {
        if (*(int32_t*)(d + i * 0x18) != tag)
            continue;
        uint8_t* r = *(uint8_t**)(d + i * 0x18 + 8);
        if (!r || IsBadReadPtr(r, 0x48))
            return 0;
        for (int q = 0; q < 2; q++)
        {
            uint8_t** p = *(uint8_t***)(r + (q ? 0x28 : 8));
            int m = *(int32_t*)(r + (q ? 0x30 : 0x10));
            if (p && m > 0 && !IsBadReadPtr(p, 8) && p[0] && obj_alive(p[0]))
            {
                cb_name(p[0], first);
                return sc_kind(p[0]);
            }
        }
    }
    return 0;
}

static int sc_fighter(const char* c)
{
    return !strstr(c, "Beggar") && !strstr(c, "Shakedown") && !strstr(c, "Story") && !strstr(c, "Exile") && !strstr(c, "Trader") &&
           !strstr(c, "Civ");
}

static void sc_rows(uint8_t* sm)
{
    char a[80], b[80];
    uint8_t* t = de_member(sm, "SpawnCommandTable");
    if (!t || !obj_alive(t))
        return;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int np = me ? cb_players(me, l) : g_lb_n + 1;
    uint8_t* d = *(uint8_t**)(t + 0x30);
    int n = *(int32_t*)(t + 0x38), ch = 0, all = 0;
    if (!d || n < 1 || n > 500 || IsBadReadPtr(d, (size_t)n * 0x18))
        return;
    for (int i = 0; i < n; i++)
    {
        uint8_t* r = *(uint8_t**)(d + i * 0x18 + 8);
        if (!r || IsBadReadPtr(r, 0x30))
            continue;
        cb_name(r + 8 - 0x18, b);
        int32_t tag = *(int32_t*)(r + 8);
        int pct = 100;
        if (!_strnicmp(b, "Loot", 4) || !_strnicmp(b, "ExteriorJunk", 12) || !_strnicmp(b, "Explosive", 9))
            pct = sc_items(np);
        else if (!_strnicmp(b, "AI_", 3))
        {
            char fc[80] = "-";
            int k = sc_tagkind(sm, tag, fc);
            pct = k == 1 ? sc_walkers(np) : k == 2 && sc_fighter(fc) ? sc_people() : 100;
        }
        else
            continue;
        int s = -1;
        for (int j = 0; j < sc_rn; j++)
            if (sc_r[j].at == r && sc_r[j].tag == tag)
                s = j;
        int v = *(int32_t*)(r + 0x18);
        if (s < 0)
        {
            if (sc_rn < 600)
                s = sc_rn++;
            else
            {
                s = 0;
                for (int j = 1; j < 600; j++)
                    if (sc_r[j].use < sc_r[s].use)
                        s = j;
            }
            sc_r[s].at = r;
            sc_r[s].tag = tag;
            sc_r[s].base = v;
            sc_r[s].wrote = v;
        }
        if (v != sc_r[s].wrote)
            sc_r[s].base = v;
        sc_r[s].use = GetTickCount();
        int w = (sc_r[s].base * pct + 50) / 100;
        if (w != v)
        {
            *(int32_t*)(r + 0x18) = w;
            ch++;
        }
        sc_r[s].wrote = w;
        all++;
    }
}

static void sc_undo(uint8_t* sm)
{
    if (!sc_rn)
        return;
    uint8_t* t = de_member(sm, "SpawnCommandTable");
    if (!t || !obj_alive(t))
        return;
    uint8_t* d = *(uint8_t**)(t + 0x30);
    int n = *(int32_t*)(t + 0x38), b = 0;
    if (!d || n < 1 || n > 500 || IsBadReadPtr(d, (size_t)n * 0x18))
        return;
    for (int i = 0; i < n; i++)
    {
        uint8_t* r = *(uint8_t**)(d + i * 0x18 + 8);
        if (!r || IsBadReadPtr(r, 0x30))
            continue;
        for (int j = 0; j < sc_rn; j++)
            if (sc_r[j].at == r && sc_r[j].tag == *(int32_t*)(r + 8) && sc_r[j].wrote == *(int32_t*)(r + 0x18) &&
                sc_r[j].base != sc_r[j].wrote)
            {
                *(int32_t*)(r + 0x18) = sc_r[j].wrote = sc_r[j].base;
                b++;
                break;
            }
    }
}

static DWORD sc_when;
static uint8_t* sc_more_for;

static struct
{
    int32_t tag[2];
    int want;
} sc_q[40];

static int sc_qn, sc_qi, sc_got;

static int sc_isspot(uint8_t* o, uint8_t* base)
{
    uint8_t* c = *(uint8_t**)(o + 0x10);
    for (int j = 0; c && j < 8; j++, c = *(uint8_t**)(c + 0x40))
        if (c == base)
            return 1;
    return 0;
}

static void sc_more(void)
{
    static DWORD step;
    if (sc_qn > 0)
    {
        if (GetTickCount() - step < 250)
            return;
        step = GetTickCount();
        if (!sc_sm || !obj_alive(sc_sm))
        {
            sc_qn = 0;
            return;
        }
        int k = -1;
        for (int i = 0; i < sc_qn; i++)
        {
            int j = (sc_qi + i) % sc_qn;
            if (sc_q[j].want > 0)
            {
                k = j;
                break;
            }
        }
        if (k < 0)
        {
            uint8_t p[16] = {0};
            de_call(sc_sm, "PopulateSpawnTagMap", p);
            sc_qn = 0;
            return;
        }
        sc_qi = k + 1;
        uint8_t* base = de_object("SDIActorSpawner");
        uint8_t* u[160];
        int un = 0, bs = 0;
        uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
        int m = *(int32_t*)(g_base + 0x69D50A4);
        for (int i = cx_at(CX("SDIActorSpawner", 1), 0); chunks && i < m && un < 160; i = cx_at(CX("SDIActorSpawner", 1), i + 1))
        {
            uint8_t* c = chunks[i >> 16];
            uint8_t* o = c ? *(uint8_t**)(c + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !sc_isspot(o, base))
                continue;
            if (!bs)
                bs = cb_prop(o, "bHasSpawned");
            uint8_t** tg;
            int nt = sc_arr(o, "SpawnTags", &tg), ok = 0;
            for (int j = 0; j < nt; j++)
                if (*(int32_t*)((uint8_t*)tg + j * 8) == sc_q[k].tag[0])
                    ok = 1;
            if (ok && (o[bs] & 1))
                u[un++] = o;
        }
        if (!un)
        {
            sc_q[k].want = 0;
            return;
        }
        int n = sc_q[k].want < un ? sc_q[k].want : un;
        for (int i = 0; i < un; i++)
        {
            int j = rand() % un;
            uint8_t* x = u[i];
            u[i] = u[j];
            u[j] = x;
        }
        for (int i = 0; i < n; i++)
            u[i][bs] &= ~1;
        uint8_t p[16] = {1};
        de_call(sc_sm, "PopulateSpawnTagMap", p);
        uint8_t cmd[0x68] = {0};
        memcpy(cmd + 8, sc_q[k].tag, 8);
        *(int32_t*)(cmd + 0x18) = n;

        struct
        {
            uint8_t** d;
            int32_t n, m;
        } out = {0};

        ((void* (*)(void*, void*, void*, int))(g_base + 0x20F4FB0))(sc_sm, &out, cmd, 0);
        int back = 0;
        for (int i = 0; i < n; i++)
        {
            if (!(u[i][bs] & 1))
            {
                back++;
                u[i][bs] |= 1;
            }
        }
        char b[80];
        static int said;
        if (said++ < 60)
            cb_name((uint8_t*)sc_q[k].tag - 0x18, b);
        sc_got += n - back;
        if (back == n)
            sc_q[k].want = 0;
        else
            sc_q[k].want -= n - back;
        return;
    }
    if (!sc_sm || !g_hosting || g_solo || sc_more_for == sc_sm || !gu_pawn())
        return;
    DWORD now = GetTickCount();
    if (!sc_when)
    {
        sc_when = now;
        return;
    }
    if (now - sc_when < 6000)
        return;
    sc_when = 0;
    sc_more_for = sc_sm;
    sc_qi = 0;
    sc_got = 0;
    uint8_t* l[8];
    int pct = sc_items(cb_players(gu_pawn(), l));
    if (pct <= 100)
        return;
    uint8_t* base = de_object("SDIActorSpawner");
    if (!base)
        return;

    static struct
    {
        int32_t tag, num;
        int spots, used, have, base;
        uint8_t* u[120];
        int un;
    } g[40];

    int gn = 0;
    memset(g, 0, sizeof g);
    uint8_t* t = de_member(sc_sm, "SpawnCommandTable");
    if (!t || !obj_alive(t))
        return;
    uint8_t* d = *(uint8_t**)(t + 0x30);
    int n = *(int32_t*)(t + 0x38);
    if (!d || n < 1 || n > 500)
        return;
    char b[80];
    for (int i = 0; i < n && gn < 40; i++)
    {
        uint8_t* r = *(uint8_t**)(d + i * 0x18 + 8);
        if (!r || IsBadReadPtr(r, 0x30))
            continue;
        cb_name(r + 8 - 0x18, b);
        if (_strnicmp(b, "Loot", 4) && _strnicmp(b, "ExteriorJunk", 12) && _strnicmp(b, "Explosive", 9))
            continue;
        g[gn].tag = *(int32_t*)(r + 8);
        g[gn].num = *(int32_t*)(r + 0xC);
        g[gn].have = *(int32_t*)(r + 0x18);
        for (int j = 0; j < sc_rn; j++)
            if (sc_r[j].at == r)
                g[gn].base = sc_r[j].base;
        gn++;
    }
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int m = *(int32_t*)(g_base + 0x69D50A4), bs = 0;
    for (int i = cx_at(CX("SDIActorSpawner", 1), 0); chunks && i < m; i = cx_at(CX("SDIActorSpawner", 1), i + 1))
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !sc_isspot(o, base))
            continue;
        if (!bs)
            bs = cb_prop(o, "bHasSpawned");
        uint8_t** tg;
        int nt = sc_arr(o, "SpawnTags", &tg);
        if (nt < 1)
            continue;
        int32_t tag = *(int32_t*)tg;
        for (int j = 0; j < gn; j++)
            if (g[j].tag == tag)
            {
                g[j].spots++;
                if (o[bs] & 1)
                {
                    g[j].used++;
                    if (g[j].un < 120)
                        g[j].u[g[j].un++] = o;
                }
            }
    }
    float v[40], c = 1.f;
    int vn = 0;
    for (int j = 0; j < gn; j++)
        if (g[j].spots > g[j].used + 1 && g[j].have > 3 && g[j].used > 3)
            v[vn++] = (float)g[j].used / (float)g[j].have;
    for (int x = 0; x < vn; x++)
        for (int y = x + 1; y < vn; y++)
            if (v[y] < v[x])
            {
                float z = v[x];
                v[x] = v[y];
                v[y] = z;
            }
    if (vn)
        c = v[vn / 2];
    if (c < .2f || c > 1.f)
        c = c > 1.f ? 1.f : .7f;
    int tot = 0, was = 0, spots = 0;
    for (int j = 0; j < gn; j++)
    {
        int one = (int)((float)g[j].base * c + .5f);
        if (one > g[j].spots)
            one = g[j].spots;
        int want = one * pct / 100 - g[j].used;
        was += one;
        spots += g[j].spots;
        cb_name((uint8_t*)&g[j].tag - 0x18, b);
        if (want > 0 && g[j].un && sc_qn < 40)
        {
            sc_q[sc_qn].tag[0] = g[j].tag;
            sc_q[sc_qn].tag[1] = g[j].num;
            sc_q[sc_qn].want = want;
            sc_qn++;
            tot += want;
        }
    }
}

static struct
{
    uint8_t* c;
    int is;
} sc_c[1024];

static uint8_t* sc_done;

static void sc_reset(void)
{
    memset(sc_c, 0, sizeof sc_c);
    sc_done = NULL;
    sc_qn = 0;
    sc_when = 0;
    sc_more_for = NULL;
    sc_sm = NULL;
}

static void sc_event(uint8_t* o)
{
    int sp = !g_hosting || g_solo;
    if ((sp && !sc_rn) || !cb_names || o == sc_done)
        return;
    uint8_t* c = *(uint8_t**)(o + 0x10);
    unsigned h = (unsigned)(((uintptr_t)c >> 5) * 2654435761u) >> 22;
    if (sc_c[h].c != c)
    {
        sc_c[h].c = c;
        sc_c[h].is = cb_is(o, "TWDSpawnManager");
    }
    if (!sc_c[h].is)
        return;
    sc_done = o;
    if (sp)
        sc_undo(o);
    else
        sc_rows(o);
}

static void sc_string(uint8_t* text, char* out, int n)
{
    out[0] = 0;
    uint8_t* k = de_object("Default__KismetTextLibrary");
    uint8_t* f = de_method(k, "Conv_TextToString");
    if (!f)
        return;
    uint8_t p[128] = {0};
    memcpy(p + gu_at(f, "InText"), text, 0x18);
    o_PE(k, f, p);
    FStr* s = (FStr*)(p + *(uint16_t*)(f + 0xB8));
    int j = 0;
    const wchar_t* w = *(const wchar_t**)s;
    if (!w)
        return;
    for (; w[j] && j < n - 1; j++)
        out[j] = w[j] < 127 ? (char)w[j] : w[j] == 0x2019 ? '\'' : '?';
    out[j] = 0;
}

static __attribute__((unused)) void sc_panels(void)
{
    static uint8_t* done;
    static uint8_t* tex;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1000 || !cb_names)
        return;
    t = now;
    static uint8_t* w;
    if (!w || !obj_alive(w))
        w = de_alive_of("WBP_MPFront_C");
    if (!w || w == done)
        return;
    done = w;
    if (!gu_keep("/Game/UI/Textures/T_UI_SketchyBG.T_UI_SketchyBG", &tex))
        return;
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4), c = 0;
    char a[80];
    for (int i = 0; chunks && i < n; i++)
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || strcmp(cb_name(*(uint8_t**)(o + 0x10), a), "Border"))
            continue;
        cb_name(o, a);
        size_t l = strlen(a);
        if (strncmp(a, "Page", 4))
            continue;
        uint8_t p[32] = {0};
        if (l > 6 && !strcmp(a + l - 7, "_Dialog"))
        {
            *(uint8_t**)p = tex;
            c += de_call(o, "SetBrushFromTexture", p);
        }
        else
        {
            int bg = cb_prop(o, "Background");
            float* tc = bg ? (float*)(o + bg + 0x20) : NULL;
            if (!tc || tc[3] < .3f || tc[3] > .35f)
            {
                continue;
            }
            tc[3] = .93f;
            float q[4] = {1, 1, 1, 1};
            memcpy(p, q, 16);
            c += de_call(o, "SetBrushColor", p);
        }
    }
}
