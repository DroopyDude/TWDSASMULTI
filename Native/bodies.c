// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    uint8_t *o, *w;
    DWORD died, t, calm;
    int on, far1, n, loose, still, kicks;
    uint8_t col[2];
    float off, tol;
    DWORD go, again, close, kick, cp, jump;
    float p[3], a[3];
} DyOne;

#define DY_MAX 40
static DyOne dy_l[DY_MAX];
#define DY_N 18
static const char* const dy_bn[DY_N] = {"pelvis",     "spine_01",   "spine_02",   "spine_03",   "neck_01", "head",
                                        "upperarm_l", "upperarm_r", "lowerarm_l", "lowerarm_r", "hand_l",  "hand_r",
                                        "thigh_l",    "thigh_r",    "calf_l",     "calf_r",     "foot_l",  "foot_r"};
static uint64_t dy_id[DY_N];

static int dy_names(void)
{
    if (!dy_id[0])
        for (int i = DY_N - 1; i >= 0; i--)
            dy_id[i] = gu_name(dy_bn[i]);
    return dy_id[0] != 0;
}

static int dy_bones(uint8_t* o, int on)
{
    static int at;
    if (!at)
    {
        at = cb_prop(o, "RepRagdollBones");
        if (at != 0x560)
        {
            at = -1;
        }
    }
    if (at < 0 || !dy_names())
        return 0;
    uint8_t** d = (uint8_t**)(o + at);
    int32_t* n = (int32_t*)(o + at + 8);
    if (!on)
    {
        if (*n == DY_N && *d && *(uint64_t*)*d == dy_id[0])
        {
            *n = 0;
            return 1;
        }
        return 0;
    }
    if (*n)
        return 0;
    if (!*d || n[1] < DY_N)
    {
        uint8_t* m = sm_mem(*d, 0x50 * DY_N);
        if (!m)
            return 0;
        *d = m;
        n[1] = DY_N;
    }
    memset(*d, 0, 0x50 * DY_N);
    for (int i = 0; i < DY_N; i++)
    {
        *(uint64_t*)(*d + i * 0x50) = dy_id[i];
        *(float*)(*d + i * 0x50 + 0x2C) = 1;
    }
    *n = DY_N;
    return DY_N;
}

static uint8_t* dy_list(uint8_t* o)
{
    uint8_t* z = *(uint8_t**)(o + 0x560);
    return z && *(int32_t*)(o + 0x568) == DY_N && !IsBadReadPtr(z, 0x50 * DY_N) && *(uint64_t*)z == dy_id[0] ? z : NULL;
}

static int dy_share(uint8_t* o, uint8_t* m)
{
    uint8_t* z = dy_list(o);
    if (!z)
        return 0;
    int mv = 0;
    for (int i = 0; i < DY_N; i++)
    {
        ObT x;
        if (!ob_sock_w(m, dy_id[i], &x))
            continue;
        float* p = (float*)(z + i * 0x50 + 0x10);
        float g = 0;
        for (int j = 0; j < 4; j++)
            g += x.q[j] * p[4 + j];
        if (hn_gap(x.t, p) < .6f && fabsf(g) > .9997f)
            continue;
        memcpy(p, x.t, 12);
        memcpy(p + 4, x.q, 16);
        mv++;
    }
    return mv;
}

static void dy_rest(uint8_t* m)
{
    uint8_t p[32] = {0};
    de_call(m, "SetAllPhysicsLinearVelocity", p);
    memset(p, 0, 32);
    de_call(m, "SetAllPhysicsAngularVelocityInDegrees", p);
    uint64_t r = gu_name("pelvis");
    memset(p, 0, 32);
    memcpy(p, &r, 8);
    de_call(m, "PutRigidBodyToSleep", p);
}

static void dy_limp(uint8_t* o, uint8_t* m)
{
    uint8_t* c = de_member(o, "ActiveRagdollComponent");
    if (!c || !obj_alive(c) || fo_flag(c, "IsActive") != 1)
        return;
    int was = wa_bit(c, "bRagdollActive");
    uint8_t p[16] = {0};
    de_call(c, "Deactivate", p);
    memset(p, 0, 16);
    p[0] = 1;
    de_call(m, "SetEnableGravity", p);
    static int said;
    char a[80];
    if (said++ < 40)
        cb_name(o, a);
}

static void dy_loose(uint8_t* m, DyOne* b, int on)
{
    uint8_t *g = de_method(m, "GetCollisionResponseToChannel"), *s = de_method(m, "SetCollisionResponseToChannel");
    if (!g || !s)
        return;
    for (int c = 0; c < 2; c++)
    {
        uint8_t p[32] = {0};
        if (on)
        {
            p[0] = (uint8_t)c;
            o_PE(m, g, p);
            b->col[c] = p[*(uint16_t*)(g + 0xB8)];
        }
        memset(p, 0, 32);
        p[ob_at(s, "Channel")] = (uint8_t)c;
        p[ob_at(s, "NewResponse")] = on ? 0 : b->col[c];
        o_PE(m, s, p);
    }
    uint8_t q[16] = {0};
    q[0] = !on;
    de_call(m, "SetEnableGravity", q);
    b->loose = on;
    b->still = 0;
}

