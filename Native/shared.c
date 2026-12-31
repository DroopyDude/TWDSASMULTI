// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    char c[48];
    int total, set;
} ShP;

static ShP sh_p[64];
static int sh_n;

typedef struct
{
    uint8_t* o;
    int last, pool;
    DWORD seen;
} ShI;

static ShI sh_i[320];
static int sh_in;
static uint8_t* sh_world;
static DWORD sh_from;
static int sh_slot = -1;

static struct
{
    char c[64];
    int lvl;
} up_t[12];

static int up_n;
static uint8_t* up_world;
static DWORD up_from;
static uint8_t* up_o[12];
static int up_on;

static int sh_count(uint8_t* o)
{
    uint8_t r[32] = {0};
    return de_call(o, "GetCount", r) ? *(int32_t*)r : -1;
}

static void sh_setc(uint8_t* o, int n)
{
    uint8_t p[32] = {0};
    *(int32_t*)p = n;
    de_call(o, "SetCount", p);
}

static int sh_pool(const char* c)
{
    for (int i = 0; i < sh_n; i++)
        if (!strcmp(sh_p[i].c, c))
            return i;
    if (sh_n >= 64)
        return -1;
    memset(&sh_p[sh_n], 0, sizeof sh_p[0]);
    snprintf(sh_p[sh_n].c, 48, "%s", c);
    return sh_n++;
}

static void sh_scan(uint8_t* w)
{
    static int at;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), end = at + 20000;
    if (end > nn)
        end = nn;
    static uint8_t* kc[4096];
    static uint8_t kv[4096];
    CxF* cf = CX("TWDIngredient", 1);
    for (int i = cx_at(cf, at); i < end; i = cx_at(cf, i + 1))
    {
        uint8_t* q = ch[i >> 16];
        if (!q)
            continue;
        uint8_t* it = q + (size_t)(i & 0xFFFF) * 0x18;
        uint8_t* o = *(uint8_t**)it;
        if (!o || (*(int32_t*)(it + 8) & (3 << 28)))
            continue;
        uint8_t* cc = *(uint8_t**)(o + 0x10);
        if (!cc)
            continue;
        int h = (int)(((uintptr_t)cc >> 4) & 4095);
        if (kc[h] != cc)
        {
            kc[h] = cc;
            kv[h] = (uint8_t)cb_is(o, "TWDIngredient");
        }
        if (!kv[h])
            continue;
        char c[80];
        if (!strncmp(cb_name(o, c), "Default__", 9) || !obj_alive(o) || actor_world(o) != w)
            continue;
        int f = 0;
        for (int j = 0; j < sh_in && !f; j++)
            f = sh_i[j].o == o;
        if (f || sh_in >= 320)
            continue;
        cb_name(cc, c);
        if (strstr(c, "WaveMode"))
            continue;
        int p = sh_pool(c);
        if (p < 0)
            continue;
        sh_i[sh_in].o = o;
        sh_i[sh_in].last = sh_count(o);
        sh_i[sh_in].pool = p;
        sh_i[sh_in].seen = GetTickCount();
        sh_in++;
    }
    at = end >= nn ? 0 : end;
}

static uint8_t* iv_add(uint8_t* me);

static struct
{
    char c[48];
    int n;
    DWORD at;
} sh_w[64];

static int sh_wn;

static void sh_hear(char** f, int n)
{
    if (!g_client)
        return;
    for (int i = 2; i + 1 < n; i += 2)
    {
        int k = -1, v = atoi(f[i + 1]);
        if (v < 0 || v > 100000)
            continue;
        for (int j = 0; j < sh_wn; j++)
            if (!strcmp(sh_w[j].c, f[i]))
                k = j;
        if (k < 0)
        {
            if (sh_wn >= 64)
                continue;
            k = sh_wn++;
            snprintf(sh_w[k].c, 48, "%s", f[i]);
        }
        sh_w[k].n = v;
        sh_w[k].at = GetTickCount();
    }
}

