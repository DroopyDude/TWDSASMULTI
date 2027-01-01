// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int wa_bit(uint8_t* o, const char* n);
static fnExec o_Signif;

static int wa_player(uint8_t* o)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int n = me ? cb_players(me, l) : 0;
    return cb_in(l, n, o);
}

static void h_Signif(void* ctx, void* stack, void* res)
{
    o_Signif(ctx, stack, res);
    if (res && g_hosting && !*(uint8_t*)res && wa_player((uint8_t*)ctx))
        *(uint8_t*)res = 1;
}

static void wa_views(void);
static void wa_every(void);
static void wa_fall(void);
static void wa_blade(void);
static void wa_pace(void);
static int wa_unwound(int all);
static int g_wa_clean;
static void ez_tick(void);
static void tun_tick(void);

static void wa_tick(void)
{
    ez_tick();
    tun_tick();
    if (g_client && g_wa_clean)
        wa_unwound(0);
    wa_views();
    wa_every();
    wa_fall();
    wa_blade();
    wa_pace();
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 2000)
        return;
    t = now;
    if (!g_hosting || !cb_names || !gu_pawn())
        return;
    static uint8_t* f;
    if (!f)
        f = de_method(gu_pawn(), "IsSignificant");
    if (!f || *(fnExec*)(f + 0xD8) == h_Signif)
        return;
    o_Signif = *(fnExec*)(f + 0xD8);
    *(fnExec*)(f + 0xD8) = h_Signif;
}

static float* wa_loc(uint8_t* a)
{
    uint8_t* r = *(uint8_t**)(a + 0x138);
    return r ? (float*)(r + 0x124) : NULL;
}

static int wa_bit(uint8_t* o, const char* n)
{
    char a[80];
    int hit;
    QkE* e = qk_at(*(uint8_t**)(o + 0x10), qk_hash(n, 6), &hit);
    if (hit && qk_good(e))
        return e->v < 0 ? -1 : (o[e->v >> 8] & (e->v & 255)) != 0;
    for (uint8_t* c = *(uint8_t**)(o + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!strcmp(cb_name(p + 0x10, a), n))
            {
                int64_t v = qk_val(e, (int64_t)(*(int32_t*)(p + 0x4C) + p[0x79]) << 8 | p[0x7A], 0);
                return (o[v >> 8] & (v & 255)) != 0;
            }
    return (int)qk_val(e, -1, 1);
}

static void wa_list(void)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    float* c = wa_loc(me);
    char a[80], b[80];
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int m = *(int32_t*)(g_base + 0x69D50A4), all = 0;
    if (!c)
        return;
    for (int i = 0; chunks && i < m; i++)
    {
        uint8_t* q = chunks[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        cb_name(*(uint8_t**)(o + 0x10), a);
        if (strstr(a, "ignificanceManager") && strncmp(cb_name(o, b), "Default__", 9))
        {
            uint8_t** v = *(uint8_t***)o;
        }
        if (!cb_is(o, "TWDCharacter") || actor_world(o) != actor_world(me))
            continue;
        cb_name(o, b);
        all++;
        float* z = wa_loc(o);
        if (!z)
            continue;
        float s = sqrtf((z[0] - c[0]) * (z[0] - c[0]) + (z[1] - c[1]) * (z[1] - c[1]) + (z[2] - c[2]) * (z[2] - c[2])) / 100;
        int hid = wa_bit(o, "bHidden");
        uint8_t** v = *(uint8_t***)o;
        int nf = cb_prop(o, "NetUpdateFrequency"), nd = cb_prop(o, "NetDormancy"), nc = cb_prop(o, "NetCullDistanceSquared");
        if (hid == 1)
            continue;
        {
            uint8_t* lv = *(uint8_t**)(o + 0x20);
            uint8_t* lw = lv ? *(uint8_t**)(lv + 0x20) : NULL;
        }
    }
}

typedef struct
{
    uint8_t* d;
    int32_t n;
} wa_view;

static void (*o_Views)(void*, wa_view*);
static __attribute__((aligned(16))) uint8_t wa_vp[8][48];
static int wa_vn;

static void h_Views(void* self, wa_view* v)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (g_hosting && !g_solo && v && v->d && v->n > 0 && v->n < 4)
    {
        uint8_t* me = gu_pawn();
        uint8_t* l[8];
        int n = me ? cb_players(me, l) : 0;
        wa_view w;
        w.d = wa_vp[0];
        w.n = 0;
        for (int i = 0; i < v->n; i++)
            memcpy(wa_vp[w.n++], v->d + i * 48, 48);
        float* vw = (float*)v->d + 4;
        float* mb = me ? wa_loc(me) : NULL;
        int away = mb && (vw[0] - mb[0]) * (vw[0] - mb[0]) + (vw[1] - mb[1]) * (vw[1] - mb[1]) + (vw[2] - mb[2]) * (vw[2] - mb[2]) >
                             1000.f * 1000.f;
        for (int i = 0; i < n && w.n < 8; i++)
            if (l[i] != me || away)
            {
                uint8_t* r = *(uint8_t**)(l[i] + 0x138);
                if (!r || !obj_alive(r))
                    continue;
                memcpy(wa_vp[w.n], r + 0x1D0, 48);
                ((float*)wa_vp[w.n])[6] += 60.f;
                w.n++;
            }
        if (w.n != wa_vn)
        {
            wa_vn = w.n;
        }
        if (w.n > v->n)
        {
            o_Views(self, &w);
            return;
        }
    }
    (void)t;
    (void)now;
    o_Views(self, v);
}

