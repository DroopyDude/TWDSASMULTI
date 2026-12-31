// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define LZ_MAX 96

typedef struct
{
    uint8_t *o, *w;
    int mask;
    DWORD t;
} LzOne;

typedef struct
{
    uint8_t *a, *w;
    uint32_t id;
    int r, mine, got, loose;
    float p[3][8];
    DWORD born, t, still;
    DyOne d;
} LzLoose;

static LzOne lz_c[LZ_MAX];
static LzLoose lz_l[24];
static int lz_in;

static uint8_t* lz_weak(uint8_t* p)
{
    int ix = *(int32_t*)p, sn = *(int32_t*)(p + 4), num = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    if (ix <= 0 || ix >= num || !sn)
        return NULL;
    uint8_t* k = ch[ix >> 16];
    uint8_t* o = k ? *(uint8_t**)(k + (size_t)(ix & 0xFFFF) * 0x18) : NULL;
    return o && *(int32_t*)(k + (size_t)(ix & 0xFFFF) * 0x18 + 0x10) == sn && obj_alive(o) ? o : NULL;
}

static uint8_t* ni_map(uint8_t* w)
{
    static uint8_t *dw, *map, *last;
    static DWORD t;
    DWORD now = GetTickCount();
    uint8_t* d = w ? de_member(w, "NetDriver") : NULL;
    if (!d || !obj_alive(d))
        return NULL;
    if (d == last && w == dw && map)
        return map;
    if (d == last && now - t < 2000)
        return NULL;
    last = d;
    dw = w;
    t = now;
    map = NULL;
    uint8_t* me = gu_pawn();
    if (!me)
        return NULL;
    int ix = *(int32_t*)(me + 0xC);
    for (int i = 0x28; i < 0xA00 && !map; i += 8)
    {
        uint8_t* p = *(uint8_t**)(d + i);
        if (CB_BAD(p) || IsBadReadPtr(p, 0x140))
            continue;
        for (int j = 0x50; j < 0x60 && !map; j += 8)
        {
            uint8_t* e = *(uint8_t**)(p + j);
            int n = *(int32_t*)(p + j + 8), x = *(int32_t*)(p + j + 12);
            if (CB_BAD(e) || n < 8 || n > x || x > 200000 || IsBadReadPtr(e, (size_t)n * 20))
                continue;
            for (int k = 0; k < n; k++)
                if (*(int32_t*)(e + k * 20) == ix && lz_weak(e + k * 20) == me && *(uint32_t*)(e + k * 20 + 8) - 1 < 0xFFFFFF)
                {
                    map = p + j;
                    break;
                }
        }
    }
    return map;
}

static uint32_t ni_of(uint8_t* o)
{
    uint8_t* m = ni_map(actor_world(o));
    if (!m)
        return 0;
    uint8_t* e = *(uint8_t**)m;
    int n = *(int32_t*)(m + 8), ix = *(int32_t*)(o + 0xC);
    if (!e || n < 1)
        return 0;
    for (int i = 0; i < n; i++, e += 20)
        if (*(int32_t*)e == ix && *(uint32_t*)(e + 8))
        {
            uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
            uint8_t* k = ch[ix >> 16];
            if (k && *(uint8_t**)(k + (size_t)(ix & 0xFFFF) * 0x18) == o &&
                *(int32_t*)(k + (size_t)(ix & 0xFFFF) * 0x18 + 0x10) == *(int32_t*)(e + 4))
                return *(uint32_t*)(e + 8);
        }
    return 0;
}

static uint8_t* ni_get(uint8_t* w, uint32_t id)
{
    uint8_t* m = id ? ni_map(w) : NULL;
    if (!m)
        return NULL;
    uint8_t* e = *(uint8_t**)m;
    int n = *(int32_t*)(m + 8), num = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    for (int i = 0; i < n; i++, e += 20)
        if (*(uint32_t*)(e + 8) == id)
        {
            int ix = *(int32_t*)e;
            if (ix <= 0 || ix >= num)
                continue;
            uint8_t* k = ch[ix >> 16];
            uint8_t* o = k ? *(uint8_t**)(k + (size_t)(ix & 0xFFFF) * 0x18) : NULL;
            if (o && *(int32_t*)(k + (size_t)(ix & 0xFFFF) * 0x18 + 0x10) == *(int32_t*)(e + 4) && obj_alive(o) && actor_world(o) == w)
                return o;
        }
    return NULL;
}