static void sh_mine(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 200)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!g_client || g_solo || !cb_names || !me)
        return;
    uint8_t* w = actor_world(me);

    static struct
    {
        int left[3], last;
        DWORD moved;
    } my[64];

    if (w != sh_world)
    {
        sh_world = w;
        sh_in = 0;
        sh_from = now;
        memset(my, 0, sizeof my);
        return;
    }
    sh_scan(w);
    if (now - sh_from < 6000)
        return;
    static int ro, rc;
    static uint8_t* on;
    for (int i = 0; i < sh_in; i++)
        if (!obj_alive(sh_i[i].o))
            sh_i[i--] = sh_i[--sh_in];
    for (int k = 0; k < sh_wn; k++)
    {
        if (now - sh_w[k].at > 9000)
            continue;
        uint8_t *real = NULL, *loc[4];
        int ln = 0;
        for (int i = 0; i < sh_in; i++)
        {
            if (strcmp(sh_p[sh_i[i].pool].c, sh_w[k].c) || de_member(sh_i[i].o, "Owner") != me)
                continue;
            uint8_t* o = sh_i[i].o;
            if (!ro)
            {
                ro = cb_prop(o, "Role");
                rc = cb_prop(o, "RepCount");
                on = de_method(o, "OnRep_RepCount");
                if (!ro || !rc)
                {
                    return;
                }
            }
            if (o[ro] == 3)
            {
                if (ln < 4)
                    loc[ln++] = o;
            }
            else
                real = o;
        }
        if (!real)
            continue;
        int have = *(int32_t*)(real + rc), low = have;
        for (int i = 0; i < ln; i++)
        {
            int c = *(int32_t*)(loc[i] + rc);
            if (my[k].moved && c != my[k].last)
                low = c;
        }
        if (!my[k].moved)
        {
            my[k].last = -5;
            my[k].moved = now - 5000;
        }
        if (my[k].last != -5 && low != have)
        {
            sh_setc(real, low);
            have = *(int32_t*)(real + rc);
            if (have != low)
                *(int32_t*)(real + rc) = have = low;
        }
        if (my[k].last != -5 && have != my[k].last)
        {
            my[k].last = have;
            my[k].moved = now;
            for (int i = 0; i < ln; i++)
                *(int32_t*)(loc[i] + rc) = have;
            continue;
        }
        if (now - my[k].moved < 3000 || (my[k].last == sh_w[k].n && have == sh_w[k].n))
            continue;
        uint8_t* all[5];
        int an = 0;
        all[an++] = real;
        for (int i = 0; i < ln; i++)
            all[an++] = loc[i];
        for (int i = 0; i < an; i++)
        {
            int was = *(int32_t*)(all[i] + rc);
            *(int32_t*)(all[i] + rc) = sh_w[k].n;
            uint8_t p[32] = {0};
            *(int32_t*)p = was;
            if (on)
                o_PE(all[i], on, p);
        }
        my[k].last = sh_w[k].n;
    }
}

static void sh_tell(void)
{
    static DWORD t;
    static int was[64];
    static uint8_t* ow;
    DWORD now = GetTickCount();
    int go = now - t > 2000 || ow != sh_world;
    for (int i = 0; i < sh_n && !go; i++)
        if (sh_p[i].set && sh_p[i].total != was[i] && now - t > 300)
            go = 1;
    if (!go)
        return;
    t = now;
    ow = sh_world;
    char m[900];
    int n = snprintf(m, 900, "V|w"), k = 0;
    for (int i = 0; i < sh_n; i++)
    {
        if (!sh_p[i].set)
            continue;
        was[i] = sh_p[i].total;
        n += snprintf(m + n, 900 - (size_t)n, "|%s|%d", sh_p[i].c, sh_p[i].total);
        if (++k >= 5 || n > 780)
        {
            tk_post(m);
            n = snprintf(m, 900, "V|w");
            k = 0;
        }
    }
    if (k)
        tk_post(m);
}

