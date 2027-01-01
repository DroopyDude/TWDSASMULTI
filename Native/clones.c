// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t* tb_cdo(uint8_t* c);
static uint8_t* tr_spawn(uint8_t* cls, const float* t, int local);
static void (*tr_pre)(uint8_t*);

static struct
{
    uint8_t *o, *w, *c[24];
    int n;
    DWORD t;
} cl_v[8];

static int cl_it, cl_cl, cl_sz, cl_ic, cl_bad;

static uint8_t* cl_list(uint8_t* o, int* n)
{
    uint8_t* l = o ? *(uint8_t**)(o + 0x20) : NULL;
    uint8_t* d = l ? *(uint8_t**)(l + 0x98) : NULL;
    *n = l ? *(int32_t*)(l + 0xA0) : 0;
    return d && *n > 0 && *n < 200000 ? d : NULL;
}

static void cl_gone(uint8_t* a)
{
    if (!a || !obj_alive(a))
        return;
    uint8_t p[16] = {0};
    de_call(a, "K2_DestroyActor", p);
}

static void cl_calm(uint8_t* a)
{
    uint8_t p[16] = {0};
    de_call(a, "SetActorEnableCollision", p);
    uint8_t* r = *(uint8_t**)(a + 0x138);
    if (r && obj_alive(r) && cb_is(r, "PrimitiveComponent"))
    {
        memset(p, 0, 16);
        de_call(r, "SetSimulatePhysics", p);
    }
    static SmA l;
    int n = sm_kids(a, &l), k = 0;
    uint8_t* d[24];
    for (int i = 0; i < n && k < 24; i++)
        if (l.d[i] && obj_alive(l.d[i]) && cb_is(l.d[i], "SDIHeldActor"))
            d[k++] = l.d[i];
    for (int i = 0; i < k; i++)
        cl_gone(d[i]);
}

static int cl_patch(uint8_t* o)
{
    uint8_t* f = de_method(o, "RebuildClones");
    uint8_t* s = f ? *(uint8_t**)(f + 0x60) : NULL;
    int n = f ? *(int32_t*)(f + 0x68) : 0;
    static const uint8_t was[5] = {0x4C, 0xD1, 0x07, 0x00, 0x00}, go[3] = {0x04, 0x0B, 0x53};
    if (!s || n < 2000 || n > 2010)
    {
        return 0;
    }
    if (!memcmp(s, go, 3))
        return 1;
    if (memcmp(s, was, 5))
    {
        return 0;
    }
    memcpy(s, go, 3);
    return 1;
}

static int cl_huge(uint8_t* a, float* s)
{
    if (cb_is(a, "SDIInventoryActor"))
        return 0;
    _Alignas(16) uint8_t p[64] = {0};
    de_call(a, "GetActorBounds", p);
    *s = 0;
    for (int i = 4; i < 7; i++)
    {
        float v = ((float*)p)[i];
        if (v > *s)
            *s = v;
    }
    return *s > 130;
}

static int cl_bag(uint8_t* c)
{
    uint8_t* d = c && obj_alive(c) ? tb_cdo(c) : NULL;
    return d && cb_is(d, "TWDBackpack");
}

static int cl_kin(uint8_t* a, uint8_t* k)
{
    static uint8_t* sc;
    uint8_t* c = *(uint8_t**)(a + 0x10);
    if (c == k)
        return 1;
    if (!cl_bag(k))
        return 0;
    if (!sc || !obj_alive(sc))
        sc = de_object("StaticMeshActor");
    return c == sc;
}

static uint8_t* cl_sack(uint8_t* c)
{
    uint8_t *b = de_member(tb_cdo(c), "BackpackMeshComponent"), *m = b ? de_member(b, "StaticMesh") : NULL,
            *sc = de_object("StaticMeshActor");
    if (!m || !obj_alive(m) || !sc)
        return NULL;
    void (*pre)(uint8_t*) = tr_pre;
    tr_pre = NULL;
    float t[9] = {0, 0, 0, 0, 0, 0, 1, 1, 1};
    uint8_t* a = tr_spawn(sc, t, 1);
    tr_pre = pre;
    uint8_t* k = a ? de_member(a, "StaticMeshComponent") : NULL;
    if (!k)
    {
        cl_gone(a);
        return NULL;
    }
    uint8_t q[32] = {0};
    q[0] = 2;
    de_call(k, "SetMobility", q);
    memset(q, 0, 32);
    memcpy(q, &m, 8);
    de_call(k, "SetStaticMesh", q);
    cl_calm(a);
    return a;
}

