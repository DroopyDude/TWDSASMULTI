// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define OB_BONES 260
#define OB_SECS 14

typedef struct
{
    float q[4], t[4], s[4];
} ObT;

typedef struct
{
    uint8_t *f, *p, *leader, *mesh, *act, *of, *src;
    int n, ok, own, seen;
    uint64_t name[OB_BONES];
    int16_t par[OB_BONES];
    int8_t has[OB_BONES], kind[OB_BONES];
    ObT ref[OB_BONES];
    float s, pel;
    int arr;
    uint8_t* pc[18];
    int16_t hd;
    float side[3], talk[2];
    float fa[2][4];
    int fok[2], def;
    uint8_t* p2;
    int8_t arm[OB_BONES], tw[OB_BONES], face[OB_BONES];
} ObSec;

static ObSec* g_ob[OB_SECS * 8];
static int g_obn;

static void q_mul(const float* a, const float* b, float* o)
{
    float r[4] = {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
                  a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
    memcpy(o, r, 16);
}

static void q_inv(const float* a, float* o)
{
    o[0] = -a[0];
    o[1] = -a[1];
    o[2] = -a[2];
    o[3] = a[3];
}

static void q_rot(const float* q, const float* v, float* o)
{
    float u[3] = {q[1] * v[2] - q[2] * v[1] + q[3] * v[0], q[2] * v[0] - q[0] * v[2] + q[3] * v[1],
                  q[0] * v[1] - q[1] * v[0] + q[3] * v[2]};
    float r[3] = {v[0] + 2 * (q[1] * u[2] - q[2] * u[1]), v[1] + 2 * (q[2] * u[0] - q[0] * u[2]), v[2] + 2 * (q[0] * u[1] - q[1] * u[0])};
    memcpy(o, r, 12);
}

static float v_dot(const float* a, const float* b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static float v_len(const float* a)
{
    return sqrtf(v_dot(a, a));
}

static void q_between(const float* a, const float* b, float* o)
{
    float la = v_len(a), lb = v_len(b);
    if (la < 1e-4f || lb < 1e-4f)
    {
        o[0] = o[1] = o[2] = 0;
        o[3] = 1;
        return;
    }
    float c[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    float w = la * lb + v_dot(a, b);
    float n = sqrtf(v_dot(c, c) + w * w);
    if (n < 1e-6f)
    {
        o[0] = 0;
        o[1] = 0;
        o[2] = 1;
        o[3] = 0;
        return;
    }
    o[0] = c[0] / n;
    o[1] = c[1] / n;
    o[2] = c[2] / n;
    o[3] = w / n;
}

static uint8_t* ob_fn(uint8_t* o, const char* n)
{
    return de_method(o, n);
}

static int ob_parm(uint8_t* f, const char* name)
{
    char a[80];
    if (!f)
        return -1;
    int hit;
    QkE* e = qk_at(f, qk_hash(name, 4), &hit);
    if (hit && qk_good(e))
        return (int)e->v;
    for (uint8_t* p = *(uint8_t**)(f + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        if (!_stricmp(cb_name(p + 0x10, a), name))
            return (int)qk_val(e, *(int32_t*)(p + 0x4C), 0);
    return (int)qk_val(e, -1, 1);
}

static int ob_at(uint8_t* f, const char* name)
{
    int o = ob_parm(f, name);
    if (o >= 0)
        return o;
    return 0;
}

static int ob_sock(uint8_t* c, uint64_t name, ObT* out)
{
    static uint8_t* f;
    static int a, b, r;
    if (!f)
    {
        f = ob_fn(c, "GetSocketTransform");
        if (!f)
            return 0;
        a = ob_parm(f, "InSocketName");
        b = ob_parm(f, "TransformSpace");
        r = ob_parm(f, "ReturnValue");
    }
    __attribute__((aligned(16))) uint8_t p[128] = {0};
    if (a < 0 || b < 0 || r < 0 || r + 48 > 128)
        return 0;
    memcpy(p + a, &name, 8);
    p[b] = 2;
    o_PE(c, f, p);
    memcpy(out, p + r, 48);
    return 1;
}

static uint32_t ob_fr = 1;

static struct
{
    uint8_t* c;
    uint64_t n;
    uint32_t f;
    int ok;
    ObT t;
} ob_sc[2048];

static int ob_sockc(uint8_t* c, uint64_t name, ObT* out)
{
    uint32_t h = (uint32_t)((((uint64_t)(uintptr_t)c >> 4) ^ name * 0x9E3779B97F4A7C15ull) * 0xD6E8FEB86659FD93ull >> 53);
    int e = -1;
    for (int k = 0; k < 6; k++)
    {
        int j = (h + k) & 2047;
        if (ob_sc[j].f != ob_fr)
        {
            if (e < 0)
                e = j;
            continue;
        }
        if (ob_sc[j].c == c && ob_sc[j].n == name)
        {
            memcpy(out, &ob_sc[j].t, sizeof(ObT));
            return ob_sc[j].ok;
        }
    }
    int r = ob_sock(c, name, out);
    if (e >= 0)
    {
        ob_sc[e].c = c;
        ob_sc[e].n = name;
        ob_sc[e].f = ob_fr;
        ob_sc[e].ok = r;
        if (r)
            memcpy(&ob_sc[e].t, out, sizeof(ObT));
    }
    return r;
}

static int ob_index(uint8_t* c, uint64_t name)
{
    static uint8_t* f;
    static int a, r;
    if (!f)
    {
        f = ob_fn(c, "GetBoneIndex");
        if (!f)
            return -1;
        a = ob_parm(f, "BoneName");
        r = ob_parm(f, "ReturnValue");
    }
    uint8_t p[64] = {0};
    memcpy(p + a, &name, 8);
    o_PE(c, f, p);
    return *(int32_t*)(p + r);
}

static uint64_t ob_bone(uint8_t* c, int i)
{
    uint8_t p[64] = {0};
    memcpy(p, &i, 4);
    uint8_t* f = ob_fn(c, "GetBoneName");
    if (!f)
        return 0;
    o_PE(c, f, p);
    uint64_t v;
    memcpy(&v, p + ob_at(f, "ReturnValue"), 8);
    return v;
}

static uint64_t ob_parent(uint8_t* c, uint64_t n)
{
    uint8_t p[64] = {0};
    memcpy(p, &n, 8);
    uint8_t* f = ob_fn(c, "GetParentBone");
    if (!f)
        return 0;
    o_PE(c, f, p);
    uint64_t v;
    memcpy(&v, p + ob_at(f, "ReturnValue"), 8);
    return v;
}

static int ob_count(uint8_t* c)
{
    uint8_t p[64] = {0};
    de_call(c, "GetNumBones", p);
    return *(int32_t*)p;
}

static uint8_t* ob_twin(uint8_t* act, uint8_t* leader, uint8_t* f)
{
    static uint8_t* cls;
    if (!cls)
        cls = de_object("PoseableMeshComponent");
    uint8_t* fn = ob_fn(act, "AddComponentByClass");
    if (!cls || !fn)
    {
        return NULL;
    }
    __attribute__((aligned(16))) uint8_t p[256] = {0};
    int a = ob_parm(fn, "Class"), m = ob_parm(fn, "bManualAttachment"), t = ob_parm(fn, "RelativeTransform"),
        r = ob_parm(fn, "ReturnValue");
    if (a < 0 || m < 0 || t < 0 || r < 0)
        return NULL;
    ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    memcpy(p + a, &cls, 8);
    p[m] = 1;
    memcpy(p + t, &id, 48);
    o_PE(act, fn, p);
    uint8_t* c = *(uint8_t**)(p + r);
    if (!c || !obj_alive(c))
        return NULL;
    uint8_t q[64] = {0};
    de_call(c, "SetCollisionEnabled", q);
    uint8_t* at = ob_fn(c, "K2_AttachToComponent");
    if (at)
    {
        memset(p, 0, 256);
        memcpy(p + ob_at(at, "Parent"), &leader, 8);
        p[ob_at(at, "LocationRule")] = 2;
        p[ob_at(at, "RotationRule")] = 2;
        p[ob_at(at, "ScaleRule")] = 2;
        o_PE(c, at, p);
    }
    uint8_t* mesh = de_member(f, "SkeletalMesh");
    uint8_t* sm = ob_fn(c, "SetSkeletalMesh");
    if (!mesh || !sm)
        return NULL;
    memset(p, 0, 256);
    memcpy(p, &mesh, 8);
    p[8] = 1;
    o_PE(c, sm, p);
    uint8_t* gm = ob_fn(f, "GetMaterial");
    uint8_t* gn = ob_fn(f, "GetNumMaterials");
    memset(q, 0, 64);
    if (gn)
        o_PE(f, gn, q);
    int nm = *(int32_t*)q;
    for (int i = 0; gm && i < nm && i < 40; i++)
    {
        memset(q, 0, 64);
        memcpy(q, &i, 4);
        o_PE(f, gm, q);
        uint8_t* mt = *(uint8_t**)(q + ob_at(gm, "ReturnValue"));
        if (!mt)
            continue;
        memset(q, 0, 64);
        memcpy(q, &i, 4);
        memcpy(q + 8, &mt, 8);
        de_call(c, "SetMaterial", q);
    }
    return c;
}

#define ARM_N 18
static const char* k_arm[ARM_N][2] = {
    {"Socket", "upperarm_r"}, {"Forearm", "lowerarm_r"},  {"Hand", "hand_r"},         {"Index1", "index_01_r"},   {"Index2", "index_02_r"},
    {"Index3", "index_03_r"}, {"Middle1", "middle_01_r"}, {"Middle2", "middle_02_r"}, {"Middle3", "middle_03_r"}, {"Ring1", "ring_01_r"},
    {"Ring2", "ring_02_r"},   {"Ring3", "ring_03_r"},     {"Pinky1", "pinky_01_r"},   {"Pinky2", "pinky_02_r"},   {"Pinky3", "pinky_03_r"},
    {"Thumb1", "thumb_01_r"}, {"Thumb2", "thumb_02_r"},   {"Thumb3", "thumb_03_r"}};

static uint8_t* arm_paint(uint8_t* c, const char* dir)
{
    uint8_t* src = de_load_asset("/Game/Interactables/Weapons/Axe/MI_Axe_02.MI_Axe_02");
    uint8_t* f = ob_fn(c, "CreateDynamicMaterialInstance");
    if (!src || !f)
    {
        return NULL;
    }
    uint8_t p[128] = {0};
    memcpy(p + ob_at(f, "SourceMaterial"), &src, 8);
    o_PE(c, f, p);
    uint8_t* d = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!d || !obj_alive(d))
        return NULL;
    static const char* n[3][2] = {{"Diffuse", "D"}, {"MetallicRoughnessAO", "M"}, {"NormalTex", "N"}};
    uint8_t* sf = ob_fn(d, "SetTextureParameterValue");
    int ok = 0;
    for (int i = 0; sf && i < 3; i++)
    {
        char a[120];
        snprintf(a, sizeof a, "/Game/TWDMP/%s/T_MP%s_%s.T_MP%s_%s", dir, dir, n[i][1], dir, n[i][1]);
        uint8_t* t = de_load_asset(a);
        if (!t)
            continue;
        uint8_t q[64] = {0};
        uint64_t nm = gu_name(n[i][0]);
        memcpy(q + ob_at(sf, "ParameterName"), &nm, 8);
        memcpy(q + ob_at(sf, "Value"), &t, 8);
        o_PE(d, sf, q);
        ok++;
    }
    uint8_t* nf = ob_fn(d, "SetScalarParameterValue");
    if (nf)
    {
        uint8_t q[64] = {0};
        uint64_t nm = gu_name("BloodAmount");
        memcpy(q + ob_at(nf, "ParameterName"), &nm, 8);
        o_PE(d, nf, q);
    }
    return d;
}

static uint8_t* arm_skin(uint8_t* c)
{
    return arm_paint(c, "Arm");
}

static int arm_set(uint8_t* act, uint8_t* to, uint8_t** out)
{
    static uint8_t* cls;
    if (!cls)
        cls = de_object("StaticMeshComponent");
    uint8_t* fn = ob_fn(act, "AddComponentByClass");
    if (!cls || !fn || !to)
        return 0;
    uint8_t* skin = NULL;
    int n = 0;
    ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    for (int i = 0; i < ARM_N; i++)
    {
        out[i] = NULL;
        char a[120];
        snprintf(a, sizeof a, "/Game/TWDMP/Arm/SM_MPArm_%s.SM_MPArm_%s", k_arm[i][0], k_arm[i][0]);
        uint8_t* mesh = de_load_asset(a);
        if (!mesh)
            continue;
        __attribute__((aligned(16))) uint8_t p[256] = {0};
        memcpy(p + ob_at(fn, "Class"), &cls, 8);
        p[ob_at(fn, "bManualAttachment")] = 1;
        memcpy(p + ob_at(fn, "RelativeTransform"), &id, 48);
        o_PE(act, fn, p);
        uint8_t* c = *(uint8_t**)(p + ob_at(fn, "ReturnValue"));
        if (!c || !obj_alive(c))
            continue;
        uint8_t q[64] = {0};
        de_call(c, "SetCollisionEnabled", q);
        uint8_t* sm = ob_fn(c, "SetStaticMesh");
        if (sm)
        {
            memset(q, 0, 64);
            memcpy(q, &mesh, 8);
            o_PE(c, sm, q);
        }
        uint8_t* at = ob_fn(c, "K2_AttachToComponent");
        if (at)
        {
            memset(p, 0, 256);
            uint64_t nm = gu_name(k_arm[i][1]);
            memcpy(p + ob_at(at, "Parent"), &to, 8);
            memcpy(p + ob_at(at, "SocketName"), &nm, 8);
            p[ob_at(at, "LocationRule")] = 2;
            p[ob_at(at, "RotationRule")] = 2;
            p[ob_at(at, "ScaleRule")] = 2;
            o_PE(c, at, p);
        }
        if (!skin)
            skin = arm_skin(c);
        else
        {
            memset(q, 0, 64);
            memcpy(q + 8, &skin, 8);
            de_call(c, "SetMaterial", q);
        }
        out[i] = c;
        n++;
    };
    return n;
}

static void arm_drop(ObSec* s)
{
    for (int i = 0; i < 18; i++)
    {
        uint8_t* c = s->pc[i];
        if (!c || !obj_alive(c))
            continue;
        ob_flag(c, "SetHiddenInGame", 1);
        uint8_t* a = *(uint8_t**)(c + 0x20);
        uint8_t q[32] = {0};
        if (a && obj_alive(a))
        {
            memcpy(q, &a, 8);
            de_call(c, "K2_DestroyComponent", q);
        }
    }
}

static int arm_for(uint8_t* mesh)
{
    char a[80];
    return mesh && strstr(cb_name(mesh, a), "Desiree") != NULL;
}

static int ob_name_is(uint64_t n, const char* s)
{
    char a[80];
    uint8_t t[0x20] = {0};
    memcpy(t + 0x18, &n, 8);
    return !_stricmp(cb_name(t, a), s);
}

static const char* k_chain[] = {"upperarm_l", "lowerarm_l", "hand_l", "upperarm_r", "lowerarm_r",  "hand_r",
                                "pelvis",     "head",       "root",   "jaw",        "l_lipCorner", "r_lipCorner",
                                "thigh_l",    "calf_l",     "foot_l", "thigh_r",    "calf_r",      "foot_r"};
static const char* k_fing[5] = {"index", "middle", "ring", "pinky", "thumb"};

static void fr_make(const float* w, const float* ix, const float* md, const float* pk, float* q)
{
    float x[3], v[3], y[3], z[3], l;
    for (int c = 0; c < 3; c++)
    {
        x[c] = md[c] - w[c];
        v[c] = pk[c] - ix[c];
    }
    l = v_len(x);
    if (l < .01f)
        l = 1;
    for (int c = 0; c < 3; c++)
        x[c] /= l;
    z[0] = x[1] * v[2] - x[2] * v[1];
    z[1] = x[2] * v[0] - x[0] * v[2];
    z[2] = x[0] * v[1] - x[1] * v[0];
    l = v_len(z);
    if (l < .001f)
        l = 1;
    for (int c = 0; c < 3; c++)
        z[c] /= l;
    y[0] = z[1] * x[2] - z[2] * x[1];
    y[1] = z[2] * x[0] - z[0] * x[2];
    y[2] = z[0] * x[1] - z[1] * x[0];
    float tr = x[0] + y[1] + z[2], s;
    if (tr > 0)
    {
        s = sqrtf(tr + 1) * 2;
        q[3] = s / 4;
        q[0] = (y[2] - z[1]) / s;
        q[1] = (z[0] - x[2]) / s;
        q[2] = (x[1] - y[0]) / s;
    }
    else if (x[0] > y[1] && x[0] > z[2])
    {
        s = sqrtf(1 + x[0] - y[1] - z[2]) * 2;
        q[3] = (y[2] - z[1]) / s;
        q[0] = s / 4;
        q[1] = (y[0] + x[1]) / s;
        q[2] = (z[0] + x[2]) / s;
    }
    else if (y[1] > z[2])
    {
        s = sqrtf(1 + y[1] - x[0] - z[2]) * 2;
        q[3] = (z[0] - x[2]) / s;
        q[0] = (y[0] + x[1]) / s;
        q[1] = s / 4;
        q[2] = (z[1] + y[2]) / s;
    }
    else
    {
        s = sqrtf(1 + z[2] - x[0] - y[1]) * 2;
        q[3] = (x[1] - y[0]) / s;
        q[0] = (z[0] + x[2]) / s;
        q[1] = (z[1] + y[2]) / s;
        q[2] = s / 4;
    }
}

static int g_vb_worn;
static float g_vb_tip[3];

static struct
{
    int on;
    float head[3], fwd[3];

    struct
    {
        int ok, el, sh, rig, tp;
        float w[3], q[4], e[3], s[3], hq[4], ht[3], tip[3], d[5][3][3];
        int df[5];
    } h[2];
} g_vb;

static int ob_setup(ObSec* s, uint8_t* act)
{
    s->ok = 0;
    s->mesh = de_member(s->f, "SkeletalMesh");
    if (!s->mesh)
        return 0;
    s->p = ob_twin(act, s->leader, s->f);
    if (!s->p)
    {
        return 0;
    }
    int n = ob_count(s->p);
    if (n < 5 || n > OB_BONES)
    {
        return 0;
    }
    s->n = n;
    static uint8_t* sk;
    if (!sk)
        sk = de_object("SkinnedMeshComponent");
    int off = sk ? (*(int32_t*)(sk + 0x58) + 7) & ~7 : 0;
    s->arr = 0;
    for (int o = off - 0x20; o < off + 0x60 && off; o += 8)
    {
        uint8_t* a = *(uint8_t**)(s->p + o);
        int c = *(int32_t*)(s->p + o + 8), m = *(int32_t*)(s->p + o + 12);
        if (c == n && m >= c && a && !((uintptr_t)a & 15) && !IsBadReadPtr(a, (size_t)n * 48))
        {
            s->arr = o;
            memcpy(s->ref, a, (size_t)n * 48);
            break;
        }
    }
    if (!s->arr)
    {
        return 0;
    }
    float pos[OB_BONES][3], rq[OB_BONES][4], head = 0;
    s->pel = 0;
    int hits = 0;
    for (int i = 0; i < n; i++)
    {
        s->name[i] = ob_bone(s->p, i);
        s->par[i] = -1;
        if (i)
        {
            uint64_t pn = ob_parent(s->p, s->name[i]);
            for (int j = 0; j < i; j++)
                if (s->name[j] == pn)
                    s->par[i] = (int16_t)j;
        }
        s->has[i] = ob_index(s->leader, s->name[i]) >= 0;
        hits += s->has[i];
        s->kind[i] = 0;
        for (int k = 0; k < 18; k++)
            if (ob_name_is(s->name[i], k_chain[k]))
                s->kind[i] = (int8_t)(k + 1);
        if (!s->kind[i])
            for (int k = 0; k < 30; k++)
            {
                char fb[24];
                snprintf(fb, sizeof fb, "%s_%02d_%s", k_fing[k % 15 / 3], k % 3 + 1, k < 15 ? "l" : "r");
                if (ob_name_is(s->name[i], fb))
                    s->kind[i] = (int8_t)(20 + k);
            }
        s->arm[i] = s->kind[i] == 1 ? 1 : s->kind[i] == 4 ? 2 : s->par[i] >= 0 ? s->arm[s->par[i]] : 0;
        s->tw[i] = ob_name_is(s->name[i], "lowerarm_twist_01_l")   ? 1
                   : ob_name_is(s->name[i], "lowerarm_twist_02_l") ? 2
                   : ob_name_is(s->name[i], "lowerarm_twist_01_r") ? 3
                   : ob_name_is(s->name[i], "lowerarm_twist_02_r") ? 4
                                                                   : 0;
        int p = s->par[i];
        if (p < 0)
        {
            memcpy(pos[i], s->ref[i].t, 12);
            memcpy(rq[i], s->ref[i].q, 16);
        }
        else
        {
            float v[3];
            q_rot(rq[p], s->ref[i].t, v);
            for (int k = 0; k < 3; k++)
                pos[i][k] = pos[p][k] + v[k];
            q_mul(rq[p], s->ref[i].q, rq[i]);
        }
        s->face[i] = s->kind[i] == 10 || (s->par[i] >= 0 && s->face[s->par[i]]);
        if (s->kind[i] == 8)
            head = pos[i][2];
        if (s->kind[i] == 7)
            s->pel = pos[i][2];
    }
    if (arm_for(s->mesh))
    {
        static int dn;
        if (!dn++)
            for (int i = 0; i < n; i++)
            {
                uint8_t t[0x20] = {0};
                char b[80];
                memcpy(t + 0x18, &s->name[i], 8);
                cb_name(t, b);
            }
    }
    {
        int hd = -1, jw = -1, ll = -1, lr = -1;
        for (int i = 0; i < n; i++)
        {
            if (s->kind[i] == 8)
                hd = i;
            if (s->kind[i] == 10)
                jw = i;
            if (s->kind[i] == 11)
                ll = i;
            if (s->kind[i] == 12)
                lr = i;
        }
        float ax[3] = {-1, 0, 0}, iv[4];
        if (ll >= 0 && lr >= 0)
        {
            for (int c = 0; c < 3; c++)
                ax[c] = pos[lr][c] - pos[ll][c];
            float l = v_len(ax);
            if (l > .1f)
                for (int c = 0; c < 3; c++)
                    ax[c] /= l;
        }
        s->hd = -1;
        if (hd >= 0 && jw >= 0)
        {
            q_inv(rq[hd], iv);
            q_rot(iv, ax, s->side);
            s->hd = (int16_t)hd;
        };
    }
    for (int d = 0; d < 2; d++)
    {
        int b[4] = {-1, -1, -1, -1}, want[4] = {d ? 6 : 3, 20 + d * 15, 23 + d * 15, 29 + d * 15};
        for (int i = 0; i < n; i++)
            for (int j = 0; j < 4; j++)
                if (s->kind[i] == want[j])
                    b[j] = i;
        if (b[3] < 0)
            for (int i = 0; i < n; i++)
                if (s->kind[i] == 26 + d * 15)
                    b[3] = i;
        s->fok[d] = b[0] >= 0 && b[1] >= 0 && b[2] >= 0 && b[3] >= 0;
        if (s->fok[d])
        {
            float f[4], iv[4];
            fr_make(pos[b[0]], pos[b[1]], pos[b[2]], pos[b[3]], f);
            q_inv(rq[b[0]], iv);
            q_mul(iv, f, s->fa[d]);
        }
    }
    if (head < 60 || s->pel < 30)
    {
        return 0;
    }
    s->s = 168.35f / head;
    s->ok = 1;
    char a[80];
    cb_name(s->mesh, a);
    return 1;
}

static float q_roll(float* c, const float* ax, const float* want, float w)
{
    float l = v_len(ax);
    if (l < .01f)
        return 0;
    float u[3] = {ax[0] / l, ax[1] / l, ax[2] / l}, z0[3] = {0, 0, 1}, z[3], a[3], b[3];
    q_rot(c, z0, z);
    float da = v_dot(z, u), db = v_dot(want, u);
    for (int i = 0; i < 3; i++)
    {
        a[i] = z[i] - u[i] * da;
        b[i] = want[i] - u[i] * db;
    }
    if (v_len(a) < .05f || v_len(b) < .05f)
        return 0;
    float x[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}, t = atan2f(v_dot(x, u), v_dot(a, b)),
          h = t * w * .5f, r[4] = {u[0] * sinf(h), u[1] * sinf(h), u[2] * sinf(h), cosf(h)}, o[4];
    q_mul(r, c, o);
    memcpy(c, o, 16);
    return t * 57.2958f;
}

#define OB_LOOSE 0
#define TH_NEW 1
static DWORD g_late_t;
static void (*o_Draw)(void*, void*, void*);
static float g_vb_out[2], g_vb_hand[2][3];
static int g_vb_fake, g_tw_off;
static float g_vb_roll;
static float g_tw[2];
static int g_tw_n[2];
static float g_push[3];

static float ob_turn(const float* from, const float* to, const float* ax)
{
    float iv[4], d[4];
    q_inv(from, iv);
    q_mul(to, iv, d);
    float t = 2 * atan2f(d[0] * ax[0] + d[1] * ax[1] + d[2] * ax[2], d[3]);
    while (t > 3.14159f)
        t -= 6.28319f;
    while (t < -3.14159f)
        t += 6.28319f;
    return t;
}

static void ob_place(uint8_t* c, uint64_t root, const ObT* r)
{
    static uint8_t* f;
    static int a0, a1, a2;
    if (!f)
    {
        f = ob_fn(c, "SetBoneTransformByName");
        if (!f)
            return;
        a0 = ob_parm(f, "BoneName");
        a1 = ob_parm(f, "InTransform");
        a2 = ob_parm(f, "BoneSpace");
    }
    __attribute__((aligned(16))) uint8_t q[128] = {0};
    memcpy(q + a0, &root, 8);
    memcpy(q + a1, r, 48);
    q[a2] = 1;
    o_PE(c, f, q);
}

static struct
{
    int on;
    float ax[3], q[4], t, w;
} g_ar[2];

static void ar_roll(ObSec* s, int i, int p, float C[][4], int d, float w)
{
    if (!g_ar[d].on)
        return;
    float* ax = g_ar[d].ax;
    float hf = g_ar[d].t * w * .5f, r[4] = {ax[0] * sinf(hf), ax[1] * sinf(hf), ax[2] * sinf(hf), cosf(hf)}, b[4];
    (void)p;
    q_mul(g_ar[d].q, s->ref[i].q, b);
    q_mul(r, b, C[i]);
}

static uint8_t* vb_rigof(int d);
static uint64_t vb_root(int d);
static uint8_t* gu_pawn(void);

static int ob_ride(uint8_t* c, int d, int ok)
{
    uint8_t* rig = ok ? vb_rigof(d) : NULL;
    uint8_t* mm = gu_pawn() ? de_member(gu_pawn(), "Mesh") : NULL;
    if (!mm || !obj_alive(mm))
        return 0;
    uint8_t* to = rig ? rig : mm;
    if (de_member(c, "AttachParent") == to)
        return rig != NULL;
    __attribute__((aligned(16))) uint8_t p[512] = {0};
    uint8_t* at = ob_fn(c, "K2_AttachToComponent");
    if (!at)
        return 0;
    uint64_t nm = rig ? vb_root(d) : 0;
    memcpy(p + ob_at(at, "Parent"), &to, 8);
    memcpy(p + ob_at(at, "SocketName"), &nm, 8);
    p[ob_at(at, "LocationRule")] = p[ob_at(at, "RotationRule")] = 2;
    p[ob_at(at, "ScaleRule")] = 1;
    o_PE(c, at, p);
    memset(p, 0, 64);
    *(float*)p = rig ? 5.f : 1.f;
    de_call(c, "SetBoundsScale", p);
    return rig != NULL;
}

static void ob_onearm(ObSec* s, uint8_t* c, int d, float C[][4], float T[][3], int ok)
{
    uint8_t* a = *(uint8_t**)(c + s->arr);
    if (*(int32_t*)(c + s->arr + 8) != s->n || !a)
        return;
    int on = ob_ride(c, d, ok && g_vb.h[d].rig && g_vb_out[0] == 0 && !g_vb_fake);
    ObT* out = (ObT*)a;
    float at[3] = {0};
    const float k = .001f;
    for (int i = 0; i < s->n; i++)
        if (s->kind[i] == (d ? 4 : 1))
            memcpy(at, T[i], 12);
    float yq[4] = {0, 0, 0, 1}, mv[3] = {0};
    if (g_vb_out[0] != 0)
    {
        float h = g_vb_out[1] * .0087266f, v[3], w[3] = {at[0] - g_vb.head[0], at[1] - g_vb.head[1], at[2]};
        yq[2] = sinf(h);
        yq[3] = cosf(h);
        q_rot(yq, w, v);
        mv[0] = g_vb.head[0];
        mv[1] = g_vb.head[1];
        for (int j = 0; j < 3; j++)
            mv[j] += v[j] + g_vb.fwd[j] * g_vb_out[0];
    }
    else
        memcpy(mv, at, 12);
    for (int i = 0; i < s->n; i++)
    {
        int p = s->par[i], in = ok && s->arm[i] == d + 1, up = p >= 0 && ok && s->arm[p] == d + 1;
        ObT o = s->ref[i];
        o.t[0] = o.t[1] = o.t[2] = 0;
        o.s[0] = o.s[1] = o.s[2] = 1;
        if (p < 0)
        {
            q_mul(yq, C[i], o.q);
            memcpy(o.t, mv, 12);
            if (on)
            {
                float iv[4], v[3] = {mv[0] - g_vb.h[d].ht[0], mv[1] - g_vb.h[d].ht[1], mv[2] - g_vb.h[d].ht[2]}, q[4];
                q_inv(g_vb.h[d].hq, iv);
                q_rot(iv, v, o.t);
                q_mul(iv, o.q, q);
                memcpy(o.q, q, 16);
            }
            o.s[0] = o.s[1] = o.s[2] = s->s * k;
        }
        else
        {
            float iv[4];
            q_inv(C[p], iv);
            q_mul(iv, C[i], o.q);
            if (in && up)
            {
                float v[3] = {T[i][0] - T[p][0], T[i][1] - T[p][1], T[i][2] - T[p][2]}, w[3];
                q_rot(iv, v, w);
                for (int j = 0; j < 3; j++)
                    o.t[j] = w[j] / s->s;
            }
            else if (in)
                o.s[0] = o.s[1] = o.s[2] = 1 / k;
        }
        out[i] = o;
    }
    ob_place(c, s->name[0], &out[0]);
}

static float g_vb_left[2] = {1, 0};

static void vb_turn(const float* o, const float* on, const float* n, const float* nn, float* q)
{
    float z[3] = {0}, v[3] = {on[1] * o[2] - on[2] * o[1], on[2] * o[0] - on[0] * o[2], on[0] * o[1] - on[1] * o[0]},
          w[3] = {nn[1] * n[2] - nn[2] * n[1], nn[2] * n[0] - nn[0] * n[2], nn[0] * n[1] - nn[1] * n[0]}, a[4], b[4], ia[4];
    fr_make(z, z, o, v, a);
    fr_make(z, z, n, w, b);
    q_inv(a, ia);
    q_mul(b, ia, q);
}

static void vb_bend(int d, const float* o1, const float* o2, const float* n1, const float* n2, float* up, float* lo)
{
    static float was[2][3];
    float a = v_len(o1), b = v_len(o2), e = v_len(n1), f = v_len(n2);
    if (a < 1 || b < 1 || e < 1 || f < 1)
    {
        q_between(o1, n1, up);
        q_between(o2, n2, lo);
        return;
    }
    float r[3] = {(o1[1] * o2[2] - o1[2] * o2[1]) / (a * b), (o1[2] * o2[0] - o1[0] * o2[2]) / (a * b),
                  (o1[0] * o2[1] - o1[1] * o2[0]) / (a * b)},
          n[3] = {(n1[1] * n2[2] - n1[2] * n2[1]) / (e * f), (n1[2] * n2[0] - n1[0] * n2[2]) / (e * f),
                  (n1[0] * n2[1] - n1[1] * n2[0]) / (e * f)},
          m = v_len(n), w = (m - .04f) / .14f, k[3];
    if (v_len(r) < .05f)
    {
        q_between(o1, n1, up);
        q_between(o2, n2, lo);
        return;
    }
    w = w < 0 ? 0 : w > 1 ? 1 : w;
    if (v_len(was[d]) < .5f)
    {
        was[d][0] = g_vb_left[0];
        was[d][1] = g_vb_left[1];
        was[d][2] = 0;
    }
    float q[3], pd = 0;
    for (int c = 0; c < 3; c++)
    {
        q[c] = n1[c] / e + n2[c] / f;
    }
    float ql = v_len(q);
    if (ql < .01f)
        ql = 1;
    for (int c = 0; c < 3; c++)
        q[c] /= ql;
    pd = v_dot(was[d], q);
    for (int c = 0; c < 3; c++)
        k[c] = (was[d][c] - q[c] * pd) * (1 - w) + (m > .001f ? n[c] / m : 0) * w;
    float l = v_len(k);
    if (l < .05f)
    {
        memcpy(k, n, 12);
        l = m > .001f ? m : 1;
    }
    for (int c = 0; c < 3; c++)
        was[d][c] = k[c] /= l;
    vb_turn(o1, r, n1, k, up);
    vb_turn(o2, r, n2, k, lo);
}

static void ob_tip(ObSec* s, int i, int k, int d, const int* by, float T[][3])
{
    static float at[2][2][3];
    int j = (k - 20) % 15;
    if (j)
    {
        if (at[d][j - 1][2] > -9e8f)
            memcpy(T[i], at[d][j - 1], 12);
        return;
    }
    at[d][0][2] = at[d][1][2] = -1e9f;
    int a = by[k + 1], b = by[k + 2];
    if (a < 0 || b < 0)
        return;
    float l[3] = {v_len(s->ref[a].t) * s->s, v_len(s->ref[b].t) * s->s, 0}, u[3][3], q[3], r[3];
    l[2] = l[1] * 1.1f;
    for (int n = 0; n < 3; n++)
    {
        float m = v_len(g_vb.h[d].d[0][n]);
        if (m < .1f)
            return;
        for (int c = 0; c < 3; c++)
            u[n][c] = g_vb.h[d].d[0][n][c] / m;
    }
    for (int c = 0; c < 3; c++)
    {
        q[c] = l[0] * u[0][c] + l[1] * u[1][c] + l[2] * u[2][c];
        r[c] = g_vb.h[d].tip[c] - T[i][c];
    }
    float m = v_dot(r, q) / v_dot(q, q);
    m = m < .75f ? .75f : m > 1.35f ? 1.35f : m;
    float e[3];
    for (int c = 0; c < 3; c++)
        e[c] = g_vb.h[d].tip[c] - l[2] * u[2][c] - T[i][c] - m * (l[0] * u[0][c] + l[1] * u[1][c]);
    if (v_len(e) > 5)
        return;
    for (int c = 0; c < 3; c++)
    {
        at[d][0][c] = T[i][c] + m * l[0] * u[0][c] + e[c] * .5f;
        at[d][1][c] = T[i][c] + m * (l[0] * u[0][c] + l[1] * u[1][c]) + e[c];
    }
}

static void ob_pose(ObSec* s, uint8_t* leader, int headless)
{
    uint8_t* a = *(uint8_t**)(s->p + s->arr);
    if (*(int32_t*)(s->p + s->arr + 8) != s->n || !a)
        return;
    ObT* out = (ObT*)a;
    static ObT L[OB_BONES];
    static float C[OB_BONES][4], T[OB_BONES][3], D[OB_BONES][4];
    static uint8_t got[OB_BONES];
    int own = s->own && g_vb.on;
    for (int i = 0; i < s->n; i++)
        if (own)
        {
            int p = s->par[i];
            got[i] = 1;
            L[i] = s->ref[i];
            for (int c = 0; c < 3; c++)
                L[i].t[c] *= s->s;
            if (p >= 0)
            {
                float v[3];
                q_rot(L[p].q, L[i].t, v);
                q_mul(L[p].q, s->ref[i].q, L[i].q);
                for (int c = 0; c < 3; c++)
                    L[i].t[c] = L[p].t[c] + v[c];
            }
        }
        else
            got[i] = s->has[i] && !s->face[i] ? (uint8_t)ob_sockc(leader, s->name[i], &L[i]) : 0;
    if (!own)
        for (int i = 0; i < s->n; i++)
            if (got[i])
            {
                float z = 0;
                for (int c = 0; c < 4; c++)
                    z += L[i].q[c] * 0 + (c < 3 ? L[i].t[c] * 0 : 0);
                if (z != 0 || z != z || fabsf(L[i].t[0]) + fabsf(L[i].t[1]) + fabsf(L[i].t[2]) > 100000)
                {
                    got[i] = 0;
                }
            }
    if (own)
    {
        float r[2] = {g_vb.fwd[1], -g_vb.fwd[0]};
        if (g_vb.h[0].sh && g_vb.h[1].sh)
        {
            r[0] = g_vb.h[0].s[0] - g_vb.h[1].s[0];
            r[1] = g_vb.h[0].s[1] - g_vb.h[1].s[1];
        }
        float a2 = atan2f(r[1], r[0]) * .5f, tq[4] = {0, 0, sinf(a2), cosf(a2)}, n[4];
        g_vb_left[0] = cosf(a2 * 2);
        g_vb_left[1] = sinf(a2 * 2);
        for (int i = 0; i < s->n; i++)
            if (got[i])
            {
                q_mul(tq, L[i].q, n);
                memcpy(L[i].q, n, 16);
                q_rot(tq, L[i].t, n);
                memcpy(L[i].t, n, 12);
            }
    }
    int hx[2] = {-1, -1};
    for (int i = 0; i < s->n; i++)
    {
        if (s->kind[i] == 3)
            hx[0] = i;
        if (s->kind[i] == 6)
            hx[1] = i;
    }
    float el[2][4];
    int elb[2] = {-1, -1}, hinge = arm_for(s->mesh);
    float h1[3] = {0}, h2[3] = {0}, hz[3] = {0};
    int vb = s->own && g_vb.on, by[52];
    float sh[3] = {0}, elT[2][3] = {{0}}, ft[2][3] = {{0}}, kn[2][3] = {{0}}, lq[2][4];
    int legs[2] = {-1, -1};
    memset(by, -1, sizeof by);
    if (vb)
        for (int i = 0; i < s->n; i++)
            if (s->kind[i] > 0 && s->kind[i] < 52)
                by[s->kind[i]] = i;
    for (int pass = vb ? 0 : 1; pass < 2; pass++)
    {
        if (vb && pass)
        {
            int hd = by[8];
            if (hd >= 0)
                for (int c = 0; c < 3; c++)
                    sh[c] = g_vb.head[c] - T[hd][c];
            float hz2 = sqrtf(sh[0] * sh[0] + sh[1] * sh[1]);
            if (hz2 > 80)
            {
                sh[0] *= 80 / hz2;
                sh[1] *= 80 / hz2;
            }
            if (sh[2] < -110)
                sh[2] = -110;
            if (sh[2] > 25)
                sh[2] = 25;
            for (int d = 0; d < 2; d++)
            {
                int f = by[15 + d * 3];
                if (f >= 0)
                {
                    memcpy(ft[d], T[f], 12);
                    ft[d][0] += sh[0];
                    ft[d][1] += sh[1];
                }
            }
        }
        for (int i = 0; i < s->n; i++)
        {
            int p = s->par[i];
            float id[4] = {0, 0, 0, 1};
            memcpy(D[i], p >= 0 ? D[p] : id, 16);
            int k = s->kind[i];
            if (p < 0)
            {
                if (got[i])
                    memcpy(C[i], L[i].q, 16);
                else
                    memcpy(C[i], s->ref[i].q, 16);
                T[i][0] = got[i] ? L[i].t[0] : 0;
                T[i][1] = got[i] ? L[i].t[1] : 0;
                T[i][2] = got[i] ? L[i].t[2] : 0;
            }
            else
            {
                float v[3], l[3] = {s->ref[i].t[0] * s->s, s->ref[i].t[1] * s->s, s->ref[i].t[2] * s->s};
                q_rot(C[p], l, v);
                if (vb && pass)
                {
                    int pk = s->kind[p], d = pk > 3, e = by[d ? 5 : 2], h = by[d ? 6 : 3];
                    if ((pk == 1 || pk == 2 || pk == 4 || pk == 5) && e >= 0 && h >= 0 && elb[d] == e && g_vb.h[d].ok)
                    {
                        int lo = pk == 2 || pk == 5;
                        float w[3], n0 = v_len(s->ref[lo ? h : e].t) * s->s;
                        for (int c = 0; c < 3; c++)
                            w[c] = lo ? g_vb.h[d].w[c] - elT[d][c] : elT[d][c] - T[p][c];
                        float m = n0 > 1 ? v_len(w) / n0 : 1;
                        if (m > .6f && m < 2.5f)
                            for (int c = 0; c < 3; c++)
                                v[c] *= m;
                    }
                }
                for (int c = 0; c < 3; c++)
                    T[i][c] = T[p][c] + v[c];
                if (k == 7 && got[i] && !own)
                {
                    T[i][0] = L[i].t[0];
                    T[i][1] = L[i].t[1];
                    T[i][2] = L[i].t[2] * (s->pel * s->s) / 98.22f;
                }
                if (vb && pass && k == 7)
                    for (int c = 0; c < 3; c++)
                        T[i][c] += sh[c];
                if (vb && pass && (k == 13 || k == 16))
                {
                    int d = k == 16, e = by[k + 1], h = by[k + 2];
                    legs[d] = -1;
                    if (e >= 0 && h >= 0 && got[i] && got[e] && got[h])
                    {
                        float la = v_len(s->ref[e].t) * s->s, lb = v_len(s->ref[h].t) * s->s, to[3], u[3], pole[3];
                        for (int c = 0; c < 3; c++)
                        {
                            to[c] = ft[d][c] - T[i][c];
                            pole[c] = L[e].t[c] - (L[i].t[c] + L[h].t[c]) * .5f + g_vb.fwd[c] * 12;
                        }
                        float l = v_len(to);
                        if (l < 1)
                            l = 1;
                        for (int c = 0; c < 3; c++)
                            u[c] = to[c] / l;
                        float dm = l;
                        if (dm > (la + lb) * .999f)
                            dm = (la + lb) * .999f;
                        if (dm < fabsf(la - lb) + .5f)
                            dm = fabsf(la - lb) + .5f;
                        float pd = v_dot(pole, u);
                        for (int c = 0; c < 3; c++)
                            pole[c] -= u[c] * pd;
                        float pl = v_len(pole);
                        if (pl < .01f)
                            pl = 1;
                        for (int c = 0; c < 3; c++)
                            pole[c] /= pl;
                        float x = (la * la - lb * lb + dm * dm) / (2 * dm), y2 = la * la - x * x, y = y2 > 0 ? sqrtf(y2) : 0, o1[3], n1[3],
                              o2[3], n2[3];
                        for (int c = 0; c < 3; c++)
                        {
                            kn[d][c] = T[i][c] + u[c] * x + pole[c] * y;
                            o1[c] = L[e].t[c] - L[i].t[c];
                            n1[c] = kn[d][c] - T[i][c];
                            o2[c] = L[h].t[c] - L[e].t[c];
                            n2[c] = T[i][c] + u[c] * dm - kn[d][c];
                            ft[d][c] = T[i][c] + u[c] * dm;
                        }
                        q_between(o1, n1, D[i]);
                        q_between(o2, n2, lq[d]);
                        legs[d] = e;
                    }
                }
                if (vb && pass && (k == 14 || k == 17) && legs[k == 17] == i)
                {
                    memcpy(D[i], lq[k == 17], 16);
                    memcpy(T[i], kn[k == 17], 12);
                }
                if (vb && pass && (k == 15 || k == 18) && legs[k == 18] == p)
                {
                    memcpy(D[i], id, 16);
                    memcpy(T[i], ft[k == 18], 12);
                }
                if (vb && pass && (k == 1 || k == 4) && got[i] && g_vb.h[k == 4].ok)
                {
                    int sd = k == 4, h = hx[sd], e = by[k + 1];
                    if (h >= 0 && e >= 0 && got[h] && got[e])
                    {
                        if (g_vb.h[sd].sh)
                            memcpy(T[i], g_vb.h[sd].s, 12);
                        float la = v_len(s->ref[e].t) * s->s, lb = v_len(s->ref[h].t) * s->s, to[3], u[3], pole[3];
                        for (int c = 0; c < 3; c++)
                        {
                            to[c] = g_vb.h[sd].w[c] - T[i][c];
                            pole[c] = g_vb.h[sd].el ? g_vb.h[sd].e[c] - (T[i][c] + g_vb.h[sd].w[c]) * .5f : -g_vb.fwd[c] * .6f - (c == 2);
                        }
                        float l = v_len(to);
                        if (l < 1)
                            l = 1;
                        for (int c = 0; c < 3; c++)
                            u[c] = to[c] / l;
                        if (l > (la + lb) * .99f)
                        {
                            float g = l / ((la + lb) * .99f);
                            la *= g;
                            lb *= g;
                        }
                        float dm = l;
                        if (dm < fabsf(la - lb) + .5f)
                            dm = fabsf(la - lb) + .5f;
                        float pd = v_dot(pole, u);
                        for (int c = 0; c < 3; c++)
                            pole[c] -= u[c] * pd;
                        float pl = v_len(pole);
                        if (pl < .5f)
                        {
                            for (int c = 0; c < 3; c++)
                                pole[c] = -(c == 2);
                            pd = v_dot(pole, u);
                            for (int c = 0; c < 3; c++)
                                pole[c] -= u[c] * pd;
                            pl = v_len(pole);
                            if (pl < .01f)
                                pl = 1;
                        }
                        for (int c = 0; c < 3; c++)
                            pole[c] /= pl;
                        float x = (la * la - lb * lb + dm * dm) / (2 * dm), y2 = la * la - x * x, y = y2 > 0 ? sqrtf(y2) : 0, o1[3], n1[3],
                              o2[3], n2[3];
                        float tf[3], tl = 0;
                        if (g_vb.h[sd].el)
                        {
                            for (int c = 0; c < 3; c++)
                                tf[c] = g_vb.h[sd].e[c] - g_vb.h[sd].w[c];
                            tl = v_len(tf);
                        }
                        float fl = v_len(s->ref[h].t) * s->s;
                        if (tl > 4 && fl > 4)
                        {
                            float m = tl / fl;
                            fl *= m < .9f ? .9f : m > 1.15f ? 1.15f : m;
                        }
                        for (int c = 0; c < 3; c++)
                        {
                            elT[sd][c] = tl > 4 ? g_vb.h[sd].w[c] + tf[c] / tl * fl : T[i][c] + u[c] * x + pole[c] * y;
                            o1[c] = L[e].t[c] - L[i].t[c];
                            n1[c] = elT[sd][c] - T[i][c];
                            o2[c] = L[h].t[c] - L[e].t[c];
                            n2[c] = g_vb.h[sd].w[c] - elT[sd][c];
                        }
                        if (!OB_LOOSE)
                        {
                            float ua = v_len(s->ref[e].t) * s->s, ul = v_len(n1);
                            if (ul > 1 && ua > 1)
                            {
                                float w2 = ul < ua * .97f ? ua * .97f : ul > ua * 1.03f ? ua * 1.03f : ul;
                                for (int c = 0; c < 3; c++)
                                {
                                    n1[c] *= w2 / ul;
                                    T[i][c] = elT[sd][c] - n1[c];
                                }
                            }
                        }
                        vb_bend(sd, o1, o2, n1, n2, D[i], el[sd]);
                        elb[sd] = e;
                        if (sd && hinge)
                        {
                            memcpy(h1, n1, 12);
                            memcpy(h2, n2, 12);
                        }
                    }
                }
                else if ((k == 1 || k == 4) && got[i])
                {
                    int sd = k == 4, h = hx[sd], e = -1;
                    for (int j = i + 1; j < s->n; j++)
                        if (s->kind[j] == k + 1)
                            e = j;
                    if (h >= 0 && e >= 0 && got[h] && got[e])
                    {
                        float la = v_len(s->ref[e].t) * s->s, lb = v_len(s->ref[h].t) * s->s, to[3], u[3], pole[3];
                        for (int c = 0; c < 3; c++)
                        {
                            to[c] = L[h].t[c] - T[i][c];
                            pole[c] = L[e].t[c] - (L[i].t[c] + L[h].t[c]) * .5f;
                        }
                        float d = v_len(to);
                        if (d < 1)
                            d = 1;
                        for (int c = 0; c < 3; c++)
                            u[c] = to[c] / d;
                        float dm = d;
                        if (dm > (la + lb) * .999f)
                            dm = (la + lb) * .999f;
                        if (dm < fabsf(la - lb) + .5f)
                            dm = fabsf(la - lb) + .5f;
                        float pd = v_dot(pole, u);
                        for (int c = 0; c < 3; c++)
                            pole[c] -= u[c] * pd;
                        float pl = v_len(pole);
                        if (pl < .01f)
                        {
                            pole[0] = 0;
                            pole[1] = 0;
                            pole[2] = -1;
                            pd = v_dot(pole, u);
                            for (int c = 0; c < 3; c++)
                                pole[c] -= u[c] * pd;
                            pl = v_len(pole);
                            if (pl < .01f)
                                pl = 1;
                        }
                        for (int c = 0; c < 3; c++)
                            pole[c] /= pl;
                        float x = (la * la - lb * lb + dm * dm) / (2 * dm), y2 = la * la - x * x, y = y2 > 0 ? sqrtf(y2) : 0, E[3], o1[3],
                              n1[3], o2[3], n2[3];
                        for (int c = 0; c < 3; c++)
                        {
                            E[c] = T[i][c] + u[c] * x + pole[c] * y;
                            o1[c] = L[e].t[c] - L[i].t[c];
                            n1[c] = E[c] - T[i][c];
                            o2[c] = L[h].t[c] - L[e].t[c];
                            n2[c] = T[i][c] + u[c] * dm - E[c];
                        }
                        q_between(o1, n1, D[i]);
                        q_between(o2, n2, el[sd]);
                        elb[sd] = e;
                        if (sd && hinge)
                        {
                            memcpy(h1, n1, 12);
                            memcpy(h2, n2, 12);
                        }
                    }
                }
                if ((k == 2 || k == 5) && elb[k == 5] == i)
                    memcpy(D[i], el[k == 5], 16);
                int hs = k == 5 || k == 6 || k >= 35, vh = vb && pass && g_vb.h[hs].ok && s->fok[hs] && elb[hs] >= 0;
                if (vb && pass && g_vb.h[k == 5].ok && (k == 2 || k == 5) && elb[k == 5] == i)
                    memcpy(T[i], elT[k == 5], 12);
                if (k == 3 || k == 6)
                    memcpy(D[i], id, 16);
                if (got[i] && !(vh && k >= 20))
                    q_mul(D[i], L[i].q, C[i]);
                else
                    q_mul(C[p], s->ref[i].q, C[i]);
                if (vh && (k == 3 || k == 6))
                {
                    float iv[4];
                    q_inv(s->fa[hs], iv);
                    q_mul(g_vb.h[hs].q, iv, C[i]);
                    memcpy(T[i], g_vb.h[hs].w, 12);
                }
                if (vb && pass && s->tw[i] && !g_tw_off)
                {
                    int d = s->tw[i] > 2;
                    if (g_vb.h[d].ok && elb[d] == p)
                        ar_roll(s, i, p, C, d, s->tw[i] & 1 ? 1 : .55f);
                }
                if (vh && k >= 20 && (k - 20) % 15 < 3 && g_vb.h[hs].tp)
                    ob_tip(s, i, k, hs, by, T);
                if (vh && k >= 20)
                {
                    int fk = (k - 20) % 15, f = fk / 3, j = fk % 3;
                    if (g_vb.h[hs].df[f])
                    {
                        float cur[3], ro[4], o[4];
                        if (j < 2 && by[k + 1] >= 0)
                            q_rot(C[i], s->ref[by[k + 1]].t, cur);
                        else
                            q_rot(C[i], s->ref[i].t, cur);
                        q_between(cur, g_vb.h[hs].d[f][j], ro);
                        q_mul(ro, C[i], o);
                        memcpy(C[i], o, 16);
                    }
                }
            }
            float n = sqrtf(C[i][0] * C[i][0] + C[i][1] * C[i][1] + C[i][2] * C[i][2] + C[i][3] * C[i][3]);
            if (n > 0)
                for (int c = 0; c < 4; c++)
                    C[i][c] /= n;
            if (hinge && v_len(h1) > 1 && (k == 4 || k == 5))
            {
                float up[3] = {0, 0, 1};
                if (k == 4)
                {
                    float l = v_len(h1) * v_len(h2),
                          n2[3] = {(h1[1] * h2[2] - h1[2] * h2[1]) / l, (h1[2] * h2[0] - h1[0] * h2[2]) / l,
                                   (h1[0] * h2[1] - h1[1] * h2[0]) / l},
                          m = v_len(n2), w = (m - .06f) / .2f;
                    w = w < 0 ? 0 : w > 1 ? 1 : w;
                    float t = w > 0 ? q_roll(C[i], h1, n2, w) : 0;
                    q_rot(C[i], up, hz);
                    static DWORD lt;
                    static int lc;
                    if (lc < 12 && GetTickCount() - lt > 2000)
                    {
                        lt = GetTickCount();
                        lc++;
                    }
                }
                else
                    q_roll(C[i], h2, hz, 1);
            }
            if (vb && pass && !g_tw_off && (k == 2 || k == 5) && s->fok[k == 5] && g_vb.h[k == 5].ok && elb[k == 5] == i && by[k + 1] >= 0)
            {
                int d = k == 5, h = by[k + 1];
                float iv[4], hq[4], rq[4], want[4], ax[3];
                q_inv(s->fa[d], iv);
                q_mul(g_vb.h[d].q, iv, hq);
                q_inv(s->ref[h].q, rq);
                q_mul(hq, rq, want);
                for (int c = 0; c < 3; c++)
                    ax[c] = g_vb.h[d].w[c] - elT[d][c];
                float l = v_len(ax);
                g_ar[d].on = 0;
                if (l > 1)
                {
                    for (int c = 0; c < 3; c++)
                        ax[c] /= l;
                    float t = ob_turn(C[i], want, ax);
                    if (g_tw_n[d]++)
                    {
                        if (t - g_tw[d] > 4.0f)
                            t -= 6.28319f;
                        else if (t - g_tw[d] < -4.0f)
                            t += 6.28319f;
                        if (t > 4.2f || t < -4.2f)
                            t = t > 0 ? t - 6.28319f : t + 6.28319f;
                    }
                    g_tw[d] = t;
                    g_ar[d].on = 1;
                    memcpy(g_ar[d].ax, ax, 12);
                    memcpy(g_ar[d].q, C[i], 16);
                    g_ar[d].t = t;
                    int tw = 0;
                    for (int j = i + 1; j < s->n; j++)
                        if (s->tw[j] && (s->tw[j] > 2) == d)
                            tw = 1;
                    g_ar[d].w = tw ? .45f : .6f;
                    float hf = t * g_ar[d].w * .5f, r[4] = {ax[0] * sinf(hf), ax[1] * sinf(hf), ax[2] * sinf(hf), cosf(hf)}, o[4];
                    q_mul(r, C[i], o);
                    memcpy(C[i], o, 16);
                }
            }
            if (s->hd >= 0 && k >= 10 && k <= 12 && s->talk[0] > .02f)
            {
                float ax[3];
                q_rot(C[s->hd], s->side, ax);
                if (k == 10)
                {
                    float h = s->talk[0] * 8 * .0087266f, sn = sinf(h), rr[4] = {ax[0] * sn, ax[1] * sn, ax[2] * sn, cosf(h)}, o[4];
                    q_mul(rr, C[i], o);
                    memcpy(C[i], o, 16);
                }
                else
                {
                    float w = (s->talk[1] - .45f) * s->talk[0] * (k == 11 ? -.9f : .9f);
                    for (int c = 0; c < 3; c++)
                        T[i][c] += ax[c] * w;
                }
            }
            if (vb)
                continue;
            ObT o = s->ref[i];
            if (p < 0)
            {
                memcpy(o.q, C[i], 16);
                memcpy(o.t, T[i], 12);
                o.s[0] = o.s[1] = o.s[2] = s->s;
            }
            else
            {
                float iv[4], d[3] = {T[i][0] - T[p][0], T[i][1] - T[p][1], T[i][2] - T[p][2]}, v[3];
                q_inv(C[p], iv);
                q_mul(iv, C[i], o.q);
                q_rot(iv, d, v);
                for (int c = 0; c < 3; c++)
                    o.t[c] = v[c] / s->s;
                if (k == 8 && headless && g_vb_out[0] == 0)
                    o.s[0] = o.s[1] = o.s[2] = .001f;
            }
            out[i] = o;
        }
    }
    if (vb)
    {
        int d = hinge ? 1 : 0;
        ob_onearm(s, s->p, d, C, T, g_vb.h[d].ok);
        if (s->p2 && obj_alive(s->p2))
            ob_onearm(s, s->p2, !d, C, T, g_vb.h[!d].ok);
        return;
    }
    ob_place(s->p, s->name[0], &out[0]);
}

static int ob_byte(uint8_t* o, const char* n)
{
    int hit;
    QkE* e = qk_at(*(uint8_t**)(o + 0x10), qk_hash(n, 5), &hit);
    if (hit && qk_good(e))
        return (int)e->v;
    for (uint8_t* c = *(uint8_t**)(o + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        {
            char a[80];
            if (!_stricmp(cb_name(p + 0x10, a), n))
                return (int)qk_val(e, *(int32_t*)(p + 0x4C) << 8 | p[0x7A], 0);
        }
    return (int)qk_val(e, -1, 1);
}

static int ob_bool(uint8_t* o, int bm)
{
    return bm >= 0 && (o[bm >> 8] & (bm & 255)) != 0;
}

static void ob_flag(uint8_t* o, const char* fn, int v)
{
    uint8_t p[16] = {0};
    p[0] = (uint8_t)v;
    de_call(o, fn, p);
}

static int ob_sock_w(uint8_t* c, uint64_t name, ObT* out)
{
    uint8_t* f = ob_fn(c, "GetSocketTransform");
    if (!f)
        return 0;
    int a = ob_parm(f, "InSocketName"), b = ob_parm(f, "TransformSpace"), r = ob_parm(f, "ReturnValue");
    __attribute__((aligned(16))) uint8_t p[128] = {0};
    if (a < 0 || b < 0 || r < 0 || r + 48 > 128)
        return 0;
    memcpy(p + a, &name, 8);
    p[b] = 0;
    o_PE(c, f, p);
    memcpy(out, p + r, 48);
    return 1;
}

static int g_vb_both;

static int ob_in(void)
{
    return g_hosting || g_client || g_solo == 1 || g_solo == 2;
}

static int vb_want(void)
{
    return ob_in() && !g_is_flat;
}

static struct
{
    uint8_t *hand, *rig;
    uint64_t b[17], el, wr, sh;
    int have[17], hel, hwr, hsh, said;
} vb_r[2];

static uint8_t* vb_rigof(int d)
{
    return vb_r[d].rig && obj_alive(vb_r[d].rig) ? vb_r[d].rig : NULL;
}

static uint64_t vb_root(int d)
{
    return vb_r[d].b[0];
}

static uint8_t* sc_hand(int i);

static int vb_rig(int d)
{
    static DWORD t[2];
    uint8_t* h = sc_hand(d);
    if (!h)
        return 0;
    if (vb_r[d].hand == h && vb_r[d].rig && obj_alive(vb_r[d].rig))
        return 1;
    DWORD now = GetTickCount();
    if (now - t[d] < 500)
        return 0;
    t[d] = now;
    memset(&vb_r[d], 0, sizeof vb_r[d]);
    uint8_t q[16] = {0};
    uint8_t* m = de_call(h, "GetVisualHandMesh", q) ? *(uint8_t**)q : NULL;
    if (!m || !obj_alive(m))
        m = de_member(h, "CosmeticHandMesh");
    if (!m || !obj_alive(m))
        return 0;
    static int dumped[2];
    int n = ob_count(m);
    char a[80], s[1200];
    int k = 0;
    const char* sd = d ? "R" : "L";
    const char* wn[4] = {"Hand", "Wrist", "hand", "wrist"};
    const char* fn[5] = {"Index", "Middle", "Ring", "Pinky", "Thumb"};
    if (!dumped[d]++)
    {
        for (int i = 0; i < n && i < 90; i++)
        {
            uint8_t tt[0x20] = {0};
            uint64_t bn = ob_bone(m, i);
            memcpy(tt + 0x18, &bn, 8);
            k += snprintf(s + k, sizeof s - k, " %s", cb_name(tt, a));
            if (k > 1000)
                break;
        };
    }
    char bn[40];
    for (int i = 0; i < 4 && !vb_r[d].have[0]; i++)
    {
        snprintf(bn, sizeof bn, "%s_%s", sd, wn[i]);
        uint64_t nm = gu_name(bn);
        if (ob_index(m, nm) >= 0)
        {
            vb_r[d].b[0] = nm;
            vb_r[d].have[0] = 1;
        }
    }
    for (int f = 0; f < 5; f++)
        for (int j = 0; j < 3; j++)
        {
            snprintf(bn, sizeof bn, "%s_%s_%02d", sd, fn[f], j + 1);
            uint64_t nm = gu_name(bn);
            if (ob_index(m, nm) >= 0)
            {
                vb_r[d].b[1 + f * 3 + j] = nm;
                vb_r[d].have[1 + f * 3 + j] = 1;
            }
        }
    {
        ObT x[4];
        int ok = 1;
        for (int j = 0; j < 4; j++)
        {
            snprintf(bn, sizeof bn, "%s_Index_%02d", sd, j + 1);
            uint64_t nm = gu_name(bn);
            ok = ok && ob_index(m, nm) >= 0 && ob_sock(m, nm, &x[j]);
        }
        if (ok)
        {
            float l[3];
            for (int j = 0; j < 3; j++)
            {
                float v[3] = {x[j + 1].t[0] - x[j].t[0], x[j + 1].t[1] - x[j].t[1], x[j + 1].t[2] - x[j].t[2]};
                l[j] = v_len(v);
            }
            int up = l[0] > 5.8f;
            if (up)
                for (int f = 0; f < 4; f++)
                    for (int j = 0; j < 3; j++)
                    {
                        snprintf(bn, sizeof bn, "%s_%s_%02d", sd, fn[f], j + 2);
                        uint64_t nm = gu_name(bn);
                        if (ob_index(m, nm) >= 0)
                            vb_r[d].b[1 + f * 3 + j] = nm;
                    }
        }
    }
    if (!vb_r[d].have[0] && vb_r[d].have[4])
    {
        uint64_t pn = ob_parent(m, vb_r[d].b[4]);
        if (ob_index(m, pn) >= 0)
        {
            vb_r[d].b[0] = pn;
            vb_r[d].have[0] = 1;
        }
    }
    int eo = cb_prop(h, "ElbowBone");
    if (eo)
    {
        memcpy(&vb_r[d].el, h + eo, 8);
        vb_r[d].hel = ob_index(m, vb_r[d].el) >= 0;
    }
    {
        int w = cb_prop(h, "WristBone"), z = cb_prop(h, "ShoulderBone");
        if (w)
        {
            memcpy(&vb_r[d].wr, h + w, 8);
            vb_r[d].hwr = ob_index(m, vb_r[d].wr) >= 0;
        }
        if (z)
        {
            memcpy(&vb_r[d].sh, h + z, 8);
            vb_r[d].hsh = ob_index(m, vb_r[d].sh) >= 0;
        }
    }
    vb_r[d].hand = h;
    vb_r[d].rig = m;
    return 1;
}

static void vb_in(const ObT* w, const float* v, float* o)
{
    float d[3] = {v[0] - w->t[0], v[1] - w->t[1], v[2] - w->t[2]}, iv[4];
    q_inv(w->q, iv);
    q_rot(iv, d, o);
    for (int c = 0; c < 3; c++)
        if (fabsf(w->s[c]) > .001f)
            o[c] /= w->s[c];
}

static void vb_calc(uint8_t* mm)
{
    memset(&g_vb, 0, sizeof g_vb);
    if (!vb_want() || !mm)
        return;
    uint8_t* pc = gu_pc();
    uint8_t* cm = pc ? de_member(pc, "PlayerCameraManager") : NULL;
    if (!cm || !obj_alive(cm))
        return;
    uint8_t p[32] = {0};
    float cl[3], cr[3];
    if (!de_call(cm, "GetCameraLocation", p))
        return;
    memcpy(cl, p, 12);
    memset(p, 0, 32);
    {
        uint8_t* me = gu_pawn();
        uint8_t* cc = me ? de_member(me, "CameraComponent") : NULL;
        if (cc && obj_alive(cc) && de_call(cc, "K2_GetComponentLocation", p))
        {
            float n[3], g[3];
            memcpy(n, p, 12);
            for (int c = 0; c < 3; c++)
                g[c] = n[c] - cl[c];
            if (v_len(g) < 150)
                memcpy(cl, n, 12);
        }
    }
    memset(p, 0, 32);
    if (!de_call(cm, "GetCameraRotation", p))
        return;
    memcpy(cr, p, 12);
    ObT w;
    if (!ob_sock_w(mm, 0, &w))
        return;
    float py = cr[0] * .0174533f, yw = cr[1] * .0174533f, f[3] = {cosf(py) * cosf(yw), cosf(py) * sinf(yw), sinf(py)},
          u[3] = {-sinf(py) * cosf(yw), -sinf(py) * sinf(yw), cosf(py)}, hd[3];
    for (int c = 0; c < 3; c++)
        hd[c] = cl[c] - f[c] * 9 - u[c] * 8;
    vb_in(&w, hd, g_vb.head);
    {
        float a[3], b[3] = {w.t[0] + cosf(yw) * 100, w.t[1] + sinf(yw) * 100, w.t[2]};
        vb_in(&w, b, a);
        float l = v_len(a);
        if (l > .1f)
            for (int c = 0; c < 3; c++)
                g_vb.fwd[c] = a[c] / l;
    }
    g_vb.on = 1;
    for (int d = 0; d < 2; d++)
    {
        if (!vb_rig(d) || !vb_r[d].have[0])
            continue;
        ObT x;
        float P[16][3], Z[5][3] = {{0}};
        for (int i = 0; i < 16; i++)
            if (vb_r[d].have[i] && ob_sock_w(vb_r[d].rig, vb_r[d].b[i], &x))
            {
                memcpy(P[i], x.t, 12);
                if (i && i % 3 == 0)
                {
                    float sg = d ? -1.f : 1.f, ax[3] = {sg, 0, 0};
                    if (i == 15 && TH_NEW)
                    {
                        ax[0] = sg * 0.9753f;
                        ax[1] = sg * 0.2205f;
                        ax[2] = sg * 0.0141f;
                    }
                    q_rot(x.q, ax, Z[i / 3 - 1]);
                }
            }
        for (int i = 0; i < 16; i++)
            if (vb_r[d].have[i])
            {
                float v[3];
                vb_in(&w, P[i], v);
                memcpy(P[i], v, 12);
            }
        int pk = vb_r[d].have[10] ? 10 : 7;
        if (!vb_r[d].have[1] || !vb_r[d].have[4] || !vb_r[d].have[pk])
            continue;
        float W[3];
        memcpy(W, P[0], 12);
        if (vb_r[d].hwr && ob_sock_w(vb_r[d].rig, vb_r[d].wr, &x))
            vb_in(&w, x.t, W);
        memcpy(g_vb.h[d].w, W, 12);
        if (ob_sock_w(vb_r[d].rig, vb_r[d].b[0], &x))
        {
            float iq[4];
            q_inv(w.q, iq);
            q_mul(iq, x.q, g_vb.h[d].hq);
            vb_in(&w, x.t, g_vb.h[d].ht);
            g_vb.h[d].rig = x.s[0] > .2f && x.s[1] > .2f && x.s[2] > .2f;
        }
        if (vb_r[d].hsh && ob_sock_w(vb_r[d].rig, vb_r[d].sh, &x))
        {
            vb_in(&w, x.t, g_vb.h[d].s);
            float hs[3] = {g_vb.h[d].s[0] - g_vb.head[0], g_vb.h[d].s[1] - g_vb.head[1], g_vb.h[d].s[2] - g_vb.head[2]};
            g_vb.h[d].sh = v_len(hs) < 70;
            float fl2 = sqrtf(hs[0] * hs[0] + hs[1] * hs[1]);
            if (fl2 > 2 && fl2 < 19)
            {
                g_vb.h[d].s[0] = g_vb.head[0] + hs[0] * 19 / fl2;
                g_vb.h[d].s[1] = g_vb.head[1] + hs[1] * 19 / fl2;
            }
            if (hs[2] > -19)
                g_vb.h[d].s[2] = g_vb.head[2] - 19;
            static int said[2];
            static DWORD st[2];
            if (said[d] < 4 && GetTickCount() - st[d] > 4000)
            {
                st[d] = GetTickCount();
                said[d]++;
                float pw[3] = {P[0][0] - W[0], P[0][1] - W[1], P[0][2] - W[2]};
            }
        }
        if (d == 1 && (g_push[0] != 0 || g_push[1] != 0 || g_push[2] != 0))
        {
            float pw[3] = {w.t[0] + g_push[0], w.t[1] + g_push[1], w.t[2] + g_push[2]}, pl[3];
            vb_in(&w, pw, pl);
            for (int c = 0; c < 3; c++)
                g_vb.h[1].w[c] += pl[c];
        }
        fr_make(W, P[1], P[4], P[pk], g_vb.h[d].q);
        if (vb_r[d].hel && ob_sock_w(vb_r[d].rig, vb_r[d].el, &x))
        {
            vb_in(&w, x.t, g_vb.h[d].e);
            g_vb.h[d].el = 1;
        }
        for (int f2 = 0; f2 < 5; f2++)
        {
            int b = 1 + f2 * 3;
            if (!vb_r[d].have[b] || !vb_r[d].have[b + 1] || !vb_r[d].have[b + 2])
                continue;
            for (int c = 0; c < 3; c++)
            {
                g_vb.h[d].d[f2][0][c] = P[b + 1][c] - P[b][c];
                g_vb.h[d].d[f2][1][c] = P[b + 2][c] - P[b + 1][c];
            }
            float ro[4], *e = g_vb.h[d].d[f2][2], zl = v_len(g_vb.h[d].d[f2][1]);
            q_inv(w.q, ro);
            q_rot(ro, Z[f2], e);
            if (v_dot(e, g_vb.h[d].d[f2][1]) > .2f * zl)
            {
                for (int c = 0; c < 3; c++)
                    e[c] *= zl;
            }
            else
            {
                q_between(g_vb.h[d].d[f2][0], g_vb.h[d].d[f2][1], ro);
                q_rot(ro, g_vb.h[d].d[f2][1], e);
            }
            if (f2 == 4 && TH_NEW)
            {
                float *m = g_vb.h[d].d[4][1], ml = v_len(m), bk[3];
                if (ml > .1f)
                {
                    for (int c = 0; c < 3; c++)
                        bk[c] = P[1][c] - P[pk][c];
                    float wide = v_len(bk), k = v_dot(bk, m) / (ml * ml);
                    for (int c = 0; c < 3; c++)
                        bk[c] -= m[c] * k;
                    float bl = v_len(bk);
                    if (bl > wide * .5f && bl > .1f)
                    {
                        for (int c = 0; c < 3; c++)
                            bk[c] /= bl;
                        float o = v_dot(e, bk);
                        if (o > 0)
                            for (int c = 0; c < 3; c++)
                                e[c] -= bk[c] * o;
                    }
                }
            }
            g_vb.h[d].df[f2] = 1;
        }
        if (g_vb.h[d].df[0])
        {
            float* z = g_vb.h[d].d[0][2];
            float l = v_len(z);
            if (l > .1f)
            {
                for (int c = 0; c < 3; c++)
                    g_vb.h[d].tip[c] = P[3][c] + z[c] / l * 2.3f + g_vb.h[d].w[c] - W[c];
                g_vb.h[d].tp = 1;
                if (d)
                {
                    float o[3], b[3];
                    for (int c = 0; c < 3; c++)
                        b[c] = (P[3][c] + z[c] / l * 2.3f) * w.s[c];
                    q_rot(w.q, b, o);
                    for (int c = 0; c < 3; c++)
                        g_vb_tip[c] = o[c] + w.t[c];
                }
            }
        }
        if (g_vb_fake)
        {
            float* f = g_vb.fwd;
            float rr[3] = {-f[1], f[0], 0};
            for (int c = 0; c < 3; c++)
            {
                float n = g_vb.head[c] + f[c] * g_vb_hand[d][0] + rr[c] * g_vb_hand[d][1] + (c == 2) * g_vb_hand[d][2];
                if (g_vb.h[d].tp)
                    g_vb.h[d].tip[c] += n - g_vb.h[d].w[c];
                g_vb.h[d].w[c] = n;
            }
            g_vb.h[d].el = g_vb.h[d].sh = 0;
            g_vb.h[d].tp = 0;
            float hr = g_vb_roll * (d ? -.0087266f : .0087266f), rq[4] = {sinf(hr), 0, 0, cosf(hr)}, nq[4];
            q_mul(g_vb.h[d].q, rq, nq);
            memcpy(g_vb.h[d].q, nq, 16);
        }
        float dx[3] = {g_vb.h[d].w[0] - g_vb.head[0], g_vb.h[d].w[1] - g_vb.head[1], g_vb.h[d].w[2] - g_vb.head[2]};
        g_vb.h[d].ok = v_len(dx) < 160;
    }
}

static int fo_flag(uint8_t* o, const char* fn);

static void vb_paint(uint8_t* m, int on)
{
    static int rm = -2, rd = -2;
    if (rm == -2)
    {
        rm = ob_byte(m, "bRenderInMainPass");
        rd = ob_byte(m, "bRenderInDepthPass");
    }
    if (rm < 0)
        return;
    if (rd >= 0)
    {
        if (on)
            m[rd >> 8] |= (uint8_t)(rd & 255);
        else
            m[rd >> 8] &= (uint8_t) ~(rd & 255);
    }
    if (ob_bool(m, rm) == on)
    {
        if (on)
            m[rm >> 8] &= (uint8_t) ~(rm & 255);
        else
            m[rm >> 8] |= (uint8_t)(rm & 255);
    }
    ob_flag(m, "SetRenderInMainPass", on);
}

static void vb_arms(int hide)
{
    static uint8_t* gone[2][2];
    static uint8_t sh[2][2];
    const char* nm[2] = {"CosmeticHandMesh", "SM_ArmL_Bandages"};
    static int rm = -2, cs = -2;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = sc_hand(d);
        for (int i = 0; i < 2; i++)
        {
            uint8_t* m = h ? de_member(h, nm[i]) : NULL;
            if (gone[d][i] && gone[d][i] != m)
                gone[d][i] = NULL;
            if (!m || !obj_alive(m))
                continue;
            if (rm == -2)
            {
                rm = ob_byte(m, "bRenderInMainPass");
                cs = ob_byte(m, "CastShadow");
            }
            if (hide)
            {
                if (gone[d][i] && !ob_bool(m, rm))
                    continue;
                if (!gone[d][i])
                {
                    sh[d][i] = (uint8_t)ob_bool(m, cs);
                }
                gone[d][i] = m;
                vb_paint(m, 0);
                ob_flag(m, "SetCastShadow", 0);
            }
            else if (gone[d][i])
            {
                vb_paint(m, 1);
                ob_flag(m, "SetCastShadow", sh[d][i]);
                gone[d][i] = NULL;
            }
        }
    }
}

static void ob_pair(ObSec* s, uint8_t* me, int hid)
{
    int need = g_vb.on && s->own && s->ok == 1 && !hid;
    if (s->p2 && !obj_alive(s->p2))
        s->p2 = NULL;
    if (need && !s->p2)
    {
        static DWORD t;
        DWORD now = GetTickCount();
        if (now - t < 300 && t)
            return;
        t = now;
        s->p2 = ob_twin(me, s->leader, s->f);
        if (s->p2 && ob_count(s->p2) != s->n)
        {
            ob_flag(s->p2, "SetHiddenInGame", 1);
            s->p2 = NULL;
        }
        if (s->p2)
        {
            ob_flag(s->p2, "SetCastShadow", 0);
            ob_flag(s->p, "SetCastShadow", 0);
        }
    }
    if (s->p2)
    {
        static int hb = -2;
        if (hb == -2)
            hb = ob_byte(s->p2, "bHiddenInGame");
        if (ob_bool(s->p2, hb) == need)
            ob_flag(s->p2, "SetHiddenInGame", !need);
    }
}

static int vb_fingertip(float* v)
{
    if (!g_vb.on || !g_vb_worn || !g_vb.h[1].tp)
        return 0;
    for (int c = 0; c < 3; c++)
        v[c] = g_vb_tip[c] + g_push[c];
    return 1;
}

static uint8_t* g_ob_sync[8];
static int g_ob_syncs;

static void ob_kill(uint8_t* c)
{
    if (!c || !obj_alive(c))
        return;
    ob_flag(c, "SetHiddenInGame", 1);
    uint8_t* a = *(uint8_t**)(c + 0x20);
    if (!a || !obj_alive(a))
        return;
    uint8_t q[32] = {0};
    memcpy(q, &a, 8);
    de_call(c, "K2_DestroyComponent", q);
}

static int ob_worn(uint8_t* c)
{
    static int hb = -2;
    if (hb == -2)
        hb = ob_byte(c, "bHiddenInGame");
    if (!ob_bool(c, hb))
        return 1;
    uint8_t q[16] = {0};
    return !de_call(c, "IsComponentTickEnabled", q) || q[0];
}

static void ob_rags(void)
{
    static uint8_t* was[24];
    static int wn;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    uint8_t* n[24];
    int nn = 0, c = 0;
    for (int i = 0; i < g_skn[SK_SEC]; i++)
    {
        uint8_t* o = g_sk[SK_SEC][i];
        if (!obj_alive(o) || !cb_is(*(uint8_t**)(o + 0x20), "BP_MPPlayerSync_C") || ob_worn(o))
            continue;
        int old = 0;
        for (int k = 0; k < wn; k++)
            old |= was[k] == o;
        if (!old)
        {
            if (nn < 24)
                n[nn++] = o;
            continue;
        }
        uint8_t* act = *(uint8_t**)(o + 0x20);
        uint8_t *h, *l[24];
        int m = 0, j = 0;
        static uint64_t tag;
        static int tg;
        if (!tag)
            tag = gu_name("TWDMPSec");
        if (!tg)
            tg = cb_prop(o, "ComponentTags");
        while (tg && m < 24 && (h = gx_next(&j, CX("StaticMeshComponent", 0))))
        {
            if (*(uint8_t**)(h + 0x20) != act || !obj_alive(h) || *(int32_t*)(h + tg + 8) != 1)
                continue;
            uint64_t* v = *(uint64_t**)(h + tg);
            if (v && v[0] == tag && !ob_worn(h))
                l[m++] = h;
        }
        for (int k = 0; k < m; k++)
            ob_kill(l[k]);
        ob_kill(o);
        c += m + 1;
    }
    memcpy(was, n, sizeof n);
    wn = nn;
}

static void ob_find(void)
{
    static int round;
    if (round == g_sk_round)
        return;
    round = g_sk_round;
    for (int i = 0; i < g_obn; i++)
    {
        ObSec* s = g_ob[i];
        if (obj_alive(s->f) && (!s->of || (obj_alive(s->of) && arm_for(de_member(s->of, "SkeletalMesh")))) && obj_alive(s->leader) &&
            (!s->p || obj_alive(s->p)) && de_member(s->f, "SkeletalMesh") == s->mesh)
            continue;
        if (s->ok == 2)
            arm_drop(s);
        else
            ob_kill(s->p);
        ob_kill(s->p2);
        free(s);
        g_ob[i--] = g_ob[--g_obn];
    }
    ob_rags();
    uint8_t* me = gu_pawn();
    for (int i = 0; i < g_skn[SK_SEC] && g_obn < OB_SECS * 8; i++)
    {
        uint8_t* o = g_sk[SK_SEC][i];
        if (!obj_alive(o))
            continue;
        int known = 0;
        for (int k = 0; k < g_obn; k++)
            if (g_ob[k]->f == o && !g_ob[k]->of)
                known++;
        if (known >= 2)
            continue;
        uint8_t* act = *(uint8_t**)(o + 0x20);
        uint8_t* ld = act && obj_alive(act) ? de_member(act, "Avatar") : NULL;
        if (!ld || !obj_alive(ld) || !de_member(ld, "SkeletalMesh") || !de_member(o, "SkeletalMesh"))
            continue;
        int mine = me && de_member(act, "OwnerChar") == me;
        if (known && !mine)
            continue;
        uint8_t* mm = mine && known ? de_member(me, "Mesh") : NULL;
        if (mine && known && (!mm || !obj_alive(mm)))
            continue;
        ObSec* s = (ObSec*)calloc(1, sizeof *s);
        if (!s)
            return;
        s->f = o;
        s->own = known;
        s->act = act;
        s->leader = known ? mm : ld;
        g_ob[g_obn++] = s;
        ob_setup(s, known ? me : act);
        if (s->ok)
        {
            ob_flag(o, "SetVisibility", 0);
            if (arm_for(s->mesh) && g_obn < OB_SECS * 8)
            {
                ObSec* a = (ObSec*)calloc(1, sizeof *a);
                if (a)
                {
                    a->f = o;
                    a->own = s->own;
                    a->act = act;
                    a->leader = s->leader;
                    a->of = o;
                    a->src = s->p;
                    a->mesh = s->mesh;
                    if (arm_set(known ? me : act, s->p, a->pc))
                    {
                        for (int j = 17; j >= 0; j--)
                            if (a->pc[j])
                                a->p = a->pc[j];
                        a->ok = 2;
                        g_ob[g_obn++] = a;
                    }
                    else
                        free(a);
                }
            }
        }
        return;
    }
}

static void ob_hats(void)
{
    static DWORD t;
    static int ch;
    DWORD now = GetTickCount();
    if (now - t < 250)
        return;
    t = now;
    for (int i = 0; i < g_obn; i++)
    {
        ObSec* s = g_ob[i];
        if (s->own || s->ok != 1 || !obj_alive(s->p) || !obj_alive(s->f))
            continue;
        if (!ch)
            ch = cb_prop(s->f, "AttachChildren");
        if (!ch)
            return;
        uint8_t* l[12];
        int n = 0;
        uint8_t** d = *(uint8_t***)(s->f + ch);
        int c = *(int32_t*)(s->f + ch + 8);
        for (int j = 0; d && j < c && j < 40 && n < 12; j++)
            if (d[j] && obj_alive(d[j]) && cb_is(d[j], "StaticMeshComponent") && de_member(d[j], "StaticMesh"))
                l[n++] = d[j];
        for (int j = 0; j < n; j++)
        {
            uint8_t q[32] = {0};
            if (!de_call(l[j], "GetAttachSocketName", q))
                continue;
            uint64_t nm = *(uint64_t*)q;
            if (!nm || ob_index(s->p, nm) < 0)
                continue;
            uint8_t* at = ob_fn(l[j], "K2_AttachToComponent");
            if (!at)
                return;
            __attribute__((aligned(16))) uint8_t p[256] = {0};
            memcpy(p + ob_at(at, "Parent"), &s->p, 8);
            memcpy(p + ob_at(at, "SocketName"), &nm, 8);
            o_PE(l[j], at, p);
            char a[80] = "";
            uint8_t* m = de_member(l[j], "StaticMesh");
            if (m)
                cb_name(m, a);
        }
    }
}

static uint8_t* tr_spawn(uint8_t* cls, const float* t, int local);

static void ob_alone(uint8_t* me)
{
    static uint8_t *w, *sy;
    static DWORD t, born;
    static int tries, said;
    DWORD now = GetTickCount();
    if (now - t < 400)
        return;
    t = now;
    uint8_t* pc = gu_pc();
    uint8_t* wd = actor_world(me);
    if (!pc || !wd)
        return;
    if (w != wd)
    {
        w = wd;
        sy = NULL;
        born = now;
        tries = said = 0;
    }
    if (now - born < 2500 || g_solo != 1)
        return;
    {
        char lv[80];
        if (g_is_flat && strstr(cb_name(wd, lv), "PrologueCh2"))
            return;
    }
    char own[24] = "", all[400];
    lb_init();
    if (g_solo_host)
    {
        EnterCriticalSection(&g_lb_cs);
        snprintf(own, sizeof own, "%s", look_allowed(look_mine(), g_slot >= 1 && g_slot <= 6 ? g_slot : 0));
        LeaveCriticalSection(&g_lb_cs);
    }
    else
    {
        EnterCriticalSection(&g_lb_cs);
        snprintf(all, sizeof all, "%s", g_looks);
        LeaveCriticalSection(&g_lb_cs);
        char k[48];
        snprintf(k, sizeof k, "%s=", my_disp());
        char* p = strstr(all, k);
        if (p)
        {
            snprintf(own, sizeof own, "%.23s", p + strlen(k));
            own[strcspn(own, "|")] = 0;
        }
    }
    int i = own[0] ? look_npc(own) : -1;
    char nm[40];
    if (i < 0 || !de_pawn_name(me, nm))
        return;
    float z[9] = {0, 0, 0, 0, 0, 0, 1, 1, 1};
    float* at = wa_loc(me);
    if (at)
        memcpy(z, at, 12);
    uint8_t* c;
    for (int k = 0; k < g_skn[SK_SYNC] && !sy; k++)
        if (obj_alive(g_sk[SK_SYNC][k]) && actor_world(g_sk[SK_SYNC][k]) == wd)
        {
            sy = g_sk[SK_SYNC][k];
        }
    if ((!sy || !obj_alive(sy)) && tries < 6)
    {
        tries++;
        c = de_load("/Game/TWDMP/BP_MPPlayerSync.BP_MPPlayerSync_C");
        sy = c ? tr_spawn(c, z, 1) : NULL;
        if (sy)
        {
            uint8_t p[32] = {0};
            *(uint8_t**)p = pc;
            de_call(sy, "SetOwner", p);
        };
        return;
    }
    if (!sy)
        return;
    const char* id = own[0] == '+' ? own + 1 : own;
    const char* path = k_av[i].mesh;
    int sk = !strncmp(path, "skin:", 5);
    wchar_t v[600];
    _snwprintf(v, 600, L"|%hs=%hs%hs%hs|", nm, path, sk ? "," : "", sk ? av_seed(id) : "");
    v[599] = 0;
    bp_set_on(wd, L"BP_MPAvatars_C", L"MeshPath", v);
}

static void ob_fresh(uint8_t* c)
{
    static const uint8_t want[14] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x83, 0xB9, 0x10, 0x0E, 0x00, 0x00, 0x00};
    static int ok = -1;
    if (ok < 0)
    {
        ok = !memcmp(g_base + 0x3E6C6D0, want, 14);
    }
    if (ok && c && obj_alive(c))
        ((void (*)(void*, void*))(g_base + 0x3E6C6D0))(c, NULL);
}

static void ob_late(void)
{
    if (OB_LOOSE || !ob_in() || g_ob_off || !cb_names || !vb_want())
    {
        g_late_t = 0;
        return;
    }
    uint8_t* me = gu_pawn();
    uint8_t* mm = me && obj_alive(me) ? de_member(me, "Mesh") : NULL;
    if (!mm || !obj_alive(mm))
        return;
    int any = 0;
    for (int i = 0; i < g_obn; i++)
        any |= g_ob[i]->own && g_ob[i]->ok == 1 && g_ob[i]->seen;
    if (!any)
        return;
    ob_fr++;
    vb_calc(mm);
    if (!g_vb.on)
        return;
    for (int i = 0; i < g_obn; i++)
    {
        ObSec* s = g_ob[i];
        if (!s->own || s->ok != 1 || !s->seen || s->leader != mm || !obj_alive(s->p) || !obj_alive(s->f))
            continue;
        ob_pose(s, mm, 1);
        ob_fresh(s->p);
        ob_fresh(s->p2);
    }
    g_late_t = GetTickCount();
    if (!g_late_t)
        g_late_t = 1;
}

static void sc_last(void);

static void h_Draw(void* a, void* b, void* c)
{
    LARGE_INTEGER x0, x1;
    QueryPerformanceCounter(&x0);
    ob_late();
    sc_last();
    QueryPerformanceCounter(&x1);
    g_mod_x += x1.QuadPart - x0.QuadPart;
    o_Draw(a, b, c);
}

static void ob_link(void)
{
    if (g_is_flat && !vb_want())
        return;
    uint8_t* pc = gu_pc();
    uint8_t* lp = pc ? de_member(pc, "Player") : NULL;
    uint8_t* vc = lp && obj_alive(lp) ? de_member(lp, "ViewportClient") : NULL;
    if (!vc || !obj_alive(vc))
        return;
    uint8_t** vt = *(uint8_t***)(vc + 0x28);
    if (!vt || vt[4] == (uint8_t*)h_Draw)
        return;
    if (vt[4] < g_base || vt[4] > g_base + 0x5000000)
        return;
    DWORD old;
    if (!VirtualProtect(&vt[4], 8, PAGE_READWRITE, &old))
        return;
    o_Draw = (void (*)(void*, void*, void*))vt[4];
    vt[4] = (uint8_t*)h_Draw;
    VirtualProtect(&vt[4], 8, old, &old);
}

static int bw_dev;

static struct
{
    uint64_t path;
    int most;
} bw_k[24];

static int bw_kn;

static struct
{
    uint8_t* y;
    DWORD bad, few;
    int tries, said;
} bw_v[8];

static void bw_again(uint8_t* y, uint8_t* av)
{
    int tg = cb_prop(y, "Tags");
    ob_flag(av, "SetHiddenInGame", 0);
    if (tg)
        *(int32_t*)(y + tg + 8) = 0;
}

static void bw_tick(uint8_t* me)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 300)
        return;
    t = now;
    static int tg, hg = -2, vg = -2, ah;
    if (!me)
        return;
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* y = g_sk[SK_SYNC][i];
        if (!obj_alive(y))
            continue;
        uint8_t* pw = de_member(y, "OwnerChar");
        uint8_t* av = de_member(y, "Avatar");
        if (!pw || !obj_alive(pw) || !av || !obj_alive(av))
            continue;
        if (!tg)
            tg = cb_prop(y, "Tags");
        if (hg == -2)
        {
            hg = ob_byte(av, "bHiddenInGame");
            vg = ob_byte(av, "bVisible");
            ah = ob_byte(y, "bHidden");
        }
        int s = -1;
        for (int j = 0; j < 8; j++)
            if (bw_v[j].y == y)
                s = j;
        for (int j = 0; j < 8 && s < 0; j++)
            if (!bw_v[j].y || !obj_alive(bw_v[j].y))
            {
                s = j;
                memset(&bw_v[j], 0, sizeof bw_v[j]);
                bw_v[j].y = y;
            }
        if (s < 0 || !tg)
            continue;
        if (bw_dev && pw != me)
        {
            bw_dev = 0;
            for (int j = 0; j < g_skn[SK_SEC]; j++)
            {
                uint8_t* o = g_sk[SK_SEC][j];
                if (obj_alive(o) && *(uint8_t**)(o + 0x20) == y)
                    ob_flag(o, "SetHiddenInGame", 1);
            }
            ob_flag(av, "SetHiddenInGame", 1);
            continue;
        }
        if (ob_bool(y, ah) || *(int32_t*)(y + tg + 8) < 1)
        {
            bw_v[s].bad = bw_v[s].few = 0;
            continue;
        }
        int n = 0;
        for (int j = 0; j < g_skn[SK_SEC]; j++)
        {
            uint8_t* o = g_sk[SK_SEC][j];
            if (obj_alive(o) && *(uint8_t**)(o + 0x20) == y && de_member(o, "SkeletalMesh") && !ob_bool(o, hg))
                n++;
        }
        if (!ob_bool(av, hg))
        {
            bw_v[s].bad = 0;
            continue;
        }
        char nm[40] = "?";
        uint64_t path = 0;
        uint8_t* td = *(uint8_t**)(y + tg);
        if (td)
            memcpy(&path, td, 8);
        de_pawn_name(pw, nm);
        int k = -1;
        for (int j = 0; j < bw_kn; j++)
            if (bw_k[j].path == path)
                k = j;
        if (k < 0 && bw_kn < 24)
        {
            k = bw_kn++;
            bw_k[k].path = path;
            bw_k[k].most = 0;
        }
        if (k >= 0 && n > bw_k[k].most)
            bw_k[k].most = n;
        int few = n && k >= 0 && n < bw_k[k].most;
        if (n && !few)
        {
            bw_v[s].bad = 0;
            bw_v[s].tries = 0;
            continue;
        }
        if (!bw_v[s].bad)
        {
            bw_v[s].bad = now;
            continue;
        }
        if (now - bw_v[s].bad < 1300)
            continue;
        bw_v[s].bad = 0;
        if (bw_v[s].tries >= (few ? 2 : 6))
        {
            if (!n)
                ob_flag(av, "SetHiddenInGame", 0);
            continue;
        }
        bw_v[s].tries++;
        bw_again(y, av);
        return;
    }
    if (hg == -2)
        return;
    for (int i = 0; i < g_obn; i++)
    {
        ObSec* s = g_ob[i];
        if (s->own || !s->ok || !obj_alive(s->p) || !obj_alive(s->f) || ob_bool(s->f, hg) || ob_bool(s->act, ah))
            continue;
        if (de_member(s->act, "OwnerChar") == me)
            continue;
        if (!ob_bool(s->p, vg))
        {
            ob_flag(s->p, "SetVisibility", 1);
        }
    }
}

static void ob_run(void)
{
    ob_fr++;
    ob_link();
    if (ob_in() && !g_ob_off && cb_names)
        bw_tick(gu_pawn());
    if (!ob_in() || g_ob_off || !cb_names)
        return;
    if (g_solo == 1 && gu_pawn())
        ob_alone(gu_pawn());
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    ob_find();
    static int hg = -2, ah = -2;
    int shown = 0, worn = 0;
    uint8_t* mm = de_member(me, "Mesh");
    if (mm && obj_alive(mm))
        vb_calc(mm);
    else
        g_vb.on = 0;
    ob_hats();
    int vr = g_vb.on;
    for (int i = 0; i < g_obn; i++)
    {
        ObSec* s = g_ob[i];
        if (s->own && s->ok && obj_alive(s->p) && obj_alive(s->f) && s->leader == mm && hg != -2 && !ob_bool(s->f, hg))
            worn = 1;
    }
    for (int i = 0; i < g_obn; i++)
    {
        ObSec* s = g_ob[i];
        if (!s->ok || !obj_alive(s->p) || !obj_alive(s->f) || !obj_alive(s->leader))
            continue;
        if (hg == -2)
        {
            hg = ob_byte(s->f, "bHiddenInGame");
            ah = ob_byte(me, "bHidden");
        }
        int hid = ob_bool(s->f, hg);
        if (s->own && s->leader != mm)
        {
            s->mesh = NULL;
            hid = 1;
        }
        if (s->own && vb_want() && !vr)
            hid = 1;
        if (ob_bool(s->p, hg) != hid)
        {
            ob_flag(s->p, "SetHiddenInGame", hid);
            if (s->ok == 2)
                for (int j = 0; j < 18; j++)
                    if (s->pc[j] && s->pc[j] != s->p && obj_alive(s->pc[j]))
                        ob_flag(s->pc[j], "SetHiddenInGame", hid);
        }
        if (s->own && s->ok == 1)
            ob_pair(s, me, hid);
        s->seen = !hid;
        if (hid)
            continue;
        if (s->own)
            shown = 1;
        if (!s->own && ob_bool(s->act, ah))
            continue;
        static int vb;
        if (!vb)
            vb = ob_byte(s->p, "bVisible");
        if (!s->own && vb && !ob_bool(s->p, vb) && de_member(s->act, "OwnerChar") == me)
            continue;
        if (s->ok != 2)
        {
            uint8_t* pw = s->own ? NULL : de_member(s->act, "OwnerChar");
            s->talk[0] = 0;
            if (pw && obj_alive(pw))
                memcpy(s->talk, pw + 0x374, 8);
            if (!(s->talk[0] >= 0 && s->talk[0] <= 1.01f))
                s->talk[0] = 0;
            if (!(s->own && g_vb.on && g_late_t && GetTickCount() - g_late_t < 300))
                ob_pose(s, s->leader, s->own);
        }
    }
    if (vr && hg == -2)
        hg = ob_byte(mm, "bHiddenInGame"), ah = ob_byte(me, "bHidden");
    vb_arms(vr && shown && !g_vb_both);
    g_vb_worn = vr && shown;
    static int was;
    static uint8_t* wm;
    if (!mm || !obj_alive(mm))
        return;
    if (vb_want())
    {
        static uint8_t* vm;
        if (vm != mm)
        {
            vm = mm;
            int o = cb_prop(mm, "VisibilityBasedAnimTickOption"), sb = ob_byte(mm, "bOwnerNoSee"), bv = ob_byte(mm, "bVisible");
        }
        was = 0;
        wm = NULL;
        return;
    }
    if (shown != was || wm != mm)
    {
        was = shown;
        wm = mm;
        if (shown)
        {
            int o = cb_prop(mm, "VisibilityBasedAnimTickOption");
            if (o)
            {
                mm[o] = 0;
            }
        }
        ob_flag(mm, "SetVisibility", !shown);
    }
}

static int pz_far(const float* at, uint8_t* pawn)
{
    uint8_t* r = *(uint8_t**)(pawn + 0x138);
    if (!r || !obj_alive(r))
        return 0;
    float* b = (float*)(r + 0x124);
    float x = at[0] - b[0], y = at[1] - b[1], z = at[2] - b[2];
    return x * x + y * y + z * z > 1000.f * 1000.f;
}

static int pz_skip(uint8_t* o, uint8_t* f, uint8_t* parms)
{
    static uint32_t id;
    static int hd, ch;
    static DWORD t;
    if (!g_hosting)
        return 0;
    if (!id)
    {
        if (!cb_names || !g_skn[SK_SYNC])
            return 0;
        DWORD now = GetTickCount();
        if (now - t < 1000)
            return 0;
        t = now;
        uint8_t* y = g_sk[SK_SYNC][0];
        if (!obj_alive(y))
            return 0;
        uint8_t* q = de_method(y, "ServerSetPose");
        if (!q)
            return 0;
        hd = ob_parm(q, "Head");
        ch = ob_parm(q, "Char");
        id = *(uint32_t*)(q + 0x18);
    }
    if (*(uint32_t*)(f + 0x18) != id)
        return 0;
    uint8_t* pw = *(uint8_t**)(parms + ch);
    (void)o;
    return pw && obj_alive(pw) && pz_far((float*)(parms + hd) + 4, pw);
}

static void pz_tick(void)
{
    static struct
    {
        uint8_t* s;
        uint32_t yaw0;
        ObT rel[3];
        int ok;
    } k[8];

    static int off[3];
    if (!g_hosting && !g_client)
        return;
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* s = g_sk[SK_SYNC][i];
        if (!obj_alive(s))
            continue;
        uint8_t* pw = de_member(s, "OwnerChar");
        if (!pw || !obj_alive(pw))
            continue;
        if (!off[0])
        {
            off[0] = cb_prop(s, "HeadT");
            off[1] = cb_prop(s, "HandLT");
            off[2] = cb_prop(s, "HandRT");
            if (!off[0] || !off[1] || !off[2])
            {
                off[0] = 0;
                return;
            }
        }
        uint8_t* r = *(uint8_t**)(pw + 0x138);
        if (!r || !obj_alive(r))
            continue;
        float* b = (float*)(r + 0x124);
        int f = -1;
        for (int j = 0; j < 8; j++)
            if (k[j].s == s)
                f = j;
        for (int j = 0; j < 8 && f < 0; j++)
            if (!k[j].s || !obj_alive(k[j].s))
            {
                f = j;
                memset(&k[j], 0, sizeof k[j]);
                k[j].s = s;
            }
        if (f < 0)
            continue;
        ObT* v[3];
        for (int j = 0; j < 3; j++)
            v[j] = (ObT*)(s + off[j]);
        if (!pz_far(v[0]->t, pw))
        {
            for (int j = 0; j < 3; j++)
            {
                memcpy(&k[f].rel[j], v[j], sizeof(ObT));
                for (int c = 0; c < 3; c++)
                    k[f].rel[j].t[c] -= b[c];
            }
            k[f].ok = 1;
            continue;
        }
        if (!k[f].ok)
            continue;
        for (int j = 0; j < 3; j++)
        {
            ObT o = k[f].rel[j];
            for (int c = 0; c < 3; c++)
                o.t[c] += b[c];
            memcpy(v[j], &o, sizeof(ObT));
        }
    }
}
