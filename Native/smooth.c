// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    uint8_t* o;
    ObT raw[3], shown[3], from[3];
    int ok, tick;
    LARGE_INTEGER t;
    double gap;
    DWORD hide;
} SmP;

static SmP sm_p[8];
static int sm_off[3], sm_patched;
static LARGE_INTEGER sm_f;

static void sm_mix(const ObT* a, const ObT* b, float k, ObT* o)
{
    float d = 0;
    for (int i = 0; i < 4; i++)
        d += a->q[i] * b->q[i];
    float s = d < 0 ? -1.f : 1.f, l = 0;
    for (int i = 0; i < 4; i++)
    {
        o->q[i] = a->q[i] + (b->q[i] * s - a->q[i]) * k;
        l += o->q[i] * o->q[i];
    }
    l = l > 1e-6f ? 1 / sqrtf(l) : 1;
    for (int i = 0; i < 4; i++)
        o->q[i] *= l;
    for (int i = 0; i < 4; i++)
    {
        o->t[i] = a->t[i] + (b->t[i] - a->t[i]) * k;
        o->s[i] = b->s[i];
    }
}

static float sm_far(const ObT* a, const ObT* b)
{
    float x = a->t[0] - b->t[0], y = a->t[1] - b->t[1], z = a->t[2] - b->t[2];
    return x * x + y * y + z * z;
}

static SmP* sm_slot(uint8_t* o)
{
    for (int i = 0; i < 8; i++)
        if (sm_p[i].o == o)
            return &sm_p[i];
    for (int i = 0; i < 8; i++)
        if (!sm_p[i].o || !obj_alive(sm_p[i].o))
        {
            memset(&sm_p[i], 0, sizeof sm_p[i]);
            sm_p[i].o = o;
            return &sm_p[i];
        }
    return NULL;
}

static void sm_pose(SmP* p, const LARGE_INTEGER* now)
{
    ObT* v[3];
    int fresh = 0;
    for (int j = 0; j < 3; j++)
    {
        v[j] = (ObT*)(p->o + sm_off[j]);
        if (memcmp(v[j], &p->raw[j], 28) && memcmp(v[j], &p->shown[j], 28))
            fresh = 1;
    }
    if (!p->ok || fresh)
    {
        double ms = p->ok ? (now->QuadPart - p->t.QuadPart) * 1000. / sm_f.QuadPart : 33;
        int jump = !p->ok;
        for (int j = 0; j < 3; j++)
        {
            ObT was = p->raw[j];
            if (memcmp(v[j], &p->shown[j], 28))
                memcpy(&p->raw[j], v[j], sizeof(ObT));
            if (sm_far(&p->raw[j], &p->shown[j]) > 200.f * 200.f)
                jump = 1;
            (void)was;
        }
        if (ms < 5)
            ms = 5;
        if (ms > 120)
            ms = 120;
        p->gap = p->ok && p->gap > 0 ? p->gap * .8 + ms * .2 : 33;
        p->t = *now;
        if (jump)
            memcpy(p->shown, p->raw, sizeof p->raw);
        memcpy(p->from, p->shown, sizeof p->from);
        p->ok = 1;
    }
    double k = (now->QuadPart - p->t.QuadPart) * 1000. / sm_f.QuadPart / (p->gap * 1.15 + 2);
    if (k > 1)
        k = 1;
    for (int j = 0; j < 3; j++)
    {
        sm_mix(&p->from[j], &p->raw[j], (float)k, &p->shown[j]);
        memcpy(v[j], &p->shown[j], sizeof(ObT));
    }
}

static void sm_raw(void)
{
    for (int i = 0; i < 8; i++)
    {
        SmP* p = &sm_p[i];
        if (!p->o || !p->ok || !obj_alive(p->o))
            continue;
        for (int j = 0; j < 3; j++)
        {
            uint8_t* v = p->o + sm_off[j];
            if (!memcmp(v, &p->shown[j], 28))
                memcpy(v, &p->raw[j], sizeof(ObT));
        }
    }
}

static int (*o_NetSend)(void*, float);

static int h_NetSend(void* s, float dt)
{
    if (g_hosting && !g_solo)
        sm_raw();
    return o_NetSend(s, dt);
}

