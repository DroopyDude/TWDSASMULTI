// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef void (*fnTk1)(uint8_t*);
typedef void (*fnTk2)(uint8_t*, uint8_t*);
static fnTk1 o_TkLine, o_TkListen;
static fnTk2 o_TkPick;
static int tk_relay;
#define TK_N 8

typedef struct
{
    uint8_t *dlg, *npc, *pawn;
    char who[40];
    int listen, open, idx, line;
    DWORD t, off;
    uint8_t *wid, *spk;
} TkS;

static TkS tkv[TK_N];
static int tkc, tkf;
#define g_tk tkv[tkc]
static char tk_ask[TK_N][1090];
static int tk_opened, tk_ghost;
static int tk_away;
static fnTk2 o_TkSkip;
static uint8_t* g_tk_mgr;
static int tk_can(uint8_t* pc);
static int tj_do(char* s);

static int tk_near(uint8_t* p, uint8_t* npc, float r)
{
    float *a = p && obj_alive(p) ? wa_loc(p) : NULL, *b = npc && obj_alive(npc) ? wa_loc(npc) : NULL;
    return a && b && (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]) < r * r;
}

static float tk_exit(uint8_t* npc)
{
    int o = npc && obj_alive(npc) ? cb_prop(npc, "DialogueExitRange") : 0;
    float r = o ? *(float*)(npc + o) : 0;
    return r < 200 || r > 3000 ? 350.f : r;
}

static int tk_slot(uint8_t* dlg, uint8_t* npc)
{
    for (int i = 0; i < TK_N; i++)
        if (tkv[i].dlg == dlg)
            return i;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0, pl = 0;
    for (int i = 0; i < k; i++)
        if (l[i] == npc)
            pl = 1;
    if (!pl)
        for (int i = 0; i < TK_N; i++)
            if (tkv[i].npc == npc)
                return i;
    for (int i = 0; i < TK_N; i++)
        if (!tkv[i].dlg)
            return i;
    int b = -1;
    for (int i = 0; i < TK_N; i++)
        if (!tkv[i].listen && (b < 0 || tkv[i].t < tkv[b].t))
            b = i;
    return b < 0 ? 0 : b;
}

static int tk_in_mp(void)
{
    return (g_hosting || g_client) && !g_solo;
}

static uint8_t* tk_weak(uint8_t* p)
{
    int32_t ix = *(int32_t*)p, sn = *(int32_t*)(p + 4);
    int num = *(int32_t*)(g_base + 0x69D50A4);
    if (ix < 0 || ix >= num)
        return NULL;
    uint8_t* k = (*(uint8_t***)(g_base + 0x69D5090))[ix >> 16];
    if (!k)
        return NULL;
    uint8_t* it = k + (size_t)(ix & 0xFFFF) * 0x18;
    uint8_t* o = *(uint8_t**)it;
    return o && *(int32_t*)(it + 0x10) == sn && obj_alive(o) ? o : NULL;
}

static void tk_path(uint8_t* o, char* out, int n)
{
    char a[80], b[80];
    uint8_t* pk = o ? *(uint8_t**)(o + 0x20) : NULL;
    out[0] = 0;
    if (!pk)
        return;
    cb_name(o, a);
    cb_name(pk, b);
    if (!b[0])
    {
        uint32_t ix = *(uint32_t*)(pk + 0x18), bl = ix >> 16;
        if (bl < 8192 && cb_names[bl])
        {
            uint8_t* e = cb_names[bl] + (ix & 0xFFFF) * 2;
            int l = *(uint16_t*)e >> 6;
            if (!(e[0] & 1) && l < 200)
            {
                snprintf(out, n, "%.*s.%s", l, (char*)(e + 2), a);
                return;
            }
        }
    }
    snprintf(out, n, "%s.%s", b, a);
}

static void tk_fname(const uint8_t* f, char* out)
{
    uint8_t t[0x20] = {0};
    memcpy(t + 0x18, f, 8);
    cb_name(t, out);
}

static void tk_who(uint8_t* c, char* out, int n)
{
    char a[80], nm[40];
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    for (int i = 0; i < k; i++)
        if (l[i] == c && de_pawn_name(c, nm))
        {
            snprintf(out, n, "@%s", nm);
            return;
        }
    float* z = wa_loc(c);
    snprintf(out, n, "%s,%.0f,%.0f,%.0f", cb_name(*(uint8_t**)(c + 0x10), a), z ? z[0] : 0, z ? z[1] : 0, z ? z[2] : 0);
}

static uint8_t* tk_find(const char* s)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return NULL;
    char nm[80];
    if (s[0] == '@')
    {
        uint8_t* l[8];
        int k = cb_players(me, l);
        for (int i = 0; i < k; i++)
            if (de_pawn_name(l[i], nm) && !strcmp(nm, s + 1))
                return l[i];
        return NULL;
    }
    char cl[80];
    float x, y, z;
    if (sscanf(s, "%79[^,],%f,%f,%f", cl, &x, &y, &z) != 4)
        return NULL;
    {
        float* h = wa_loc(me);
        tk_away = h && (h[0] - x) * (h[0] - x) + (h[1] - y) * (h[1] - y) > 6000.f * 6000.f;
    }
    uint8_t *b = NULL, *o;
    float bd = 1500.f * 1500.f;
    CxF* cf = cx_f(cl, 0);
    if (!cf)
        return NULL;
    int i = 0;
    while ((o = gx_next(&i, cf)))
    {
        if (!obj_live(o) || actor_world(o) != actor_world(me))
            continue;
        float* c = wa_loc(o);
        if (!c)
            continue;
        float d = (c[0] - x) * (c[0] - x) + (c[1] - y) * (c[1] - y) + (c[2] - z) * (c[2] - z);
        if (d < bd)
        {
            bd = d;
            b = o;
        }
    }
    return b;
}

static uint8_t *rt_first, *rt_fnpc;
static float tk_apart(uint8_t* p, uint8_t* npc);

static struct
{
    uint8_t *npc, *pawn;
    DWORD t, seen;
} tk_ar[96];

static float tk_talk(uint8_t* npc)
{
    int o = cb_prop(npc, "DialogueRange");
    float r = o ? *(float*)(npc + o) : 0;
    return r >= 150 && r <= 400 ? r + 50 : 350.f;
}

