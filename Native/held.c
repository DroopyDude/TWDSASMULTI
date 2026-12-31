// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t* tr_spawn(uint8_t* cls, const float* t, int local);
static void lm_bit(uint8_t* c, const char* fn, int v);

typedef struct
{
    char who[40], path[230], cls[80];
    int hand, ammo, cham;
    float dur;
} HdItem;

static HdItem hi_v[16];
static int hi_n;
static DWORD hi_t;
static uint8_t* hi_w;

static struct
{
    int on, hand;
    char cls[80];
    float at[3];
    DWORD t;
} hi_g[4];

static int hi_int(uint8_t* o, const char* fn, int arg)
{
    uint8_t* f = de_method(o, fn);
    if (!f)
        return -1;
    uint8_t p[64] = {0};
    p[0] = (uint8_t)arg;
    o_PE(o, f, p);
    return *(int32_t*)(p + *(uint16_t*)(f + 0xB8));
}

static uint8_t* hi_hand(uint8_t* p, int i)
{
    uint8_t* f = de_method(p, "GetPlayerHand");
    if (!f)
        return NULL;
    uint8_t q[64] = {0};
    q[0] = (uint8_t)i;
    o_PE(p, f, q);
    return *(uint8_t**)(q + *(uint16_t*)(f + 0xB8));
}

static float* hi_wear(uint8_t* o, int rep)
{
    int a = cb_prop(o, rep ? "RepTWDDurabilityData" : "TWDDurabilityData");
    return a ? (float*)(o + a + (rep ? 0 : 0x14)) : NULL;
}

static void hi_setwear(uint8_t* o, float v)
{
    static uint8_t* f;
    if (!f)
        f = de_find("SetDurability", "TWDDurabilityInterface");
    uint8_t q[32] = {0};
    *(float*)q = v;
    if (f)
        o_PE(o, f, q);
}

static int hi_skip(const char* c)
{
    static const char* const no[] = {"Backpack", "Flashlight", "Journal", "Notebook", "Notepad",  "_Map_", "BP_Map",
                                     "Walkie",   "Ammo",       "Flask",   "Watch",    "Currency", "Broken"};
    for (int i = 0; i < (int)(sizeof no / sizeof no[0]); i++)
        if (strstr(c, no[i]))
            return 1;
    return 0;
}

typedef struct
{
    float q[4], p[4], s[4];
} HiTf;

typedef struct
{
    char path[230], cls[80];
    int slot, ammo, cham;
    float dur, q[4], p[3];
} SkItem;

static SkItem sk_v[8];
static int sk_n;
static float sk_at[3];
static DWORD sk_t;
static uint8_t* sk_w;

