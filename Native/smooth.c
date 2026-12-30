// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static float hn_gap(const float* a, const float* b);
static uint8_t* hn_ptr(uint8_t* o, const char* fn, int arg);
static void cl_tick(uint8_t* me);
static void cl_one(uint8_t* o, uint8_t* me);
static void cl_hold(uint8_t* o);
#define SM_HIST 32

typedef struct
{
    uint8_t* o;
    ObT raw[3], shown[3], from[3], aim[3];
    ObT put[3];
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

static void sm_grip(SmP* p);
static void sm_real(SmP* p);

static void sm_put(SmP* p)
{
    for (int j = 0; j < 3; j++)
    {
        p->put[j] = p->shown[j];
        p->put[j].t[0] += p->by[0];
        p->put[j].t[1] += p->by[1];
        memcpy(p->o + sm_off[j], &p->put[j], sizeof(ObT));
    }
}

static double sm_now(void)
{
    LARGE_INTEGER q;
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

static void sm_add_pose(SmP* p, double ms)
{
    double ts = ms;
    float x = p->raw[0].s[0];
    int st = x > 1.f && x < 1.0625f;
    if (st)
    {
        double c = (x - 1) * 8388608.;
        double l = p->hn ? p->hs[(p->hw + SM_HIST - 1) % SM_HIST].ts : c;
        ts = p->hn && p->stamp ? l + sm_wrap(c - fmod(l, 524288.)) : c;
    }
    int jump = p->hn && sm_far(&p->raw[0], &p->hs[(p->hw + SM_HIST - 1) % SM_HIST].v[0]) > 250.f * 250.f;
    double last = p->hn ? p->hs[(p->hw + SM_HIST - 1) % SM_HIST].ts : ts;
    if (p->hn && (!!p->stamp != st || ts < last - 1000 || ts > last + 3000 || jump))
        p->hn = 0;
    else if (p->hn && ts <= last)
        return;
    double off = ms - ts;
    if (!p->hn)
    {
        p->base = off;
        if (!p->lag)
            p->lag = 45;
        if (!p->step)
            p->step = 14;
        p->hw = 0;
        p->play = 0;
    }
    else
    {
        double g = ts - last;
        if (g < 200)
            p->step += (g - p->step) * .08;
        if (off < p->base)
            p->base = off;
        else
            p->base += (off - p->base) * .002;
        double w = off - p->base + p->step * 1.6 + 4;
        if (w > 180)
            w = 180;
        p->lag += (w - p->lag) * (w > p->lag ? .25 : .006);
        if (p->lag < 18)
            p->lag = 18;
    }
    p->stamp = (float)st;
    p->hs[p->hw].ts = ts;
    memcpy(p->hs[p->hw].v, p->raw, sizeof p->raw);
    p->hw = (p->hw + 1) % SM_HIST;
    if (p->hn < SM_HIST)
        p->hn++;
}

static int sm_get(SmP* p, double ms)
{
    double want = p->base + p->lag, dt = ms - p->last;
    if (!p->play || dt > 500 || fabs(want - p->play) > 250)
        p->play = want;
    else
    {
        double m = dt * (want > p->play ? .12 : .05), e = want - p->play;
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
    if (b < 0)
    {
        int q = (a + SM_HIST - 1) % SM_HIST;
        double over = at - p->hs[a].ts, g = p->hn > 1 ? p->hs[a].ts - p->hs[q].ts : 0;
        p->late++;
        if (over > 60)
            over = 60;
        if (g > 2 && g < 120)
        {
            for (int j = 0; j < 3; j++)
            {
                sm_mix(&p->hs[q].v[j], &p->hs[a].v[j], 1, &p->cur[j]);
                for (int c = 0; c < 3; c++)
                    p->cur[j].t[c] += (p->hs[a].v[j].t[c] - p->hs[q].v[j].t[c]) * (float)(over / g) * .8f;
            }
            return 1;
        }
        memcpy(p->cur, p->hs[a].v, sizeof p->cur);
        return 1;
    }
    double g = p->hs[b].ts - p->hs[a].ts;
    float k = g > .01 ? (float)((at - p->hs[a].ts) / g) : 1;
    k = k < 0 ? 0 : k > 1 ? 1 : k;
    for (int j = 0; j < 3; j++)
        sm_mix(&p->hs[a].v[j], &p->hs[b].v[j], k, &p->cur[j]);
    return 0;
}

static void sm_play(SmP* p, double ms)
{
    float o[3];
    memcpy(o, p->cur[0].t, 12);
    double dt = ms - p->last;
    int l = sm_get(p, ms);
    if (p->was && !l)
    {
        float d = 0;
        for (int c = 0; c < 3; c++)
        {
            p->fix[c] = o[c] - p->cur[0].t[c];
            d += p->fix[c] * p->fix[c];
        }
        if (d > 250.f * 250.f)
            memset(p->fix, 0, 12);
    }
    p->was = l;
    float k = expf(-(float)(dt > 0 ? dt : 0) / 110.f);
    if (l)
        k = 1;
    for (int c = 0; c < 3; c++)
    {
        p->fix[c] *= k;
        if (l)
            p->fix[c] = 0;
        for (int j = 0; j < 3; j++)
            p->cur[j].t[c] += p->fix[c];
    }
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
        sm_add_pose(p, ms);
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
        if (l.d[i] && l.d[i] != o && obj_alive(l.d[i]) && !cb_is(l.d[i], "Pawn"))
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
    if (sm_walk < 0)
        sm_walk = sm_feet(p->o);
    if (!sm_walk)
        return;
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
    QueryPerformanceCounter(&now);
    float dt = p->stand ? (float)((now.QuadPart - p->bt.QuadPart) / (double)sm_f.QuadPart) : 1;
    p->bt = now;
    if (dt > .2f)
        dt = 1;
    float l[3], r[4] = {0}, q[2], *h = p->cur[0].t;
    fo_spot(ms, l);
    o_PE(ms, gr, r);
    q[0] = l[0] - h[0];
    q[1] = l[1] - h[1];
    int off = !p->ok || fabsf(q[0]) + fabsf(q[1]) > 150 || tg_dead(pw);
    if (off || !p->stand)
    {
        p->off[0] = -q[0];
        p->off[1] = -q[1];
        memcpy(p->rot, r, 12);
        memcpy(p->at, l, 12);
        p->walk = 0;
    }
    uint8_t v[64] = {0};
    de_call(pw, "GetVelocity", v);
    float *u = (float*)v, sp = sqrtf(u[0] * u[0] + u[1] * u[1]), g = 1 - expf(-dt * 15);
    for (int i = 0; i < 3; i++)
    {
        p->rot[i] = sm_yaw(p->rot[i] + sm_yaw(r[i] - p->rot[i]) * g);
        if (i == 2)
            p->at[i] += (l[i] - p->at[i]) * g;
    }
    p->stand = 1;
    int go = !off && sp > 25;
    p->walk += ((go ? 1.f : 0.f) - p->walk) * (1 - expf(-dt / (go ? .06f : .25f)));
    if (off)
        p->walk = 0;
    float k = 1 - expf(-dt / (go ? 1.2f : .2f));
    for (int i = 0; i < 2; i++)
    {
        p->off[i] += (h[i] - l[i] - p->off[i]) * k;
        p->by[i] = 0;
        p->at[i] = h[i] - p->off[i];
    }
    uint8_t b[512] = {0};
    memcpy(b + ml, p->at, 12);
    memcpy(b + mr, p->rot, 12);
    b[mt] = 1;
    o_PE(av, mv, b);
    sm_put(p);
}

static void sm_see(uint8_t* o, uint8_t* f)
{
    static uint8_t *tk, *an;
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
                if (!tk)
                {
                    char n[80];
                    if (!strcmp(cb_name(f, n), "ReceiveTick"))
                    {
                        tk = f;
                        hit = 2;
                    }
                }
                break;
            }
    if (!hit)
        return;
    in = 1;
    for (int i = 0; i < 8; i++)
    {
        SmP* p = &sm_p[i];
        if (!p->ok || !p->o || hit == 2 && p->o != o || !obj_alive(p->o))
            continue;
        if (!an)
        {
            uint8_t* av = de_member(p->o, "Avatar");
            uint8_t* ai = av && obj_alive(av) ? sm_obj(av, "GetAnimInstance") : NULL;
            if (ai)
                an = de_method(ai, "BlueprintUpdateAnimation");
        }
        int d = 0;
        for (int j = 0; j < 3; j++)
            if (memcmp(p->o + sm_off[j], &p->put[j], 28))
                d = 1;
        if (d)
        {
            LARGE_INTEGER n;
            QueryPerformanceCounter(&n);
            sm_pose(p, &n);
        }
        if (hit == 2)
            sm_body(p);
    }
    in = 0;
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
    QueryPerformanceCounter(&now);
    DWORD ms = GetTickCount();
    cl_tick(me);
    sm_live = 1;
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* o = g_sk[SK_SYNC][i];
        if (!obj_alive(o) || actor_world(o) != actor_world(me))
            continue;
        if (de_member(o, "Owner") == gu_pc())
        {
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
        if (p->tick == 1 && ms - p->hide >= 70)
        {
            p->hide = ms;
            sm_cover(o, pw, me);
        }
    }
}