static void tk_arrive(DWORD now)
{
    static DWORD t;
    if (now - t < 100)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 2)
        return;
    for (int i = 0; i < g_skn[SK_NPC]; i++)
    {
        uint8_t* n = g_sk[SK_NPC][i];
        if (!obj_alive(n))
            continue;
        float* c = wa_loc(n);
        if (!c)
            continue;
        for (int j = 0; j < k; j++)
        {
            float* z = l[j] && obj_alive(l[j]) ? wa_loc(l[j]) : NULL;
            if (!z || fabsf(z[0] - c[0]) > 450 || fabsf(z[1] - c[1]) > 450 || fabsf(z[2] - c[2]) > 250 || !tk_near(l[j], n, tk_talk(n)) ||
                tg_dead(l[j]))
                continue;
            int e = -1, f = 0;
            for (int x = 0; x < 96 && e < 0; x++)
            {
                if (tk_ar[x].npc == n && tk_ar[x].pawn == l[j])
                    e = x;
                if (now - tk_ar[x].seen > now - tk_ar[f].seen)
                    f = x;
            }
            if (e < 0)
            {
                e = f;
                tk_ar[e].npc = n;
                tk_ar[e].pawn = l[j];
                tk_ar[e].t = now;
            }
            else if (now - tk_ar[e].seen > 1200)
                tk_ar[e].t = now;
            tk_ar[e].seen = now;
        }
    }
}

static uint8_t* tk_early(uint8_t* npc, uint8_t** l, int k)
{
    uint8_t* b = NULL;
    DWORD now = GetTickCount(), bt = 0;
    for (int x = 0; x < 96; x++)
    {
        if (!tk_ar[x].npc || tk_ar[x].npc != npc || now - tk_ar[x].seen > 1200 || !cb_in(l, k, tk_ar[x].pawn) ||
            !obj_alive(tk_ar[x].pawn) || tg_dead(tk_ar[x].pawn))
            continue;
        DWORD a = now - tk_ar[x].t;
        if (!b || a > bt + 150 || (a + 150 > bt && tk_apart(tk_ar[x].pawn, npc) < tk_apart(b, npc)))
        {
            b = tk_ar[x].pawn;
            bt = a;
        }
    }
    return b;
}

static void tk_owner(uint8_t* dlg, uint8_t* npc)
{
    if (g_tk.dlg == dlg && g_tk.pawn && obj_alive(g_tk.pawn))
    {
        uint8_t* m0 = gu_pawn();
        uint8_t* q0[8];
        int k0 = m0 ? cb_players(m0, q0) : 0, p0 = 0;
        for (int i = 0; i < k0; i++)
            if (q0[i] == npc)
                p0 = 1;
        if (npc && !p0)
            g_tk.npc = npc;
        return;
    }
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* had = g_tk.npc == npc && g_tk.dlg && tk_near(g_tk.pawn, npc, tk_exit(npc) + 100) ? g_tk.pawn : NULL;
    memset(&g_tk, 0, sizeof g_tk);
    g_tk.t = GetTickCount();
    g_tk.dlg = dlg;
    g_tk.npc = npc;
    uint8_t* ins = de_member(dlg, "Instigator");
    uint8_t* p = ins && obj_alive(ins) ? de_member(ins, "Pawn") : NULL;
    if (!p || !obj_alive(p))
        p = me;
    uint8_t* l[8];
    int k = cb_players(me, l);
    float* c = npc ? wa_loc(npc) : NULL;
    int isp = 0;
    for (int i = 0; i < k; i++)
        if (l[i] == npc)
            isp = 1;
    if (c && !isp)
    {
        float bd = 1e18f, pd = 1e18f;
        uint8_t* b = NULL;
        for (int i = 0; i < k; i++)
        {
            float* z = wa_loc(l[i]);
            if (!z)
                continue;
            float d = (z[0] - c[0]) * (z[0] - c[0]) + (z[1] - c[1]) * (z[1] - c[1]);
            if (l[i] == p)
                pd = d;
            if (d < bd)
            {
                bd = d;
                b = l[i];
            }
        }
        if (b && pd > 450.f * 450.f)
            p = b;
        uint8_t* e = tk_early(npc, l, k);
        if (p == me || p == b)
        {
            if (e)
                p = e;
            else if (b && p == me && bd * 2.25f < pd)
                p = b;
        }
        if (!e && rt_first && rt_fnpc == npc && cb_in(l, k, rt_first) && obj_alive(rt_first) && tk_near(rt_first, npc, 900) &&
            !tg_dead(rt_first))
            p = rt_first;
    }
    if (had)
        p = had;
    g_tk.pawn = p;
    de_pawn_name(p, g_tk.who);
    int o = cb_prop(dlg, "Instigator");
    uint8_t* pc = de_member(p, "Controller");
    if (o && pc && obj_alive(pc))
        *(uint8_t**)(dlg + o) = pc;
    char a[80], b2[80];
}

static uint8_t *g_fc_w, *g_fc_npc;
static int g_fc_n;
static int (*o_TkSay)(uint8_t*, int, void*, void*, int, int);

static int h_TkSay(uint8_t* who, int a, void* line, void* done, int bark, int over)
{
    if (!cb_names)
        return o_TkSay(who, a, line, done, bark, over);
    char n[80], c[80];
    cb_name(who, n);
    cb_name(*(uint8_t**)(who + 0x10), c);
    int kafe = strstr(n, "Prelude_Helper") != NULL, father = strstr(n, "Carter") || strstr(c, "Carter");
    if (st_hush(kafe) || (g_solo && father))
    {
        return 0;
    }
    int rr = o_TkSay(who, a, line, done, bark, over);
    if (father && !g_solo && !bark && line)
    {
        g_fc_w = actor_world(who);
        g_fc_n++;
    }
    return rr;
}

static void (*o_TkHand)(uint8_t*, uint8_t*);
static void (*o_TkQuiet)(uint8_t*, uint8_t*);

static void h_TkQuiet(uint8_t* mgr, uint8_t* npc)
{
    if (mgr)
        o_TkQuiet(mgr, npc);
}

static void h_TkHand(uint8_t* npc, uint8_t* by)
{
    if (g_client)
        return;
    if (cb_names && npc)
    {
        char n[80], c[80];
        cb_name(npc, n);
        cb_name(*(uint8_t**)(npc + 0x10), c);
        if (strstr(n, "Carter") || strstr(c, "Carter"))
        {
            static DWORD t;
            if (GetTickCount() - t > 3000)
            {
                t = GetTickCount();
            }
            return;
        }
    }
    o_TkHand(npc, by);
}

static void (*o_TkOut)(uint8_t*, uint8_t*);

static struct
{
    uint8_t *d, *npc, *who;
} g_tko;

static float tk_apart(uint8_t* a, uint8_t* b)
{
    float *x = wa_loc(a), *y = x ? wa_loc(b) : NULL, p[3];
    if (!x)
        return -1;
    memcpy(p, x, 12);
    y = wa_loc(b);
    if (!y)
        return -1;
    return sqrtf((p[0] - y[0]) * (p[0] - y[0]) + (p[1] - y[1]) * (p[1] - y[1]));
}