static void wa_views(void)
{
    static int done;
    static DWORD t;
    if (done || !g_hosting)
        return;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    uint8_t* o = de_alive_of("SDISignificanceManager");
    if (!o)
        return;
    uint8_t** vt = *(uint8_t***)o;
    if ((uint8_t*)vt[78] - g_base != 0xE4E2C0)
    {
        done = 1;
        return;
    }
    DWORD old;
    if (!VirtualProtect(&vt[78], 8, PAGE_READWRITE, &old))
        return;
    o_Views = (void (*)(void*, wa_view*))vt[78];
    vt[78] = (uint8_t*)h_Views;
    VirtualProtect(&vt[78], 8, old, &old);
    done = 1;
}

static int wa_tpk;

static int wa_put(uint8_t* o, float x, float y, float z)
{
    uint8_t* f = de_method(o, "K2_TeleportTo");
    if (!f)
        return 0;
    uint8_t rt[32] = {0};
    de_call(o, "K2_GetActorRotation", rt);
    for (int k = 0; k < 14; k++)
    {
        uint8_t p[64] = {0};
        memcpy(p + gu_at(f, "DestRotation"), rt, 12);
        float* v = (float*)(p + gu_at(f, "DestLocation"));
        v[0] = x;
        v[1] = y;
        v[2] = z + k * 25.f;
        o_PE(o, f, p);
        if (p[*(uint16_t*)(f + 0xB8)])
            return 1;
    }
    return 0;
}

static void wa_by(float m, int hide)
{
    uint8_t* me = gu_pawn();
    uint8_t* pc = gu_pc();
    if (!me || !pc)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    uint8_t* o = NULL;
    for (int i = 0; i < n; i++)
        if (l[i] != me)
            o = l[i];
    if (!o)
        return;
    float c[3];
    memcpy(c, wa_loc(me), 12);
    uint8_t* lf = ob_fn(pc, "LineOfSightTo");
    for (int k = 0; k < 24; k++)
    {
        float a = k * .2618f;
        if (!wa_put(o, c[0] + cosf(a) * m * 100, c[1] + sinf(a) * m * 100, c[2]))
            continue;
        uint8_t q[64] = {0};
        memcpy(q + ob_at(lf, "Other"), &o, 8);
        o_PE(pc, lf, q);
        int see = q[ob_at(lf, "ReturnValue")];
        if (see == !hide)
        {
            return;
        }
    };
}

static int g_wl_auto;

static void wa_every(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (!g_wl_auto || now - t < (DWORD)g_wl_auto * 1000)
        return;
    t = now;
    wa_list();
}

