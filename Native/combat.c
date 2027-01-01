// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef void (*fnPE)(void*, void*, void*);
static fnPE o_PE;

static struct
{
    uint8_t* pawn;
    DWORD t;
    int step;
} g_fallen[8];

static uint8_t** cb_names;

static void cb_find_names(void)
{
    static int done;
    if (done)
        return;
    done = 1;
    IMAGE_DOS_HEADER* d = (IMAGE_DOS_HEADER*)g_base;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(g_base + d->e_lfanew);
    IMAGE_SECTION_HEADER* sh = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, sh++)
    {
        if (!(sh->Characteristics & IMAGE_SCN_MEM_WRITE))
            continue;
        uint8_t* a = g_base + sh->VirtualAddress;
        uint8_t* e = a + sh->Misc.VirtualSize - 0x20;
        for (; a < e; a += 8)
        {
            uint32_t blk = *(uint32_t*)(a + 8), cur = *(uint32_t*)(a + 12);
            uint8_t* b0 = *(uint8_t**)(a + 16);
            if (!blk || blk >= 8192 || cur > 0x20000 || (uintptr_t)b0 < 0x10000 || ((uintptr_t)b0 & 0xFFFF) || (uintptr_t)b0 >> 47)
                continue;
            if (IsBadReadPtr(b0, 32) || memcmp(b0 + 2, "None", 4) || memcmp(b0 + 8, "ByteProperty", 12))
                continue;
            cb_names = (uint8_t**)(a + 16);
            return;
        }
    }
}

#define CB_BAD(p) ((uintptr_t)(p) < 0x10000 || ((uintptr_t)(p) & 7) || (uintptr_t)(p) >> 47)

static __attribute__((noinline)) const char* cb_name(uint8_t* obj, char* out)
{
    out[0] = 0;
    if (!cb_names || CB_BAD(obj))
        return out;
    uint32_t ix = *(uint32_t*)(obj + 0x18), bl = ix >> 16;
    if (bl >= 8192 || !cb_names[bl])
        return out;
    uint8_t* e = cb_names[bl] + (ix & 0xFFFF) * 2;
    int l = *(uint16_t*)e >> 6;
    if ((e[0] & 1) || l > 79)
        return out;
    memcpy(out, e + 2, l);
    out[l] = 0;
    return out;
}

static void cb_find_once(void)
{
    if (!cb_names)
        cb_find_names();
}

typedef struct
{
    uint8_t *c, *f;
    uint64_t nm, h, fn;
    int64_t v;
    uint32_t fi;
    DWORD t;
} QkE;

static QkE qk_t[8192];

static uint64_t qk_hash(const char* s, uint64_t h)
{
    h = h * 0x9E3779B97F4A7C15ull ^ 0xCBF29CE484222325ull;
    for (; *s; s++)
    {
        uint8_t c = (uint8_t)*s;
        if (c >= 'A' && c <= 'Z')
            c += 32;
        h = (h ^ c) * 0x100000001B3ull;
    }
    return h ? h : 1;
}

static QkE* qk_at(uint8_t* c, uint64_t h, int* hit)
{
    *hit = 0;
    if (!cb_names || GetCurrentThreadId() != g_main_tid)
        return NULL;
    uint64_t nm = *(uint64_t*)(c + 0x18) ^ (uint64_t)(uintptr_t) * (uint8_t**)(c + 0x20) << 13;
    uint32_t b = (uint32_t)(((uint64_t)(uintptr_t)c ^ h) * 0x9E3779B97F4A7C15ull >> 51) & 8188;
    QkE* o = NULL;
    for (int i = 0; i < 4; i++)
    {
        QkE* e = &qk_t[b + i];
        if (e->c == c && e->h == h && e->nm == nm)
        {
            *hit = 1;
            return e;
        }
        if (!o && !e->c)
            o = e;
    }
    static uint32_t r;
    if (!o)
        o = &qk_t[b + (r++ & 3)];
    memset(o, 0, sizeof *o);
    o->c = c;
    o->h = h;
    o->nm = nm;
    return o;
}