static void sm_hook(void)
{
    static const uint8_t p[19] = {0x40, 0x55, 0x53, 0x57, 0x48, 0x8D, 0xAC, 0x24, 0xE0, 0xFD,
                                  0xFF, 0xFF, 0x48, 0x81, 0xEC, 0x20, 0x03, 0x00, 0x00};
    hook_fn("NetSend", 0x40FEF40, p, 19, (void*)h_NetSend, (void**)&o_NetSend);
}

static int sm_shown(uint8_t* c, int d)
{
    static int hb, ca;
    if (!hb)
    {
        hb = ob_byte(c, "bHiddenInGame");
        ca = cb_prop(c, "AttachChildren");
        if (hb < 0)
            hb = 0;
    }
    if (!hb || !ca)
        return 1;
    if (!ob_bool(c, hb))
        return 1;
    if (d > 12)
        return 0;
    uint8_t** l = *(uint8_t***)(c + ca);
    int n = *(int32_t*)(c + ca + 8);
    for (int i = 0; l && i < n && i < 200; i++)
        if (l[i] && sm_shown(l[i], d + 1))
            return 1;
    return 0;
}

static void sm_hide(uint8_t* a)
{
    uint8_t* r = *(uint8_t**)(a + 0x138);
    if (!r || !obj_alive(r) || !sm_shown(r, 0))
        return;
    uint8_t p[16] = {1, 1};
    de_call(r, "SetHiddenInGame", p);
}

typedef struct
{
    uint8_t** d;
    int32_t n, m;
} SmA;

static int sm_kids(uint8_t* a, SmA* l)
{
    static int ok = -1;
    static const uint8_t w[16] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xDA, 0x48, 0x8B, 0xF9};
    if (ok < 0)
        ok = !memcmp(g_base + 0x3CE64D0, w, 16);
    if (!ok)
        return 0;
    ((void (*)(uint8_t*, SmA*, uint8_t))(g_base + 0x3CE64D0))(a, l, 1);
    return l->n;
}

static void sm_cover(uint8_t* o, uint8_t* pw, uint8_t* me)
{
    static SmA l;
    int n = sm_kids(pw, &l);
    for (int i = 0; i < n; i++)
        if (l.d[i] && l.d[i] != o && obj_alive(l.d[i]))
            sm_hide(l.d[i]);
    float *b = wa_loc(pw), *c = wa_loc(me);
    if (!b || !c)
        return;
    for (int i = 0; i < g_skn[SK_SLOT]; i++)
    {
        uint8_t* s = g_sk[SK_SLOT][i];
        if (!obj_alive(s) || actor_world(s) != actor_world(me))
            continue;
        uint8_t* ow = de_member(s, "Owner");
        if (ow != pw)
        {
            if (ow == me)
                continue;
            HiTf t;
            if (!hi_tf(s, "GetTransform", &t))
                continue;
            float x = 0, y = 0;
            for (int j = 0; j < 3; j++)
            {
                x += (t.p[j] - b[j]) * (t.p[j] - b[j]);
                y += (t.p[j] - c[j]) * (t.p[j] - c[j]);
            }
            if (x >= y)
                continue;
        }
        sm_hide(s);
    }
}

static int sm_patch(uint8_t* o)
{
    uint8_t* f = de_method(o, "Hide Real Items");
    if (!f)
        return 2;
    uint8_t* s = *(uint8_t**)(f + 0x60);
    int n = *(int32_t*)(f + 0x68);
    static const uint8_t end[5] = {0x06, 0xE6, 0x0E, 0x00, 0x00}, go[5] = {0x06, 0xB7, 0x1B, 0x00, 0x00};
    if (!s || n < 7097 || n > 7100)
    {
        return 2;
    }
    if (!memcmp(s + 3768, go, 5))
        return 1;
    if (memcmp(s + 7090, end, 5) || s[3768] != 0x0F || s[7095] != 0x04)
    {
        return 2;
    }
    memcpy(s + 3768, go, 5);
    return 1;
}

static void sm_back(const HiTf* a, const HiTf* b, HiTf* o)
{
    float c[4] = {-b->q[0], -b->q[1], -b->q[2], b->q[3]}, d[3] = {a->p[0] - b->p[0], a->p[1] - b->p[1], a->p[2] - b->p[2]};
    memset(o, 0, sizeof *o);
    hi_mul(c, a->q, o->q);
    hi_turn(b->q, d, 1, o->p);
    for (int i = 0; i < 3; i++)
    {
        float s = fabsf(b->s[i]) > 1e-4f ? b->s[i] : 1;
        o->p[i] /= s;
        o->s[i] = a->s[i] / s;
    }
}