static int wa_unwound(int all)
{
    static struct
    {
        uint8_t* o;
        uint8_t* mat;
        DWORD t;
        int k;
    } l[96];

    static DWORD last;
    DWORD now = GetTickCount();
    if (!all && now - last < 500)
        return 0;
    last = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return 0;
    uint8_t* lv = actor_world(me);
    if (!lv)
        return 0;
    int n = 0;
    static int om;
    uint8_t z[64];
    for (int i = 0; i < g_skn[SK_WALKER]; i++)
    {
        uint8_t* o = g_sk[SK_WALKER][i];
        if (!obj_alive(o) || actor_world(o) != lv)
            continue;
        if (!om)
            om = cb_prop(o, "Mesh");
        uint8_t* m = om ? *(uint8_t**)(o + om) : NULL;
        uint8_t* sk = m && obj_alive(m) ? de_member(m, "SkeletalMesh") : NULL;
        if (!sk)
            continue;
        if (all)
        {
            memset(z, 0, 64);
            de_call(o, "RemoveAllWounds", z);
            n++;
            continue;
        }
        int k = -1, f = -1;
        for (int j = 0; j < 96; j++)
        {
            if (l[j].o == o)
                k = j;
            if (f < 0 && (!l[j].o || !obj_alive(l[j].o)))
                f = j;
        }
        if (k < 0)
        {
            if (f < 0)
                continue;
            k = f;
            l[k].o = o;
            l[k].mat = sk;
            l[k].t = now;
            l[k].k = 0;
        }
        if (l[k].mat != sk)
        {
            l[k].mat = sk;
            l[k].t = now;
            l[k].k = 0;
        }
        static const DWORD at[3] = {200, 1500, 4000};
        if (l[k].k < 3 && now - l[k].t >= at[l[k].k])
        {
            l[k].k++;
            memset(z, 0, 64);
            de_call(o, "RemoveAllWounds", z);
            n++;
        }
    }
    static int said;
    return n;
}

static void wa_hands(void)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    float* a = wa_loc(me);
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* s = g_sk[SK_SYNC][i];
        if (!obj_alive(s) || de_member(s, "OwnerChar") != me)
            continue;
        int h = cb_prop(s, "HeadT"), l = cb_prop(s, "HandLT"), r = cb_prop(s, "HandRT");
        if (!h || !l || !r)
        {
            return;
        }
        float *H = (float*)(s + h) + 4, *L = (float*)(s + l) + 4, *R = (float*)(s + r) + 4;
    }
}


static int wa_down(uint8_t* o)
{
    uint8_t* f = de_method(o, "StartRagdoll");
    if (!f)
        return 0;
    _Alignas(16) uint8_t p[256] = {0};
    int n = 0, said = 0;
    char a[80];
    static int once;
    if (!once)
        said = once = 1;
    for (uint8_t* q = *(uint8_t**)(f + 0x50); q && n < 7; q = *(uint8_t**)(q + 0x20), n++)
    {
        int at = *(int32_t*)(q + 0x4C);
        uint64_t k = **(uint64_t**)(q + 8);
        uint8_t t[0x20] = {0};
        memcpy(t + 0x18, &k, 8);
        cb_name(t, a);
        if (n == 2 || n == 5)
        {
            if (!strncmp(a, "Float", 5))
                *(float*)(p + at) = -1;
            else if (!strncmp(a, "Int", 3))
                *(int32_t*)(p + at) = -1;
        }
    }
    o_PE(o, f, p);
    return 1;
}

static void wa_fall(void)
{
    static struct
    {
        uint8_t* o;
        DWORD t;
        int n;
    } d[48];

    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 120 || !cb_names || (!g_hosting && !g_client) || g_solo)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    for (int k = 0; k < 2; k++)
    {
        int s = k ? SK_NPC : SK_WALKER;
        for (int i = 0; i < g_skn[s]; i++)
        {
            uint8_t* o = g_sk[s][i];
            if (!obj_alive(o) || actor_world(o) != w || cb_is(o, "TWDPlayerCharacter") || !tg_dead(o))
                continue;
            uint8_t* c = de_member(o, "CapsuleComponent");
            uint8_t* m = de_member(o, "Mesh");
            uint8_t q[16] = {0};
            if (!c || !m || !obj_alive(c) || !obj_alive(m) || !de_call(c, "GetCollisionEnabled", q) || !q[0])
                continue;
            int j = -1;
            for (int x = 0; x < 48; x++)
                if (d[x].o == o)
                    j = x;
            for (int x = 0; x < 48 && j < 0; x++)
                if (!d[x].o || now - d[x].t > 20000)
                {
                    j = x;
                    d[x].o = o;
                    d[x].t = now;
                    d[x].n = 0;
                }
            if (j < 0)
                continue;
            if (now - d[j].t < 250 || d[j].n > 2)
                continue;
            static const char* const up[3] = {"IsRagdollActive", "IsRagdollQueued", "IsRagdollAnimationActive"};
            int busy = 0;
            for (int x = 0; x < 3; x++)
            {
                uint8_t r[16] = {0};
                if (de_call(o, up[x], r) && r[0])
                    busy = 1 + x;
            }
            if (busy == 2 || busy == 3 && now - d[j].t < 2500)
                continue;
            d[j].n++;
            if (busy != 1)
                wa_down(o);
            memset(q, 0, 16);
            de_call(c, "SetCollisionEnabled", q);
            uint8_t r[16] = {0};
            de_call(o, "IsRagdollActive", r);
            static int said;
            char a[80];
            if (said++ < 20)
                cb_name(o, a);
        }
    }
}