static int tk_stays(uint8_t* d, uint8_t* c)
{
    if (!cb_names || !d || st_closed())
        return 0;
    uint8_t** l = *(uint8_t***)(d + 0xA0);
    int n = *(int32_t*)(d + 0xA8);
    uint8_t *npc = NULL, *pl = NULL, *me = gu_pawn(), *pw[8];
    if (!l || n < 1 || n > 16 || !me)
        return 0;
    int k = cb_players(me, pw);
    if (k < 1)
    {
        pw[0] = me;
        k = 1;
    }
    for (int i = 0; i < n; i++)
    {
        if (!l[i] || !obj_alive(l[i]))
            continue;
        char a[80], b[80];
        cb_name(l[i], a);
        cb_name(*(uint8_t**)(l[i] + 0x10), b);
        if (strstr(a, "Carter") || strstr(b, "Carter"))
            npc = l[i];
        for (int j = 0; j < k; j++)
            if (pw[j] == l[i])
                pl = l[i];
    }
    if (!pl)
        for (int j = 0; j < k; j++)
            if (pw[j] == c)
                pl = c;
    if (!npc)
        return 0;
    if (!pl)
    {
        float b = 1e9f;
        for (int j = 0; j < k; j++)
        {
            float r = tk_apart(pw[j], npc);
            if (r >= 0 && r < b)
            {
                b = r;
                pl = pw[j];
            }
        }
    }
    float r = pl ? tk_apart(pl, npc) : -1;
    uint8_t q[32] = {0};
    int dead = pl && de_call(pl, "IsDeadOrDying", q) && q[0];
    if (pl && !dead && r >= 0 && r < 600)
    {
        g_tko.d = d;
        g_tko.npc = npc;
        g_tko.who = pl;
        return 1;
    }
    g_tko.d = NULL;
    return 0;
}

static void h_TkOut(uint8_t* d, uint8_t* c)
{
    if (!tk_stays(d, c))
        o_TkOut(d, c);
}

static void (*o_TkStop)(uint8_t*);

__attribute__((noinline)) static void h_TkStop(uint8_t* d)
{
    size_t a = (uint8_t*)__builtin_return_address(0) - g_base;
    if ((a == 0x2208E09 || a == 0x21F7079 || a == 0x1F25C33) && d && d[0xB8] == 0 && tk_stays(d, NULL))
        return;
    o_TkStop(d);
}

static void tk_left(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (!g_tko.d || now - t < 300)
        return;
    t = now;
    if (!obj_alive(g_tko.d) || !obj_alive(g_tko.npc) || !obj_alive(g_tko.who))
    {
        g_tko.d = NULL;
        return;
    }
    float r = tk_apart(g_tko.who, g_tko.npc);
    if (r < 700)
        return;
    uint8_t *d = g_tko.d, *w = g_tko.who;
    g_tko.d = NULL;
    uint8_t** l = *(uint8_t***)(d + 0xA0);
    int n = *(int32_t*)(d + 0xA8), in = 0;
    for (int i = 0; l && i < n && i < 16; i++)
        if (l[i] == w)
            in = 1;
    o_TkOut(d, in ? w : g_tko.npc);
}

static void h_TkLine(uint8_t* px)
{
    if (!tk_in_mp())
    {
        char zz[80];
        tk_fname(px + 0x60, zz);
        o_TkLine(px);
        return;
    }
    if (g_client)
    {
        if (tk_relay)
            o_TkLine(px);
        return;
    }
    uint8_t *d = tk_weak(px + 0x48), *c = tk_weak(px + 0x50), *tb = *(uint8_t**)(px + 0x58);
    if (d && c)
    {
        tkc = tk_slot(d, c);
        tk_owner(d, c);
        g_tk.t = GetTickCount();
    }
    o_TkLine(px);
    if (!c || !tb || !obj_alive(tb))
        return;
    char w[160], p[300], r[80], m[1000];
    tk_who(c, w, sizeof w);
    tk_path(tb, p, sizeof p);
    tk_fname(px + 0x60, r);
    if (!p[0] || !r[0])
        return;
    snprintf(m, sizeof m, "L%d|%s|%s|%s|%d|%s|%d|%d", tkc, w, g_tk.who, p, *(int32_t*)(px + 0x64), r, px[0x68],
             g_tk.pawn && obj_alive(g_tk.pawn) ? tk_can(de_member(g_tk.pawn, "Controller")) : 0);
    tk_post(m);
}

static void h_TkListen(uint8_t* px)
{
    if (!tk_in_mp())
    {
        o_TkListen(px);
        return;
    }
    if (g_client)
    {
        if (tk_relay)
            o_TkListen(px);
        return;
    }
    uint8_t *d = tk_weak(px + 0x4C), *c = tk_weak(px + 0x54);
    if (d && c)
    {
        tkc = tk_slot(d, c);
        tk_owner(d, c);
        g_tk.t = GetTickCount();
    }
    o_TkListen(px);
    if (!c)
        return;
    g_tk.npc = c;
    g_tk.listen = 1;
    int n = *(int32_t*)(px + 0x68);
    uint8_t* a = *(uint8_t**)(px + 0x60);
    char w[160], p[300], r[80], m[1090];
    tk_who(c, w, sizeof w);
    if (n < 1 || n > 8 || !a)
        return;
    tk_path(*(uint8_t**)a, p, sizeof p);
    int l = snprintf(m, sizeof m, "O%d|%s|%s|%s|%.2f", tkc, w, g_tk.who, p, *(float*)(px + 0x70));
    for (int i = 0; i < n && l < 1000; i++)
    {
        tk_fname(a + i * 16 + 8, r);
        l += snprintf(m + l, sizeof m - l, "|%s,%d", r, *(int32_t*)(a + i * 16 + 12));
    }
    tk_post(m);
    snprintf(tk_ask[tkc], sizeof tk_ask[tkc], "%s", m);
}

static uint8_t* tk_mgr(void)
{
    if (g_tk_mgr && obj_alive(g_tk_mgr))
        return g_tk_mgr;
    g_tk_mgr = NULL;
    static DWORD t;
    if (GetTickCount() - t < 1500)
        return NULL;
    t = GetTickCount();
    uint8_t* me = gu_pawn();
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int num = *(int32_t*)(g_base + 0x69D50A4);
    if (!me)
        return NULL;
    for (int i = cx_at(CX("TWDDialogueManager", 1), 0); i < num; i = cx_at(CX("TWDDialogueManager", 1), i + 1))
    {
        uint8_t* q = chunks[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "TWDDialogueManager") || actor_world(o) != actor_world(me))
            continue;
        char a[80];
        if (!strncmp(cb_name(o, a), "Default__", 9))
            continue;
        g_tk_mgr = o;
        break;
    }
    return g_tk_mgr;
}

static int tk_ready(uint8_t* m)
{
    uint8_t** d = *(uint8_t***)(m + 0x2F0);
    int n = *(int32_t*)(m + 0x2F8);
    if (n < 1)
        return 1;
    if (!d || n > 64 || IsBadReadPtr(d, (size_t)n * 8))
        return 0;
    for (int i = 0; i < n; i++)
        if (!d[i] || IsBadReadPtr(d[i], 0xC0) || !d[i][0xB8] && !*(uint8_t**)(d[i] + 0xB0))
            return 0;
    return 1;
}