static void hi_mul(const float* a, const float* b, float* o)
{
    float r[4] = {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
                  a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
    memcpy(o, r, 16);
}

static void hi_turn(const float* q, const float* v, int back, float* o)
{
    float x = back ? -q[0] : q[0], y = back ? -q[1] : q[1], z = back ? -q[2] : q[2], w = q[3], a = 2 * (y * v[2] - z * v[1]),
          b = 2 * (z * v[0] - x * v[2]), c = 2 * (x * v[1] - y * v[0]);
    float r[3] = {v[0] + w * a + y * c - z * b, v[1] + w * b + z * a - x * c, v[2] + w * c + x * b - y * a};
    memcpy(o, r, 12);
}

static void hi_euler(const float* q, float* r)
{
    float x = q[0], y = q[1], z = q[2], w = q[3], s = z * x - w * y, yy = 2 * (w * z + x * y), yx = 1 - 2 * (y * y + z * z);
    r[1] = atan2f(yy, yx) * 57.29578f;
    if (s < -.4999995f)
    {
        r[0] = -90;
        r[2] = -r[1] - 2 * atan2f(x, w) * 57.29578f;
    }
    else if (s > .4999995f)
    {
        r[0] = 90;
        r[2] = r[1] - 2 * atan2f(x, w) * 57.29578f;
    }
    else
    {
        r[0] = asinf(2 * s) * 57.29578f;
        r[2] = atan2f(-2 * (w * x + y * z), 1 - 2 * (x * x + y * y)) * 57.29578f;
    }
}

static int hi_tf(uint8_t* o, const char* fn, HiTf* t)
{
    uint8_t* f = de_method(o, fn);
    if (!f)
        return 0;
    _Alignas(16) uint8_t p[128] = {0};
    o_PE(o, f, p);
    memcpy(t, p + *(uint16_t*)(f + 0xB8), 48);
    return fabsf(t->q[3]) + fabsf(t->q[2]) + fabsf(t->q[1]) + fabsf(t->q[0]) > .5f;
}

static int sk_find(uint8_t* w, const float* z, uint8_t** out, int cap)
{
    static uint8_t *km[4096], *kw;
    static uint8_t kv[4096];
    static int so;
    if (kw != w)
    {
        kw = w;
        memset(km, 0, sizeof km);
    }
    int n = 0;
    float d[8];
    uint8_t* o;
    int i = 0;
    char a[80];
    while ((o = gx_next(&i, CX("StaticMeshComponent", 1))))
    {
        if (!so)
            so = cb_prop(o, "StaticMesh");
        uint8_t* m = so ? *(uint8_t**)(o + so) : NULL;
        if (!m)
            continue;
        int h = (int)(((uintptr_t)m >> 4) & 4095);
        if (km[h] != m)
        {
            km[h] = m;
            cb_name(m, a);
            kv[h] = strstr(a, "Skiff") && !strstr(a, "Tarp") && !strstr(a, "Ground") && !strstr(a, "Motor") && !strstr(a, "Engine");
        }
        if (!kv[h] || !obj_alive(m) || !strstr(cb_name(m, a), "Skiff"))
            continue;
        uint8_t* own = *(uint8_t**)(o + 0x20);
        if (!own || !obj_live(own) || !cb_is(own, "Actor") || actor_world(own) != w)
            continue;
        uint8_t* f = de_method(o, "GetLocalBounds");
        if (!f)
            continue;
        uint8_t q[64] = {0};
        o_PE(o, f, q);
        float mn[3], mx[3];
        memcpy(mn, q + ob_at(f, "Min"), 12);
        memcpy(mx, q + ob_at(f, "Max"), 12);
        if (mx[0] - mn[0] < 150 || mx[1] - mn[1] < 60)
            continue;
        HiTf t;
        if (!hi_tf(o, "K2_GetComponentToWorld", &t))
            continue;
        float r = z ? sqrtf((t.p[0] - z[0]) * (t.p[0] - z[0]) + (t.p[1] - z[1]) * (t.p[1] - z[1]) + (t.p[2] - z[2]) * (t.p[2] - z[2])) : 0;
        if (n >= cap && d[n - 1] <= r)
            continue;
        int j = n < cap ? n++ : n - 1;
        while (j > 0 && d[j - 1] > r)
        {
            d[j] = d[j - 1];
            out[j] = out[j - 1];
            j--;
        }
        d[j] = r;
        out[j] = o;
    }
    return n;
}

static int hi_path(uint8_t* o, char* path, char* cls)
{
    uint8_t* c = *(uint8_t**)(o + 0x10);
    cb_name(c, cls);
    char pk[150] = "";
    uint8_t* u = *(uint8_t**)(c + 0x20);
    if (!u || !gr_name(u, pk, 150) || strncmp(pk, "/Game/", 6))
        return 0;
    snprintf(path, 230, "%s.%s", pk, cls);
    return 1;
}

static const float kz_at[4][3] = {{-54, 4, 13}, {53, 4, 13}, {-34, -13, 37}, {36, -13, 37}},
                   kz_mark[4][3] = {{-48, 40, 14}, {48, 40, 14}, {-34, -14, 37.5f}, {36, -14, 37.5f}};
static uint8_t *kz_o[4], *kz_ring[4], *kz_w, *kz_b[8];
static int kz_nb, kz_k[4], kz_need[4];
static float kz_pos[4][3];
static DWORD kz_t[4];

static int kz_big(uint8_t* o)
{
    int a = cb_prop(o, "TWDInventoryData");
    return a && o[a] == 2;
}

static int kz_loose(uint8_t* o, uint8_t* w)
{
    if (!obj_live(o) || actor_world(o) != w || !cb_is(o, "SDIInventoryActor"))
        return 0;
    uint8_t* h = cb_held_by(o);
    if (h && obj_alive(h))
        return 0;
    uint8_t r[32] = {0};
    de_call(o, "IsInsideInventory", r);
    if (r[0])
        return 0;
    char c[80];
    return !hi_skip(cb_name(*(uint8_t**)(o + 0x10), c));
}

static int kz_local(uint8_t* skiff, const float* v, float* l)
{
    HiTf s;
    if (!hi_tf(skiff, "K2_GetComponentToWorld", &s))
        return 0;
    float d[3] = {v[0] - s.p[0], v[1] - s.p[1], v[2] - s.p[2]};
    hi_turn(s.q, d, 1, l);
    for (int c = 0; c < 3; c++)
        l[c] /= s.s[c] ? s.s[c] : 1;
    return 1;
}

static int kz_move(uint8_t* o, const float* v, const float* r)
{
    uint8_t* f = de_method(o, "K2_SetActorLocationAndRotation");
    if (!f)
        return 0;
    uint8_t q[512] = {0};
    memcpy(q + ob_at(f, "NewLocation"), v, 12);
    memcpy(q + ob_at(f, "NewRotation"), r, 12);
    q[ob_at(f, "bTeleport")] = 1;
    o_PE(o, f, q);
    return 1;
}

static uint8_t* kz_mesh;

static void kz_still(uint8_t* o, uint8_t* m)
{
    uint8_t p[16] = {0};
    uint8_t* r = *(uint8_t**)(o + 0x138);
    if (r && obj_alive(r))
        de_call(r, "SetSimulatePhysics", p);
    if (m && m != r && obj_alive(m))
    {
        memset(p, 0, 16);
        de_call(m, "SetSimulatePhysics", p);
    }
}

static int kz_size(uint8_t* o, float* c, float* e)
{
    kz_mesh = NULL;
    static uint8_t *k, *f;
    if (!k)
    {
        k = de_object("Default__KismetSystemLibrary");
        f = k ? de_method(k, "GetComponentBounds") : NULL;
    }
    if (!f)
        return 0;
    float best = 0;
    int i = 0;
    uint8_t* m;
    while ((m = gx_next(&i, CX("MeshComponent", 1))))
    {
        if (*(uint8_t**)(m + 0x20) != o)
            continue;
        if (wa_bit(m, "bVisible") == 0)
            continue;
        uint8_t p[96] = {0};
        *(uint8_t**)(p + ob_at(f, "Component")) = m;
        o_PE(k, f, p);
        float* g = (float*)(p + ob_at(f, "Origin"));
        float* x = (float*)(p + ob_at(f, "BoxExtent"));
        float s = x[0] + x[1] + x[2];
        if (s > best && x[0] < 110 && x[1] < 110 && x[2] < 110)
        {
            best = s;
            kz_mesh = m;
            memcpy(c, g, 12);
            memcpy(e, x, 12);
        }
    }
    return best > 2;
}

static int kz_lay(uint8_t* skiff, uint8_t* o, int j)
{
    HiTf s;
    if (!hi_tf(skiff, "K2_GetComponentToWorld", &s))
        return 0;
    float at[3], v[3], zero[3] = {0}, c[3], e[3], r[3];
    memcpy(at, kz_at[j], 12);
    at[2] += 40;
    hi_turn(s.q, at, 0, v);
    for (int i = 0; i < 3; i++)
        v[i] += s.p[i];
    if (kz_need[j] != 1)
    {
        kz_need[j] = 1;
        kz_still(o, NULL);
        at[2] -= 25;
        hi_turn(s.q, at, 0, v);
        for (int i = 0; i < 3; i++)
            v[i] += s.p[i];
        kz_local(skiff, v, kz_pos[j]);
        return kz_move(o, v, zero);
    }
    kz_need[j] = 0;
    memcpy(v, wa_loc(o), 12);
    if (!kz_size(o, c, e))
    {
        kz_local(skiff, v, kz_pos[j]);
        return 1;
    }
    int lo = 0, sh = 0;
    for (int i = 1; i < 3; i++)
    {
        if (e[i] > e[lo])
            lo = i;
        if (e[i] < e[sh])
            sh = i;
    }
    if (lo == sh)
    {
        lo = 0;
        sh = 2;
    }
    int md = 3 - lo - sh;
    float m[3][3] = {{0}};
    int up = j < 2 ? md : sh, sd = j < 2 ? sh : md;
    m[1][lo] = 1;
    m[2][up] = 1;
    m[0][sd] = 1;
    float dt = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
               m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    if (dt < 0)
        m[0][sd] = -1;
    float q[4], w = 1 + m[0][0] + m[1][1] + m[2][2];
    if (w > .01f)
    {
        w = sqrtf(w) / 2;
        q[3] = w;
        q[0] = (m[2][1] - m[1][2]) / (4 * w);
        q[1] = (m[0][2] - m[2][0]) / (4 * w);
        q[2] = (m[1][0] - m[0][1]) / (4 * w);
    }
    else
    {
        int a = m[0][0] > m[1][1] ? (m[0][0] > m[2][2] ? 0 : 2) : (m[1][1] > m[2][2] ? 1 : 2), b = (a + 1) % 3, d = (a + 2) % 3;
        float x = sqrtf(1 + m[a][a] - m[b][b] - m[d][d]) / 2;
        if (x < .01f)
            x = .01f;
        q[a] = x;
        q[b] = (m[a][b] + m[b][a]) / (4 * x);
        q[d] = (m[a][d] + m[d][a]) / (4 * x);
        q[3] = (m[d][b] - m[b][d]) / (4 * x);
    }
    float off[3] = {c[0] - v[0], c[1] - v[1], c[2] - v[2]}, ol[3], full[4], u[3];
    hi_turn(q, off, 0, ol);
    float pos[3] = {kz_at[j][0] - ol[0], kz_at[j][1] - ol[1], kz_at[j][2] + e[up] + .5f - ol[2]};
    hi_turn(s.q, pos, 0, u);
    for (int i = 0; i < 3; i++)
        u[i] += s.p[i];
    hi_mul(s.q, q, full);
    hi_euler(full, r);
    kz_still(o, kz_mesh);
    kz_move(o, u, r);
    kz_local(skiff, u, kz_pos[j]);
    static int said;
    if (said++ < 40)
    {
    }
    return 1;
}

static void kz_rings(void)
{
    static uint8_t *mesh, *mat;
    static int tried;
    if ((!mesh || !obj_alive(mesh)) && tried < 6)
    {
        tried++;
        mesh = de_load_asset("/Engine/BasicShapes/Plane.Plane");
        if (!mesh)
            mesh = de_load_asset("/Engine/BasicShapes/Cube.Cube");
        mat = de_load_asset("/Game/UI/Materials/M_InventoryHighlight.M_InventoryHighlight");
        char n[80] = "-";
        if (mesh)
            cb_name(mesh, n);
    }
    if (!mesh || !obj_alive(mesh))
        return;
    HiTf s;
    if (!kz_nb || !hi_tf(kz_b[0], "K2_GetComponentToWorld", &s))
        return;
    uint8_t* sc = de_object("StaticMeshActor");
    for (int j = 0; j < 4; j++)
    {
        if (!kz_ring[j] || !obj_alive(kz_ring[j]))
        {
            float l[3] = {kz_mark[j][0], kz_mark[j][1], kz_mark[j][2]}, v[3], r[3], q[4], tip[4] = {0, 0, 0, 1};
            hi_turn(s.q, l, 0, v);
            hi_mul(s.q, tip, q);
            hi_euler(q, r);
            float z = j < 2 ? .2f : .2f, t[9] = {s.p[0] + v[0], s.p[1] + v[1], s.p[2] + v[2], r[0], r[1], r[2], z, z, .05f};
            uint8_t* o = sc ? tr_spawn(sc, t, 1) : NULL;
            uint8_t* k = o ? de_member(o, "StaticMeshComponent") : NULL;
            if (!k)
                return;
            uint8_t p[32] = {0};
            p[0] = 2;
            de_call(k, "SetMobility", p);
            memset(p, 0, 32);
            *(uint8_t**)p = mesh;
            de_call(k, "SetStaticMesh", p);
            memset(p, 0, 32);
            uint64_t nm = gu_name("NoCollision");
            memcpy(p, &nm, 8);
            de_call(k, "SetCollisionProfileName", p);
            if (mat)
            {
                memset(p, 0, 32);
                *(uint8_t**)(p + 8) = mat;
                de_call(k, "SetMaterial", p);
            }
            lm_bit(k, "SetCastShadow", 0);
            kz_ring[j] = o;
            kz_k[j] = -1;
        }
        int show = kz_o[j] == NULL;
        if (show != kz_k[j])
        {
            kz_k[j] = show;
            lm_bit(kz_ring[j], "SetActorHiddenInGame", !show);
        }
    }
}

static void kz_tick(uint8_t* me, DWORD now, DWORD age)
{
    static DWORD t, ft;
    if (now - t < 350)
        return;
    t = now;
    uint8_t* w = actor_world(me);
    if (w != kz_w)
    {
        kz_w = w;
        kz_nb = 0;
        ft = 0;
        memset(kz_o, 0, sizeof kz_o);
        memset(kz_ring, 0, sizeof kz_ring);
    }
    if (age < 2500)
        return;
    if (!kz_nb || !obj_alive(kz_b[0]) || now - ft > 45000)
    {
        if (kz_nb && !obj_alive(kz_b[0]))
            kz_nb = 0;
        static int no;
        if (now - ft < (no < 5 ? 4000 : 20000))
        {
            if (!kz_nb)
                return;
        }
        else
        {
            ft = now;
            uint8_t* b[8];
            int n = sk_find(w, wa_loc(me), b, 8);
            uint8_t* was = kz_nb ? kz_b[0] : NULL;
            memcpy(kz_b, b, sizeof b);
            kz_nb = n;
            no = n ? 0 : no + 1;
            if (n && was != b[0])
            {
                memset(kz_o, 0, sizeof kz_o);
                for (int j = 0; j < 4; j++)
                    if (kz_ring[j] && obj_alive(kz_ring[j]))
                    {
                        uint8_t z[16] = {0};
                        de_call(kz_ring[j], "K2_DestroyActor", z);
                    }
                memset(kz_ring, 0, sizeof kz_ring);
            }
        }
    }
    if (!kz_nb)
        return;
    HiTf s;
    if (!hi_tf(kz_b[0], "K2_GetComponentToWorld", &s))
        return;
    float* z = wa_loc(me);
    if (z && fabsf(z[0] - s.p[0]) + fabsf(z[1] - s.p[1]) > 4000 && g_client)
        return;
    uint8_t* keep[4] = {0};
    uint8_t* fresh[8];
    int nf = 0, i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("SDIHeldActor", 1))))
    {
        float* v = wa_loc(o);
        if (!v || IsBadReadPtr(v, 12) || fabsf(v[0] - s.p[0]) > 260 || fabsf(v[1] - s.p[1]) > 260 || fabsf(v[2] - s.p[2]) > 260 ||
            !kz_loose(o, w))
            continue;
        float l[3];
        if (!kz_local(kz_b[0], v, l))
            continue;
        int in = fabsf(l[0]) < 95 && l[1] > -125 && l[1] < 175 && l[2] > 0 && l[2] < 120;
        if (!in)
            continue;
        int j = 0;
        while (j < 4 && kz_o[j] != o)
            j++;
        if (j < 4)
        {
            keep[j] = o;
            float d = fabsf(l[0] - kz_pos[j][0]) + fabsf(l[1] - kz_pos[j][1]) + fabsf(l[2] - kz_pos[j][2]);
            if (!g_client && d > 15 && now - kz_t[j] > 2500 || !g_client && kz_need[j] && now - kz_t[j] > 300)
            {
                kz_t[j] = now;
                kz_lay(kz_b[0], o, j);
            }
        }
        else if (nf < 8)
            fresh[nf++] = o;
    }
    memcpy(kz_o, keep, sizeof keep);
    for (int n = 0; n < nf; n++)
    {
        int big = kz_big(fresh[n]), a = big ? 0 : 2, j = -1;
        float bd = 1e9f, l[3];
        if (!kz_local(kz_b[0], wa_loc(fresh[n]), l))
            continue;
        for (int c = a; c < a + 2; c++)
        {
            float d = fabsf(l[0] - kz_at[c][0]);
            if (!kz_o[c] && d < bd)
            {
                bd = d;
                j = c;
            }
        }
        if (j < 0 || (g_client && bd > 25))
            continue;
        kz_o[j] = fresh[n];
        kz_t[j] = now;
        if (!g_client)
            kz_lay(kz_b[0], fresh[n], j);
    }
    kz_rings();
}