static struct
{
    uint8_t* c;
    HiTf r;
    int w;
} sm_i[24], sm_was[24];

static int sm_in, sm_wn;
static DWORD sm_sent;

static void sm_add(uint8_t* o, const HiTf* rel, int w)
{
    if (sm_in >= 24)
        return;
    sm_i[sm_in].c = *(uint8_t**)(o + 0x10);
    sm_i[sm_in].r = *rel;
    sm_i[sm_in++].w = w;
}

static void sm_under(uint8_t* a, const HiTf* g, int w, int d, uint8_t* const* gr)
{
    SmA l = {0};
    static SmA pool[4];
    if (d >= 4)
        return;
    l = pool[d];
    int n = sm_kids(a, &l);
    pool[d] = l;
    for (int i = 0; i < n && i < 40; i++)
    {
        uint8_t* o = pool[d].d[i];
        if (!o || !obj_alive(o) || o == gr[0] || o == gr[1] || cb_is(o, "Pawn"))
            continue;
        HiTf t, r;
        if (cb_is(o, "SDIHeldActor") && hi_tf(o, "GetTransform", &t))
        {
            sm_back(&t, g, &r);
            sm_add(o, &r, w);
        }
        sm_under(o, g, w, d + 1, gr);
    }
}

static uint8_t* sm_obj(uint8_t* o, const char* fn)
{
    uint8_t p[64] = {0};
    uint8_t* f = o ? de_method(o, fn) : NULL;
    if (!f)
        return NULL;
    o_PE(o, f, p);
    uint8_t* r = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    return r && obj_alive(r) ? r : NULL;
}

static uint8_t* sm_mem(uint8_t* p, size_t n)
{
    uint8_t* m = *(uint8_t**)(g_base + 0x6C40A10);
    if (!m)
        return NULL;
    return ((uint8_t * (*)(uint8_t*, uint8_t*, size_t, uint32_t))(*(uint8_t***)m)[4])(m, p, n, 0);
}

