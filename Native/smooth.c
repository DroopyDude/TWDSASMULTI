// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static float hn_gap(const float* a, const float* b);
static uint8_t* hn_ptr(uint8_t* o, const char* fn, int arg);
static void cl_tick(uint8_t* me);
static void cl_one(uint8_t* o, uint8_t* me);
static void cl_hold(uint8_t* o);
#define SM_HIST 64

typedef struct
{
    uint8_t* o;
    ObT raw[3], shown[3], from[3], aim[3];
    ObT put[3];
    float sat, sure;
    float off[2], by[2], at[3], rot[3], walk;
    int stand;
    LARGE_INTEGER bt;
    int ok, tick;
    LARGE_INTEGER t;
    double gap;
    DWORD hide, kt;
    int kn;
    HiTf k[2];
    ObT cur[3];

    struct
    {
        double ts;
        ObT v[3];
    } hs[SM_HIST];

    int hn, hw, late;
    double base, lag, step, play, last;
    float stamp, fix[3];
    int was;
    uint64_t id;
    float vel[2], vsum[2], vdt;
    uint8_t* pw;
    float hv[3], calm, away, lost;
    int mend;
    uint32_t key;
    DWORD line;
    uint8_t* had[2];
    float tall, low, lift;
    int seen;
    LARGE_INTEGER tt;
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

static uint64_t sm_id(uint8_t* o)
{
    return (uint64_t) * (uint32_t*)(o + 0xC) << 32 ^ *(uint64_t*)(o + 0x18);
}

static SmP* sm_slot(uint8_t* o)
{
    uint64_t d = sm_id(o);
    for (int i = 0; i < 8; i++)
        if (sm_p[i].o == o)
        {
            if (sm_p[i].id != d)
            {
                memset(&sm_p[i], 0, sizeof sm_p[i]);
                sm_p[i].o = o;
                sm_p[i].id = d;
            }
            return &sm_p[i];
        }
    for (int i = 0; i < 8; i++)
        if (!sm_p[i].o || !obj_alive(sm_p[i].o))
        {
            memset(&sm_p[i], 0, sizeof sm_p[i]);
            sm_p[i].o = o;
            sm_p[i].id = d;
            return &sm_p[i];
        }
    return NULL;
}

static void sm_grip(SmP* p);
static void sm_real(SmP* p);

static void sm_put(SmP* p)
{
    for (int j = 0; j < 3; j++)
    {
        p->put[j] = p->shown[j];
        p->put[j].t[0] += p->by[0];
        p->put[j].t[1] += p->by[1];
        if (!j)
            p->put[j].t[2] += p->lift;
        memcpy(p->o + sm_off[j], &p->put[j], sizeof(ObT));
    }
}

static int sm_clk;
static DWORD sm_end;
static LARGE_INTEGER sm_frm;

static void sm_clock(LARGE_INTEGER* t)
{
    if (sm_clk && sm_end && GetTickCount() - sm_end < 250)
    {
        *t = sm_frm;
        return;
    }
    QueryPerformanceCounter(&sm_frm);
    sm_clk = 1;
    *t = sm_frm;
}

static double sm_now(void)
{
    LARGE_INTEGER q;
    if (!sm_f.QuadPart)
        QueryPerformanceFrequency(&sm_f);
    QueryPerformanceCounter(&q);
    return q.QuadPart * 1000. / sm_f.QuadPart;
}

static double sm_wrap(double d)
{
    while (d > 262144)
        d -= 524288;
    while (d < -262144)
        d += 524288;
    return d;
}

static void sm_feed(SmP* p, const ObT* v, double ms)
{
    double ts = ms;
    float x = v[0].s[0];
    int st = x > 1.f && x < 1.0625f, n = p->hn, e = (p->hw + SM_HIST - 1) % SM_HIST;
    if (st)
    {
        double c = (x - 1) * 8388608.;
        double l = n ? p->hs[e].ts : c;
        ts = n && p->stamp ? l + sm_wrap(c - fmod(l, 524288.)) : c;
    }
    double last = n ? p->hs[e].ts : ts, g = ts - last;
    if (n && g <= 0 && g > -1000 && (p->stamp != 0) == st)
        return;
    float far2 = 250.f + (g > 0 && g < 3000 ? (float)g * .9f : 0);
    int cut = n && ((p->stamp != 0) != st || g < -1000 || g > 3000 || sm_far(&v[0], &p->hs[e].v[0]) > far2 * far2);
    if (cut)
        p->hn = 0;
    double off = ms - ts;
    if (!p->hn)
    {
        p->base = off;
        if (!p->lag)
            p->lag = 60;
        if (!p->step)
            p->step = 33;
        p->hw = 0;
        p->play = 0;
    }
    else
    {
        if (g < 1000)
            p->step += ((g < 300 ? g : 300) - p->step) * (g > p->step ? .2 : .06);
        if (off < p->base)
            p->base = off;
        else
            p->base += (off - p->base) * .002;
        double w = off - p->base + p->step * 1.5 + 6;
        if (w > 420)
            w = 420;
        p->lag += (w - p->lag) * (w > p->lag ? .35 : .008);
        if (p->lag < 18)
            p->lag = 18;
    }
    if (p->was)
        p->mend = 1;
    p->stamp = (float)st;
    p->hs[p->hw].ts = ts;
    memcpy(p->hs[p->hw].v, v, sizeof p->hs[0].v);
    p->hw = (p->hw + 1) % SM_HIST;
    if (p->hn < SM_HIST)
        p->hn++;
}

static void sm_speed(SmP* p, int a)
{
    int c = a, back = (p->hw + SM_HIST - 1 - a + SM_HIST) % SM_HIST;
    for (int i = back + 1; i < p->hn; i++)
    {
        int q = (p->hw + SM_HIST * 2 - 1 - i) % SM_HIST;
        double g = p->hs[a].ts - p->hs[q].ts;
        if (g > 400)
            break;
        c = q;
        if (g >= 90)
            break;
    }
    double g = p->hs[a].ts - p->hs[c].ts;
    memset(p->hv, 0, 12);
    if (g < 5)
        return;
    float l = 0;
    for (int i = 0; i < 3; i++)
    {
        p->hv[i] = (float)((p->hs[a].v[0].t[i] - p->hs[c].v[0].t[i]) / g);
        l += p->hv[i] * p->hv[i];
    }
    l = sqrtf(l);
    if (l > .9f)
        for (int i = 0; i < 3; i++)
            p->hv[i] *= .9f / l;
}

static int sm_get(SmP* p, double ms)
{
    double want = p->base + p->lag, dt = ms - p->last;
    if (!p->play || dt > 1000 || fabs(want - p->play) > 700)
        p->play = want;
    else
    {
        double e = want - p->play, r = fabs(e) / 500;
        r = r < .08 ? .08 : r > .35 ? .35 : r;
        double m = dt * (e > 0 ? r : r * .5);
        p->play += e > m ? m : e < -m ? -m : e;
    }
    p->last = ms;
    double at = ms - p->play;
    int a = -1, b = -1;
    for (int i = 0; i < p->hn; i++)
    {
        int q = (p->hw + SM_HIST - 1 - i) % SM_HIST;
        if (p->hs[q].ts <= at)
        {
            a = q;
            break;
        }
        b = q;
    }
    if (a < 0)
        a = b;
    sm_speed(p, a);
    if (b < 0)
    {
        double over = at - p->hs[a].ts;
        if (over > 5000)
            over = 5000;
        p->late++;
        float d = (float)(160 * (1 - exp(-over / 160)));
        memcpy(p->cur, p->hs[a].v, sizeof p->cur);
        for (int j = 0; j < 3; j++)
        {
            p->cur[j].t[0] += p->hv[0] * d;
            p->cur[j].t[1] += p->hv[1] * d;
        }
        float f = expf(-(float)over / 160);
        for (int c = 0; c < 3; c++)
            p->hv[c] *= f;
        return 1;
    }
    double g = p->hs[b].ts - p->hs[a].ts;
    float k = g > .01 ? (float)((at - p->hs[a].ts) / g) : 1;
    k = k < 0 ? 0 : k > 1 ? 1 : k;
    for (int j = 0; j < 3; j++)
        sm_mix(&p->hs[a].v[j], &p->hs[b].v[j], k, &p->cur[j]);
    if (g > 60)
    {
        int z = (b + 1) % SM_HIST, y = (a + SM_HIST - 1) % SM_HIST, hz = b != (p->hw + SM_HIST - 1) % SM_HIST,
            hy = p->hn > 2 && a != (p->hw + SM_HIST - p->hn) % SM_HIST;
        if (hy)
        {
            double g0 = p->hs[a].ts - p->hs[y].ts, g2 = hz ? p->hs[z].ts - p->hs[b].ts : 0;
            if (g0 > 1 && g0 < 600)
            {
                float k2 = k * k, k3 = k2 * k, h1 = k3 - 2 * k2 + k, h2 = k3 - k2, o[3];
                for (int c = 0; c < 3; c++)
                {
                    float s = (float)((p->hs[b].v[0].t[c] - p->hs[a].v[0].t[c]) / g),
                          s0 = (float)((p->hs[a].v[0].t[c] - p->hs[y].v[0].t[c]) / g0),
                          s2 = g2 > 1 && g2 < 600 ? (float)((p->hs[z].v[0].t[c] - p->hs[b].v[0].t[c]) / g2) : s, m0 = (s0 + s) * .5f,
                          m1 = (s + s2) * .5f;
                    o[c] = (float)g * ((m0 - s) * h1 + (m1 - s) * h2);
                }
                float l = v_len(o);
                if (l < 60)
                    for (int j = 0; j < 3; j++)
                        for (int c = 0; c < 3; c++)
                            p->cur[j].t[c] += o[c];
            }
        }
    }
    return 0;
}

static void sm_play(SmP* p, double ms)
{
    float o[3], ov[3];
    memcpy(o, p->cur[0].t, 12);
    memcpy(ov, p->hv, 12);
    double dt = ms - p->last;
    int first = !p->play, l = sm_get(p, ms);
    if (dt < 0)
        dt = 0;
    if (p->lost < 140)
        p->lost = 140;
    float k = expf(-(float)dt / p->lost);
    if (!first && dt < 1000 && (p->mend || p->was != l))
    {
        float d = 0;
        for (int c = 0; c < 3; c++)
        {
            p->fix[c] = o[c] + ov[c] * (float)dt - p->cur[0].t[c];
            d += p->fix[c] * p->fix[c];
        }
        if (d > 700.f * 700.f)
            memset(p->fix, 0, 12);
        else
            p->lost = 140 + (sqrtf(d) < 300 ? sqrtf(d) : 300) * 1.4f;
    }
    else
        for (int c = 0; c < 3; c++)
            p->fix[c] *= k;
    p->mend = 0;
    p->was = l;
    for (int c = 0; c < 3; c++)
        for (int j = 0; j < 3; j++)
            p->cur[j].t[c] += p->fix[c];
}

static void sm_pose(SmP* p, const LARGE_INTEGER* now)
{
    double ms = now->QuadPart * 1000. / sm_f.QuadPart;
    ObT* v[3];
    int fresh = 0;
    for (int j = 0; j < 3; j++)
    {
        v[j] = (ObT*)(p->o + sm_off[j]);
        if (memcmp(v[j]->q, p->raw[j].q, 16) && memcmp(v[j]->q, p->put[j].q, 16) ||
            memcmp(v[j]->t, p->raw[j].t, 12) && memcmp(v[j]->t, p->put[j].t, 12))
            fresh = 1;
    }
    if (p->ok && v[0]->s[0] != p->put[0].s[0] && v[0]->s[0] != p->raw[0].s[0])
        fresh = 1;
    if (!p->ok || fresh)
    {
        for (int j = 0; j < 3; j++)
        {
            if (!p->ok)
                memcpy(&p->raw[j], v[j], sizeof(ObT));
            else
            {
                if (memcmp(v[j]->q, p->put[j].q, 16))
                    memcpy(p->raw[j].q, v[j]->q, 16);
                if (memcmp(v[j]->t, p->put[j].t, 12))
                    memcpy(p->raw[j].t, v[j]->t, 12);
                if (memcmp(v[j]->s, p->put[j].s, 12))
                    memcpy(p->raw[j].s, v[j]->s, 12);
            }
        }
        double was = p->t.QuadPart ? p->t.QuadPart * 1000. / sm_f.QuadPart : ms;
        if (p->ok)
            p->gap = p->gap > 0 ? p->gap * .9 + (ms - was) * .1 : ms - was;
        p->t = *now;
        sm_feed(p, p->raw, ms);
        p->ok = 1;
    }
    sm_play(p, ms);
    sm_grip(p);
    memcpy(p->shown, p->aim, sizeof p->shown);
    for (int j = 0; j < 3; j++)
        for (int c = 0; c < 3; c++)
            p->shown[j].s[c] = 1;
    sm_put(p);
}

static void sm_stamp(uint8_t* o)
{
    static uint8_t *c, *cls;
    static DWORD t;
    uint8_t* k = *(uint8_t**)(o + 0x10);
    if (cls != k || !c)
    {
        DWORD n = GetTickCount();
        if (cls == k && n - t < 5000)
            return;
        t = n;
        cls = k;
        c = NULL;
        uint8_t* f = de_method(o, "ExecuteUbergraph_BP_MPPlayerSync");
        uint8_t* s = f ? *(uint8_t**)(f + 0x60) : NULL;
        int m = f ? *(int32_t*)(f + 0x68) : 0;
        static const float one[3] = {1, 1, 1};
        char a[80];
        for (int i = 18; s && i < m - 13 && !c; i++)
        {
            if (s[i] != 0x23 || s[i - 9] != s[i - 18])
                continue;
            float y[3];
            memcpy(y, s + i + 1, 12);
            if (y[1] != 1 || y[2] != 1 || y[0] < 1 || y[0] > 1.0625f)
                continue;
            (void)one;
            uint8_t* p = *(uint8_t**)(s + i - 17);
            if ((uintptr_t)p < 0x10000 || IsBadReadPtr(p, 0x40) || strcmp(cb_name(p + 0x10, a), "CallFunc_GetCameraLocation_ReturnValue"))
                continue;
            c = s + i + 1;
        };
        if (!c)
            return;
    }
    float x = 1 + (float)((int)fmod(sm_now(), 524288.)) / 8388608.f;
    if (x <= 1)
        x = 1 + 1 / 8388608.f;
    memcpy(c, &x, 4);
}

static int ps_spot(uint8_t* f, const char* n, uint32_t k)
{
    char a[80];
    for (uint8_t* p = *(uint8_t**)(f + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        if (*(uint32_t*)(p + 0x2C) == k && !strcmp(cb_name(p + 0x10, a), n))
            return *(int32_t*)(p + 0x4C);
    return -1;
}

static void ps_say(uint8_t* o, uint8_t* me)
{
    static uint8_t* f;
    static int fr, at[3], bad;
    static float was;
    static double t;
    static uint32_t key;
    static uint8_t* who;
    static uint8_t seq;
    if (bad > 3)
        return;
    uint8_t* g = de_method(o, "ExecuteUbergraph_BP_MPPlayerSync");
    if (!g)
        return;
    if (g != f)
    {
        static const char* const n[3] = {"CallFunc_MakeTransform_ReturnValue", "CallFunc_SelectTransform_ReturnValue",
                                         "CallFunc_SelectTransform_ReturnValue"};
        static const uint32_t nr[3] = {5, 0, 2};
        f = g;
        fr = cb_prop(o, "UberGraphFrame");
        for (int i = 0; i < 3; i++)
            at[i] = ps_spot(g, n[i], nr[i]);
        if (!fr || at[0] < 0 || at[1] < 0 || at[2] < 0)
        {
            bad = 9;
            return;
        }
    }
    uint8_t* m = *(uint8_t**)(o + fr);
    if (!m || ((uintptr_t)m & 7) || (uintptr_t)m >> 47)
        return;
    ObT v[3];
    for (int i = 0; i < 3; i++)
        memcpy(&v[i], m + at[i], sizeof(ObT));
    float x = v[0].s[0];
    double now = sm_now();
    if (x == was || !(x > 1 && x < 1.0625f) || now - t < 27)
        return;
    float* z = wa_loc(me);
    if (!z || fabsf(v[0].t[0] - z[0]) + fabsf(v[0].t[1] - z[1]) + fabsf(v[0].t[2] - z[2]) > 1200)
        return;
    if (who != me || !key)
    {
        char n[40];
        if (!de_pawn_name(me, n))
            return;
        who = me;
        key = ps_key(n);
    }
    was = x;
    t = now;
    EvPs e;
    memset(&e, 0, sizeof e);
    e.kind = 10;
    e.seq = seq++;
    e.key = key;
    e.x = x;
    memcpy(e.h, v[0].t, 12);
    for (int i = 0; i < 3; i++)
    {
        float l = 0;
        for (int c = 0; c < 4; c++)
            l += v[i].q[c] * v[i].q[c];
        if (!(l > .5f && l < 2))
            return;
        for (int c = 0; c < 4; c++)
            e.q[i][c] = (int16_t)(v[i].q[c] / sqrtf(l) * 32000);
    }
    for (int i = 0; i < 2; i++)
        for (int c = 0; c < 3; c++)
        {
            float d = (v[i + 1].t[c] - v[0].t[c]) * 50;
            if (!(fabsf(d) < 32000))
                return;
            e.d[i][c] = (int16_t)d;
        }
    LONG h = ps_oh;
    if (h - ps_ot >= 8)
        return;
    ps_out[h & 7] = e;
    InterlockedIncrement(&ps_oh);
}

static DWORD ps_any;

static int ps_live(uint8_t* o, int own)
{
    DWORD now = GetTickCount();
    if (own)
        return ps_any && now - ps_any < 4000;
    for (int i = 0; i < 8; i++)
        if (sm_p[i].o == o)
            return sm_p[i].line && now - sm_p[i].line < 4000;
    return 0;
}

static void ps_hear(void)
{
    static DWORD kt, lt;
    DWORD now = GetTickCount();
    if (now - kt > 700)
    {
        kt = now;
        for (int i = 0; i < 8; i++)
        {
            char n[40];
            SmP* p = &sm_p[i];
            uint8_t* pw = p->o && obj_alive(p->o) ? de_member(p->o, "OwnerChar") : NULL;
            p->key = pw && obj_alive(pw) && de_pawn_name(pw, n) ? ps_key(n) : 0;
        }
    }
    for (int k = 0; ps_it < ps_ih && k < PS_Q; k++)
    {
        EvPs e = ps_in[ps_it & (PS_Q - 1)].p;
        double ms = ps_in[ps_it & (PS_Q - 1)].t.QuadPart * 1000. / sm_f.QuadPart;
        InterlockedIncrement(&ps_it);
        SmP* p = NULL;
        for (int i = 0; i < 8 && !p; i++)
            if (sm_p[i].key && sm_p[i].key == e.key && sm_p[i].ok)
                p = &sm_p[i];
        if (!p)
            continue;
        p->line = ps_any = now;
        ObT v[3];
        memset(v, 0, sizeof v);
        for (int i = 0; i < 3; i++)
        {
            for (int c = 0; c < 4; c++)
                v[i].q[c] = e.q[i][c] / 32000.f;
            for (int c = 0; c < 3; c++)
            {
                v[i].t[c] = e.h[c] + (i ? e.d[i - 1][c] * .02f : 0);
                v[i].s[c] = 1;
            }
            float l = 0;
            for (int c = 0; c < 4; c++)
                l += v[i].q[c] * v[i].q[c];
            l = l > .1f ? 1 / sqrtf(l) : 0;
            for (int c = 0; c < 4; c++)
                v[i].q[c] *= l;
            if (!l)
                v[i].q[3] = 1;
        }
        v[0].s[0] = e.x;
        sm_feed(p, v, ms);
    }
    if (now - lt > 20000)
    {
        lt = now;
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
            ObT* v = (ObT*)(p->o + sm_off[j]);
            if (!memcmp(v->q, p->put[j].q, 16))
                memcpy(v->q, p->raw[j].q, 16);
            if (!memcmp(v->t, p->put[j].t, 12))
                memcpy(v->t, p->raw[j].t, 12);
            if (!memcmp(v->s, p->put[j].s, 12))
                memcpy(v->s, p->raw[j].s, 12);
        }
    }
}

static int (*o_NetSend)(void*, float);

static int h_NetSend(void* s, float dt)
{
    if (g_hosting && !g_solo)
        sm_raw();
    LARGE_INTEGER a, b, f;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    int r = o_NetSend(s, dt);
    QueryPerformanceCounter(&b);
    double m = (b.QuadPart - a.QuadPart) * 1000. / f.QuadPart;
    pl_net += m;
    if (m > pl_nett)
        pl_nett = m;
    return r;
}

static void sm_vel_hook(void);
static void mt_hook(void);

static void sm_hook(void)
{
    sm_vel_hook();
    mt_hook();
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

static struct
{
    uint8_t *a, *c[64];
    uint64_t id, ci[64];
    int n;
} ih[96];

static int ih_at;

static int ih_find(uint8_t* a)
{
    for (int i = 0; i < 96; i++)
        if (ih[i].a == a)
        {
            if (ih[i].id == sm_id(a))
                return i;
            ih[i].a = NULL;
            ih[i].n = 0;
        }
    return -1;
}

static void ih_note(uint8_t* c, int e, int d)
{
    static int hb, ca;
    if (!hb)
    {
        hb = ob_byte(c, "bHiddenInGame");
        ca = cb_prop(c, "AttachChildren");
        if (hb < 0)
            hb = 0;
    }
    if (!hb || !ca || d > 12)
        return;
    if (!ob_bool(c, hb) && ih[e].n < 64)
    {
        int k = 0;
        while (k < ih[e].n && ih[e].c[k] != c)
            k++;
        if (k == ih[e].n)
        {
            ih[e].ci[k] = sm_id(c);
            ih[e].c[ih[e].n++] = c;
        }
    }
    uint8_t** l = *(uint8_t***)(c + ca);
    int n = *(int32_t*)(c + ca + 8);
    for (int i = 0; l && i < n && i < 200; i++)
        if (l[i] && obj_alive(l[i]))
            ih_note(l[i], e, d + 1);
}

static void ih_bare(uint8_t* c, int d)
{
    int ca = cb_prop(c, "AttachChildren");
    if (!ca || d > 12)
        return;
    char n[90];
    cb_name(c, n);
    uint8_t p[16] = {0};
    if (!cb_is(c, "ShapeComponent") && !strstr(n, "Grip") && !strstr(n, "Highlight"))
        de_call(c, "SetHiddenInGame", p);
    uint8_t** l = *(uint8_t***)(c + ca);
    int m = *(int32_t*)(c + ca + 8);
    for (int i = 0; l && i < m && i < 200; i++)
        if (l[i] && obj_alive(l[i]))
            ih_bare(l[i], d + 1);
}

static void sm_hide(uint8_t* a)
{
    uint8_t* r = *(uint8_t**)(a + 0x138);
    if (!r || !obj_alive(r) || !sm_shown(r, 0))
        return;
    int e = ih_find(a);
    if (e < 0)
    {
        for (int i = 0; i < 96 && e < 0; i++)
            if (!ih[i].a || !obj_alive(ih[i].a))
                e = i;
        if (e < 0)
            e = ih_at++ % 96;
        ih[e].a = a;
        ih[e].id = sm_id(a);
        ih[e].n = 0;
    }
    ih_note(r, e, 0);
    uint8_t p[16] = {1, 1};
    de_call(r, "SetHiddenInGame", p);
}

static void sm_show(uint8_t* a)
{
    uint8_t* r = *(uint8_t**)(a + 0x138);
    if (!r || !obj_alive(r))
        return;
    int e = ih_find(a);
    if (e < 0)
    {
        ih_bare(r, 0);
        return;
    }
    for (int i = 0; i < ih[e].n; i++)
        if (ih[e].c[i] && obj_alive(ih[e].c[i]) && sm_id(ih[e].c[i]) == ih[e].ci[i])
        {
            uint8_t p[16] = {0};
            de_call(ih[e].c[i], "SetHiddenInGame", p);
        }
    ih[e].a = NULL;
    ih[e].n = 0;
    for (int i = 0; i < 96; i++)
    {
        uint8_t* b = ih[i].a;
        if (!b || b == a || !obj_alive(b) || ih_find(b) != i)
            continue;
        uint8_t* c = *(uint8_t**)(b + 0x138);
        for (int k = 0; c && obj_alive(c) && k < 6; k++)
        {
            if (*(uint8_t**)(c + 0x20) == a)
            {
                sm_show(b);
                break;
            }
            c = de_member(c, "AttachParent");
        }
    }
}

static int sm_worn(uint8_t* a, uint8_t* pw)
{
    uint8_t* c = *(uint8_t**)(a + 0x138);
    for (int i = 0; c && obj_alive(c) && i < 8; i++)
    {
        uint8_t* o = *(uint8_t**)(c + 0x20);
        if (o == pw)
            return 1;
        if (o && o != a && obj_alive(o) && cb_is(o, "TWDPlayerInventorySlot"))
            return 1;
        c = de_member(c, "AttachParent");
    }
    return 0;
}

static void sm_held(uint8_t* o, uint8_t* pw, uint8_t** had)
{
    static int il, ir;
    if (!ir)
    {
        il = cb_prop(o, "ItemL");
        ir = cb_prop(o, "ItemR");
        if (!il || !ir)
        {
            ir = 0;
            return;
        }
    }
    uint8_t* it[2] = {*(uint8_t**)(o + il), *(uint8_t**)(o + ir)};
    for (int i = 0; i < 2; i++)
    {
        uint8_t* w = had[i];
        if (!w || w == it[0] || w == it[1])
            continue;
        if (obj_alive(w) && !sm_worn(w, pw))
            sm_show(w);
        had[i] = NULL;
    }
    for (int i = 0; i < 2; i++)
    {
        if (it[i] && !obj_alive(it[i]))
            it[i] = NULL;
        if (it[i] != had[i])
        {
            had[i] = it[i];
            if (it[i] && cb_held_by(it[i]) != gu_pawn())
                sm_hide(it[i]);
        }
    }
}

static void sm_mine(uint8_t* me)
{
    for (int i = 0; i < 96; i++)
        if (ih[i].a && obj_alive(ih[i].a) && ih_find(ih[i].a) == i && cb_held_by(ih[i].a) == me)
        {
            static int said;
            char n[80];
            if (said++ < 10)
                cb_name(*(uint8_t**)(ih[i].a + 0x10), n);
            sm_show(ih[i].a);
        }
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
        if (l.d[i] && l.d[i] != o && obj_alive(l.d[i]) && !cb_is(l.d[i], "Pawn"))
            sm_hide(l.d[i]);
    float *b = wa_loc(pw), *c = wa_loc(me);
    if (!b || !c)
        return;

    static struct
    {
        uint8_t* p;
        DWORD t;
    } lk[8];

    DWORD tn = GetTickCount();
    int e = 0;
    while (e < 7 && lk[e].p && lk[e].p != pw)
        e++;
    if (lk[e].p == pw && tn - lk[e].t < 250)
        return;
    lk[e].p = pw;
    lk[e].t = tn;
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
    static const uint8_t put[5] = {0x06, 0xD0, 0x05, 0x00, 0x00};
    static const int pa[4] = {839, 4541, 2658, 3261};
    static const uint8_t past[2][5] = {{0x06, 0xCE, 0x0A, 0x00, 0x00}, {0x06, 0x29, 0x0D, 0x00, 0x00}};
    for (int i = 0; i < 4; i++)
        if (s[pa[i]] != s[839] || i < 2 && s[pa[i] - 14] != 0x07)
        {
            return 2;
        }
    if (memcmp(s + 7090, end, 5) || s[3768] != 0x0F || s[7095] != 0x04)
    {
        return 2;
    }
    static const int hs[5][2] = {{2319, 2353}, {2531, 2565}, {2922, 2956}, {3134, 3168}, {3734, 3768}};
    for (int i = 1; i < 5; i++)
        if (s[hs[i][0]] != s[hs[0][0]])
        {
            return 2;
        }
    for (int i = 0; i < 5; i++)
    {
        s[hs[i][0]] = 6;
        memcpy(s + hs[i][0] + 1, &hs[i][1], 4);
    }
    memcpy(s + 3768, go, 5);
    for (int i = 0; i < 2; i++)
        memcpy(s + pa[i], put, 5);
    for (int i = 0; i < 2; i++)
        memcpy(s + pa[i + 2], past[i], 5);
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

static int pm_frame(const float* w, const float* i, const float* m, const float* k, HiTf* o)
{
    float x[3], y[3], z[3];
    for (int j = 0; j < 3; j++)
    {
        x[j] = m[j] - w[j];
        y[j] = i[j] - k[j];
        o->p[j] = w[j] * .5f + (i[j] + k[j]) * .25f;
    }
    float l = v_len(x);
    if (l < 1)
        return 0;
    for (int j = 0; j < 3; j++)
        x[j] /= l;
    float d = v_dot(x, y);
    for (int j = 0; j < 3; j++)
        y[j] -= x[j] * d;
    l = v_len(y);
    if (l < .5f)
        return 0;
    for (int j = 0; j < 3; j++)
        y[j] /= l;
    z[0] = x[1] * y[2] - x[2] * y[1];
    z[1] = x[2] * y[0] - x[0] * y[2];
    z[2] = x[0] * y[1] - x[1] * y[0];
    float t = x[0] + y[1] + z[2], q[4];
    if (t > 0)
    {
        float s = sqrtf(t + 1) * 2;
        q[3] = s / 4;
        q[0] = (y[2] - z[1]) / s;
        q[1] = (z[0] - x[2]) / s;
        q[2] = (x[1] - y[0]) / s;
    }
    else if (x[0] > y[1] && x[0] > z[2])
    {
        float s = sqrtf(1 + x[0] - y[1] - z[2]) * 2;
        q[3] = (y[2] - z[1]) / s;
        q[0] = s / 4;
        q[1] = (y[0] + x[1]) / s;
        q[2] = (z[0] + x[2]) / s;
    }
    else if (y[1] > z[2])
    {
        float s = sqrtf(1 + y[1] - x[0] - z[2]) * 2;
        q[3] = (z[0] - x[2]) / s;
        q[0] = (y[0] + x[1]) / s;
        q[1] = s / 4;
        q[2] = (z[1] + y[2]) / s;
    }
    else
    {
        float s = sqrtf(1 + z[2] - x[0] - y[1]) * 2;
        q[3] = (x[1] - y[0]) / s;
        q[0] = (z[0] + x[2]) / s;
        q[1] = (z[1] + y[2]) / s;
        q[2] = s / 4;
    }
    memcpy(o->q, q, 16);
    o->s[0] = o->s[1] = o->s[2] = 1;
    o->p[3] = o->s[3] = 0;
    return 1;
}

static int pm_own(int d, HiTf* o)
{
    ObT x[4];
    static const int k[4] = {0, 1, 4, 10};
    if (!vb_rig(d))
        return 0;
    for (int i = 0; i < 4; i++)
        if (!vb_r[d].have[k[i]] || !ob_sock_w(vb_r[d].rig, vb_r[d].b[k[i]], &x[i]))
            return 0;
    return pm_frame(x[0].t, x[1].t, x[2].t, x[3].t, o);
}

static int pm_av(uint8_t* av, int d, HiTf* o)
{
    static const char* const n[2][4] = {{"hand_l", "index_01_l", "middle_01_l", "pinky_01_l"},
                                        {"hand_r", "index_01_r", "middle_01_r", "pinky_01_r"}};
    ObT x[4];
    for (int i = 0; i < 4; i++)
        if (!ob_sock_w(av, gu_name(n[d][i]), &x[i]))
            return 0;
    return pm_frame(x[0].t, x[1].t, x[2].t, x[3].t, o);
}

static void sm_join(const HiTf* a, const HiTf* b, HiTf* o)
{
    HiTf r;
    memset(&r, 0, sizeof r);
    float v[3];
    hi_mul(b->q, a->q, r.q);
    for (int i = 0; i < 3; i++)
        v[i] = a->p[i] * b->s[i];
    hi_turn(b->q, v, 0, r.p);
    for (int i = 0; i < 3; i++)
    {
        r.p[i] += b->p[i];
        r.s[i] = a->s[i] * b->s[i];
    }
    *o = r;
}

static void sm_turn(const float* v, float* q)
{
    float p = v[0] * .00872665f, y = v[1] * .00872665f, l = v[2] * .00872665f, sp = sinf(p), cp = cosf(p), sy = sinf(y), cy = cosf(y),
          sr = sinf(l), cr = cosf(l);
    q[0] = cr * sp * sy - sr * cp * cy;
    q[1] = -cr * sp * cy - sr * cp * sy;
    q[2] = cr * cp * sy - sr * sp * cy;
    q[3] = cr * cp * cy + sr * sp * sy;
}

static int sm_sent_at(uint8_t* h, const HiTf* item, HiTf* o)
{
    memset(o, 0, sizeof *o);
    o->s[0] = o->s[1] = o->s[2] = 1;
    float v[4] = {0};
    if (g_is_flat)
    {
        uint8_t* cm = gu_pc() ? de_member(gu_pc(), "PlayerCameraManager") : NULL;
        if (!cm || !sc_vec(cm, "GetCameraRotation", v))
            return 0;
        memcpy(o->p, item->p, 12);
        sm_turn(v, o->q);
        return 1;
    }

    static struct
    {
        uint8_t *h, *m;
    } c[2];

    int k = c[1].h == h;
    if (c[k].h != h || !c[k].m || !obj_alive(c[k].m))
    {
        k = sc_hand(1) == h;
        uint8_t* hm = de_member(h, "HandMesh");
        uint8_t* cl = hm && obj_alive(hm) ? *(uint8_t**)(hm + 0x10) : NULL;
        char b[80];
        while (cl && strcmp(cb_name(cl, b), "SkeletalMeshComponent"))
            cl = *(uint8_t**)(cl + 0x40);
        uint8_t p[64] = {0};
        if (!cl)
            return 0;
        *(uint8_t**)p = cl;
        uint8_t* f = de_method(h, "GetComponentByClass");
        if (!f)
            return 0;
        o_PE(h, f, p);
        c[k].h = h;
        c[k].m = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
        static int said;
        if (said++ < 4)
            (void)(c[k].m ? cb_name(c[k].m, b) : "nothing");
        if (!c[k].m)
            return 0;
    }
    uint8_t* mc = hn_ptr(h, "GetMotionController", 0);
    if (!mc || !sc_vec(c[k].m, "K2_GetComponentLocation", o->p) || !sc_vec(mc, "K2_GetComponentRotation", v))
        return 0;
    o->p[3] = 0;
    sm_turn(v, o->q);
    return 1;
}

static void sm_way(int i, uint8_t* it, const HiTf* palm, const HiTf* sent, HiTf* r)
{
    static struct
    {
        uint8_t* o;
        HiTf q;
        int bad;
        float s[3];
    } f[2];

    HiTf q;
    sm_back(palm, sent, &q);
    if (hn_gap(q.p, (float[3]){0}) > 31)
        return;
    float d = 0;
    for (int j = 0; j < 4; j++)
        d += q.q[j] * f[i].q.q[j];
    int far2 = fabsf(d) < .97f || hn_gap(q.p, f[i].q.p) > 8;
    if (f[i].o != it || far2 && ++f[i].bad > 3)
    {
        f[i].o = it;
        f[i].q = q;
        f[i].bad = 0;
        f[i].s[0] = 0;
    }
    else if (!far2)
    {
        f[i].bad = 0;
        float l = 0;
        for (int j = 0; j < 4; j++)
        {
            f[i].q.q[j] = f[i].q.q[j] * .6f + q.q[j] * (d < 0 ? -.4f : .4f);
            l += f[i].q.q[j] * f[i].q.q[j];
        }
        l = 1 / sqrtf(l);
        for (int j = 0; j < 4; j++)
            f[i].q.q[j] *= l;
        for (int j = 0; j < 3; j++)
            f[i].q.p[j] = f[i].q.p[j] * .6f + q.p[j] * .4f;
    }
    float s = f[i].q.q[3] < 0 ? -1.f : 1.f, n[3];
    int mv = f[i].s[0] == 0;
    for (int j = 0; j < 3; j++)
    {
        int a = (int)((f[i].q.q[j] * s + 1) * 1023.5f + .5f), b = (int)((f[i].q.p[j] + 32) * 32 + .5f);
        a = a < 0 ? 0 : a > 2047 ? 2047 : a;
        b = b < 0 ? 0 : b > 2047 ? 2047 : b;
        n[j] = 8388608.f + (float)(a * 2048 + b);
        if (!mv)
        {
            int w = (int)(f[i].s[j] - 8388608.f);
            if (abs(w / 2048 - a) > 6 || abs(w % 2048 - b) > 8)
                mv = 1;
        }
    }
    if (mv)
        memcpy(f[i].s, n, 12);
    memcpy(r->s, f[i].s, 12);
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
        if (cb_is(o, "SDIHeldActor") && wa_bit(o, "bHidden") != 1 && *(uint8_t**)(o + 0x138) && sm_shown(*(uint8_t**)(o + 0x138), 0) &&
            hi_tf(o, "GetTransform", &t))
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

static int sm_flat = 1;

static uint8_t* hn_item(uint8_t* me, int d)
{
    uint8_t* h = hi_hand(me, d);
    uint8_t* o = h && obj_alive(h) ? hn_ptr(h, "GetGripActor", 0) : NULL;
    if (o && obj_alive(o))
        return o;
    if (!g_is_flat || !sm_flat)
        return NULL;
    o = de_member(me, d ? "RepRightHandHeldActor" : "RepLeftHandHeldActor");
    return o && obj_alive(o) && cb_held_by(o) == me ? o : NULL;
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
        for (uint8_t* q = *(uint8_t**)(st + 0x50); !CB_BAD(q); q = *(uint8_t**)(q + 0x20))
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
        g[i] = hn_item(me, i);
        if (g[i] && (cb_is(g[i], "Pawn") || cb_is(g[i], "BP_Recipe_C")))
            g[i] = NULL;
    }
    if (g[1] == g[0])
        g[1] = NULL;
    for (int i = 0; i < 2; i++)
    {
        HiTf h;
        int own = 1;
        if (!g[i] || !hi_tf(g[i], "GetTransform", &w))
            continue;
        if (!pm_own(i, &h) || hn_gap(h.p, w.p) > 120)
        {
            own = 0;
            sm_join(&(HiTf){{0, 0, 0, 1}, {5.2f, 0, 0, 0}, {1, 1, 1, 0}}, &w, &h);
        }
        sm_under(g[i], &h, i + 1, 0, g);
        sm_back(&w, &h, &r);
        {
            HiTf se;
            if (own && sm_sent_at(hi_hand(me, i), &w, &se))
                sm_way(i, g[i], &h, &se, &r);
        }
        sm_add(g[i], &r, i + 1);
    }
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
        for (int j = 0; j < 3; j++)
            e += fabsf(sm_i[i].r.s[j] - sm_was[i].r.s[j]) * 50;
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

static int sm_walk = -1;
#define SM_LIE 1

static int sm_feet(uint8_t* o)
{
    uint8_t* f = de_method(o, "ExecuteUbergraph_BP_MPPlayerSync");
    uint8_t* s = f ? *(uint8_t**)(f + 0x60) : NULL;
    int n = f ? *(int32_t*)(f + 0x68) : 0;
    static const uint8_t bk[5] = {0x06, 0x20, 0x02, 0x00, 0x00}, go[5] = {0x06, 0xA3, 0x21, 0x00, 0x00};
    if (!s || n < 8652 || n > 8656)
    {
        return 0;
    }
    if (!memcmp(s + 8186, go, 5))
        return 1;
    if (memcmp(s + 8181, bk, 5) || s[8186] != 0x0F || s[8639] != 0x4D)
    {
        return 0;
    }
    memcpy(s + 8186, go, 5);
    return 1;
}

static float sm_yaw(float a)
{
    while (a > 180)
        a -= 360;
    while (a < -180)
        a += 360;
    return a;
}

static void sm_body(SmP* p)
{
    static uint8_t *mv, *gr;
    static int ml, mr, mt;
    uint8_t *av = de_member(p->o, "Avatar"), *pw = de_member(p->o, "OwnerChar");
    if (!av || !pw || !obj_alive(av) || !obj_alive(pw))
        return;
    uint8_t* ms = de_member(pw, "Mesh");
    if (!ms || !obj_alive(ms))
        return;
    {
        static uint8_t* bc;
        static uint64_t bi;
        uint8_t* k = *(uint8_t**)(p->o + 0x10);
        if (sm_walk < 0 || k != bc || sm_id(k) != bi)
        {
            bc = k;
            bi = sm_id(k);
            sm_walk = sm_feet(p->o);
        }
    }
    if (!sm_walk)
        return;
    p->pw = pw;
    if (SM_LIE && tg_dead(pw))
    {
        p->stand = 0;
        p->walk = 0;
        p->vel[0] = p->vel[1] = p->vsum[0] = p->vsum[1] = p->vdt = 0;
        sm_put(p);
        return;
    }
    if (!mv)
    {
        mv = ob_fn(av, "K2_SetWorldLocationAndRotation");
        gr = ob_fn(ms, "K2_GetComponentRotation");
        if (!mv || !gr)
        {
            mv = NULL;
            return;
        }
        ml = ob_at(mv, "NewLocation");
        mr = ob_at(mv, "NewRotation");
        mt = ob_at(mv, "bTeleport");
    }
    LARGE_INTEGER now;
    sm_clock(&now);
    float dt = p->stand ? (float)((now.QuadPart - p->bt.QuadPart) / (double)sm_f.QuadPart) : 1, rdt = dt, was[2] = {p->at[0], p->at[1]};
    int stood = p->stand;
    p->bt = now;
    if (dt > .2f)
        dt = 1;
    float l[3], r[4] = {0}, q[2], *h = p->cur[0].t;
    fo_spot(ms, l);
    o_PE(ms, gr, r);
    q[0] = l[0] - h[0];
    q[1] = l[1] - h[1];
    uint8_t v[64] = {0};
    de_call(pw, "GetVelocity", v);
    float *u = (float*)v, sp = sqrtf(u[0] * u[0] + u[1] * u[1]), hs = sqrtf(p->hv[0] * p->hv[0] + p->hv[1] * p->hv[1]) * 1000,
          g = 1 - expf(-dt * 15), d = sqrtf(q[0] * q[0] + q[1] * q[1]);
    int go = sp > 25 || hs > 40;
    p->calm = go ? 0 : p->calm + dt;
    p->away = d > 220 && !go ? p->away + dt : 0;
    int off = !p->ok || tg_dead(pw) || p->away > 1.5f || d > 1500;
    for (int i = 0; i < 3; i++)
    {
        p->rot[i] = p->stand && !off ? sm_yaw(p->rot[i] + sm_yaw(r[i] - p->rot[i]) * g) : r[i];
        if (i == 2)
            p->at[i] = p->stand && !off && fabsf(l[i] - p->at[i]) < 250 ? p->at[i] + (l[i] - p->at[i]) * g : l[i];
    }
    float cs = cosf(p->rot[1] * .0174533f), sn = sinf(p->rot[1] * .0174533f), lo[2] = {-q[0] * cs - q[1] * sn, q[0] * sn - q[1] * cs};
    if (!p->stand && !off)
        for (int i = 0; i < 2; i++)
            p->off[i] = d < 60 ? lo[i] : 0;
    if (p->calm > .7f && d < 90)
        for (int i = 0; i < 2; i++)
            p->off[i] += (lo[i] - p->off[i]) * (1 - expf(-dt / .35f));
    p->stand = 1;
    p->walk += ((go && !off ? 1.f : 0.f) - p->walk) * (1 - expf(-dt / (go ? .06f : .25f)));
    if (off)
        p->walk = 0;
    float wo[2] = {p->off[0] * cs - p->off[1] * sn, p->off[0] * sn + p->off[1] * cs};
    for (int i = 0; i < 2; i++)
    {
        p->by[i] = 0;
        p->at[i] = off ? l[i] : h[i] - wo[i];
    }
    uint8_t b[512] = {0};
    memcpy(b + ml, p->at, 12);
    memcpy(b + mr, p->rot, 12);
    b[mt] = 1;
    o_PE(av, mv, b);
    sm_put(p);
    if (off || !stood || rdt > .5f || rdt <= 0)
    {
        p->vel[0] = p->vel[1] = p->vsum[0] = p->vsum[1] = p->vdt = 0;
        return;
    }
    p->vdt += rdt;
    for (int i = 0; i < 2; i++)
        p->vsum[i] += p->at[i] - was[i];
    if (p->vdt < .05f)
        return;
    float vk = 1 - expf(-p->vdt / .09f);
    for (int i = 0; i < 2; i++)
    {
        p->vel[i] += (p->vsum[i] / p->vdt - p->vel[i]) * vk;
        p->vsum[i] = 0;
    }
    p->vdt = 0;
}

static uint8_t *sm_tk, *sm_an;
static int sm_ac;

static void sm_keep(uint8_t* o, uint8_t* pw)
{
    uint8_t *f = de_method(o, "ReceiveTick"), *av = de_member(o, "Avatar"), *ms = de_member(pw, "Mesh"),
            *ai = av && obj_alive(av) ? sm_obj(av, "GetAnimInstance") : NULL, *g = ai ? de_method(ai, "BlueprintUpdateAnimation") : NULL;
    if (f && f != sm_tk)
    {
        sm_tk = f;
    }
    if (g && g != sm_an)
    {
        sm_an = g;
    }
    static int vt, pa, no;
    for (int k = 0; k < 2; k++)
    {
        uint8_t* m = k ? av : ms;
        if (!m || !obj_alive(m))
            continue;
        if (!vt)
        {
            vt = cb_prop(m, "VisibilityBasedAnimTickOption");
            pa = ob_byte(m, "bPauseAnims");
            no = ob_byte(m, "bNoSkeletonUpdate");
        }
        int bad = 0;
        if (vt && m[vt] != 0)
        {
            bad = 1 + m[vt];
            m[vt] = 0;
        }
        if (pa > 0 && ob_bool(m, pa))
        {
            bad |= 16;
            m[pa >> 8] &= (uint8_t) ~(pa & 255);
        }
        if (no > 0 && ob_bool(m, no))
        {
            bad |= 32;
            m[no >> 8] &= (uint8_t) ~(no & 255);
        }
        uint8_t q[16] = {0};
        if (de_call(m, "IsComponentTickEnabled", q) && !q[0])
        {
            bad |= 64;
            memset(q, 0, 16);
            q[0] = 1;
            de_call(m, "SetComponentTickEnabled", q);
        }
        static int said;
    }
}

static float* (*o_AnVel)(uint8_t*, float*, uint8_t*);

static float* h_AnVel(uint8_t* an, float* out, uint8_t* who)
{
    float* r = o_AnVel(an, out, who);
    if (!sm_live || !who || GetCurrentThreadId() != g_main_tid)
        return r;
    for (int i = 0; i < 8; i++)
    {
        SmP* p = &sm_p[i];
        if (p->pw != who || !p->o || !p->stand)
            continue;
        float sp = sqrtf(p->vel[0] * p->vel[0] + p->vel[1] * p->vel[1]);
        if (sp < 22)
        {
            r[0] = r[1] = 0;
            return r;
        }
        r[0] = p->vel[0];
        r[1] = p->vel[1];
        uint8_t* mv = de_member(who, "CharacterMovement");
        if (mv && !sm_ac)
            sm_ac = cb_prop(mv, "Acceleration");
        if (g_client && mv && sm_ac)
        {
            float* a = (float*)(mv + sm_ac);
            a[0] = r[0] / sp * 500;
            a[1] = r[1] / sp * 500;
            a[2] = 0;
        }
        return r;
    }
    return r;
}

static void sm_vel_hook(void)
{
    static const uint8_t p[15] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x49, 0x8B, 0x00, 0x49, 0x8B, 0xC8, 0x48, 0x8B, 0xDA};
    hook_fn("OtherPlayersWalk", 0x1F5E530, p, 15, (void*)h_AnVel, (void**)&o_AnVel);
}

static void sm_hold(void)
{
    sm_clk = 0;
    sm_end = GetTickCount();
    static uint8_t* mv;
    static int ml, mr, mt;
    for (int i = 0; i < 8; i++)
    {
        SmP* p = &sm_p[i];
        if (!p->o || !p->ok || !p->stand || !obj_alive(p->o) || sm_walk <= 0)
            continue;
        uint8_t* av = de_member(p->o, "Avatar");
        if (!av || !obj_alive(av))
            continue;
        float l[3];
        fo_spot(av, l);
        if (hn_gap(l, p->at) < .05f)
            continue;
        if (!mv)
        {
            mv = ob_fn(av, "K2_SetWorldLocationAndRotation");
            if (!mv)
                return;
            ml = ob_at(mv, "NewLocation");
            mr = ob_at(mv, "NewRotation");
            mt = ob_at(mv, "bTeleport");
        }
        uint8_t b[512] = {0};
        memcpy(b + ml, p->at, 12);
        memcpy(b + mr, p->rot, 12);
        b[mt] = 1;
        o_PE(av, mv, b);
    }
}

static void sm_tall(SmP* p)
{
    uint8_t* pw = de_member(p->o, "OwnerChar");
    uint8_t* ms = pw && obj_alive(pw) ? de_member(pw, "Mesh") : NULL;
    ObT h;
    if (!ms || !obj_alive(ms) || tg_dead(pw) || !ob_sock_w(ms, gu_name("head"), &h))
        return;
    LARGE_INTEGER n;
    QueryPerformanceCounter(&n);
    float dt = p->tt.QuadPart ? (float)((n.QuadPart - p->tt.QuadPart) / (double)sm_f.QuadPart) : 1;
    p->tt = n;
    if (dt > .2f)
        dt = .2f;
    float d = p->cur[0].t[2] - h.t[2], e = d - p->tall;
    p->low = e;
    if (fabsf(d) > 130)
        return;
    if (p->seen < 30)
    {
        p->tall = p->seen && e < 0 ? p->tall : d;
        p->seen++;
    }
    else
    {
        p->sat = e < -14 ? p->sat + dt : 0;
        if (e > 6)
            p->sure = 0;
        else if (e > -14)
            p->sure += dt;
        p->tall += e * (e > 0                               ? 1 - expf(-dt / .5f)
                        : e > -14                           ? 1 - expf(-dt / 3)
                        : p->sat > (p->sure > 20 ? 900 : 6) ? 1 - expf(-dt / 4)
                                                            : 0);
    }
    float v = p->tall < -45 ? -45 : p->tall > 45 ? 45 : p->tall;
    p->lift = 5 - v;
}

static void sm_see(uint8_t* o, uint8_t* f)
{
    {
        static uint8_t *cf, *cm;
        static DWORD ct;
        DWORD n = GetTickCount();
        if (n - ct > 500)
        {
            ct = n;
            uint8_t* pc = gu_pc();
            cm = pc && obj_alive(pc) ? de_member(pc, "PlayerCameraManager") : NULL;
            uint8_t* g = cm && obj_alive(cm) ? de_method(cm, "BlueprintUpdateCamera") : NULL;
            cf = g;
        }
        if (cf && f == cf && o == cm)
        {
            static int once;
            sm_hold();
            return;
        }
    }
    uint8_t *tk = sm_tk, *an = sm_an;
    static int in;
    if (in)
        return;
    int hit = 0;
    if (f == an && an)
        hit = 1;
    else
        for (int i = 0; i < 8; i++)
            if (sm_p[i].o == o)
            {
                hit = f == tk && tk ? 2 : 0;
                break;
            }
    if (!hit)
        return;
    in = 1;
    LARGE_INTEGER mx0, mx1;
    QueryPerformanceCounter(&mx0);
    for (int i = 0; i < 8; i++)
    {
        SmP* p = &sm_p[i];
        if (!p->ok || !p->o || hit == 2 && p->o != o || !obj_alive(p->o))
            continue;
        int d = 0;
        for (int j = 0; j < 3; j++)
            if (memcmp(p->o + sm_off[j], &p->put[j], 28))
                d = 1;
        if (d || hit == 2)
        {
            LARGE_INTEGER n;
            sm_clock(&n);
            sm_pose(p, &n);
        }
        if (hit == 2)
        {
            sm_tall(p);
            sm_body(p);
        }
        else
        {
            uint8_t* av = de_member(p->o, "Avatar");
            if (av && obj_alive(av) && de_member(av, "AnimScriptInstance") == o)
                sm_body(p);
        }
    }
    in = 0;
    QueryPerformanceCounter(&mx1);
    g_mod_x += mx1.QuadPart - mx0.QuadPart;
}

static int sm_dis;

static void sm_tick(void)
{
    sm_live = 0;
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
    sm_clock(&now);
    DWORD ms = GetTickCount();
    cl_tick(me);
    sm_live = 1;
    ps_hear();
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* o = g_sk[SK_SYNC][i];
        if (!obj_alive(o) || actor_world(o) != actor_world(me))
            continue;
        if (de_member(o, "Owner") == gu_pc())
        {
            ps_say(o, me);
            sm_stamp(o);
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
        cl_one(o, me);
        cl_hold(o);
        SmP* p = sm_slot(o);
        if (!p)
            continue;
        {
            static DWORD kt[8];
            int e = (int)(p - sm_p);
            if (ms - kt[e] > 400)
            {
                kt[e] = ms;
                sm_keep(o, pw);
            }
        }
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
        if (g_hosting && p->tick == 1)
            sm_real(p);
        if (p->tick == 1)
            sm_held(o, pw, p->had);
        if (p->tick == 1 && ms - p->hide >= 70)
        {
            p->hide = ms;
            sm_cover(o, pw, me);
            for (int j = 0; j < 2; j++)
                if (p->had[j] && obj_alive(p->had[j]) && cb_held_by(p->had[j]) != me)
                    sm_hide(p->had[j]);
            sm_mine(me);
        }
    }
}