static void sk_take(void)
{
    uint8_t* me = gu_pawn();
    if (g_client || g_trial || !me || !cb_names || !kz_nb || kz_w != actor_world(me) || !obj_alive(kz_b[0]))
        return;
    HiTf s;
    if (!hi_tf(kz_b[0], "K2_GetComponentToWorld", &s))
        return;
    sk_n = 0;
    sk_w = kz_w;
    sk_t = GetTickCount();
    memcpy(sk_at, s.p, 12);
    for (int j = 0; j < 4; j++)
    {
        uint8_t* o = kz_o[j];
        if (!o || !obj_alive(o) || !kz_loose(o, kz_w))
            continue;
        SkItem* e = &sk_v[sk_n];
        memset(e, 0, sizeof *e);
        if (!hi_path(o, e->path, e->cls))
            continue;
        e->slot = j;
        float* w = hi_wear(o, 0);
        e->dur = w ? *w : -1;
        e->ammo = -1;
        if (cb_is(o, "SDIWeaponFirearm"))
        {
            e->ammo = hi_int(o, "GetAmmoCount", 0);
            e->cham = hi_int(o, "GetChamberedAmmoCount", 0);
        }
        sk_n++;
        uint8_t z[16] = {0};
        de_call(o, "K2_DestroyActor", z);
        kz_o[j] = NULL;
        kz_need[j] = 0;
    }
}