static int sm_carry(uint8_t* o, uint8_t* me)
{
    static int tm, sz, at[3], bad;
    static DWORD t;
    if (bad)
        return 0;
    uint8_t* f = de_method(o, "ServerSetItems");
    if (!f)
        return 0;
    if (!sz)
    {
        tm = cb_prop(o, "ItemTimer");
        uint8_t* p = *(uint8_t**)(f + 0x50);
        uint8_t* in = p ? *(uint8_t**)(p + 0x78) : NULL;
        uint8_t* st = in ? *(uint8_t**)(in + 0x78) : NULL;
        if (!tm || !st)
        {
            bad = 1;
            return 0;
        }
        char a[80];
        for (uint8_t* q = *(uint8_t**)(st + 0x50); q; q = *(uint8_t**)(q + 0x20))
        {
            cb_name(q + 0x10, a);
            int of = *(int32_t*)(q + 0x4C) + 1;
            if (!strncmp(a, "ItemClass", 9))
                at[0] = of;
            if (!strncmp(a, "Rel", 3))
                at[1] = of;
            if (!strncmp(a, "Where", 5))
                at[2] = of;
        }
        int k = *(int32_t*)(st + 0x58);
        if (!at[0] || !at[1] || !at[2] || k < 0x40 || k > 0x80)
        {
            bad = 1;
            return 0;
        }
        sz = (k + 15) & ~15;
    }
    *(float*)(o + tm) = -100000.f;
    DWORD now = GetTickCount();
    if (now - t < 200)
        return 1;
    t = now;
    sm_in = 0;
    uint8_t* g[2] = {0};
    HiTf w, r, one = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    for (int i = 0; i < 2; i++)
    {
        uint8_t* h = hi_hand(me, i);
        g[i] = h && obj_alive(h) ? sm_obj(h, "GetGripActor") : NULL;
    }
    if (g[1] == g[0])
        g[1] = NULL;
    for (int i = 0; i < 2; i++)
        if (g[i] && hi_tf(g[i], "GetTransform", &w))
            sm_under(g[i], &w, i + 1, 0, g);
    for (int i = 0; i < 2; i++)
        if (g[i])
            sm_add(g[i], &one, i + 1);
    uint8_t* fl = sm_obj(me, "GetFlashlight");
    if (fl && fl != g[0] && fl != g[1] && sm_obj(fl, "GetAttachParentActor") && hi_tf(fl, "GetTransform", &w))
    {
        uint8_t* cm = gu_pc() ? de_member(gu_pc(), "PlayerCameraManager") : NULL;
        if (cm)
        {
            HiTf c = one;
            float v[4] = {0}, y;
            sc_vec(cm, "GetCameraLocation", c.p);
            sc_vec(cm, "GetCameraRotation", v);
            y = v[1] * .00872665f;
            c.q[2] = sinf(y);
            c.q[3] = cosf(y);
            sm_back(&w, &c, &r);
            sm_add(fl, &r, 0);
        }
    }
    int same = sm_in == sm_wn;
    for (int i = 0; same && i < sm_in; i++)
    {
        if (sm_i[i].c != sm_was[i].c || sm_i[i].w != sm_was[i].w)
            same = 0;
        float e = 0, q = 0;
        for (int j = 0; j < 3; j++)
            e += fabsf(sm_i[i].r.p[j] - sm_was[i].r.p[j]);
        for (int j = 0; j < 4; j++)
            q += sm_i[i].r.q[j] * sm_was[i].r.q[j];
        if (e > .5f || fabsf(q) < .9999f)
            same = 0;
    }
    if (same && now - sm_sent < 1000)
        return 1;
    sm_sent = now;
    sm_wn = sm_in;
    memcpy(sm_was, sm_i, sizeof sm_i);
    uint8_t* buf = sm_in ? sm_mem(NULL, (size_t)sm_in * sz) : NULL;
    if (sm_in && !buf)
        return 1;
    if (buf)
        memset(buf, 0, (size_t)sm_in * sz);
    for (int i = 0; i < sm_in; i++)
    {
        uint8_t* b = buf + i * sz;
        memcpy(b + at[0] - 1, &sm_i[i].c, 8);
        memcpy(b + at[1] - 1, &sm_i[i].r, 48);
        b[at[2] - 1] = (uint8_t)sm_i[i].w;
    }
    _Alignas(16) uint8_t p[64] = {0};
    *(uint8_t**)p = buf;
    *(int32_t*)(p + 8) = sm_in;
    *(int32_t*)(p + 12) = sm_in;
    o_PE(o, f, p);
    if (g_hosting && buf)
        sm_mem(buf, 0);
    return 1;
}

static int sm_dis;

static void sm_tick(void)
{
    if (sm_dis)
        return;
    if ((!g_hosting && !g_client) || g_solo || !cb_names)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    if (!sm_f.QuadPart)
        QueryPerformanceFrequency(&sm_f);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    DWORD ms = GetTickCount();
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* o = g_sk[SK_SYNC][i];
        if (!obj_alive(o) || actor_world(o) != actor_world(me))
            continue;
        if (de_member(o, "Owner") == gu_pc())
        {
            sm_carry(o, me);
            continue;
        }
        uint8_t* pw = de_member(o, "OwnerChar");
        if (!pw || !obj_alive(pw) || pw == me)
            continue;
        if (!sm_off[0])
        {
            static const char* const n[3] = {"HeadT", "HandLT", "HandRT"};
            for (int j = 0; j < 3; j++)
                sm_off[j] = cb_prop(o, n[j]);
            if (!sm_off[0] || !sm_off[1] || !sm_off[2])
            {
                sm_off[0] = 0;
                return;
            }
        }
        SmP* p = sm_slot(o);
        if (!p)
            continue;
        if (!p->tick)
        {
            p->tick = sm_patch(o);
            uint8_t q[16] = {0};
            if (p->tick == 1)
            {
                de_call(o, "SetActorTickInterval", q);
                p->hide = ms - i * 25;
            };
        }
        if (sm_far((ObT*)(o + sm_off[0]), &(ObT){0}) > 1.f)
            sm_pose(p, &now);
        if (p->tick == 1 && ms - p->hide >= 70)
        {
            p->hide = ms;
            sm_cover(o, pw, me);
        }
    }
}
