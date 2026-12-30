// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static struct
{
    uint8_t* o;
    float p[3];
    DWORD t;
} rs_t[SK_MAX];

static uint8_t* rs_c[SK_MAX];
static int rs_cn, rs_n, rs_off, rs_all;

static int rs_bool(uint8_t* c, const char* fn)
{
    uint8_t p[64] = {0};
    uint8_t* f = de_method(c, fn);
    if (!f)
        return -1;
    o_PE(c, f, p);
    return p[*(uint16_t*)(f + 0xB8)] != 0;
}

static void rs_tick(void)
{
    static DWORD t, rt;
    static int at, round;
    if (rs_off || !g_client || g_solo || !cb_names)
        return;
    DWORD now = GetTickCount();
    if (now - t < 20)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    int n = g_skn[SK_PROP], m = n / 25 + 1;
    uint8_t* w = actor_world(me);
    if (at >= n)
    {
        if (now - rt < 600)
            return;
        rt = now;
        at = 0;
        int k = 0;
        for (int i = 0; i < rs_cn; i++)
        {
            uint8_t* r = rs_c[i];
            if (!obj_alive(r))
                continue;
            uint8_t q[16] = {0};
            k += de_call(r, "PutRigidBodyToSleep", q);
        }
        rs_n += k;
        rs_cn = 0;
        round++;
        static int said;
        return;
    }
    for (int e = at + m < n ? at + m : n; at < e; at++)
    {
        uint8_t* o = g_sk[SK_PROP][at];
        int i = at;
        if (!obj_alive(o) || actor_world(o) != w)
            continue;
        uint8_t* r = *(uint8_t**)(o + 0x138);
        if (!r || !obj_alive(r) || !cb_is(r, "PrimitiveComponent"))
            continue;
        if (rs_t[i].o != o)
        {
            memset(&rs_t[i], 0, sizeof rs_t[i]);
            rs_t[i].o = o;
        }
        if (rs_bool(r, "IsAnyRigidBodyAwake") != 1 || cb_held_by(o) || de_member(r, "AttachParent"))
        {
            rs_t[i].t = 0;
            continue;
        }
        float* z = (float*)(r + 0x124);
        float x = z[0] - rs_t[i].p[0], y = z[1] - rs_t[i].p[1], h = z[2] - rs_t[i].p[2];
        if (!rs_t[i].t || x * x + y * y + h * h > 16.f)
        {
            memcpy(rs_t[i].p, z, 12);
            rs_t[i].t = now | 1;
            continue;
        }
        if (now - rs_t[i].t > 1200 && rs_cn < SK_MAX)
            rs_c[rs_cn++] = r;
    }
}

static struct
{
    uint8_t* b;
    uint8_t st[0x38];
    DWORD t;
    int n;
} rb_t[2048];

static char (*o_RbState)(void*, float, uint8_t*, uint8_t*, void*, float);
static int rb_n;

static char h_RbState(void* self, float dt, uint8_t* b, uint8_t* tg, void* ec, float ping)
{
    if (rs_off || !g_client || g_solo || !b)
        return o_RbState(self, dt, b, tg, ec, ping);
    uint32_t h = (uint32_t)(((uint64_t)(uintptr_t)b * 0x9E3779B97F4A7C15ull) >> 53);
    int e = -1;
    for (int k = 0; k < 8; k++)
        if (rb_t[(h + k) & 2047].b == b)
        {
            e = (h + k) & 2047;
            break;
        }
    DWORD now = GetTickCount();
    if (e < 0)
    {
        uint32_t old = 0;
        for (int k = 0; k < 8; k++)
        {
            int j = (h + k) & 2047;
            uint32_t a = rb_t[j].b ? now - rb_t[j].t : 0xFFFFFFFF;
            if (e < 0 || a > old)
            {
                e = j;
                old = a;
            }
        }
        rb_t[e].b = b;
        rb_t[e].n = 0;
        rb_t[e].t = now;
        memcpy(rb_t[e].st, tg, 0x38);
    }
    if (memcmp(rb_t[e].st, tg, 0x38))
    {
        memcpy(rb_t[e].st, tg, 0x38);
        rb_t[e].t = now;
        rb_t[e].n = 0;
    }
    if (now - rb_t[e].t < 1000)
        return o_RbState(self, dt, b, tg, ec, ping);
    tg[0x38] |= 1;
    char r = o_RbState(self, dt, b, tg, ec, ping);
    if (r || ++rb_t[e].n >= 4)
    {
        rb_t[e].b = NULL;
        rb_n++;
        return 1;
    }
    return r;
}

static void rb_hook(void)
{
    static const uint8_t p[14] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x55, 0x57, 0x41, 0x56};
    hook_fn("LooseThings", 0x420B5C0, p, 14, (void*)h_RbState, (void**)&o_RbState);
}