static void wa_blade1(uint8_t* o)
{
    static int st, cp;
    static uint8_t* cl;
    if (!o || !obj_alive(o) || !cb_is(o, "TWDWeaponActor"))
        return;
    if (!st)
    {
        st = cb_prop(o, "RepStabState");
        cp = cb_prop(o, "CurrentStabCapsule");
        if (!st || !cp)
        {
            st = 0;
            return;
        }
    }
    if (!o[st] || *(uint8_t**)(o + cp))
        return;
    if (!cl)
    {
        cl = de_object("TWDWeaponHitCapsuleComponent");
        if (!cl)
            return;
    }
    uint8_t* f = de_method(o, "GetComponentByClass");
    if (!f)
        return;
    uint8_t p[64] = {0};
    *(uint8_t**)p = cl;
    o_PE(o, f, p);
    uint8_t* c = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    if (!c || !obj_alive(c))
        return;
    *(uint8_t**)(o + cp) = c;
    static int said;
    char a[80];
    if (said++ < 10)
        cb_name(o, a);
}

static void wa_blade(void)
{
    if (!cb_names || (!g_hosting && !g_client) || g_solo || !gu_pawn())
        return;
    static int l, r;
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* y = g_sk[SK_SYNC][i];
        if (!obj_alive(y) || de_member(y, "Owner") == gu_pc())
            continue;
        if (!r)
        {
            l = cb_prop(y, "ItemL");
            r = cb_prop(y, "ItemR");
            if (!l || !r)
            {
                r = 0;
                return;
            }
        }
        wa_blade1(*(uint8_t**)(y + l));
        wa_blade1(*(uint8_t**)(y + r));
    }
    static DWORD t;
    DWORD n = GetTickCount();
    if (n - t < 100)
        return;
    t = n;
    for (int i = 0; i < g_skn[SK_PROP]; i++)
        wa_blade1(g_sk[SK_PROP][i]);
}

#define WA_PC 160

typedef struct
{
    uint8_t* o;
    float p[8][2], v[2];
    DWORD t[8], last;
    int n;
    float seen[4], e[4], iv, lag;
    double at, st[8], lt;
    float sp[8][4];
    int sn, on;
} WaPc;

static WaPc wa_pc[WA_PC];
static void (*o_WalkAnim)(uint8_t*, float);

static int wa_mode(uint8_t* mv)
{
    static int at;
    if (!at)
        at = cb_prop(mv, "MovementMode");
    return at ? mv[at] : 1;
}

static void wj_after(uint8_t* a, uint8_t* o);

static void h_WalkAnim(uint8_t* an, float dt)
{
    if (g_client && an && GetCurrentThreadId() == g_main_tid)
    {
        uint8_t *o = *(uint8_t**)(an + 0xB60), *mv = *(uint8_t**)(an + 0xB68);
        if (o && mv)
            for (int j = 0; j < WA_PC; j++)
                if (wa_pc[j].o == o)
                {
                    if (GetTickCount() - wa_pc[j].last < 1500)
                    {
                        float* v = (float*)(mv + 0x27C);
                        v[0] = wa_pc[j].v[0];
                        v[1] = wa_pc[j].v[1];
                        if (wa_mode(mv) != 3)
                            v[2] = 0;
                    }
                    break;
                }
    }
    o_WalkAnim(an, dt);
    if (g_client && an && GetCurrentThreadId() == g_main_tid)
        wj_after(an, *(uint8_t**)(an + 0xB60));
}