static int64_t qk_val(QkE* e, int64_t v, int none)
{
    if (e)
    {
        e->v = v;
        e->t = none ? GetTickCount() | 1 : 0;
    }
    return v;
}

static int qk_good(QkE* e)
{
    return !e->t || GetTickCount() - e->t < 3000;
}

static int cb_is(uint8_t* obj, const char* cls)
{
    char nm[80];
    uint8_t* c = CB_BAD(obj) ? NULL : *(uint8_t**)(obj + 0x10);
    if (CB_BAD(c))
        return 0;
    int hit;
    QkE* e = qk_at(c, qk_hash(cls, 1), &hit);
    if (hit && qk_good(e))
        return (int)e->v;
    for (int i = 0; !CB_BAD(c) && i < 40; i++, c = *(uint8_t**)(c + 0x40))
        if (!_stricmp(cb_name(c, nm), cls))
            return (int)qk_val(e, 1, 0);
    return (int)qk_val(e, 0, 1);
}

static int cb_prop(uint8_t* obj, const char* name);

static int cb_players(uint8_t* any, uint8_t** out)
{
    uint8_t* w = obj_alive(any) ? actor_world(any) : NULL;
    if (!w || !obj_alive(w))
        return 0;
    uint8_t* gs = *(uint8_t**)(w + 0x120);
    if (!gs || !obj_alive(gs))
        return 0;
    uint8_t** a = *(uint8_t***)(gs + 0x278);
    int n = *(int32_t*)(gs + 0x280), k = 0;
    if ((uintptr_t)a < 0x10000 || n < 1 || n > 16 || IsBadReadPtr(a, (size_t)n * 8))
        return 0;
    for (int i = 0; i < n && k < 8; i++)
        if ((uintptr_t)a[i] > 0x10000 && obj_alive(a[i]))
        {
            uint8_t* p = *(uint8_t**)(a[i] + 0x2C0);
            if (p)
                out[k++] = p;
        }
    return k;
}

static int cb_off(uint8_t* o, const char* name, int* keep)
{
    if (!*keep && o)
    {
        *keep = cb_prop(o, name);
    }
    return *keep;
}

static uint8_t* cb_ptr(uint8_t* o, const char* name, int* keep)
{
    if (!o || !obj_alive(o) || !cb_off(o, name, keep))
        return NULL;
    uint8_t* v = *(uint8_t**)(o + *keep);
    return (uintptr_t)v > 0x10000 && !((uintptr_t)v >> 47) && obj_alive(v) ? v : NULL;
}

static int g_o_ps, g_o_pawn;

static int cb_in(uint8_t** l, int n, void* p)
{
    for (int i = 0; i < n; i++)
        if (l[i] == p)
            return 1;
    return 0;
}

static uint8_t* cb_source(uint8_t** l, int n, uint8_t* inst, uint8_t* causer)
{
    uint8_t* who = NULL;
    who = cb_ptr(inst, "Pawn", &g_o_pawn);
    if (cb_in(l, n, who))
        return who;
    if (cb_in(l, n, causer))
        return causer;
    if (!inst && causer && !IsBadReadPtr(causer + 0xE8, 8) && cb_in(l, n, *(uint8_t**)(causer + 0xE8)))
        return *(uint8_t**)(causer + 0xE8);
    return NULL;
}

static uint8_t* actor_world(uint8_t* a);
static int tg_dead(uint8_t* p);
static int de_pawn_name(uint8_t* pawn, char* nm);
static int obj_alive(uint8_t* o);

static int cb_fallen(uint8_t* p)
{
    for (int i = 0; i < 8; i++)
        if (g_fallen[i].pawn == p && GetTickCount() - g_fallen[i].t < 3000)
            return 1;
    return 0;
}

static void cb_fall(uint8_t* p)
{
    int k = 0;
    DWORD now = GetTickCount();
    for (int i = 0; i < 8; i++)
    {
        if (g_fallen[i].pawn == p)
        {
            k = i;
            break;
        }
        if (now - g_fallen[i].t > now - g_fallen[k].t)
            k = i;
    }
    g_fallen[k].pawn = p;
    g_fallen[k].t = now;
    g_fallen[k].step = 1;
}