static void sk_put(uint8_t* me)
{
    if (!sk_n || g_client || actor_world(me) == sk_w || !kz_nb || kz_w != actor_world(me) || !obj_alive(kz_b[0]))
        return;
    uint8_t* k = kz_b[0];
    HiTf s;
    for (int i = 0; i < kz_nb; i++)
        if (obj_alive(kz_b[i]) && hi_tf(kz_b[i], "K2_GetComponentToWorld", &s) && fabsf(s.p[0] - sk_at[0]) < 60 &&
            fabsf(s.p[1] - sk_at[1]) < 60)
            k = kz_b[i];
    if (!hi_tf(k, "K2_GetComponentToWorld", &s))
        return;
    int n = sk_n;
    sk_n = 0;
    for (int i = 0; i < n; i++)
    {
        SkItem* e = &sk_v[i];
        int j = e->slot;
        if (k == kz_b[0] && kz_o[j])
        {
            int a = j < 2 ? 0 : 2;
            j = !kz_o[a] ? a : !kz_o[a + 1] ? a + 1 : j;
        }
        float l[3] = {kz_at[j][0], kz_at[j][1], kz_at[j][2] + 40}, v[3];
        hi_turn(s.q, l, 0, v);
        float t[9] = {s.p[0] + v[0], s.p[1] + v[1], s.p[2] + v[2], 0, 0, 0, 1, 1, 1};
        uint8_t* c = de_load(e->path);
        uint8_t* o = c ? tr_spawn(c, t, 0) : NULL;
        if (!o)
        {
            continue;
        }
        if (e->dur > 0)
            hi_setwear(o, e->dur);
        if (e->ammo >= 0)
        {
            uint8_t z[32] = {0};
            *(int32_t*)z = e->ammo;
            *(int32_t*)(z + 4) = e->cham > 0 ? e->cham : 0;
            de_call(o, "ServerSetAmmoCount", z);
        }
        kz_lay(k, o, j);
        if (k == kz_b[0])
        {
            kz_o[j] = o;
            kz_t[j] = GetTickCount();
        };
    }
}