static int lz_at;
static int lz_sz;

static uint8_t* lz_map(uint8_t* o)
{
    if (!lz_at)
    {
        lz_at = cb_prop(o, "DismemberedLimbs");
        if (!lz_at)
            lz_at = -1;
    }
    return lz_at > 0 ? o + lz_at : NULL;
}

static uint8_t* lz_get(uint8_t* o, int r)
{
    uint8_t* m = lz_map(o);
    if (!m)
        return NULL;
    uint8_t* e = *(uint8_t**)m;
    int n = *(int32_t*)(m + 8);
    if (!e || n < 1 || n > 16)
        return NULL;
    if (!lz_sz)
    {
        if (IsBadReadPtr(e, 0x60))
            return NULL;
        lz_sz = 0x54;
    }
    for (int i = 0; i < n; i++)
        if (e[i * lz_sz] == r && e[i * lz_sz + 4] == r)
            return e + i * lz_sz + 4;
    return NULL;
}

static const char* lz_name(uint8_t* e, char* s)
{
    _Alignas(8) uint8_t q[0x20] = {0};
    memcpy(q + 0x18, e, 8);
    return cb_name(q, s);
}

static int lz_mask(uint8_t* o)
{
    uint8_t* m = lz_map(o);
    if (!m || *(int32_t*)(m + 8) < 1)
        return 0;
    int k = 0;
    for (int r = 1; r < 7; r++)
        if (lz_get(o, r))
            k |= 1 << r;
    return k;
}

static LzOne* lz_slot(uint8_t* o, uint8_t* w, int make)
{
    int f = -1;
    for (int i = 0; i < LZ_MAX; i++)
    {
        if (lz_c[i].o == o && lz_c[i].w == w)
            return &lz_c[i];
        if (f < 0 && (!lz_c[i].o || lz_c[i].w != w || !obj_alive(lz_c[i].o)))
            f = i;
    }
    if (!make || f < 0)
        return NULL;
    memset(&lz_c[f], 0, sizeof lz_c[f]);
    lz_c[f].o = o;
    lz_c[f].w = w;
    return &lz_c[f];
}

static void lz_hold(uint8_t* o, int r, uint32_t id, int mine)
{
    uint8_t* e = lz_get(o, r);
    uint8_t* a = e ? lz_weak(e + 0x3C) : NULL;
    if (!a)
        return;
    int f = 0;
    for (int i = 0; i < 24; i++)
    {
        if (lz_l[i].a == a)
        {
            if (lz_l[i].id == id && lz_l[i].r == r)
                return;
            uint8_t* m = de_member(a, "SkeletalMeshComponent");
            if (m && lz_l[i].d.loose)
                dy_loose(m, &lz_l[i].d, 0);
            f = i;
            break;
        }
        if (!lz_l[i].a || !obj_alive(lz_l[i].a) || lz_l[i].w != actor_world(o))
        {
            f = i;
            break;
        }
        if (lz_l[i].born - lz_l[f].born > 0x80000000u)
            f = i;
    }
    LzLoose* l = &lz_l[f];
    memset(l, 0, sizeof *l);
    l->a = a;
    l->w = actor_world(o);
    l->id = id;
    l->r = r;
    l->mine = mine;
    l->born = l->t = GetTickCount();
}

static int lz_cut(uint8_t* o, int r, const char* bone, const float* v)
{
    uint8_t* f = de_method(o, "DismemberLimb");
    if (!f)
        return 0;
    _Alignas(16) uint8_t q[512] = {0};
    uint64_t b = gu_name(bone);
    q[ob_at(f, "Region")] = (uint8_t)r;
    memcpy(q + ob_at(f, "WoundBoneName"), &b, 8);
    memcpy(q + ob_at(f, "WoundCenter"), v, 12);
    memcpy(q + ob_at(f, "WoundForward"), v + 3, 12);
    memcpy(q + ob_at(f, "WoundUp"), v + 6, 12);
    q[ob_at(f, "bDropLimb")] = 1;
    float d[3] = {0, 0, .2f};
    memcpy(q + ob_at(f, "ActorSpaceImpulseDirection"), d, 12);
    lz_in = 1;
    o_PE(o, f, q);
    lz_in = 0;
    return q[*(uint16_t*)(f + 0xB8)] & 1;
}