static uint8_t (*o_TkCan)(uint8_t*, uint8_t*);

static uint8_t h_TkCan(uint8_t* m, uint8_t* pc)
{
    return m && tk_ready(m) ? o_TkCan(m, pc) : 0;
}

static int tk_can(uint8_t* pc)
{
    uint8_t* m = tk_mgr();
    return m && pc && obj_alive(pc) && tk_ready(m) && ((uint8_t(*)(uint8_t*, uint8_t*))(g_base + 0x1F25D90))(m, pc);
}

static void h_TkSkip(uint8_t* mgr, uint8_t* pc)
{
    o_TkSkip(mgr, pc);
    if (tk_in_mp() && g_hosting)
    {
        for (int i = 0; i < TK_N; i++)
            if (tkv[i].dlg && tkv[i].pawn && obj_alive(tkv[i].pawn) && de_member(tkv[i].pawn, "Controller") == pc)
                tkc = i;
        g_tk_mgr = mgr;
        char m[8];
        snprintf(m, 8, "Q%d", tkc);
        tk_post(m);
    }
}

static int tk_mine(void)
{
    char me[40];
    uint8_t* p = gu_pawn();
    return p && de_pawn_name(p, me) && !strcmp(me, g_tk.who);
}

static void h_TkPick(uint8_t* pawn, uint8_t* opt)
{
    if (tk_in_mp() && pawn == gu_pawn())
    {
        uint8_t* n = *(uint8_t**)(pawn + 0x4260);
        int hit = 0;
        for (int i = 0; i < TK_N && n; i++)
            if (tkv[i].npc == n && tkv[i].listen)
            {
                tkc = i;
                hit = 1;
            }
        if (!hit)
            tkc = tkf;
    }
    if (!tk_in_mp() || pawn != gu_pawn() || !g_tk.listen)
    {
        o_TkPick(pawn, opt);
        return;
    }
    if (!tk_mine())
    {
        static DWORD t;
        if (GetTickCount() - t > 1000)
        {
            t = GetTickCount();
        }
        return;
    }
    char r[80], m[200];
    tk_fname(opt + 8, r);
    int nu = *(int32_t*)(opt + 12);
    g_tk.listen = 0;
    snprintf(m, sizeof m, "%s%d|%s|%s|%d", g_client ? "S" : "X", tkc, g_tk.who, r, nu);
    o_TkPick(pawn, opt);
    tk_post(m);
}

static uint8_t* tk_table(const char* p)
{
    static char last[300];
    static uint8_t* o;
    if (strncmp(p, "/Game/", 6) || strstr(p, ".."))
        return NULL;
    if (o && obj_alive(o) && !strcmp(last, p))
        return o;
    snprintf(last, sizeof last, "%s", p);
    o = de_load_asset(p);
    return o;
}

static int tk_split(char* s, char** f, int max)
{
    int n = 0;
    f[n++] = s;
    for (; *s && n < max; s++)
        if (*s == '|')
        {
            *s = 0;
            f[n++] = s + 1;
        }
    return n;
}

static void tk_stop(uint8_t* c)
{
    uint8_t q[64] = {0};
    if (c && obj_alive(c))
        de_call(c, "StopListeningForResponse", q);
}

static int tk_lost, g_tk_new;
static char tk_late[1100];
static DWORD tk_lt, tk_l0;