static void sk_undo(void)
{
    uint8_t* me = gu_pawn();
    if (!sk_n || !me)
        return;
    sk_w = NULL;
    sk_put(me);
}

static int hi_kafe(void)
{
    uint8_t* me = gu_pawn();
    uint8_t* o = me ? de_alive_of("Map_FQ_Scenario_Prelude_C") : NULL;
    return o && actor_world(o) == actor_world(me);
}

static void hi_take(void)
{
    uint8_t* gone[16];
    sk_take();
    int was = 0;
    for (int i = 0; i < hi_n; i++)
        if (hi_v[i].path[0])
        {
            HdItem x = hi_v[i];
            hi_v[was++] = x;
        }
    hi_n = was;
    uint8_t* me = gu_pawn();
    if (g_client || g_trial || !me || !cb_names)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (!g_hosting)
    {
        l[0] = me;
        k = 1;
    }
    hi_w = actor_world(me);
    hi_t = GetTickCount();
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(CX("SDIHeldActor", 1), 0); i < nn && hi_n < 16; i = cx_at(CX("SDIHeldActor", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "SDIHeldActor") || !cb_is(o, "SDIInventoryActor") || actor_world(o) != hi_w)
            continue;
        uint8_t* h = cb_held_by(o);
        if (!h || !obj_alive(h))
            continue;
        int j = 0;
        while (j < k && l[j] != h)
            j++;
        if (j == k || tg_dead(h))
            continue;
        HdItem* e = &hi_v[hi_n];
        memset(e, 0, sizeof *e);
        uint8_t* c = *(uint8_t**)(o + 0x10);
        cb_name(c, e->cls);
        if (hi_skip(e->cls))
            continue;
        uint8_t r[32] = {0};
        de_call(o, "IsInsideInventory", r);
        if (r[0])
            continue;
        char pk[150] = "";
        uint8_t* u = *(uint8_t**)(c + 0x20);
        if (!u || !gr_name(u, pk, 150) || strncmp(pk, "/Game/", 6))
            continue;
        snprintf(e->path, 230, "%s.%s", pk, e->cls);
        if (h == me && !g_hosting)
            strcpy(e->who, "me");
        else if (!de_pawn_name(h, e->who))
            continue;
        uint8_t* pf = de_method(o, "GetPrimaryHeldHand");
        if (pf)
        {
            uint8_t p[32] = {0};
            o_PE(o, pf, p);
            uint8_t* hd = *(uint8_t**)(p + *(uint16_t*)(pf + 0xB8));
            e->hand = hd && hd == hi_hand(h, 0) ? 0 : 1;
        }
        else
            e->hand = 1;
        {
            float* w = hi_wear(o, 0);
            e->dur = w ? *w : -1;
            float* r2 = hi_wear(o, 1);
        }
        e->ammo = -1;
        if (cb_is(o, "SDIWeaponFirearm"))
        {
            e->ammo = hi_int(o, "GetAmmoCount", 0);
            e->cham = hi_int(o, "GetChamberedAmmoCount", 0);
        }
        gone[hi_n] = o;
        hi_n++;
    }
    for (int j = was; j < hi_n; j++)
    {
        uint8_t z[16] = {0};
        de_call(gone[j], "K2_DestroyActor", z);
    }
}

