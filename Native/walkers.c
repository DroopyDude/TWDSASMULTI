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
static int wa_unwound(int all);
static int g_wa_clean;

static void wa_tick(void)
{
    if (g_client && g_wa_clean)
        wa_unwound(0);
    wa_views();
    wa_every();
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
    for (uint8_t* c = *(uint8_t**)(o + 0x10); c; c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); p; p = *(uint8_t**)(p + 0x20))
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
    return n;
}

static void wa_hands(void)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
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

static void wa_watch(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (!g_wa_watch || now - t < 500)
        return;
    t = now;
    g_wa_watch--;
    wa_hands();
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* l[8];
    cb_players(me, l);
}