static struct
{
    uint8_t* ai;
    uint8_t* who;
    DWORD since, seen;
} wt_g[256];

static int (*o_WtPick)(uint8_t*, uint8_t*);
static int wt_calls, wt_flips;

static float* wt_loc(uint8_t* a)
{
    uint8_t* r = *(uint8_t**)(a + 0x138);
    return r ? (float*)(r + 0x1E0) : NULL;
}

static uint8_t* wt_brain(uint8_t* w)
{
    static int oc;
    if (!oc)
        oc = cb_prop(w, "Controller");
    uint8_t* ai = oc ? *(uint8_t**)(w + oc) : NULL;
    return ai && obj_alive(ai) && cb_is(ai, "TWDAIController") ? ai : NULL;
}

static float wt_gap(const float* a, const float* b)
{
    float x = a[0] - b[0], y = a[1] - b[1], z = (a[2] - b[2]) * 1.5f;
    return sqrtf(x * x + y * y + z * z);
}

static int wt_busy(uint8_t* w)
{
    return *(int32_t*)(w + 0x31C8) > 0 || *(int32_t*)(w + 0x31A8) > 0;
}

static int wt_crowd(uint8_t* w, uint8_t* p, float mine)
{
    float* z = wt_loc(p);
    int n = 0;
    if (!z)
        return 0;
    for (int i = 0; i < g_skn[SK_WALKER] && n < 3; i++)
    {
        uint8_t* o = g_sk[SK_WALKER][i];
        if (o == w || !obj_alive(o))
            continue;
        float* c = wt_loc(o);
        if (!c)
            continue;
        float d = wt_gap(c, z);
        if (d > 260 || (d >= mine && !wt_busy(o)))
            continue;
        uint8_t* ai = wt_brain(o);
        if (!ai || *(uint8_t**)(ai + 0x450) != p || vt_f(o, "GetHealthValue") <= 0)
            continue;
        n++;
    }
    return n;
}

static int h_WtPick(uint8_t* ai, uint8_t* list)
{
    int r = o_WtPick(ai, list);
    if (!g_hosting || g_solo || r < 0 || GetCurrentThreadId() != g_main_tid)
        return r;
    wt_calls++;
    uint8_t* w = *(uint8_t**)(ai + 0x290);
    uint8_t* e = *(uint8_t**)list;
    int n = *(int32_t*)(list + 8);
    if (!w || !e || r >= n || !obj_alive(w))
        return r;
    int gho = gs_is(*(uint8_t**)(e + r * 0x38));
    float* me = wt_loc(w);
    if (!me)
        return gho ? -1 : r;
    uint8_t* l[8];
    int np = cb_players(w, l);
    if (np < 2)
        return gho ? -1 : r;
    int in = 0;
    for (int i = 0; i < np; i++)
        if (l[i] == *(uint8_t**)(e + r * 0x38))
            in = 1;
    if (!in)
        return r;
    DWORD now = GetTickCount();
    int k = -1, old = 0;
    for (int i = 0; i < 256; i++)
    {
        if (wt_g[i].ai == ai)
        {
            k = i;
            break;
        }
        if (now - wt_g[i].seen > now - wt_g[old].seen)
            old = i;
    }
    if (k < 0)
    {
        k = old;
        memset(&wt_g[k], 0, sizeof wt_g[k]);
        wt_g[k].ai = ai;
    }
    if (now - wt_g[k].seen > 6000)
        wt_g[k].who = NULL;
    wt_g[k].seen = now;
    float need = *(float*)(g_base + 0x63C5128), gap[8];
    int at[8], cur = -1;
    for (int i = 0; i < np; i++)
    {
        at[i] = -1;
        float* z = wt_loc(l[i]);
        if (!z || !obj_alive(l[i]) || gs_is(l[i]))
            continue;
        int was = l[i] == wt_g[k].who;
        for (int j = 0; j < n; j++)
        {
            uint8_t* q = e + j * 0x38;
            if (*(uint8_t**)q == l[i] && *(float*)(q + 8) > need && *(float*)(q + 0x1C) <= (was ? 1.5f : 0.f))
            {
                at[i] = j;
                break;
            }
        }
        gap[i] = wt_gap(me, z);
        if (was && at[i] >= 0)
            cur = i;
    }
    if (cur >= 0 && (gap[cur] < 150 || wt_busy(w)))
        return at[cur];
    int best = -1, any = -1, full[8] = {0};
    for (int i = 0; i < np; i++)
    {
        if (at[i] < 0)
            continue;
        if (any < 0 || gap[i] < gap[any])
            any = i;
        full[i] = wt_crowd(w, l[i], gap[i]) >= 2;
        if (!full[i] && (best < 0 || gap[i] < gap[best]))
            best = i;
    }
    if (best < 0)
        best = cur >= 0 ? cur : any;
    if (best < 0)
        return gho ? -1 : r;
    if (cur >= 0 && best != cur && (now - wt_g[k].since < 1500 || (!full[cur] && gap[best] > gap[cur] * .75f - 40)))
        best = cur;
    if (l[best] != wt_g[k].who)
    {
        wt_flips++;
        wt_g[k].who = l[best];
        wt_g[k].since = now;
    }
    return at[best];
}