static void dy_push(uint8_t* m, const char* fn, const char* arg, const float* v, uint64_t bone)
{
    uint8_t* f = de_method(m, fn);
    if (!f)
        return;
    uint8_t q[64] = {0};
    memcpy(q + ob_at(f, arg), v, 12);
    memcpy(q + ob_at(f, "BoneName"), &bone, 8);
    o_PE(m, f, q);
}

static float dy_drive(uint8_t* m, uint64_t bone, const float* p, const float* t, float cap)
{
    ObT x;
    if (!ob_sock_w(m, bone, &x))
        return -1;
    float v[3], a[4], c[4] = {-x.q[0], -x.q[1], -x.q[2], x.q[3]};
    for (int j = 0; j < 3; j++)
        v[j] = (p[j] - x.t[j]) * 13;
    float l = v_len(v);
    if (l > cap)
        for (int j = 0; j < 3; j++)
            v[j] *= cap / l;
    a[0] = t[3] * c[0] + t[0] * c[3] + t[1] * c[2] - t[2] * c[1];
    a[1] = t[3] * c[1] - t[0] * c[2] + t[1] * c[3] + t[2] * c[0];
    a[2] = t[3] * c[2] + t[0] * c[1] - t[1] * c[0] + t[2] * c[3];
    a[3] = t[3] * c[3] - t[0] * c[0] - t[1] * c[1] - t[2] * c[2];
    if (a[3] < 0)
        for (int j = 0; j < 4; j++)
            a[j] = -a[j];
    float s = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), e[3] = {0};
    if (s > 1e-4f)
    {
        float d = 2 * atan2f(s, a[3]) * 57.29578f * 11;
        if (d > 1400)
            d = 1400;
        for (int j = 0; j < 3; j++)
            e[j] = a[j] / s * d;
    }
    dy_push(m, "SetPhysicsLinearVelocity", "NewVel", v, bone);
    dy_push(m, "SetPhysicsAngularVelocityInDegrees", "NewAngVel", e, bone);
    return hn_gap(p, x.t);
}

static void dy_follow(uint8_t* o, uint8_t* m, DyOne* b, DWORD now)
{
    uint8_t* z = dy_list(o);
    float* r = z ? (float*)(z + 0x10) : NULL;
    if (!z || fabsf(r[0]) + fabsf(r[1]) + fabsf(r[2]) < 1)
    {
        if (b->loose)
            dy_loose(m, b, 0);
        return;
    }
    float worst = 0, w0 = 0;
    for (int i = 0; i < DY_N; i++)
    {
        ObT x;
        float* p = (float*)(z + i * 0x50 + 0x10);
        if (!ob_sock_w(m, dy_id[i], &x))
            continue;
        float g = hn_gap(x.t, p);
        if (!i)
            w0 = g;
        if (i && hn_gap(p, r) > 220)
            continue;
        if (g > worst)
            worst = g;
    }
    b->off = worst;
    if (!b->loose)
    {
        if (worst < (now - b->died < 6000 ? 2.5f : 5.f))
            return;
        dy_loose(m, b, 1);
        b->go = now;
    }
    if (worst < 1.4f)
    {
        if (!b->close)
            b->close = now;
        if (!b->still && now - b->close > 250)
        {
            dy_rest(m);
            b->still = 1;
        }
        if (b->still)
            return;
    }
    else
    {
        if (b->still && worst < (b->tol > 4 ? b->tol : 4))
            return;
        if (b->still)
        {
            b->still = 0;
            b->go = now;
            b->tol = 0;
        }
        b->close = 0;
        if (now - b->go > 5000)
        {
            b->still = 1;
            b->tol = worst + 3;
            dy_rest(m);
            return;
        }
    }
    for (int i = 0; i < DY_N; i++)
    {
        float* p = (float*)(z + i * 0x50 + 0x10);
        if (i && hn_gap(p, r) > 220)
            continue;
        dy_drive(m, dy_id[i], p, p + 4, w0 > 350 ? 1e6f : 1600);
    }
}