static void sh_give(uint8_t** l, int k, uint8_t* me)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 2500)
        return;
    t = now;

    static struct
    {
        uint8_t* p;
        DWORD from;
    } who[8];

    static DWORD gave[64][8];
    static uint8_t* gw;
    if (gw != sh_world)
    {
        gw = sh_world;
        memset(gave, 0, sizeof gave);
        memset(who, 0, sizeof who);
    }
    for (int i = 0; i < k && i < 8; i++)
    {
        int s = -1, fr = -1;
        for (int j = 0; j < 8; j++)
        {
            if (who[j].p == l[i])
                s = j;
            if (fr < 0 && (!who[j].p || !obj_alive(who[j].p)))
                fr = j;
        }
        if (s < 0)
        {
            if (fr < 0)
                continue;
            who[fr].p = l[i];
            who[fr].from = now;
            for (int p = 0; p < 64; p++)
                gave[p][fr] = 0;
            continue;
        }
        if (now - who[s].from < 20000)
            continue;
        for (int p = 0; p < sh_n; p++)
        {
            uint8_t* c = NULL;
            int has = 0;
            for (int j = 0; j < sh_in; j++)
            {
                if (sh_i[j].pool != p || !obj_alive(sh_i[j].o))
                    continue;
                c = *(uint8_t**)(sh_i[j].o + 0x10);
                if (de_member(sh_i[j].o, "Owner") != l[i])
                    continue;
                has = 1;
                if (!sh_p[p].set && l[i] != me)
                {
                    int n = sh_count(sh_i[j].o);
                    if (n > 0)
                    {
                        sh_p[p].total = n;
                        sh_p[p].set = 1;
                        sh_i[j].last = n;
                    }
                }
            }
            if (has || !c || !sh_p[p].set || sh_p[p].total < 1 || (gave[p][s] && now - gave[p][s] < 20000))
                continue;
            uint8_t* f = iv_add(l[i]);
            if (!f)
                return;
            uint8_t q[64] = {0};
            memcpy(q, &c, 8);
            *(int32_t*)(q + 8) = 1;
            o_PE(l[i], f, q);
            gave[p][s] = now;
            char nm[40] = "";
            de_pawn_name(l[i], nm);
        }
    }
}

static void sh_fresh(void)
{
    static int was = -1;
    uint8_t* me = gu_pawn();
    char a[80];
    int r = g_solo ? 3 : g_hosting ? 1 : g_client ? 2 : 0;
    if (me && cb_names && strstr(cb_name(actor_world(me), a), "FrontEnd"))
        r = 4;
    if (r == was)
        return;
    was = r;
    sh_n = sh_in = sh_wn = 0;
    sh_world = NULL;
    up_n = up_on = 0;
    up_world = NULL;
}

static void sh_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 150)
        return;
    t = now;
    sh_fresh();
    uint8_t* me = gu_pawn();
    if (!g_hosting || g_solo || !cb_names || !me)
        return;
    uint8_t* w = actor_world(me);
    if (sh_slot != g_slot)
    {
        sh_slot = g_slot;
        sh_n = sh_in = 0;
    }
    if (w != sh_world)
    {
        sh_world = w;
        sh_in = 0;
        sh_from = now;
        return;
    }
    sh_scan(w);
    if (now - sh_from < 9000)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (!k)
        return;
    for (int i = 0; i < sh_in; i++)
        if (!obj_alive(sh_i[i].o))
            sh_i[i--] = sh_i[--sh_in];
    sh_give(l, k, me);
    if (k > 1)
        sh_tell();
    for (int i = 0; i < sh_in; i++)
    {
        ShI* e = &sh_i[i];
        if (sh_p[e->pool].set || de_member(e->o, "Owner") != me)
            continue;
        int c = sh_count(e->o);
        if (c < 0)
            continue;
        sh_p[e->pool].total = c;
        sh_p[e->pool].set = 1;
        e->last = c;
    }
    int dirty[64] = {0};
    for (int i = 0; i < sh_in; i++)
    {
        ShI* e = &sh_i[i];
        ShP* p = &sh_p[e->pool];
        if (!p->set || !cb_in(l, k, de_member(e->o, "Owner")) || now - e->seen < 9000)
            continue;
        int c = sh_count(e->o);
        if (c < 0 || c == e->last)
            continue;
        if (e->last != -7)
        {
            int d = c - e->last;
            p->total += d;
            if (p->total < 0)
                p->total = 0;
            dirty[e->pool] = 1;
            char nm[40] = "";
            de_pawn_name(de_member(e->o, "Owner"), nm);
        }
        e->last = c;
    }
    for (int i = 0; i < sh_in; i++)
    {
        ShI* e = &sh_i[i];
        ShP* p = &sh_p[e->pool];
        if (!p->set || !cb_in(l, k, de_member(e->o, "Owner")) || now - e->seen < 9000)
            continue;
        if (e->last != p->total)
        {
            sh_setc(e->o, p->total);
            int c = sh_count(e->o);
            static int said;
            if (!dirty[e->pool] && said++ < 60)
            {
                char nm[40] = "";
                de_pawn_name(de_member(e->o, "Owner"), nm);
            }
            e->last = c;
        }
    }
}