static uint8_t* cl_new(uint8_t* c)
{
    char mb[80];
    if (c && obj_alive(c) && !strncmp(cb_name(c, mb), "BP_Map", 6))
    {
        return NULL;
    }
    if (cl_bag(c))
        return cl_sack(c);
    uint8_t* d = c && obj_alive(c) ? tb_cdo(c) : NULL;
    if (!d || cb_is(d, "Pawn") || !cb_is(d, "Actor"))
        return NULL;
    int n0 = 0, n1 = 0;
    cl_list(gu_pawn(), &n0);
    void (*pre)(uint8_t*) = tr_pre;
    tr_pre = NULL;
    float t[9] = {0, 0, 0, 0, 0, 0, 1, 1, 1};
    uint8_t* lv = *(uint8_t**)(actor_world(gu_pawn()) + 0x30);
    if (lv)
        n0 = *(int32_t*)(lv + 0xA0);
    uint8_t* a = tr_spawn(c, t, 1);
    tr_pre = pre;
    if (!a)
        return NULL;
    uint8_t** l = (uint8_t**)cl_list(a, &n1);
    int x = 0, at = -1;
    uint8_t* own = *(uint8_t**)(a + 0x20);
    if (l && own == lv)
    {
        uint8_t* k[32];
        int m = 0;
        for (int i = n0; i < n1; i++)
        {
            if (l[i] == a)
            {
                at = i;
                continue;
            }
            if (l[i] && m < 32 && obj_alive(l[i]) && cb_is(l[i], "Actor"))
                k[m++] = l[i];
        }
        if (at == n0)
            for (int i = 0; i < m; i++)
                if (cb_is(k[i], "SDIHeldActor"))
                {
                    cl_gone(k[i]);
                    x++;
                }
    }
    float hs = 0;
    if (cl_huge(a, &hs))
    {
        static int hd;
        if (hd++ < 20)
            cb_name(c, mb);
        cl_gone(a);
        return NULL;
    }
    cl_calm(a);
    static int said;
    char b[80];
    if (said++ < 40)
        cb_name(c, b);
    return a;
}

static int cl_is(uint8_t* o)
{
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < cl_v[i].n; j++)
            if (cl_v[i].c[j] == o)
                return 1;
    return 0;
}

static void cl_drop(int i)
{
    for (int j = 0; j < cl_v[i].n; j++)
        cl_gone(cl_v[i].c[j]);
    memset(&cl_v[i], 0, sizeof cl_v[i]);
}