static void hi_mine(int hand, const char* cls, const float* at)
{
    for (int i = 0; i < 4; i++)
        if (!hi_g[i].on)
        {
            hi_g[i].on = 1;
            hi_g[i].hand = hand;
            snprintf(hi_g[i].cls, 80, "%s", cls);
            memcpy(hi_g[i].at, at, 12);
            hi_g[i].t = GetTickCount();
            return;
        }
}

static void hi_give(const char* who)
{
    uint8_t* me = gu_pawn();
    if (g_client || !hi_n || !me || actor_world(me) == hi_w)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    uint8_t* p = g_hosting ? NULL : me;
    char n[40];
    if (g_hosting)
        for (int i = 0; i < k; i++)
            if (de_pawn_name(l[i], n) && !strcmp(n, who))
                p = l[i];
    float* z = p ? wa_loc(p) : NULL;
    if (!z || tg_dead(p))
        return;
    if (hi_w && hi_kafe())
    {
        static DWORD kt;
        if (GetTickCount() - kt > 20000)
        {
            kt = GetTickCount();
        }
        hi_t = GetTickCount();
        return;
    }
    for (int i = 0; i < hi_n; i++)
    {
        HdItem* e = &hi_v[i];
        if (!e->path[0] || strcmp(e->who, who))
            continue;
        char path[230];
        snprintf(path, 230, "%s", e->path);
        e->path[0] = 0;
        uint8_t* c = de_load(path);
        uint8_t r4[32] = {0};
        de_call(p, "K2_GetActorRotation", r4);
        float y = ((float*)r4)[1] * .0174533f + (e->hand ? .5f : -.5f);
        float t[9] = {z[0] + cosf(y) * 45, z[1] + sinf(y) * 45, z[2] - 45, 0, ((float*)r4)[1], 0, 1, 1, 1};
        uint8_t* o = c ? tr_spawn(c, t, 0) : NULL;
        if (!o)
        {
            snprintf(e->path, 230, "%s", path);
            continue;
        }
        if (e->dur > 0)
            hi_setwear(o, e->dur);
        if (e->ammo >= 0)
        {
            uint8_t q[32] = {0};
            *(int32_t*)q = e->ammo;
            *(int32_t*)(q + 4) = e->cham > 0 ? e->cham : 0;
            de_call(o, "ServerSetAmmoCount", q);
        }
        float* w2 = hi_wear(o, 0);
        if (p == me)
            hi_mine(e->hand, e->cls, t);
        else
        {
            char m[200];
            snprintf(m, 200, "V|h|%s|%d|%s|%.0f|%.0f|%.0f", who, e->hand, e->cls, t[0], t[1], t[2]);
            tk_post(m);
        }
    }
}