static void dy_free(uint8_t* o, uint8_t* m, DyOne* b, DWORD now, float mv)
{
    ObT x;
    if (b->kicks >= 6 || now - b->died < 1200 || now - b->kick < 1300 || mv > 7 || !ob_sock_w(m, dy_id[0], &x))
        return;
    float lo = x.t[2], best = -1, by = 0;
    int low = 0;
    for (int i = 1; i < DY_N; i++)
    {
        ObT y;
        if (ob_sock_w(m, dy_id[i], &y) && hn_gap(y.t, x.t) < 160 && y.t[2] < lo)
            lo = y.t[2];
    }
    for (int i = 0; i < 12; i++)
    {
        float y = i * .5235988f, cx = cosf(y), cy = sinf(y), s[3] = {x.t[0], x.t[1], x.t[2] + 14},
              e[3] = {s[0] + cx * 170, s[1] + cy * 170, s[2]}, d = rm_ahead(s, e);
        if (d > 170)
            d = 170;
        if (d < 100)
            continue;
        float q[3] = {x.t[0] + cx * 95, x.t[1] + cy * 95, x.t[2] + 14}, u[3] = {q[0], q[1], x.t[2] - 200}, k = rm_ahead(q, u) - 14;
        if (k < 42 || k > 170)
            continue;
        low++;
        float sc = d + k * 1.5f;
        if (sc > best)
        {
            best = sc;
            by = y;
        }
    }
    if (best < 0 || low < 7 && x.t[2] - lo < 55)
        return;
    b->kick = now;
    b->kicks++;
    float v[3] = {cosf(by) * (190 + 35 * b->kicks), sinf(by) * (190 + 35 * b->kicks), 60 + 20.f * b->kicks};
    uint8_t p[32] = {0};
    memcpy(p, v, 12);
    de_call(m, "SetAllPhysicsLinearVelocity", p);
    static int said;
    char a[80];
    if (said++ < 40)
        cb_name(o, a);
}

static void dy_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    static int fr;
    fr = now - t >= 100;
    if (!cb_names || !dy_names() || g_solo || !(g_hosting || g_client))
        return;
    if (fr)
        t = now;
    else if (g_hosting)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    static uint64_t root;
    if (!root)
        root = gu_name("pelvis");
    for (int kd = 0; kd < 2; kd++)
        for (int i = 0, sk = kd ? SK_WALKER : SK_NPC; i < g_skn[sk]; i++)
        {
            uint8_t* o = g_sk[sk][i];
            if (!obj_alive(o) || actor_world(o) != w || cb_is(o, "TWDPlayerCharacter"))
                continue;
            DyOne* b = NULL;
            for (int j = 0; j < DY_MAX && !b; j++)
                if (dy_l[j].o == o)
                    b = &dy_l[j];
            int dead = tg_dead(o);
            if (!dead)
            {
                if (b)
                {
                    if (g_hosting)
                        dy_bones(o, 0);
                    memset(b, 0, sizeof *b);
                }
                continue;
            }
            if (!b)
            {
                for (int j = 0; j < DY_MAX && !b; j++)
                    if (!dy_l[j].o || !obj_alive(dy_l[j].o) || dy_l[j].w != w)
                        b = &dy_l[j];
                if (!b)
                {
                    int k = 0;
                    for (int j = 1; j < DY_MAX; j++)
                        if (dy_l[j].died - dy_l[k].died > 0x80000000u)
                            k = j;
                    b = &dy_l[k];
                    uint8_t* om = b->loose ? de_member(b->o, "Mesh") : NULL;
                    if (om && obj_alive(om))
                        dy_loose(om, b, 0);
                }
                memset(b, 0, sizeof *b);
                b->o = o;
                b->w = w;
                b->died = b->t = now;
                char a[80];
                cb_name(o, a);
            }
            uint8_t* h = cb_is(o, "SDIHeldActor") ? cb_held_by(o) : NULL;
            int drag = fo_flag(o, "IsDraggedRagdoll") == 1 || h;
            uint8_t* m = de_member(o, "Mesh");
            if (!m || !obj_alive(m))
                continue;
            int fall = fo_flag(o, "IsRagdollActive") == 1;
            if (fall)
                dy_limp(o, m);
            if (g_hosting)
            {
                if (fall != b->on)
                {
                    b->on = fall;
                    int k = dy_bones(o, fall);
                }
                if (fall)
                {
                    if (dy_share(o, m))
                        b->again = now;
                    if (now - b->again < 1200)
                    {
                        uint8_t q[16] = {0};
                        de_call(o, "ForceNetUpdate", q);
                    }
                }
            }
            if (g_client && fall)
            {
                int mine = drag && (h == me || !h);
                if (mine)
                    b->cp = now;
                if (now - b->cp > 900 || !b->cp)
                    dy_follow(o, m, b, now);
                else if (b->loose)
                    dy_loose(m, b, 0);
            }
            if (now - b->t < 400)
                continue;
            ObT x;
            if (!ob_sock_w(m, root, &x))
                continue;
            float* z = wa_loc(o);
            float mv = hn_gap(x.t, b->p), ma = z ? hn_gap(z, b->a) : 0;
            int seen = b->n++ > 0;
            b->t = now;
            memcpy(b->p, x.t, 12);
            if (z)
                memcpy(b->a, z, 12);
            if (g_hosting && seen && !drag && fall)
                dy_free(o, m, b, now, mv);
            if (g_client)
                continue;
            if (!seen || drag || !fall || now - b->died < 5000)
            {
                b->far1 = 0;
                continue;
            }
            if (mv > 45)
                b->far1++;
            else if (b->far1 > 0 && mv < 5)
                b->far1--;
            if (b->far1 < 4)
                continue;
            b->far1 = 0;
            char a[80];
            static int said;
            cb_name(o, a);
            if (said++ < 10)
                plog("A dead body (%s) kept moving, so it was calmed down", a);
            dy_rest(m);
        }
}