static void cl_one(uint8_t* o, uint8_t* me)
{
    if (cl_bad)
        return;
    if (!cl_cl)
    {
        cl_it = cb_prop(o, "Items");
        cl_cl = cb_prop(o, "Clones");
        uint8_t* f = de_method(o, "ServerSetItems");
        uint8_t* p = f ? *(uint8_t**)(f + 0x50) : NULL;
        uint8_t* in = p ? *(uint8_t**)(p + 0x78) : NULL;
        uint8_t* st = in ? *(uint8_t**)(in + 0x78) : NULL;
        char a[80];
        if (st)
            for (uint8_t* q = *(uint8_t**)(st + 0x50); !CB_BAD(q); q = *(uint8_t**)(q + 0x20))
            {
                cb_name(q + 0x10, a);
                if (!strncmp(a, "ItemClass", 9))
                    cl_ic = *(int32_t*)(q + 0x4C) + 1;
                int e = *(int32_t*)(q + 0x4C) + *(int32_t*)(q + 0x3C);
                if (((e + 15) & ~15) > cl_sz)
                    cl_sz = (e + 15) & ~15;
            }
        if (!cl_it || !cl_cl || !cl_ic || cl_sz < 0x50 || cl_sz > 0x80 || !cl_patch(o))
        {
            cl_bad = 1;
            return;
        }
    }
    int s = -1;
    for (int i = 0; i < 8; i++)
        if (cl_v[i].o == o)
            s = i;
    for (int i = 0; i < 8 && s < 0; i++)
        if (!cl_v[i].o)
        {
            s = i;
            memset(&cl_v[i], 0, sizeof cl_v[i]);
            cl_v[i].o = o;
            cl_v[i].w = actor_world(o);
        }
    if (s < 0)
        return;
    uint8_t* d = *(uint8_t**)(o + cl_it);
    int n = *(int32_t*)(o + cl_it + 8);
    uint8_t** c = *(uint8_t***)(o + cl_cl);
    int m = *(int32_t*)(o + cl_cl + 8), mx = *(int32_t*)(o + cl_cl + 12);
    if (n < 0 || n > 200 || m < 0 || m > 200)
        return;
    if (n > 24)
        n = 24;
    DWORD now = GetTickCount();
    uint8_t* keep[24] = {0};
    int same = m == n;
    for (int i = 0; i < n; i++)
    {
        uint8_t* k = *(uint8_t**)(d + (size_t)i * cl_sz + cl_ic - 1);
        for (int j = 0; j < cl_v[s].n; j++)
        {
            uint8_t* a = cl_v[s].c[j];
            if (!a || !obj_alive(a) || !cl_kin(a, k))
                continue;
            if (j != i)
                same = 0;
            keep[i] = a;
            cl_v[s].c[j] = NULL;
            break;
        }
        if (!keep[i] && k && !(cl_v[s].t && now - cl_v[s].t < 60000 && i < m && !c[i]))
            same = 0;
    }
    if (same)
    {
        memcpy(cl_v[s].c, keep, sizeof keep);
        cl_v[s].n = n;
        static DWORD t;
        if (now - t > 500)
        {
            t = now;
            for (int i = 0; i < n; i++)
                if (keep[i])
                    cl_calm(keep[i]);
        }
        return;
    }
    for (int j = 0; j < cl_v[s].n; j++)
        cl_gone(cl_v[s].c[j]);
    for (int i = 0; i < m; i++)
    {
        int k = 0;
        for (int j = 0; j < n; j++)
            if (c[i] == keep[j])
                k = 1;
        if (!k)
            cl_gone(c[i]);
    }
    if (n > mx)
    {
        uint8_t* q = sm_mem((uint8_t*)c, (size_t)24 * 8);
        if (!q)
            return;
        c = (uint8_t**)q;
        *(uint8_t***)(o + cl_cl) = c;
        *(int32_t*)(o + cl_cl + 12) = 24;
    }
    *(int32_t*)(o + cl_cl + 8) = 0;
    for (int i = 0; i < n; i++)
    {
        if (!keep[i])
            keep[i] = cl_new(*(uint8_t**)(d + (size_t)i * cl_sz + cl_ic - 1));
        d = *(uint8_t**)(o + cl_it);
    }
    memcpy(c, keep, (size_t)n * 8);
    *(int32_t*)(o + cl_cl + 8) = n;
    memcpy(cl_v[s].c, keep, sizeof keep);
    cl_v[s].n = n;
    cl_v[s].t = now;
}

static void mb_tick(uint8_t* me);

static void cl_tick(uint8_t* me)
{
    mb_tick(me);
    uint8_t* w = actor_world(me);
    for (int i = 0; i < 8; i++)
    {
        if (!cl_v[i].o)
            continue;
        if (cl_v[i].w != w)
            memset(&cl_v[i], 0, sizeof cl_v[i]);
        else if (!obj_alive(cl_v[i].o))
        {
            cl_drop(i);
        }
    }
}

static const float cl_turn[2][4] = {{1, 0, 0, 0}, {0, 0, 1, 0}};

static struct
{
    uint8_t* a;
    HiTf from, to, at;
    DWORD t;
    int w, ok;
} cl_h[48];