static int hi_grip(uint8_t* pc, int right)
{
    if (g_is_flat)
        return 1;
    uint8_t* h = gu_pawn() ? hi_hand(gu_pawn(), right) : NULL;
    uint8_t q[16] = {0};
    if (h && obj_alive(h) && de_call(h, "GetGripInputValue", q) && *(float*)q > .5f)
        return 1;
    for (int i = 0; i < VRN; i++)
        if (strstr(k_vr[i], "_Grip_") && strstr(k_vr[i], right ? "_Right_" : "_Left_") && tg_vrdown(pc, i))
            return 1;
    return 0;
}

static void hi_hear(char** f, int n)
{
    char me[40];
    uint8_t* p = gu_pawn();
    if (n == 3 && g_hosting)
    {
        hi_give(f[2]);
        return;
    }
    if (n >= 8 && g_client && p && de_pawn_name(p, me) && !strcmp(me, f[2]))
    {
        float at[3] = {(float)atof(f[5]), (float)atof(f[6]), (float)atof(f[7])};
        hi_mine(atoi(f[3]), f[4], at);
    }
}

static void hi_undo(void)
{
    hi_w = NULL;
    for (int i = 0; i < hi_n; i++)
        if (hi_v[i].path[0])
        {
            char n[40];
            snprintf(n, 40, "%s", hi_v[i].who);
            hi_give(n);
        }
    hi_n = 0;
    sk_undo();
}