static struct
{
    uint8_t *p, *w;
    int32_t id;
    DWORD t;
    int back;
} cb_new[8];

static char cb_why[120];

static int cb_fresh(uint8_t* p)
{
    uint8_t* w = actor_world(p);
    int32_t id = *(int32_t*)(p + 0xC);
    int e = 0;
    DWORD now = GetTickCount();
    for (int i = 0; i < 8; i++)
    {
        if (cb_new[i].p == p && cb_new[i].w == w && cb_new[i].id == id)
            return now - cb_new[i].t < 8000;
        if (!cb_new[i].p || now - cb_new[i].t > now - cb_new[e].t)
            e = i;
    }
    cb_new[e].p = p;
    cb_new[e].w = w;
    cb_new[e].id = id;
    cb_new[e].t = now;
    cb_new[e].back = 0;
    return 1;
}

static int cb_prop(uint8_t* obj, const char* name)
{
    char nm[80];
    uint8_t* c = CB_BAD(obj) ? NULL : *(uint8_t**)(obj + 0x10);
    if (CB_BAD(c))
        return 0;
    int hit;
    QkE* e = qk_at(c, qk_hash(name, 2), &hit);
    if (hit && qk_good(e))
        return (int)e->v;
    for (int i = 0; !CB_BAD(c) && i < 40; i++, c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!_stricmp(cb_name(p + 0x10, nm), name))
                return (int)qk_val(e, *(int32_t*)(p + 0x4C), 0);
    return (int)qk_val(e, 0, 1);
}

static uint8_t* cb_held_by(uint8_t* item)
{
    static int rep, loc;
    if (!rep && !loc)
    {
        rep = cb_prop(item, "RepHeldBy");
        loc = cb_prop(item, "LocalHeldBy");
    }
    uint8_t* h = loc ? *(uint8_t**)(item + loc) : NULL;
    return h ? h : rep ? *(uint8_t**)(item + rep) : NULL;
}

static int cb_which(uint8_t* f)
{
    static uint8_t* seen[4];
    int np = f[0xB4], sz = *(uint16_t*)(f + 0xB6);
    char nm[80];
    for (int i = 0; i < 4; i++)
        if (seen[i] == f)
            return i + 1;
    if (np == 11 && sz == 0xCC && !strcmp(cb_name(f, nm), "ModifyDamageTaken"))
    {
        seen[0] = f;
        return 1;
    }
    if (np == 12 && sz >= 0xC7 && sz <= 0xC8 && !strcmp(cb_name(f, nm), "CanDieFromDamage"))
    {
        seen[1] = f;
        return 2;
    }
    if (np == 8 && sz <= 0x20 && !strcmp(cb_name(f, nm), "Grab"))
    {
        seen[3] = f;
        return 4;
    }
    if (np == 3 && sz <= 8 && !strcmp(cb_name(f, nm), "CanDismemberLimb"))
    {
        seen[2] = f;
        return 3;
    }
    return 0;
}

static void de_event(void* obj, uint8_t* f, void* parms);
static void de_event2(uint8_t* f, void* parms);
static int de_refuse(uint8_t* obj, uint8_t* f, void* parms);
static char g_bag_for[40];
static DWORD g_bag_t;
static int wk_is(uint8_t* o);
static void wk_event(uint8_t* o, uint8_t* f);
static void sc_event(uint8_t* o);
static int tg_flask(uint8_t* o, uint8_t* f, void* parms);
static int vf_skip(uint8_t* o, uint8_t* f);
static int pz_skip(uint8_t* o, uint8_t* f, uint8_t* parms);
static int ab_undying(uint8_t* o, int w, uint8_t* r);
static int rv_tele(uint8_t* o, uint8_t* f, uint8_t* parms);
static int wk_theirs(uint8_t* o, uint8_t* pawn);
static void ge_event(uint8_t* o, uint8_t* f);
static int gr_event(uint8_t* o, uint8_t* f, uint8_t* parms);
static int rv_stay(uint8_t* o, uint8_t* f);
static void ng_begin(uint8_t* o, uint8_t* f);
static uint8_t* volatile g_pe_o, * volatile g_pe_f;
static void lf_see(uint8_t* f);
static int rm_skip(uint8_t* o, uint8_t* f);
#define h_PE2 h_PE
static volatile int g_trial;
static int gs_is(void* p);
static int gs_ask(const char* n);
static int tm_pe(uint8_t* o, uint8_t* f, uint8_t* parms);
static int hn_mine(uint8_t* o, uint8_t* f);
static int sm_live;
static void sm_see(uint8_t* o, uint8_t* f);
static uint8_t* ns_bf;
static void ns_after(uint8_t* a);
static uint8_t* g_pe_flee;
static void pe_stay(uint8_t* m, uint8_t* f, uint8_t* parms);
static int gf_on;
static void gf_pe(uint8_t* o, uint8_t* f);
static uint8_t* gu_pc(void);
static uint8_t* gu_pawn(void);