static int cl_way(HiTf* d, HiTf* k)
{
    if (d->s[0] < 1e6f)
        return 0;
    float l = 0;
    memset(k, 0, sizeof *k);
    for (int i = 0; i < 3; i++)
    {
        int v = (int)(d->s[i] - 8388608.f);
        if (v < 0 || v > 4194303)
            v = 0;
        k->q[i] = (v / 2048) / 1023.5f - 1;
        k->p[i] = (v % 2048) / 32.f - 32;
        l += k->q[i] * k->q[i];
        d->s[i] = k->s[i] = 1;
    }
    k->q[3] = l < 1 ? sqrtf(1 - l) : 0;
    l = 1 / sqrtf(l > 1 ? l : 1);
    for (int i = 0; i < 4; i++)
        k->q[i] *= l;
    return 1;
}

static int cl_item(uint8_t* o, int w, HiTf* d)
{
    static int re, wh;
    if (!cl_ic || !cl_it)
        return 0;
    if (!re)
    {
        uint8_t* f = de_method(o, "ServerSetItems");
        uint8_t* p = f ? *(uint8_t**)(f + 0x50) : NULL;
        uint8_t* in = p ? *(uint8_t**)(p + 0x78) : NULL;
        uint8_t* st = in ? *(uint8_t**)(in + 0x78) : NULL;
        char a[80];
        if (st)
            for (uint8_t* q = *(uint8_t**)(st + 0x50); !CB_BAD(q); q = *(uint8_t**)(q + 0x20))
            {
                cb_name(q + 0x10, a);
                if (!strncmp(a, "Rel", 3))
                    re = *(int32_t*)(q + 0x4C) + 1;
                if (!strncmp(a, "Where", 5))
                    wh = *(int32_t*)(q + 0x4C) + 1;
            }
        if (!re || !wh)
        {
            re = 0;
            return 0;
        }
    }
    uint8_t* b = *(uint8_t**)(o + cl_it);
    int n = *(int32_t*)(o + cl_it + 8);
    if (!b || n < 1 || n > 24)
        return 0;
    if (w < 0)
    {
        w = -w - 1;
        if (w >= n)
            return 0;
        memcpy(d, b + (size_t)w * cl_sz + re - 1, 48);
        return b[(size_t)w * cl_sz + wh - 1];
    }
    int r = -1;
    for (int i = 0; i < n; i++)
        if (b[(size_t)i * cl_sz + wh - 1] == w)
            r = i;
    if (r < 0)
        return 0;
    memcpy(d, b + (size_t)r * cl_sz + re - 1, 48);
    return hn_gap(d->p, (float[3]){0}) < 120;
}

static void cl_mix(const HiTf* a, const HiTf* b, float k, HiTf* o)
{
    float d = 0, l = 0;
    HiTf r = *b;
    for (int i = 0; i < 4; i++)
        d += a->q[i] * b->q[i];
    for (int i = 0; i < 4; i++)
    {
        r.q[i] = a->q[i] * (d < 0 ? -1.f : 1.f) * (1 - k) + b->q[i] * k;
        l += r.q[i] * r.q[i];
    }
    l = l > 1e-6f ? 1 / sqrtf(l) : 1;
    for (int i = 0; i < 4; i++)
        r.q[i] *= l;
    for (int i = 0; i < 3; i++)
        r.p[i] = a->p[i] * (1 - k) + b->p[i] * k;
    *o = r;
}

static uint8_t* hn_my[2];

static struct
{
    uint8_t *a, *w;
    HiTf home, now, last;
    DWORD t, seen, drop;
    int on, d;
} mb_v;