static void lz_say(uint8_t* o, int r)
{
    uint8_t* e = lz_get(o, r);
    if (!e)
        return;
    uint32_t id = ni_of(o);
    char bn[80], c[80], s[500];
    HiTf t;
    if (!hi_tf(o, "GetTransform", &t))
        return;
    cb_name(*(uint8_t**)(o + 0x10), c);
    lz_name(e + 4, bn);
    float* v = (float*)(e + 0xC);
    snprintf(s, 500, "V|q|c|%u|%d|%s|%.0f|%.0f|%.0f|%s|%.2f|%.2f|%.2f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f", id, r, c, t.p[0], t.p[1], t.p[2], bn,
             v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8]);
    tk_post(s);
    lz_hold(o, r, id, 1);
}

static uint8_t* lz_find(uint8_t* w, const char* cls, const float* p)
{
    uint8_t* b = NULL;
    float bd = 260;
    char c[80];
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < g_skn[k ? SK_NPC : SK_WALKER]; i++)
        {
            uint8_t* o = g_sk[k ? SK_NPC : SK_WALKER][i];
            float* z = obj_alive(o) && actor_world(o) == w ? wa_loc(o) : NULL;
            float d = z ? hn_gap(z, p) : 1e9f;
            if (d < bd && !strcmp(cb_name(*(uint8_t**)(o + 0x10), c), cls))
            {
                bd = d;
                b = o;
            }
        }
    return b;
}

static void lz_pass(char** f, int n)
{
    char s[800];
    int k = 0;
    for (int i = 0; i < n && k < 780; i++)
        k += snprintf(s + k, 800 - k, "%s%s", i ? "|" : "", f[i]);
    tk_post(s);
}

static void lz_hear(char** f, int n)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    if (n >= 19 && f[2][0] == 'c')
    {
        uint32_t id = (uint32_t)strtoul(f[3], NULL, 10);
        int r = atoi(f[4]);
        if (r < 1 || r > 6)
            return;
        float p[3], v[9];
        for (int i = 0; i < 3; i++)
            p[i] = (float)atof(f[6 + i]);
        for (int i = 0; i < 9; i++)
        {
            v[i] = (float)atof(f[10 + i]);
            if (!(fabsf(v[i]) < 5000))
                return;
        }
        uint8_t* o = ni_get(w, id);
        if (o && strcmp(cb_name(*(uint8_t**)(o + 0x10), (char[80]){0}), f[5]))
            o = NULL;
        if (!o)
            o = lz_find(w, f[5], p);
        if (!o || cb_is(o, "TWDPlayerCharacter") || strlen(f[9]) > 60)
            return;
        if (g_hosting)
            lz_pass(f, n);
        LzOne* k = lz_slot(o, w, 1);
        int had = lz_mask(o) >> r & 1, ok = 0;
        if (!had)
        {
            if (k)
                k->mask |= 1 << r;
            ok = lz_cut(o, r, f[9], v);
            lz_hold(o, r, id, 0);
        }
        return;
    }
    if (n >= 6 && f[2][0] == 'p')
    {
        if (g_hosting)
            lz_pass(f, 6);
        uint32_t id = (uint32_t)strtoul(f[3], NULL, 10);
        int r = atoi(f[4]);
        float v[21] = {0};
        int k = 0;
        for (char* s = f[5]; s && k < 21; k++)
        {
            v[k] = (float)atof(s);
            if (!(fabsf(v[k]) < 1e7f))
                return;
            s = strchr(s, ',');
            if (s)
                s++;
        }
        if (k < 21)
            return;
        for (int i = 0; i < 24; i++)
            if (lz_l[i].a && !lz_l[i].mine && lz_l[i].id == id && lz_l[i].r == r && obj_alive(lz_l[i].a))
            {
                for (int b = 0; b < 3; b++)
                {
                    memcpy(lz_l[i].p[b], v + b * 7, 12);
                    memcpy(lz_l[i].p[b] + 4, v + b * 7 + 3, 16);
                }
                lz_l[i].got = 1;
            }
    }
}

static const char* const lz_bn[7][3] = {{"", "", ""},
                                        {"thigh_r", "calf_r", "foot_r"},
                                        {"thigh_l", "calf_l", "foot_l"},
                                        {"upperarm_r", "lowerarm_r", "hand_r"},
                                        {"upperarm_l", "lowerarm_l", "hand_l"},
                                        {"pelvis", "spine_02", "spine_03"},
                                        {"neck_01", "head", "head"}};