static void tk_do(char* s)
{
    char* f[16];
    int n = tk_split(s, f, 16);
    tkc = f[0][0] && f[0][1] >= '0' && f[0][1] < '0' + TK_N ? f[0][1] - '0' : 0;
    if (g_client && f[0][0] == 'W' && n >= 2)
    {
        snprintf(g_tk.who, 40, "%s", f[1]);
        g_tk.open = 0;
        return;
    }
    if (g_client && f[0][0] == 'L' && n >= 7)
    {
        uint8_t* c = tk_find(f[1]);
        uint8_t* tb = tk_table(f[3]);
        if (!c)
        {
            tk_lost = 1;
            return;
        };
        if (!c || !tb)
            return;
        snprintf(g_tk.who, 40, "%s", f[2]);
        if (f[1][0] != '@')
            g_tk.npc = c;
        g_tk.spk = c;
        g_tk.line = n >= 8 && atoi(f[7]) ? 2 : 1;
        g_tk.listen = 0;
        uint8_t* k = de_object("Default__PlayDialogueLineCallbackProxy");
        uint8_t* dg = de_object("Default__TWDDialogue");
        uint8_t* fn = k ? de_method(k, "CreateProxyObjectForPlayDialogueLine") : NULL;
        if (!fn || !dg)
        {
            return;
        }
        uint8_t p[256] = {0};
        memcpy(p + ob_at(fn, "Dialogue"), &dg, 8);
        memcpy(p + ob_at(fn, "Character"), &c, 8);
        uint8_t* h = p + ob_at(fn, "DialogueLineHandle");
        memcpy(h, &tb, 8);
        uint64_t nm = gu_name(f[5]);
        memcpy(h + 8, &nm, 8);
        *(int32_t*)(h + 12) = atoi(f[4]);
        p[ob_at(fn, "OverlapHandlingMethod")] = (uint8_t)atoi(f[6]);
        tk_relay = 1;
        o_PE(k, fn, p);
        tk_relay = 0;
        return;
    }
    if (g_client && f[0][0] == 'O' && n >= 6)
    {
        uint8_t* c = tk_find(f[1]);
        uint8_t* tb = tk_table(f[3]);
        if (!c)
        {
            tk_lost = 1;
            return;
        }
        snprintf(g_tk.who, 40, "%s", f[2]);
        if (g_tk.listen && g_tk.npc == c && g_tk.wid && obj_alive(g_tk.wid))
            return;
        g_tk.npc = c;
        if (!c || !tb)
            return;
        uint8_t* k = de_object("Default__ListenForDialogueCallbackProxy");
        uint8_t* dg = de_object("Default__TWDDialogue");
        uint8_t* fn = k ? de_method(k, "CreateProxyObjectForListenForDialogue") : NULL;
        if (!fn || !dg)
            return;
        static uint8_t arr[8 * 16];
        int m = 0;
        for (int i = 5; i < n && m < 8; i++)
        {
            char* cm = strrchr(f[i], ',');
            if (!cm)
                continue;
            *cm = 0;
            uint64_t nm = gu_name(f[i]);
            memcpy(arr + m * 16, &tb, 8);
            memcpy(arr + m * 16 + 8, &nm, 8);
            *(int32_t*)(arr + m * 16 + 12) = atoi(cm + 1);
            m++;
        }
        uint8_t p[256] = {0};
        memcpy(p + ob_at(fn, "Dialogue"), &dg, 8);
        memcpy(p + ob_at(fn, "Character"), &c, 8);
        uint8_t* h = p + ob_at(fn, "OptionHandles");
        uint8_t* ap = arr;
        memcpy(h, &ap, 8);
        memcpy(h + 8, &m, 4);
        memcpy(h + 12, &m, 4);
        float du = (float)atof(f[4]);
        memcpy(p + ob_at(fn, "Duration"), &du, 4);
        tk_relay = 1;
        o_PE(k, fn, p);
        tk_relay = 0;
        g_tk.listen = 1;
        return;
    }
    if (f[0][0] == 'H' && n >= 4)
    {
        if (strcmp(f[1], g_tk.who))
            return;
        if (g_hosting)
        {
            char m[120];
            snprintf(m, sizeof m, "H%d|%s|%s|%s", tkc, f[1], f[2], f[3]);
            tk_post(m);
        }
        if (!tk_mine())
        {
            g_tk.open = atoi(f[2]);
            g_tk.idx = atoi(f[3]);
        }
        return;
    }
    if (g_client && f[0][0] == 'Q')
    {
        g_tk.line = 0;
        uint8_t q[64] = {0};
        if (g_tk.spk && obj_alive(g_tk.spk))
            de_call(g_tk.spk, "StopDialogueLine", q);
        return;
    }
    if (g_hosting && f[0][0] == 'K' && n >= 2)
    {
        uint8_t* pc = !strcmp(f[1], g_tk.who) && g_tk.pawn && obj_alive(g_tk.pawn) ? de_member(g_tk.pawn, "Controller") : NULL;
        int c = tk_can(pc);
        if (c)
            h_TkSkip(tk_mgr(), pc);
        return;
    }
    if (g_client && f[0][0] == 'X' && n >= 4)
    {
        int was = g_tk.listen;
        g_tk.listen = 0;
        if (was || !tk_mine())
            tk_stop(g_tk.npc);
        return;
    }
    if (g_client && f[0][0] == 'E')
    {
        g_tk.listen = 0;
        tk_stop(g_tk.npc);
        uint8_t q[64] = {0};
        if (g_tk.npc && obj_alive(g_tk.npc))
            de_call(g_tk.npc, "StopDialogueLine", q);
        g_tk.npc = NULL;
        return;
    }
    if (g_hosting && f[0][0] == 'S' && n >= 4)
    {
        if (!g_tk.listen || strcmp(f[1], g_tk.who) || !g_tk.npc || !obj_alive(g_tk.npc) || !g_tk.pawn || !obj_alive(g_tk.pawn))
        {
            return;
        }
        int o = cb_prop(g_tk.npc, "ResponseOptions");
        uint8_t* a = *(uint8_t**)(g_tk.npc + o);
        int c = *(int32_t*)(g_tk.npc + o + 8);
        uint8_t* l[2] = {a, NULL};
        char r[80];
        int hit = -1;
        for (int i = 0; l[0] && i < c && i < 12; i++)
        {
            tk_fname(a + i * 0x30 + 8, r);
            if (!strcmp(r, f[2]) && *(int32_t*)(a + i * 0x30 + 12) == atoi(f[3]))
                hit = i;
        };
        if (hit < 0)
            return;
        uint8_t op[0x30];
        memcpy(op, a + hit * 0x30, 0x30);
        int dr = cb_prop(g_tk.pawn, "DialogueResponseCharacter");
        if (dr)
            *(uint8_t**)(g_tk.pawn + dr) = g_tk.npc;
        g_tk.listen = 0;
        o_TkPick(g_tk.pawn, op);
        char m[200];
        snprintf(m, sizeof m, "X%d|%s|%s|%s", tkc, f[1], f[2], f[3]);
        tk_post(m);
    }
}

static void tk_range(void)
{
    uint8_t* me = gu_pawn();
    static uint8_t* in;
    if (!me)
        return;
    uint8_t* n = g_tk.listen && g_tk.npc && obj_alive(g_tk.npc) ? g_tk.npc : NULL;
    uint8_t** d = *(uint8_t***)(me + 0x4230);
    int32_t* c = (int32_t*)(me + 0x4238);
    int at = -1;
    uint8_t* w = in ? in : n;
    if (!w)
        return;
    for (int i = 0; d && i < *c && i < 64; i++)
        if (d[i] == w)
            at = i;
    float *a = wa_loc(me), *b = n ? wa_loc(n) : NULL;
    int o = cb_prop(me, "DialogueExitRange");
    float r = n && o ? *(float*)(n + o) : 350.f;
    if (r < 200)
        r = 350.f;
    int want = a && b && (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]) < r * r;
    static DWORD lt;
    if (n && GetTickCount() - lt > 2000)
    {
        lt = GetTickCount();
    }
    if (at >= 0 && (!want || w != n))
    {
        for (int i = at; i + 1 < *c; i++)
            d[i] = d[i + 1];
        (*c)--;
        in = NULL;
        return;
    }
    if (at < 0)
    {
        in = NULL;
        if (!want || w != n)
            return;
        int k = *c;
        *c = k + 1;
        if (k + 1 > c[1])
            ((void (*)(void*, int))(g_base + 0xD559F0))(me + 0x4230, k);
        (*(uint8_t***)(me + 0x4230))[k] = n;
        in = n;
        static DWORD jt;
        jt = GetTickCount();
    }
}

static void tk_keys(void)
{
    static int down;
    static float x, y;
    if (!g_is_flat || !cb_names)
    {
        down = 0;
        return;
    }
    uint8_t* me = gu_pawn();
    if (!me || !cb_is(me, "TWDPlayerCharacter"))
        return;
    if (!me[0x4268] || (tk_in_mp() && (!g_tk.listen || !tk_mine())))
    {
        down = 0;
        x = y = 0;
        return;
    }
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId())
        return;
#define TK_K(a, b) ((GetAsyncKeyState(a) | GetAsyncKeyState(b)) & 0x8000 ? 1 : 0)
    float h = (float)(TK_K('D', VK_RIGHT) - TK_K('A', VK_LEFT)), v = (float)(TK_K('S', VK_DOWN) - TK_K('W', VK_UP));
    if (h != 0 || v != 0)
    {
        x = h;
        y = v;
        down = 1;
    }
    else
        down = 0;
    if (x == 0 && y == 0)
        return;
    uint8_t* cam = ((uint8_t * (*)(uint8_t*))(g_base + 0x1FABF50))(me);
    if (!cam || !obj_alive(cam))
        return;
    *(float*)(cam + 0x8C0) = x;
    *(float*)(cam + 0x8C4) = y;
}