static void wa_hook(void)
{
    static const uint8_t wp[18] = {0x48, 0x8B, 0xC4, 0x55, 0x56, 0x41, 0x54, 0x41, 0x55,
                                   0x41, 0x56, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00};
    hook_fn("WalkerPick", 0x1EE59D0, wp, sizeof wp, (void*)h_WtPick, (void**)&o_WtPick);
    static const uint8_t b[15] = {0x40, 0x53, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00, 0x44, 0x0F, 0x29, 0x44, 0x24, 0x50};
    hook_fn("WalkersOfOthers", 0x1F616A0, b, 15, (void*)h_WalkAnim, (void**)&o_WalkAnim);
}

static double sm_now(void);
static int ws_off;

static int ws_on(uint8_t* o)
{
    for (int j = 0; j < WA_PC; j++)
        if (wa_pc[j].o == o)
            return wa_pc[j].on;
    return 0;
}

static int pr_rl, pr_rr;

static float ws_turn(float d)
{
    d = fmodf(d, 360);
    return d > 180 ? d - 360 : d < -180 ? d + 360 : d;
}

static void ws_put(uint8_t* o, uint8_t* ms, const float* e, float yaw, int up)
{
    static int bo, br;
    static uint8_t *fc, *f;
    if (!bo)
    {
        bo = cb_prop(o, "BaseTranslationOffset");
        br = cb_prop(o, "BaseRotationOffset");
    }
    if (!bo || !br)
        return;
    uint8_t* c0 = *(uint8_t**)(ms + 0x10);
    if (c0 != fc)
    {
        fc = c0;
        f = de_method(ms, "K2_SetRelativeLocationAndRotation");
    }
    if (!f)
        return;
    float a = yaw * .0174533f, c = cosf(a), s = sinf(a), *q = (float*)(o + br),
          by = atan2f(2 * (q[3] * q[2] + q[0] * q[1]), 1 - 2 * (q[1] * q[1] + q[2] * q[2])) * 57.29578f;
    uint8_t p[256] = {0};
    static int al, ar, at;
    if (!at)
    {
        al = ob_at(f, "NewLocation");
        ar = ob_at(f, "NewRotation");
        at = ob_at(f, "bTeleport");
    }
    float *b = (float*)(o + bo), *n = (float*)(p + al), *r = (float*)(p + ar), *was = (float*)(ms + pr_rr);
    n[0] = b[0] + e[0] * c + e[1] * s;
    n[1] = b[1] - e[0] * s + e[1] * c;
    n[2] = up ? b[2] + e[2] : ((float*)(ms + pr_rl))[2];
    r[0] = was[0];
    r[1] = by + e[3];
    r[2] = was[2];
    p[at] = 1;
    o_PE(ms, f, p);
}

static void ws_add(WaPc* c, double t, const float* z)
{
    if (c->sn == 8)
    {
        memmove(c->st, c->st + 1, sizeof c->st[0] * 7);
        memmove(c->sp, c->sp + 1, sizeof c->sp[0] * 7);
        c->sn = 7;
    }
    if (c->sn && t <= c->st[c->sn - 1])
        t = c->st[c->sn - 1] + 1;
    c->st[c->sn] = t;
    memcpy(c->sp[c->sn++], z, 16);
}