static void lz_loose(uint8_t* w, DWORD now)
{
    for (int i = 0; i < 24; i++)
    {
        LzLoose* l = &lz_l[i];
        if (!l->a)
            continue;
        if (!obj_alive(l->a) || l->w != w || l->r < 1 || l->r > 6)
        {
            memset(l, 0, sizeof *l);
            continue;
        }
        uint8_t* m = de_member(l->a, "SkeletalMeshComponent");
        if (!m || !obj_alive(m))
            continue;
        uint8_t* h = cb_held_by(l->a);
        static uint64_t id[7][3];
        if (!id[l->r][2])
            for (int b = 0; b < 3; b++)
                id[l->r][b] = gu_name(lz_bn[l->r][b]);
        {
            static DWORD lt[24];
            static int pl;
            if (now - lt[i] > 1000 && now - l->born < 25000 && pl++ < 40)
            {
                lt[i] = now;
                ObT x;
                uint8_t v[32] = {0};
                char hn[80] = "-";
                if (h)
                    cb_name(h, hn);
                if (ob_sock_w(m, id[l->r][1], &x))
                {
                    de_call(m, "GetPhysicsLinearVelocity", v);
                }
            }
        }
        if (h == gu_pawn() && !l->mine)
        {
            l->mine = 1;
            if (l->d.loose)
                dy_loose(m, &l->d, 0);
        }
        if (l->mine)
        {
            if (h && h != gu_pawn())
            {
                l->mine = 0;
                l->got = 0;
                continue;
            }
            if (now - l->t < 90 || fo_flag(m, "IsAnySimulatingPhysics") != 1)
                continue;
            l->t = now;
            char s[400];
            int mv = 0, k = snprintf(s, 400, "V|q|p|%u|%d|", l->id, l->r);
            for (int b = 0; b < 3; b++)
            {
                ObT x;
                if (!ob_sock_w(m, id[l->r][b], &x))
                    continue;
                if (hn_gap(x.t, l->p[b]) > .8f)
                    mv = 1;
                memcpy(l->p[b], x.t, 12);
                memcpy(l->p[b] + 4, x.q, 16);
                k += snprintf(s + k, 400 - k, "%s%.1f,%.1f,%.1f,%.4f,%.4f,%.4f,%.4f", b ? "," : "", x.t[0], x.t[1], x.t[2], x.q[0], x.q[1],
                              x.q[2], x.q[3]);
            }
            if (mv)
                l->still = now;
            if (mv || (l->still && now - l->still < 700))
                tk_post(s);
            continue;
        }
        if (!l->got || h)
        {
            if (l->d.loose)
                dy_loose(m, &l->d, 0);
            continue;
        }
        float g = 0;
        for (int b = 0; b < 3; b++)
        {
            ObT x;
            if (ob_sock_w(m, id[l->r][b], &x) && hn_gap(x.t, l->p[b]) > g)
                g = hn_gap(x.t, l->p[b]);
        }
        if (l->still)
        {
            if (g < 4)
                continue;
            l->still = 0;
        }
        if (g < 1.3f)
        {
            l->still = now | 1;
            dy_rest(m);
            continue;
        }
        if (!l->d.loose)
            dy_loose(m, &l->d, 1);
        for (int b = 0; b < 3; b++)
            dy_drive(m, id[l->r][b], l->p[b], l->p[b] + 4, g > 350 ? 1e6f : 1600);
    }
}

static void lz_tick(void)
{
    static DWORD t;
    static int part;
    DWORD now = GetTickCount();
    if (!cb_names || g_solo || !(g_hosting || g_client))
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    lz_loose(w, now);
    if (now - t < 40)
        return;
    t = now;
    part = !part;
    for (int i = 0; i < g_skn[part ? SK_NPC : SK_WALKER]; i++)
    {
        uint8_t* o = g_sk[part ? SK_NPC : SK_WALKER][i];
        if (!obj_alive(o) || actor_world(o) != w || cb_is(o, "TWDPlayerCharacter"))
            continue;
        uint8_t* mp = lz_map(o);
        if (!mp)
            return;
        int n = *(int32_t*)(mp + 8);
        LzOne* k = n > 0 ? lz_slot(o, w, 1) : lz_slot(o, w, 0);
        if (!k)
            continue;
        int m = lz_mask(o), nw = m & ~k->mask;
        k->mask = m;
        for (int r = 1; nw && r < 7; r++)
            if (nw >> r & 1)
                lz_say(o, r);
    }
}