static void tk_show(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 80)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    static int so = -1, si = -9;
    if (g_tk_new)
    {
        so = -1;
        si = -9;
        g_tk_new = 0;
    }
    if (!me || !g_tk.listen)
    {
        so = -1;
        si = -9;
        return;
    }
    uint8_t* w = g_tk.wid && obj_alive(g_tk.wid) ? g_tk.wid : NULL;
    int o = w ? cb_prop(w, "SelectedIndex") : 0;
    int ix = o ? *(int32_t*)(w + o) : -1, op = me[0x4268];
    if (tk_mine())
    {
        if (op == so && ix == si)
            return;
        so = op;
        si = ix;
        char m[120];
        snprintf(m, sizeof m, "H%d|%s|%d|%d", tkc, g_tk.who, op, ix);
        tk_post(m);
        return;
    }
    if (*(uint8_t**)(me + 0x4260) == NULL)
        return;
    if (g_tk.open && !op)
    {
        ((fnTk1)(g_base + 0x1FB47E0))(me);
        tk_opened = 1;
        me[0x4269] = me[0x426a] = 0;
        tk_ghost = me[0x4268];
    }
    else if (!g_tk.open && op)
    {
        ((fnTk1)(g_base + 0x1FB4B90))(me);
        me[0x4269] = me[0x426a] = 0;
    }
    if (g_tk.open && w && ix != g_tk.idx && g_tk.idx >= 0)
    {
        uint8_t q[16] = {0};
        memcpy(q, &g_tk.idx, 4);
        de_call(w, "SelectOption", q);
        if (o)
            *(int32_t*)(w + o) = g_tk.idx;
    }
}

static void tk_test(const char* a)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    if (a[0] == 'o')
    {
        ((fnTk1)(g_base + 0x1FB47E0))(me);
        return;
    }
    if (a[0] == 'h')
    {
        int i = atoi(a + 1), o = g_tk.wid && obj_alive(g_tk.wid) ? cb_prop(g_tk.wid, "SelectedIndex") : 0;
        if (o)
        {
            uint8_t q[16] = {0};
            memcpy(q, &i, 4);
            de_call(g_tk.wid, "SelectOption", q);
            *(int32_t*)(g_tk.wid + o) = i;
        };
        return;
    }
    if (a[0] == 's')
    {
        me[0x426a] = a[1] != '0';
        return;
    }
    uint8_t* n = g_tk.npc;
    int i = atoi(a), o = n && obj_alive(n) ? cb_prop(n, "ResponseOptions") : 0;
    if (!o)
        return;
    uint8_t* d = *(uint8_t**)(n + o);
    int c = *(int32_t*)(n + o + 8);
    if (!d || i < 0 || i >= c)
        return;
    uint8_t op[0x30];
    memcpy(op, d + i * 0x30, 0x30);
    ((fnTk2)(g_base + 0x1FB4E90))(me, op);
}

static void tk_skip(void)
{
    static DWORD t0, lt;
    static int shown;
    DWORD now = GetTickCount();
    if (now - lt < 30)
        return;
    lt = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    int hold = me[0x426a] && !g_tk.listen && g_tk.line == 2 && tk_mine();
    uint8_t* cam = hold || shown ? ((uint8_t * (*)(uint8_t*))(g_base + 0x1FABF50))(me) : NULL;
    if (!hold)
    {
        t0 = 0;
        if (shown && cam)
        {
            cam[0x8ba] = 0;
            *(float*)(cam + 0x8bc) = 0;
        }
        shown = 0;
        return;
    }
    if (!t0)
        t0 = now;
    int o = cb_prop(me, "DialogueSkipDuration");
    float d = o ? *(float*)(me + o) : 2.f;
    if (d < .2f)
        d = 2.f;
    float k = (now - t0) / 1000.f / d;
    if (cam)
    {
        cam[0x8ba] = 1;
        *(float*)(cam + 0x8bc) = k > 1 ? 1 : k;
        shown = 1;
    }
    if (k < 1)
        return;
    char m[80];
    snprintf(m, sizeof m, "K%d|%s", tkc, g_tk.who);
    tk_post(m);
    g_tk.line = 0;
    t0 = 0;
}

static void tk_grey(void)
{
    static uint8_t* w;
    static DWORD t;
    static int last = -1, lf = -1;
    DWORD now = GetTickCount();
    if (now - t < 200)
        return;
    t = now;
    if (lf != tkc)
    {
        lf = tkc;
        last = -1;
        w = NULL;
    }
    int g = g_tk.listen && g_tk.who[0] && !tk_mine();
    if (!g_tk.listen)
    {
        last = -1;
        w = NULL;
        g_tk.wid = NULL;
        return;
    }
    if (!w || !obj_alive(w))
    {
        uint8_t* o[1][4];
        static const char* cn[] = {"WBP_DialogueSelection_C"};
        static DWORD ft;
        if (now - ft < 600)
            return;
        ft = now;
        sl_find(cn, 1, o);
        w = NULL;
        for (int i = 0; i < 4; i++)
            if (o[0][i])
            {
                float v = g ? .45f : 1.f;
                uint8_t q[16] = {0};
                memcpy(q, &v, 4);
                de_call(o[0][i], "SetRenderOpacity", q);
                w = o[0][i];
            }
        last = g;
        g_tk.wid = w;
        if (w && !g && g_is_flat)
        {
            static int told;
            static DWORD ht;
            if (told < 3 && now - ht > 20000)
            {
                told++;
                ht = now;
                tg_say("Hold F to answer. Pick with W A S D, then let go of F.");
            }
        }
        return;
    }
    if (g == last)
        return;
    last = g;
    float v = g ? .45f : 1.f;
    uint8_t q[16] = {0};
    memcpy(q, &v, 4);
    de_call(w, "SetRenderOpacity", q);
}

static uint8_t* g_tk_puppet;
static float g_tk_pp[3];

static void tk_hold(void)
{
    uint8_t* n = g_tk_puppet;
    if (!n || !obj_alive(n))
        return;
    uint8_t* mv = de_member(n, "CharacterMovement");
    static int gs, ve;
    if (mv && !gs)
    {
        gs = cb_prop(mv, "GravityScale");
        ve = cb_prop(mv, "Velocity");
    }
    if (mv && gs)
        *(float*)(mv + gs) = 0;
    if (mv && ve)
        memset(mv + ve, 0, 12);
    float* c = wa_loc(n);
    if (!c || fabsf(c[2] - g_tk_pp[2]) < 15)
        return;
    uint8_t* f = de_method(n, "K2_SetActorLocation");
    if (!f)
        return;
    uint8_t q[256] = {0};
    memcpy(q + ob_at(f, "NewLocation"), g_tk_pp, 12);
    q[ob_at(f, "bTeleport")] = 1;
    o_PE(n, f, q);
}

static void tk_info(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (!g_tk.listen)
        return;
    if (now - t < 2000)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* n = g_tk.npc;
    float *a = wa_loc(me), *b = n && obj_alive(n) ? wa_loc(n) : NULL;
}