static void hi_tick(void)
{
    static DWORD t, born;
    static uint8_t* w;
    static int asked;
    DWORD now = GetTickCount();
    if (now - t < 200)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    static uint8_t* mp;
    if (!me)
    {
        w = NULL;
        return;
    }
    if (!cb_names || g_trial)
        return;
    uint8_t* mw = actor_world(me);
    if (mw != w || me != mp)
    {
        w = mw;
        mp = me;
        born = now;
        asked = 0;
        memset(hi_g, 0, sizeof hi_g);
    }
    {
        static int mode = -1;
        int m = g_hosting ? 1 : g_client ? 2 : 0;
        char wn[80];
        if (m != mode || strstr(cb_name(mw, wn), "FrontEnd"))
        {
            mode = m;
            hi_n = sk_n = 0;
        }
    }
    static const int at[6] = {3000, 7000, 13000, 25000, 45000, 70000};
    if (asked < 6 && now - born > (DWORD)at[asked])
    {
        asked++;
        char n[40];
        if (!g_hosting && !g_client)
            hi_give("me");
        else if (de_pawn_name(me, n))
        {
            if (g_hosting)
                hi_give(n);
            else
            {
                char m[60];
                snprintf(m, 60, "V|h|%s", n);
                tk_post(m);
            }
        }
    }
    kz_tick(me, now, now - born);
    {
        static DWORD pt;
        if (sk_n && now - born > 3000 && now - pt > 500)
        {
            pt = now;
            sk_put(me);
        }
    }
    for (int i = 0; i < 4; i++)
    {
        if (!hi_g[i].on)
            continue;
        if (now - hi_g[i].t > 8000)
        {
            hi_g[i].on = 0;
            continue;
        }
        if (now - hi_g[i].t < 400)
            continue;
        uint8_t* b = NULL;
        float bd = 400;
        int k = 0;
        uint8_t* o;
        while ((o = gx_next(&k, CX("SDIHeldActor", 1))))
        {
            char c[80];
            if (!obj_live(o) || actor_world(o) != mw || strcmp(cb_name(*(uint8_t**)(o + 0x10), c), hi_g[i].cls))
                continue;
            uint8_t* h = cb_held_by(o);
            if (h && obj_alive(h))
                continue;
            uint8_t r[32] = {0}, lp[32] = {0};
            de_call(o, "IsInsideInventory", r);
            if (r[0])
                continue;
            de_call(o, "K2_GetActorLocation", lp);
            float* c3 = (float*)lp;
            float d = sqrtf((c3[0] - hi_g[i].at[0]) * (c3[0] - hi_g[i].at[0]) + (c3[1] - hi_g[i].at[1]) * (c3[1] - hi_g[i].at[1]) +
                            (c3[2] - hi_g[i].at[2]) * (c3[2] - hi_g[i].at[2]));
            if (d < bd)
            {
                bd = d;
                b = o;
            }
        }
        if (!b)
            continue;
        hi_g[i].on = 0;
        uint8_t* hd = hi_hand(me, hi_g[i].hand);
        uint8_t* f = de_method(b, "GrabWithHand");
        int g = hi_grip(gu_pc(), hi_g[i].hand);
        {
            uint8_t* hf = de_method(me, "GetHeldActor");
            if (hf)
            {
                uint8_t p[64] = {0};
                p[0] = (uint8_t)hi_g[i].hand;
                o_PE(me, hf, p);
                uint8_t* x = *(uint8_t**)(p + *(uint16_t*)(hf + 0xB8));
                if (x && obj_alive(x))
                {
                    g = 0;
                }
            }
        }
        if (g && hd && f)
        {
            uint8_t p[64] = {0};
            memcpy(p, &hd, 8);
            p[8] = 1;
            o_PE(b, f, p);
        };
    }
}