static int up_find(const char* c)
{
    for (int i = 0; i < up_n; i++)
        if (!strcmp(up_t[i].c, c))
            return i;
    return -1;
}

static void up_scan(void)
{
    up_on = 0;
    uint8_t* pr = sl_prog();
    int a = pr ? cb_prop(pr, "CraftingTableProgressions") : 0;
    if (!a)
        return;
    uint8_t** d = *(uint8_t***)(pr + a);
    int n = *(int32_t*)(pr + a + 8);
    for (int i = 0; d && i < n && up_on < 12; i++)
        if (d[i] && obj_live(d[i]))
            up_o[up_on++] = d[i];
}

static void up_key(uint8_t* o, char* out)
{
    char a[200];
    int f = cb_prop(o, "CraftingTableBlueprint");
    a[0] = 0;
    for (int k = 0x10; f && k >= 8; k -= 4)
        if (gr_name(o + f + k - 0x18, a, 200) > 8 && a[0] == '/')
            break;
        else
            a[0] = 0;
    char* p = strrchr(a, '.');
    snprintf(out, 64, "%.63s", p ? p + 1 : a);
}

static void up_apply(uint8_t* o, int lvl)
{
    int cl = cb_prop(o, "CurrentLevel");
    if (!cl)
        return;
    int was = *(int32_t*)(o + cl);
    if (was >= lvl)
        return;
    for (int i = was + 1; i <= lvl; i++)
    {
        uint8_t p[32] = {0};
        *(int32_t*)p = i;
        *(int32_t*)(o + cl) = i;
        de_call(o, "UnlockBuffsAtLevel", p);
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t* w = actor_world(gu_pawn());
    static int off;
    for (int i = cx_at(CX("TWDCraftingTable", 1), 0); i < nn; i = cx_at(CX("TWDCraftingTable", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* a = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!a || !obj_live(a) || !cb_is(a, "TWDCraftingTable") || actor_world(a) != w)
            continue;
        uint8_t z[64] = {0};
        off += de_call(a, "RefreshAllRecipes", z);
    };
}

static void up_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if ((!g_hosting && !g_client) || g_solo || !cb_names || !me)
        return;
    uint8_t* w = actor_world(me);
    if (w != up_world)
    {
        up_world = w;
        up_from = now;
        up_on = up_n = 0;
        return;
    }
    if (now - up_from < 10000)
        return;
    if (!up_on || !obj_alive(up_o[0]))
    {
        static DWORD st;
        if (now - st < 8000)
            return;
        st = now;
        up_scan();
    }
    static DWORD rt;
    int rep = g_hosting && now - rt > 12000;
    if (rep)
        rt = now;
    for (int i = 0; i < up_on; i++)
    {
        if (!obj_alive(up_o[i]))
        {
            up_on = 0;
            return;
        }
        char c[64], m[120];
        up_key(up_o[i], c);
        if (!c[0])
            continue;
        int cl = cb_prop(up_o[i], "CurrentLevel");
        if (!cl)
            return;
        int v = *(int32_t*)(up_o[i] + cl), f = up_find(c);
        if (f < 0)
        {
            if (up_n >= 12)
                return;
            f = up_n++;
            snprintf(up_t[f].c, 64, "%s", c);
            up_t[f].lvl = v;
            if (g_client)
                continue;
        }
        if (v != up_t[f].lvl || rep)
        {
            up_t[f].lvl = v;
            snprintf(m, sizeof m, "V|U|%s|%d", c, v);
            tk_post(m);
        }
    }
}

static void up_hear(const char* c, int lvl)
{
    if (lvl < 0 || lvl > 40)
        return;
    for (int i = 0; i < up_on; i++)
    {
        char k[64];
        if (!obj_alive(up_o[i]))
            return;
        up_key(up_o[i], k);
        if (strcmp(k, c))
            continue;
        up_apply(up_o[i], lvl);
        int f = up_find(k), cl = cb_prop(up_o[i], "CurrentLevel");
        if (f >= 0 && cl)
        {
            up_t[f].lvl = *(int32_t*)(up_o[i] + cl);
            if (g_hosting)
            {
                char m[120];
                snprintf(m, sizeof m, "V|U|%s|%d", k, up_t[f].lvl);
                tk_post(m);
            }
        }
        return;
    }
}

static struct
{
    char p[200];
    uint8_t* o;
    int d, c;
} xe[48];

static int xe_n, xe_serial, xe_cs, xe_got;
static char xe_new[48][3][200];
static int xe_nd[48], xe_nc[48];
static uint8_t* xe_world;
static DWORD xe_from;

static uint8_t* xe_mgr(void)
{
    uint8_t* pr = sl_prog();
    uint8_t r[32] = {0};
    if (!pr || !de_call(pr, "GetScenarioManager", r))
        return NULL;
    uint8_t* m = *(uint8_t**)r;
    return m && obj_alive(m) ? m : NULL;
}

static int xe_list(uint8_t** out, int cap)
{
    uint8_t* m = xe_mgr();
    if (!m)
        return -1;
    int a = cb_prop(m, "ActiveEvents");
    if (!a)
        return -1;
    uint8_t** d = *(uint8_t***)(m + a);
    int n = *(int32_t*)(m + a + 8), k = 0;
    for (int i = 0; d && i < n && k < cap; i++)
        if (d[i] && obj_live(d[i]))
            out[k++] = d[i];
    return k;
}

static void xe_put(uint8_t* o, const char* order, int d, int c, int force)
{
    int dc = cb_prop(o, "bDeliveryComplete"), rc = cb_prop(o, "bRewardClaimed");
    if (!dc || !rc)
        return;
    if (order[0] == '/')
    {
        int a = cb_prop(o, "AssignedOrderClass");
        uint8_t* cl = tj_class(order);
        if (a && cl && *(uint8_t**)(o + a) != cl)
        {
            *(uint8_t**)(o + a) = cl;
        }
    }
    if (force || d)
        o[dc] = (uint8_t)d;
    if (force || c)
        o[rc] = (uint8_t)c;
}

static void xe_tick(void)
{
    static DWORD t, rt;
    DWORD now = GetTickCount();
    if (now - t < 1000)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if ((!g_hosting && !g_client) || g_solo || !cb_names || !me)
        return;
    uint8_t* w = actor_world(me);
    if (w != xe_world)
    {
        xe_world = w;
        xe_from = now;
        xe_n = 0;
        return;
    }
    if (now - xe_from < (g_hosting ? 6000u : 16000u))
        return;
    uint8_t* l[48];
    int n = xe_list(l, 48);
    if (n < 0)
        return;
    int ch = 0;
    char p[200], q[200], m[520];
    for (int i = 0; i < n; i++)
    {
        int dc = cb_prop(l[i], "bDeliveryComplete"), rc = cb_prop(l[i], "bRewardClaimed");
        int d = dc ? l[i][dc] != 0 : 0, c = rc ? l[i][rc] != 0 : 0, f = -1;
        for (int j = 0; j < xe_n; j++)
            if (xe[j].o == l[i])
                f = j;
        if (f < 0)
        {
            ch = 1;
            continue;
        }
        if (xe[f].d != d || xe[f].c != c)
        {
            ch = 1;
            if (g_client && (d > xe[f].d || c > xe[f].c))
            {
                tk_path(*(uint8_t**)(l[i] + 0x10), p, 200);
                snprintf(m, sizeof m, "V|Y|%s|%d,%d", p, d, c);
                tk_post(m);
            }
        }
    }
    if (n != xe_n)
        ch = 1;
    if (ch)
    {
        xe_n = 0;
        for (int i = 0; i < n; i++)
        {
            int dc = cb_prop(l[i], "bDeliveryComplete"), rc = cb_prop(l[i], "bRewardClaimed");
            xe[xe_n].o = l[i];
            xe[xe_n].d = dc ? l[i][dc] != 0 : 0;
            xe[xe_n].c = rc ? l[i][rc] != 0 : 0;
            xe_n++;
        }
    }
    if (g_hosting && (ch || now - rt > 25000))
    {
        rt = now;
        xe_serial++;
        for (int i = 0; i < n; i++)
        {
            tk_path(*(uint8_t**)(l[i] + 0x10), p, 200);
            q[0] = '-';
            q[1] = 0;
            uint8_t* a = cb_prop(l[i], "AssignedOrderClass") ? de_member(l[i], "AssignedOrderClass") : NULL;
            if (a)
                tk_path(a, q, 200);
            snprintf(m, sizeof m, "V|X|%d,%d,%d,%d,%d|%s|%s", xe_serial, i, n, xe[i].d, xe[i].c, p, q);
            tk_post(m);
        }
    }
}

static void xe_hear(char** f, int n)
{
    if (f[1][0] == 'Y' && g_hosting && n >= 4)
    {
        int d = 0, c = 0;
        if (sscanf(f[3], "%d,%d", &d, &c) != 2)
            return;
        uint8_t* l[48];
        int k = xe_list(l, 48);
        char p[200];
        for (int i = 0; i < k; i++)
        {
            tk_path(*(uint8_t**)(l[i] + 0x10), p, 200);
            if (!strcmp(p, f[2]))
            {
                xe_put(l[i], "-", d != 0, c != 0, 0);
            }
        }
        return;
    }
    if (f[1][0] != 'X' || !g_client || n < 5)
        return;
    int s, i, k, d, c;
    if (sscanf(f[2], "%d,%d,%d,%d,%d", &s, &i, &k, &d, &c) != 5 || i < 0 || i >= 48 || k > 48)
        return;
    if (s != xe_cs)
    {
        xe_cs = s;
        xe_got = 0;
        memset(xe_new, 0, sizeof xe_new);
    }
    snprintf(xe_new[i][0], 200, "%.199s", f[3]);
    snprintf(xe_new[i][1], 200, "%.199s", f[4]);
    xe_nd[i] = d;
    xe_nc[i] = c;
    if (++xe_got != k)
        return;
    uint8_t* l[48];
    int h = xe_list(l, 48);
    uint8_t* mg = xe_mgr();
    if (h < 0 || !mg)
        return;
    char p[200];
    int used[48] = {0};
    for (int a = 0; a < h; a++)
    {
        tk_path(*(uint8_t**)(l[a] + 0x10), p, 200);
        int g = -1;
        for (int j = 0; j < k; j++)
            if (!used[j] && !strcmp(xe_new[j][0], p))
            {
                g = j;
                break;
            }
        if (g >= 0)
        {
            used[g] = 1;
            xe_put(l[a], xe_new[g][1], xe_nd[g], xe_nc[g], 0);
        }
        else
        {
            uint8_t z[32] = {0};
            memcpy(z, &l[a], 8);
            de_call(mg, "RemoveActiveEvent", z);
        }
    }
    for (int j = 0; j < k; j++)
        if (!used[j])
        {
            uint8_t* cl = tj_class(xe_new[j][0]);
            uint8_t* fn = de_method(mg, "AddActiveEventFromClass");
            if (!cl || !fn)
                continue;
            uint8_t z[64] = {0};
            memcpy(z + ob_at(fn, "NewEvent"), &cl, 8);
            z[ob_at(fn, "bNotifyMapManager")] = 1;
            z[ob_at(fn, "bForceAdd")] = 1;
            o_PE(mg, fn, z);
            uint8_t* ne = *(uint8_t**)(z + ob_at(fn, "ReturnValue"));
            if (ne && obj_alive(ne))
                xe_put(ne, xe_new[j][1], xe_nd[j], xe_nc[j], 1);
        }
}

static uint32_t rcp_h[512];
static int rcp_n;
static uint8_t* rcp_world;
static int rcp_first;

static uint32_t rcp_hash(const char* a, const char* b)
{
    uint32_t h = 2166136261u;
    for (; *a; a++)
        h = (h ^ (uint8_t)*a) * 16777619u;
    h = (h ^ 7) * 16777619u;
    for (; *b; b++)
        h = (h ^ (uint8_t)*b) * 16777619u;
    return h ? h : 1;
}

static int rcp_know(uint32_t h)
{
    for (int i = 0; i < rcp_n; i++)
        if (rcp_h[i] == h)
            return 1;
    if (rcp_n < 512)
        rcp_h[rcp_n++] = h;
    return 0;
}

static void rcp_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 2000)
        return;
    t = now;
    if ((!g_hosting && !g_client) || g_solo || !cb_names || !gu_pawn() || !up_on)
        return;
    uint8_t* w = actor_world(gu_pawn());
    if (w != rcp_world)
    {
        rcp_world = w;
        rcp_first = 1;
        rcp_n = 0;
    }
    int fresh = 0;
    for (int i = 0; i < up_on; i++)
    {
        if (!obj_alive(up_o[i]))
            return;
        int s = cb_prop(up_o[i], "CurrentSpecificRecipesUnlocked");
        if (!s)
            return;
        uint8_t* d = *(uint8_t**)(up_o[i] + s);
        int n = *(int32_t*)(up_o[i] + s + 8);
        if (!d || n < 0 || n > 400 || IsBadReadPtr(d, (size_t)n * 0x38))
            continue;
        char k[64], r[256], m[400];
        up_key(up_o[i], k);
        for (int j = 0; j < n; j++)
        {
            if (!gr_name(d + j * 0x30 + 0x10 - 0x18, r, 256) || r[0] != '/')
                continue;
            if (rcp_know(rcp_hash(k, r)) || rcp_first)
                continue;
            fresh++;
            snprintf(m, sizeof m, "V|L|%s|%s", k, r);
            tk_post(m);
        }
    }
    if (rcp_first)
    {
        rcp_first = 0;
    }
}

static void rcp_hear(const char* key, const char* path)
{
    if (path[0] != '/')
        return;
    for (int i = 0; i < up_on; i++)
    {
        char k[64];
        if (!obj_alive(up_o[i]))
            return;
        up_key(up_o[i], k);
        if (strcmp(k, key))
            continue;
        uint32_t h = rcp_hash(k, path);
        if (rcp_know(h))
            return;
        uint8_t p[128] = {0};
        uint64_t n = gu_name(path);
        *(int32_t*)p = -1;
        memcpy(p + 0x10, &n, 8);
        uint8_t* f = de_method(up_o[i], "TrySpecificUnlock");
        if (!f)
            return;
        o_PE(up_o[i], f, p);
        if (g_hosting)
        {
            char m[400];
            snprintf(m, sizeof m, "V|L|%s|%s", k, path);
            tk_post(m);
        }
        return;
    }
}