static int tk_focus(void)
{
    uint8_t* me = gu_pawn();
    uint8_t* n = me ? *(uint8_t**)(me + 0x4260) : NULL;
    int b = -1;
    float bd = 1e18f;
    for (int i = 0; i < TK_N; i++)
        if (n && tkv[i].npc == n && tkv[i].listen)
            return i;
    for (int i = 0; i < TK_N; i++)
    {
        if (!tkv[i].who[0] || !tkv[i].npc || !obj_alive(tkv[i].npc))
            continue;
        tkc = i;
        float *p = wa_loc(tkv[i].npc), *q = wa_loc(me);
        if (!p || !q)
            continue;
        float d = (p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2]);
        if (!tkv[i].listen)
            d += 1e10f;
        if (tk_mine())
            d *= .25f;
        if (d < bd)
        {
            bd = d;
            b = i;
        }
    }
    return b >= 0 ? b : tkf;
}

static void tk_again(int i)
{
    if (i < 0 || i >= TK_N || !tkv[i].dlg || !tkv[i].listen || !tk_ask[i][0])
        return;
    char s[1090], *f[4];
    snprintf(s, sizeof s, "%s", tk_ask[i]);
    int n = 0;
    f[n++] = s;
    for (char* p = s; *p && n < 4; p++)
        if (*p == '|')
        {
            *p = 0;
            f[n++] = p + 1;
        }
    if (n < 4)
        return;
    char m[1140];
    snprintf(m, sizeof m, "O%d|%s|%s|%s", i, f[1], tkv[i].who, f[3]);
    tk_post(m);
}

static void tk_newcomer(DWORD now)
{
    static int had;
    static DWORD t;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    if (k > had)
        t = now + 6000;
    had = k;
    if (!t || (int)(now - t) < 0)
        return;
    t = 0;
    for (int i = 0; i < TK_N; i++)
        tk_again(i);
}

static void tk_give(DWORD now)
{
    if (!g_tk.npc || !obj_alive(g_tk.npc))
        return;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = cb_players(me, l);
    float r = tk_exit(g_tk.npc);
    int gone = !g_tk.pawn || !obj_alive(g_tk.pawn) || !cb_in(l, k, g_tk.pawn) || tg_dead(g_tk.pawn),
        on = !gone && tk_near(g_tk.pawn, g_tk.npc, r + 100);
    for (int i = 0; i < k; i++)
        if (l[i] == g_tk.npc)
            return;
    if (on)
    {
        g_tk.off = 0;
        return;
    }
    if (!g_tk.off)
    {
        g_tk.off = now;
    }
    if (now - g_tk.off < 1500)
        return;
    uint8_t* b = NULL;
    float bd = r * r;
    float* c = wa_loc(g_tk.npc);
    for (int i = 0; i < k && c; i++)
    {
        if (l[i] == g_tk.pawn || tg_dead(l[i]))
            continue;
        float* z = wa_loc(l[i]);
        if (!z)
            continue;
        float d = (z[0] - c[0]) * (z[0] - c[0]) + (z[1] - c[1]) * (z[1] - c[1]) + (z[2] - c[2]) * (z[2] - c[2]);
        if (d < bd)
        {
            bd = d;
            b = l[i];
        }
    }
    if (!b)
        return;
    char nm[40];
    if (!de_pawn_name(b, nm))
        return;
    g_tk.pawn = b;
    g_tk.off = 0;
    g_tk.open = 0;
    snprintf(g_tk.who, 40, "%s", nm);
    int o = cb_prop(g_tk.dlg, "Instigator");
    uint8_t* pc = de_member(b, "Controller");
    if (o && pc && obj_alive(pc))
        *(uint8_t**)(g_tk.dlg + o) = pc;
    char m[60];
    snprintf(m, 60, "W%d|%s", tkc, nm);
    tk_post(m);
    tk_again(tkc);
}

static void (*o_TkTurn[3])(uint8_t*, float);

static void tk_turn(int i, uint8_t* p, float v)
{
    if (!tk_ghost || p != gu_pawn() || !p[0x4268])
    {
        o_TkTurn[i](p, v);
        return;
    }
    p[0x4268] = 0;
    o_TkTurn[i](p, v);
    p[0x4268] = 1;
}

static void h_TkTurn0(uint8_t* p, float v)
{
    tk_turn(0, p, v);
}

static void h_TkTurn1(uint8_t* p, float v)
{
    tk_turn(1, p, v);
}

static void h_TkTurn2(uint8_t* p, float v)
{
    tk_turn(2, p, v);
}

static void tk_free(void)
{
    uint8_t* me = gu_pawn();
    static uint8_t* was;
    if (me != was)
    {
        was = me;
        tk_opened = tk_ghost = 0;
    }
    if (!me)
        return;
    int other = 0, mine = 0;
    for (int i = 0; i < TK_N; i++)
        if (tkv[i].listen && tkv[i].npc)
        {
            int k = tkc;
            tkc = i;
            if (tk_mine())
                mine = tkv[i].npc == *(uint8_t**)(me + 0x4260) || mine;
            else
                other = 1;
            tkc = k;
        }
    if (!tk_opened)
    {
        tk_ghost = 0;
        return;
    }
    me[0x4269] = me[0x426a] = 0;
    tk_ghost = !mine && me[0x4268];
    if (mine)
    {
        tk_opened = 0;
        return;
    }
    if (other)
        return;
    if (me[0x4268])
        ((fnTk1)(g_base + 0x1FB4B90))(me);
    me[0x4269] = me[0x426a] = 0;
    tk_opened = tk_ghost = 0;
}