static int cb_axe(uint8_t* o, uint8_t* f, uint8_t* p)
{
    if (!cb_names)
        cb_find_names();
    int w = cb_which(f);
    if ((w != 1 && w != 2) || !cb_is(o, "BP_TWD_Axeman_C"))
        return 0;
    uint8_t **by = (uint8_t**)(p + 0x10), *was = *by, *l[8],
            *who = w == 1 && g_hosting ? cb_source(l, cb_players(o, l), was, *(uint8_t**)(p + 0x18)) : NULL;
    if (who && who != gu_pawn() && gu_pc())
        *by = gu_pc();
    o_PE(o, f, p);
    *by = was;
    ab_undying(o, w, p + *(uint16_t*)(f + 0xB8));
    return 1;
}

static void h_PE2(void* obj, void* fn, void* parms)
{
    uint8_t* f = (uint8_t*)fn;
    if (gf_on && f && obj && f[0xB4] && f[0xB4] < 3 && GetCurrentThreadId() == g_main_tid)
        gf_pe((uint8_t*)obj, f);
    if (sm_live && f && obj && GetCurrentThreadId() == g_main_tid)
        sm_see((uint8_t*)obj, f);
    if (g_client && f && f == ns_bf && obj && GetCurrentThreadId() == g_main_tid)
    {
        ns_after((uint8_t*)obj);
        o_PE(obj, fn, parms);
        ns_after((uint8_t*)obj);
        return;
    }
    if (g_pe_flee && f == g_pe_flee && obj && parms && !g_client && GetCurrentThreadId() == g_main_tid)
    {
        o_PE(obj, fn, parms);
        pe_stay((uint8_t*)obj, f, (uint8_t*)parms);
        return;
    }
    if (g_client && f && obj && f[0xB4] == 0 && GetCurrentThreadId() == g_main_tid && hn_mine((uint8_t*)obj, f))
        return;
    if (!g_client && f && obj && parms && (f[0xB4] == 11 || f[0xB4] == 12) && GetCurrentThreadId() == g_main_tid &&
        cb_axe((uint8_t*)obj, f, (uint8_t*)parms))
        return;
    if (g_trial && f && obj && parms && GetCurrentThreadId() == g_main_tid && tm_pe((uint8_t*)obj, f, (uint8_t*)parms))
        return;
    if (!g_hosting && !g_client)
    {
        if (obj && f && GetCurrentThreadId() == g_main_tid)
            sc_event((uint8_t*)obj);
        o_PE(obj, fn, parms);
        if (g_trial && f && parms && f[0xB4] == 2)
            de_event2(f, parms);
        return;
    }
    if (GetCurrentThreadId() == g_main_tid)
    {
        g_pe_o = (uint8_t*)obj;
        g_pe_f = f;
    }
    sc_event((uint8_t*)obj);
    if (f && f[0xB4] == 5 && GetCurrentThreadId() == g_main_tid)
        lf_see(f);
    if (f && f[0xB4] == 0 && obj)
        ng_begin((uint8_t*)obj, f);
    if (f && tg_flask((uint8_t*)obj, f, parms))
        return;
    if (f && vf_skip((uint8_t*)obj, f))
        return;
    if (f && obj && rm_skip((uint8_t*)obj, f))
        return;
    if (f && parms && rv_stay((uint8_t*)obj, f))
        return;
    if (f && parms && pz_skip((uint8_t*)obj, f, (uint8_t*)parms))
        return;
    if (f && parms && rv_tele((uint8_t*)obj, f, (uint8_t*)parms))
        return;
    if (f && f[0xB4] == 0 && obj)
        ge_event((uint8_t*)obj, f);
    if (f && parms && f[0xB4] == 2 && gr_event((uint8_t*)obj, f, (uint8_t*)parms))
        return;
    if (f && wk_is((uint8_t*)obj))
        wk_event((uint8_t*)obj, f);
    if (!f || (f[0xB4] > 1 && !parms) || (f[0xB4] > 1 && f[0xB4] != 11 && f[0xB4] != 12 && f[0xB4] != 2 && f[0xB4] != 3 && f[0xB4] != 8))
    {
        o_PE(obj, fn, parms);
        return;
    }
    if (!cb_names)
        cb_find_names();
    if (f[0xB4] <= 1)
    {
        de_event(obj, f, parms);
        return;
    }
    if (f[0xB4] == 2)
    {
        if (de_refuse((uint8_t*)obj, f, parms))
            return;
        o_PE(obj, fn, parms);
        de_event2(f, parms);
        return;
    }
    int w = cb_which(f);
    if (w == 4)
    {
        uint8_t* l[8];
        int n = cb_players((uint8_t*)obj, l);
        uint8_t* who = *(uint8_t**)parms;
        uint8_t* has = cb_held_by((uint8_t*)obj);
        if (gs_is(who))
        {
            ((uint8_t*)parms)[*(uint16_t*)(f + 0xB8)] = 0;
            return;
        }
        if (cb_in(l, n, who) && wk_theirs((uint8_t*)obj, who))
        {
            ((uint8_t*)parms)[*(uint16_t*)(f + 0xB8)] = 0;
            return;
        }
        if (cb_in(l, n, who) && has != who && cb_in(l, n, has))
        {
            ((uint8_t*)parms)[*(uint16_t*)(f + 0xB8)] = 0;
            return;
        }
    }
    o_PE(obj, fn, parms);
    if (!w || w == 4)
        return;
    uint8_t* l[8];
    int n = cb_players((uint8_t*)obj, l);
    if (!cb_in(l, n, obj))
        return;
    uint8_t* p = (uint8_t*)parms;
    uint8_t* r = p + *(uint16_t*)(f + 0xB8);
    if (w == 3)
    {
        r[0] = 0;
        return;
    }
    if (!g_hosting)
        return;
    uint8_t* inst = *(uint8_t**)(p + 0x10);
    uint8_t* causer = *(uint8_t**)(p + 0x18);
    if (w == 1)
    {
        float* res = (float*)r;
        const char* why = "";
        uint8_t* who = cb_source(l, n, inst, causer);
        int melee = causer && !p[0x20] && cb_is(causer, "TWDWeaponActor") && !cb_is(causer, "TWDWeaponGun");
        if (gs_is(obj))
        {
            *res = 0;
            why = " (ghost)";
        }
        else if (cb_fresh((uint8_t*)obj))
        {
            *res = 0;
            why = " (just arrived)";
        }
        else if (cb_fallen(obj))
        {
            *res = 0;
            why = " (already down)";
        }
        else if (who == obj && melee)
        {
            *res = 0;
            why = " (own melee weapon)";
        }
        else if (who && who != obj && (g_hub_map || g_slot < 1 || g_slot > 3 || !g_ss[g_slot].ff))
        {
            *res = 0;
            why = g_hub_map ? " (blocked, resting place)" : " (blocked, friendly fire is off)";
        }
        if (*res > 0)
        {
            char c1[80], c2[80];
            snprintf(cb_why, 120, "%s, %s",
                     causer       ? cb_name(*(uint8_t**)(causer + 0x10), c1)
                     : who == obj ? "themselves"
                                  : "the world",
                     *(uint8_t**)(p + 8) ? cb_name(*(uint8_t**)(p + 8), c2) : "-");
        }
        static DWORD t;
        if (GetTickCount() - t > 250)
        {
            t = GetTickCount();
            char a[80], b[80];
        }
    }
    else
    {
        if (cb_fresh((uint8_t*)obj) || gs_is(obj))
            r[0] = 0;
        if (r[0])
        {
            cb_fall(obj);
            char w9[40] = "A player";
            de_pawn_name((uint8_t*)obj, w9);
            plog("%s died. The last damage came from %s", w9, cb_why[0] ? cb_why : "the world");
            cb_why[0] = 0;
        }
    }
}