static uint8_t* mb_find(uint8_t* me, const float* at)
{
    int i = 0;
    uint8_t *o, *b = NULL;
    float bd = 1e18f;
    char n[80];
    uint8_t* w = actor_world(me);
    while ((o = gx_next(&i, CX("SDIHeldActor", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != w || strcmp(cb_name(*(uint8_t**)(o + 0x10), n), "BP_Map_C"))
            continue;
        HiTf t;
        if (!hi_tf(o, "GetTransform", &t))
            continue;
        float d = hn_gap(t.p, at);
        if (d < bd)
        {
            bd = d;
            b = o;
        }
    }
    return bd < 1500 ? b : NULL;
}

static void mb_put(uint8_t* a, const HiTf* w)
{
    uint8_t* f = de_method(a, "K2_SetActorTransform");
    if (!f)
        return;
    _Alignas(16) uint8_t q[512] = {0};
    HiTf n = *w;
    memcpy(n.s, mb_v.home.s, 12);
    memcpy(q + ob_at(f, "NewTransform"), &n, 48);
    q[ob_at(f, "bTeleport")] = 1;
    o_PE(a, f, q);
}

static void mb_hold(uint8_t* o, int i, int w)
{
    uint8_t* me = gu_pawn();
    uint8_t* av = de_member(o, "Avatar");
    HiTf d, z, p, h, pb, n;
    ObT b;
    DWORD now = GetTickCount();
    if (!me || !av || !obj_alive(av) || (w != 1 && w != 2))
        return;
    if (!ob_sock_w(av, gu_name(w == 2 ? "hand_r" : "hand_l"), &b) || !pm_av(av, w - 1, &p))
        return;
    if (!mb_v.on || !mb_v.a || !obj_alive(mb_v.a) || mb_v.w != actor_world(me))
    {
        uint8_t* a = mb_find(me, b.t);
        if (!a || cb_held_by(a) == me)
            return;
        if (mb_v.a != a || mb_v.w != actor_world(me))
        {
            mb_v.a = a;
            mb_v.w = actor_world(me);
            if (!hi_tf(a, "GetTransform", &mb_v.home))
            {
                mb_v.a = NULL;
                return;
            }
        }
        if (!hi_tf(a, "GetTransform", &mb_v.now))
            return;
        mb_v.on = 1;
        mb_v.t = now;
    }
    if (cl_item(o, -i - 1, &d) != w)
        return;
    memcpy(&h, &b, 48);
    sm_back(&p, &h, &pb);
    cl_way(&d, &z);
    for (int j = 0; j < 3; j++)
        d.s[j] = 1;
    sm_join(&d, &pb, &z);
    sm_join(&z, &h, &n);
    float k = (now - mb_v.t) / 90.f;
    mb_v.t = mb_v.seen = now;
    HiTf r;
    cl_mix(&mb_v.now, &n, k > 1 ? 1 : k, &r);
    memcpy(r.s, mb_v.home.s, 12);
    mb_v.now = r;
    mb_put(mb_v.a, &r);
}

static void mb_tick(uint8_t* me)
{
    DWORD now = GetTickCount();
    static DWORD ht;
    if (g_client && now - ht > 150)
    {
        ht = now;
        for (int d = 0; d < 2; d++)
        {
            uint8_t* o = hn_my[d];
            char n[80];
            if (o && obj_alive(o) && !strcmp(cb_name(*(uint8_t**)(o + 0x10), n), "BP_Map_C"))
            {
                uint8_t z[16] = {0};
                de_call(o, "Drop", z);
            }
        }
    }
    if (!mb_v.on)
        return;
    if (!mb_v.a || !obj_alive(mb_v.a) || mb_v.w != actor_world(me))
    {
        memset(&mb_v, 0, sizeof mb_v);
        return;
    }
    if (now - mb_v.seen < 250)
        return;
    float k = (now - mb_v.t) / 130.f;
    mb_v.t = now;
    HiTf r;
    cl_mix(&mb_v.now, &mb_v.home, k > 1 ? 1 : k, &r);
    memcpy(r.s, mb_v.home.s, 12);
    mb_v.now = r;
    if (hn_gap(r.p, mb_v.home.p) < .5f && now - mb_v.seen > 900)
    {
        r = mb_v.home;
        mb_v.on = 0;
    }
    mb_put(mb_v.a, &r);
}

static void cl_hold(uint8_t* o)
{
    if (cl_bad || !cl_cl)
        return;
    uint8_t* av = de_member(o, "Avatar");
    if (!av || !obj_alive(av))
        return;
    uint8_t** c = *(uint8_t***)(o + cl_cl);
    int m = *(int32_t*)(o + cl_cl + 8);
    DWORD now = GetTickCount();
    HiTf pb[2];
    int have[2] = {0};
    {
        uint8_t* b = *(uint8_t**)(o + cl_it);
        int n = *(int32_t*)(o + cl_it + 8);
        char mn[80];
        for (int i = 0; b && i < n && i < 24; i++)
        {
            uint8_t* k = *(uint8_t**)(b + (size_t)i * cl_sz + cl_ic - 1);
            HiTf d;
            if (k && obj_alive(k) && !strcmp(cb_name(k, mn), "BP_Map_C"))
                mb_hold(o, i, cl_item(o, -i - 1, &d));
        }
    }
    for (int i = 0; c && i < m && i < 24; i++)
    {
        HiTf d;
        int w = c[i] && obj_alive(c[i]) ? cl_item(o, -i - 1, &d) : 0;
        if (w != 1 && w != 2)
            continue;
        uint8_t* r = *(uint8_t**)(c[i] + 0x138);
        if (!r || !obj_alive(r))
            continue;
        int s = -1;
        for (int j = 0; j < 48; j++)
            if (cl_h[j].a == c[i])
                s = j;
        for (int j = 0; j < 48 && s < 0; j++)
            if (!cl_h[j].a || !obj_alive(cl_h[j].a))
            {
                s = j;
                memset(&cl_h[j], 0, sizeof cl_h[j]);
                cl_h[j].a = c[i];
            }
        if (s < 0)
            continue;
        const char* bn = w == 2 ? "hand_r" : "hand_l";
        if (cl_h[s].w != w)
        {
            ObT b;
            HiTf p, h;
            if (!have[w - 1])
            {
                if (!ob_sock_w(av, gu_name(bn), &b) || !pm_av(av, w - 1, &p))
                    continue;
                memcpy(&h, &b, 48);
                sm_back(&p, &h, &pb[w - 1]);
                have[w - 1] = 1;
            }
            uint8_t* f = ob_fn(r, "K2_AttachToComponent");
            if (!f)
                continue;
            uint8_t q[256] = {0};
            uint64_t nm = gu_name(bn);
            memcpy(q + ob_at(f, "Parent"), &av, 8);
            memcpy(q + ob_at(f, "SocketName"), &nm, 8);
            o_PE(r, f, q);
            if (de_member(r, "AttachParent") != av)
            {
                continue;
            }
            cl_h[s].w = w;
            cl_h[s].ok = 0;
            cl_h[s].at = pb[w - 1];
        }
        HiTf z;
        cl_way(&d, &z);
        if (!strcmp(cb_name(*(uint8_t**)(c[i] + 0x10), (char[80]){0}), "StaticMeshActor"))
        {
            static const HiTf bk = {{0, 0, 0, 1}, {0, -4.185f, -6.852f, 0}, {1, 1, 1, 0}};
            HiTf x;
            sm_join(&bk, &d, &x);
            d = x;
        }
        sm_join(&d, &cl_h[s].at, &z);
        int go = 0;
        if (!cl_h[s].ok)
        {
            cl_h[s].from = cl_h[s].to = z;
            cl_h[s].ok = 1;
            go = 1;
        }
        else
        {
            float e = hn_gap(z.p, cl_h[s].to.p), g = 0;
            for (int j = 0; j < 4; j++)
                g += z.q[j] * cl_h[s].to.q[j];
            if (e > .05f || fabsf(g) < .99999f)
            {
                float k = (now - cl_h[s].t) / 200.f;
                HiTf n;
                cl_mix(&cl_h[s].from, &cl_h[s].to, k > 1 ? 1 : k, &n);
                cl_h[s].from = n;
                cl_h[s].to = z;
                cl_h[s].t = now;
            }
            go = now - cl_h[s].t < 260;
        }
        if (!go)
            continue;
        float k = (now - cl_h[s].t) / 200.f;
        HiTf n;
        cl_mix(&cl_h[s].from, &cl_h[s].to, k > 1 ? 1 : k, &n);
        uint8_t* f = ob_fn(r, "K2_SetRelativeTransform");
        if (!f)
            continue;
        _Alignas(16) uint8_t q[512] = {0};
        memcpy(q + ob_at(f, "NewTransform"), &n, 48);
        q[ob_at(f, "bTeleport")] = 1;
        o_PE(r, f, q);
    }
}

static void sm_grip(SmP* p)
{
    static int re[2];
    uint8_t* o = p->o;
    memcpy(p->aim, p->cur, sizeof p->aim);
    if (!re[1])
    {
        re[0] = cb_prop(o, "ItemLRel");
        re[1] = cb_prop(o, "ItemRRel");
        if (!re[0] || !re[1])
        {
            re[1] = 0;
            return;
        }
    }
    for (int i = 0; i < 2; i++)
    {
        HiTf d, rel, h, w, pr, di, n, one = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
        if (!cl_item(o, i + 1, &d))
            continue;
        memcpy(&rel, o + re[i], 48);
        if (hn_gap(rel.p, (float[3]){0}) > 120)
            continue;
        int way = cl_way(&d, &rel);
        DWORD now = GetTickCount();
        if (!p->kn || now - p->kt > 3000)
        {
            uint8_t* av = de_member(o, "Avatar");
            int ok = av && obj_alive(av);
            p->kt = now;
            for (int c = 0; c < 2 && ok; c++)
            {
                ObT bo;
                HiTf a, b, pb, kb;
                if (!ob_sock_w(av, gu_name(c ? "hand_r" : "hand_l"), &bo) || !pm_av(av, c, &a))
                {
                    ok = 0;
                    break;
                }
                memcpy(&b, &bo, 48);
                sm_back(&a, &b, &pb);
                for (int j = 0; j < 3; j++)
                {
                    pb.p[j] *= b.s[j];
                    pb.s[j] = 1;
                }
                kb = one;
                memcpy(kb.q, cl_turn[c], 16);
                sm_join(&pb, &kb, &p->k[c]);
            }
            if (ok)
                p->kn = 1;
        }
        if (!p->kn)
            continue;
        memcpy(&h, &p->cur[i + 1], 48);
        sm_join(&rel, &h, &w);
        for (int j = 0; j < 3; j++)
            w.s[j] = d.s[j] = 1;
        if (way)
            pr = w;
        else
        {
            sm_back(&one, &d, &di);
            sm_join(&di, &w, &pr);
        }
        sm_back(&one, &p->k[i], &di);
        sm_join(&di, &pr, &n);
        if (hn_gap(n.p, h.p) > 60)
            continue;
        memcpy(p->aim[i + 1].q, n.q, 16);
        memcpy(p->aim[i + 1].t, n.p, 12);
    }
}

static void sm_real(SmP* p)
{
    static int it[2], re[2];
    uint8_t* o = p->o;
    if (!re[1])
    {
        it[0] = cb_prop(o, "ItemL");
        it[1] = cb_prop(o, "ItemR");
        re[0] = cb_prop(o, "ItemLRel");
        re[1] = cb_prop(o, "ItemRRel");
        if (!it[0] || !it[1] || !re[0] || !re[1])
        {
            re[1] = 0;
            return;
        }
    }
    for (int i = 0; i < 2; i++)
    {
        uint8_t* x = *(uint8_t**)(o + it[i]);
        uint8_t* f = x && obj_alive(x) ? de_method(x, "K2_SetActorTransform") : NULL;
        if (!f)
            continue;
        char xn[80];
        if (!strncmp(cb_name(*(uint8_t**)(x + 0x10), xn), "BP_Map", 6))
            continue;
        HiTf r, h, w;
        memcpy(&r, o + re[i], 48);
        memcpy(&h, &p->cur[i + 1], 48);
        sm_join(&r, &h, &w);
        _Alignas(16) uint8_t q[512] = {0};
        memcpy(q + ob_at(f, "NewTransform"), &w, 48);
        q[ob_at(f, "bTeleport")] = 1;
        o_PE(x, f, q);
    }
}