static void tk_tick(void)
{
    tk_left();
    if (!tk_in_mp())
    {
        tk_ghost = tk_opened = 0;
        tk_it = tk_ih;
        for (int i = 0; i < TK_N; i++)
            if (tkv[i].who[0])
            {
                memset(tkv, 0, sizeof tkv);
                break;
            }
        tkc = tkf = 0;
        return;
    }
    if (!gu_pawn())
        return;
    {
        static DWORD ft;
        if (GetTickCount() - ft > 100)
        {
            ft = GetTickCount();
            int f = tk_focus();
            if (f != tkf)
            {
                tkf = f;
                g_tk_new = 1;
            }
        }
    }
    tkc = tkf;
    tk_free();
    if (g_client)
        tk_range();
    if (g_client)
        tk_skip();
    tk_grey();
    tk_show();
    tk_hold();
    tk_info();
    while (tk_it < tk_ih)
    {
        static char s[1100];
        memcpy(s, tk_in[tk_it & (TK_Q - 1)].s, 1100);
        s[1099] = 0;
        {
            int jr = tj_do(s);
            if (jr == 2)
                break;
            if (jr)
            {
                InterlockedIncrement(&tk_it);
                continue;
            }
        }
        tk_lost = 0;
        tk_away = 0;
        static char s0[1100];
        memcpy(s0, s, 1100);
        tk_do(s);
        if (tk_lost && !tk_away)
        {
            memcpy(tk_late, s0, 1100);
            tk_lt = tk_l0 = GetTickCount();
        }
        else if (s0[1] == tk_late[1] && strchr("LOE", s0[0]))
            tk_late[0] = 0;
        InterlockedIncrement(&tk_it);
    }
    if (tk_late[0])
    {
        DWORD nw = GetTickCount();
        if (nw - tk_l0 > 2500)
        {
            tk_late[0] = 0;
        }
        else if (nw - tk_lt > 150)
        {
            static char s1[1100];
            tk_lt = nw;
            memcpy(s1, tk_late, 1100);
            tk_lost = tk_away = 0;
            tk_do(s1);
            if (!tk_lost || tk_away)
                tk_late[0] = 0;
        }
    }
    static DWORD t;
    DWORD now = GetTickCount();
    if (g_hosting)
        tk_arrive(now);
    if (g_hosting && now - t > 300)
    {
        t = now;
        tk_newcomer(now);
        for (tkc = 0; tkc < TK_N; tkc++)
        {
            if (!g_tk.dlg)
                continue;
            int on = obj_alive(g_tk.dlg);
            if (on)
            {
                uint8_t* f = de_method(g_tk.dlg, "IsPlaying");
                uint8_t p[16] = {0};
                if (f)
                {
                    o_PE(g_tk.dlg, f, p);
                    on = p[*(uint16_t*)(f + 0xB8)];
                }
            }
            if (!on)
            {
                char m[8];
                snprintf(m, 8, "E%d", tkc);
                tk_post(m);
                memset(&g_tk, 0, sizeof g_tk);
            }
            else
                tk_give(now);
        }
    }
    tkc = tkf;
}

static uint8_t** g_tk_had;
static int* g_tk_hn;
static int rm_talk(uint8_t* npc, uint8_t* cls);
typedef uint8_t* (*fnTkPlay)(uint8_t*, uint8_t*, uint8_t*, void*);
static fnTkPlay o_TkPlay;

static uint8_t* h_TkPlay(uint8_t* npc, uint8_t* cls, uint8_t* pc, void* dl)
{
    if (g_tko.d && obj_alive(g_tko.d) && g_tko.npc == npc && *(uint8_t**)(g_tko.d + 0x10) == cls && g_tko.d[0xB8] == 0)
        return g_tko.d;
    if (tk_in_mp() && g_hosting && cls)
        for (int i = 0; i < TK_N; i++)
            if (tkv[i].dlg && obj_alive(tkv[i].dlg) && tkv[i].npc == npc && *(uint8_t**)(tkv[i].dlg + 0x10) == cls)
            {
                uint8_t* f = de_method(tkv[i].dlg, "IsPlaying");
                uint8_t p[16] = {0};
                if (f)
                    o_PE(tkv[i].dlg, f, p);
                if (f && p[*(uint16_t*)(f + 0xB8)])
                {
                    return tkv[i].dlg;
                }
            }
    if (tk_in_mp() && g_hosting && cls && cb_names && rm_talk(npc, cls))
        return NULL;
    return o_TkPlay(npc, cls, pc, dl);
}

static void sv_hook(void);

static void tk_hooks(void)
{
    sv_hook();
    static const uint8_t tu[16] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x80, 0xB9, 0x68, 0x42, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD9},
                         tv[16] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x80, 0xB9, 0x30, 0x31, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD9};
    hook_fn("TurnA", 0x1FA2300, tu, 16, (void*)h_TkTurn0, (void**)&o_TkTurn[0]);
    hook_fn("TurnB", 0x1FA2440, tu, 16, (void*)h_TkTurn1, (void**)&o_TkTurn[1]);
    hook_fn("TurnC", 0x2094D00, tv, 16, (void*)h_TkTurn2, (void**)&o_TkTurn[2]);
    static const uint8_t pl[16] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x48, 0x8B, 0xEC};
    hook_fn("TalkPlay", 0x1FB03C0, pl, sizeof pl, (void*)h_TkPlay, (void**)&o_TkPlay);
    static const uint8_t sk[17] = {0x40, 0x55, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x33, 0xF6, 0x4C, 0x8B, 0xFA, 0x48, 0x8B, 0xE9};
    hook_fn("TalkSkip", 0x1F25990, sk, sizeof sk, (void*)h_TkSkip, (void**)&o_TkSkip);
    static const uint8_t cn[20] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10,
                                   0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20};
    hook_fn("TalkCan", 0x1F25D90, cn, sizeof cn, (void*)h_TkCan, (void**)&o_TkCan);
    static const uint8_t a[15] = {0x40, 0x55, 0x57, 0x41, 0x56, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8B, 0xF9},
                         c[17] = {0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x48, 0x8D, 0x68, 0xA1, 0x48, 0x81, 0xEC, 0x90, 0, 0, 0};
    static const uint8_t b2[18] = {0x40, 0x55, 0x41, 0x55, 0x41, 0x57, 0x48, 0x8D, 0x6C, 0x24, 0xB9, 0x48, 0x81, 0xEC, 0xE0, 0, 0, 0};
    static const uint8_t sy[16] = {0x4C, 0x89, 0x44, 0x24, 0x18, 0x88, 0x54, 0x24, 0x10, 0x55, 0x53, 0x56, 0x41, 0x54, 0x41, 0x56};
    static const uint8_t hn[15] = {0x40, 0x53, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xB1, 0x70, 0x3F, 0x00, 0x00};
    static const uint8_t qu[15] = {0x40, 0x55, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x45, 0x33, 0xED};
    hook_fn("TalkQuiet", 0x1F25B50, qu, sizeof qu, (void*)h_TkQuiet, (void**)&o_TkQuiet);
    hook_fn("TalkHand", 0x1FB4690, hn, sizeof hn, (void*)h_TkHand, (void**)&o_TkHand);
    static const uint8_t ou[16] = {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x81, 0xA0, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xF9};
    static const uint8_t so[16] = {0x40, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x80, 0xB9, 0xB8, 0x00, 0x00, 0x00, 0x02, 0x48, 0x8B, 0xF9};
    hook_fn("TalkStop", 0x1F237D0, so, sizeof so, (void*)h_TkStop, (void**)&o_TkStop);
    hook_fn("TalkOut", 0x1F24010, ou, sizeof ou, (void*)h_TkOut, (void**)&o_TkOut);
    hook_fn("TalkSay", 0x1FB0650, sy, sizeof sy, (void*)h_TkSay, (void**)&o_TkSay);
    hook_fn("TalkLine", 0x1F1F5E0, a, sizeof a, (void*)h_TkLine, (void**)&o_TkLine);
    hook_fn("TalkChoices", 0x1F1EDE0, b2, sizeof b2, (void*)h_TkListen, (void**)&o_TkListen);
    hook_fn("TalkPick", 0x1FB4E90, c, sizeof c, (void*)h_TkPick, (void**)&o_TkPick);
}