static void cb_arrive(int settled)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 200 || !cb_names || g_solo)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    for (int i = 0; i < n; i++)
    {
        if (!l[i] || !obj_alive(l[i]))
            continue;
        cb_fresh(l[i]);
        int e = -1;
        for (int j = 0; j < 8; j++)
            if (cb_new[j].p == l[i] && cb_new[j].id == *(int32_t*)(l[i] + 0xC))
                e = j;
        if (e < 0 || cb_new[e].back > 2)
            continue;
        int down = tg_dead(l[i]);
        if (!down)
        {
            if (cb_new[e].back == 1 && now - cb_new[e].t > 30000)
                cb_new[e].back = 3;
            continue;
        }
        if (!cb_new[e].back)
        {
            if (now - cb_new[e].t > 12000)
            {
                cb_new[e].back = 3;
                continue;
            }
            cb_new[e].back = 1;
            char w[40] = "A player";
            de_pawn_name(l[i], w);
            plog("%s was already dead when they arrived, bringing them back", w);
        }
        static DWORD asked;
        if (!settled || now - asked < 3000)
            continue;
        asked = now;
        char w[40];
        if (!de_pawn_name(l[i], w))
            continue;
        cb_new[e].back++;
        EnterCriticalSection(&g_lb_cs);
        for (int j = 0; j < 8; j++)
            if (!g_revive[j][0])
            {
                snprintf(g_revive[j], 28, "%.27s", w);
                break;
            }
        LeaveCriticalSection(&g_lb_cs);
    }
}