static void ws_step(WaPc* c, uint8_t* o, uint8_t* mv, const float* me, double now, int man)
{
    uint8_t* rt = *(uint8_t**)(o + 0x138);
    if (!rt)
        return;
    if (!pr_rr || !pr_rl)
    {
        pr_rl = cb_prop(rt, "RelativeLocation");
        pr_rr = cb_prop(rt, "RelativeRotation");
        if (!pr_rl || !pr_rr)
            return;
    }
    float* l = wa_loc(o);
    float z[4] = {l[0], l[1], l[2], *(float*)(rt + pr_rr + 4)}, x = z[0] - me[0], y = z[1] - me[1], dt = c->lt ? (float)(now - c->lt) : 0;
    c->lt = now;
    if (!c->sn)
    {
        ws_add(c, now, z);
        memcpy(c->seen, z, 16);
        c->at = now;
        c->iv = 30;
        c->lag = 45;
        return;
    }
    float d = hypotf(z[0] - c->seen[0], z[1] - c->seen[1]), u = fabsf(z[2] - c->seen[2]), w = fabsf(ws_turn(z[3] - c->seen[3]));
    if (d > .05f || u > .3f || w > .2f)
    {
        double g = now - c->at;
        if (d > 250 || u > 250)
        {
            c->sn = 0;
            ws_add(c, now, z);
        }
        else if (g > 220)
        {
            double was = now - c->iv;
            if (was > c->st[c->sn - 1])
                ws_add(c, was, c->seen);
            ws_add(c, now, z);
        }
        else
        {
            c->iv += ((float)g - c->iv) * .12f;
            double t = c->st[c->sn - 1] + c->iv;
            t += (now - t) * .25;
            if (fabs(now - t) > 90)
                t = now;
            ws_add(c, t, z);
        }
        c->at = now;
        memcpy(c->seen, z, 16);
    }
    float want = c->iv * 1.7f + 8;
    if (want < 22)
        want = 22;
    if (want > 190)
        want = 190;
    c->lag += (want - c->lag) * (dt > 0 ? 1 - expf(-dt / 700) : 0);
    uint8_t* ms = de_member(o, "Mesh");
    if (!ms || !obj_alive(ms))
        return;
    int dead = tg_dead(o);
    int go = !ws_off && !dead && cb_is(o, "TWDCharacter") && !cb_is(o, "TWDPlayerCharacter") && x * x + y * y < 4000.f * 4000.f &&
             fo_flag(mv, "IsComponentTickEnabled") != 1 && !wt_busy(o) && fo_flag(o, "IsRagdollActive") != 1;
    float e[4] = {0};
    if (go)
    {
        double t = now - c->lag;
        int i = c->sn - 1;
        while (i > 0 && c->st[i] > t)
            i--;
        float* a = c->sp[i];
        float k = 0, *b = a;
        if (i + 1 < c->sn && t > c->st[i])
        {
            b = c->sp[i + 1];
            k = (float)((t - c->st[i]) / (c->st[i + 1] - c->st[i]));
        }
        for (int j = 0; j < 3; j++)
            e[j] = a[j] + (b[j] - a[j]) * k - z[j];
        e[3] = ws_turn(a[3] + ws_turn(b[3] - a[3]) * k - z[3]);
        if (fabsf(e[0]) + fabsf(e[1]) > 260)
            memset(e, 0, sizeof e);
    }
    else
    {
        if (!c->on)
            return;
        if (dead || fo_flag(o, "IsRagdollActive") == 1)
        {
            c->on = 0;
            return;
        }
        float k = expf(-dt / 60);
        for (int j = 0; j < 4; j++)
            e[j] = c->e[j] * k;
    }
    float big = fabsf(e[0]) + fabsf(e[1]) + fabsf(e[2]) + fabsf(e[3]);
    if (big < .05f)
    {
        if (!c->on)
            return;
        memset(e, 0, sizeof e);
        c->on = 0;
    }
    else
        c->on = 1;
    memcpy(c->e, e, sizeof e);
    ws_put(o, ms, e, z[3], man);
}