static void hook_combat(void)
{
    static const uint8_t o[15] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20};
    hook_fn("PlayerDamage", 0x3CE1900, o, sizeof o, (void*)h_PE, (void**)&o_PE);
}

static void cb_tick(uint8_t* world, int settled)
{
    if (!g_hosting || !world)
        return;
    cb_arrive(settled);
    static uint8_t* lw;
    static DWORD ck;
    static int marked;
    DWORD now = GetTickCount();
    if (lw != world)
    {
        lw = world;
        marked = 0;
        ck = g_ckpt_t;
        memset(g_fallen, 0, sizeof g_fallen);
    }
    if (!settled)
        return;
    for (int i = 0; i < 8; i++)
        if (g_fallen[i].step && now - g_fallen[i].t > 700)
            g_fallen[i].step = 0;
    {
        char nm[28] = "";
        EnterCriticalSection(&g_lb_cs);
        for (int i = 0; i < 8; i++)
            if (g_revive[i][0])
            {
                snprintf(nm, 28, "%s", g_revive[i]);
                g_revive[i][0] = 0;
                break;
            }
        LeaveCriticalSection(&g_lb_cs);
        if (nm[0] && g_trial && !gs_ask(nm))
            return;
        if (nm[0])
        {
            wchar_t w[80];
            _snwprintf(w, 80, L"go|%hs", nm);
            w[79] = 0;
            snprintf(g_bag_for, 40, "%s", nm);
            g_bag_t = GetTickCount();
            bp_set_on(world, L"BP_MPRules_C", L"Shot", w);
            return;
        }
    }
    int me_down = 0;
    for (int i = 0; i < 8; i++)
        if (g_fallen[i].step)
            me_down = 1;
    if (!marked || (!me_down && ck != g_ckpt_t))
    {
        marked = 1;
        ck = g_ckpt_t;
        bp_set_on(world, L"BP_MPRules_C", L"Shot", L"mark|");
    }
}

static void cb_down(int on)
{
    g_dead_me = on;
    plog(on ? "You died" : "You are alive again");
}