static void wa_pace(void)
{
    WaPc* l = wa_pc;
    static int ve, ag;
    if (!g_client || !cb_names)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    DWORD now = GetTickCount();
    double wn = sm_now();
    uint8_t* pl[8];
    int pn = -1;
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < g_skn[k ? SK_NPC : SK_WALKER]; i++)
        {
            uint8_t* o = g_sk[k ? SK_NPC : SK_WALKER][i];
            if (!obj_alive(o) || actor_world(o) != w)
                continue;
            if (k && tg_dead(o))
                continue;
            float* z = wa_loc(o);
            uint8_t* mv = de_member(o, "CharacterMovement");
            if (!z || !mv || !obj_alive(mv))
                continue;
            if (!ve)
            {
                ve = cb_prop(mv, "Velocity");
                if (!ve)
                    return;
            }
            int e = -1, f = -1;
            for (int j = 0; j < WA_PC; j++)
            {
                if (l[j].o == o)
                {
                    e = j;
                    break;
                }
                if (f < 0 && (!l[j].o || now - l[j].last > 5000))
                    f = j;
            }
            if (e < 0)
            {
                if (f < 0)
                    continue;
                e = f;
                memset(&l[e], 0, sizeof l[e]);
                l[e].o = o;
            }
            WaPc* c = &l[e];
            if (c->n && now - c->last > 1000)
                c->n = 0;
            c->last = now;
            if (!c->n || now - c->t[0] >= 45)
            {
                memmove(c->p[1], c->p[0], sizeof c->p[0] * 7);
                memmove(&c->t[1], &c->t[0], sizeof c->t[0] * 7);
                c->p[0][0] = z[0];
                c->p[0][1] = z[1];
                c->t[0] = now;
                if (c->n < 8)
                    c->n++;
                int b = c->n - 1;
                float g[2] = {0, 0};
                if (b > 1 && c->t[0] != c->t[b])
                {
                    float s = 1000.f / (c->t[0] - c->t[b]);
                    g[0] = (c->p[0][0] - c->p[b][0]) * s;
                    g[1] = (c->p[0][1] - c->p[b][1]) * s;
                }
                float q = sqrtf(g[0] * g[0] + g[1] * g[1]);
                if (q > 700 || q < 6)
                    g[0] = g[1] = 0;
                c->v[0] += (g[0] - c->v[0]) * .5f;
                c->v[1] += (g[1] - c->v[1]) * .5f;
                if (fabsf(c->v[0]) + fabsf(c->v[1]) < 4)
                    c->v[0] = c->v[1] = 0;
            }
            if (!cb_is(o, "TWDPlayerCharacter"))
                ws_step(c, o, mv, wa_loc(me), wn, k);
            if (fo_flag(mv, "IsComponentTickEnabled") == 1)
                continue;
            float* v = (float*)(mv + ve);
            v[0] = c->v[0];
            v[1] = c->v[1];
            v[2] = 0;
            if (k)
                continue;
            uint8_t* ms = de_member(o, "Mesh");
            uint8_t* an = ms && obj_alive(ms) ? de_member(ms, "AnimScriptInstance") : NULL;
            if (!an || !obj_alive(an))
                continue;
            if (!ag)
            {
                ag = ob_byte(an, "bIsAggro");
                if (ag < 0)
                    ag = 0;
                if (!ag)
                    continue;
                ag >>= 8;
            }
            if (!cb_is(an, "TWDAnimInstanceWalker"))
                continue;
            if (pn < 0)
            {
                pn = cb_players(me, pl);
                if (!pn)
                {
                    pl[0] = me;
                    pn = 1;
                }
            }
            float best = 1e9f, sp = sqrtf(v[0] * v[0] + v[1] * v[1]), to = 0;
            for (int j = 0; j < pn; j++)
            {
                float* q = wa_loc(pl[j]);
                if (!q || tg_dead(pl[j]))
                    continue;
                float x = q[0] - z[0], y = q[1] - z[1], d = sqrtf(x * x + y * y);
                if (d < best)
                {
                    best = d;
                    to = d > 1 && sp > 1 ? (x * v[0] + y * v[1]) / (d * sp) : 0;
                }
            }
            an[ag] = !tg_dead(o) && (sp > 105 || (best < 260) || (best < 1500 && sp > 40 && to > .8f));
        }
}
