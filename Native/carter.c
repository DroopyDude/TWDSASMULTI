// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    char path[150];
    float w;
    int out;
} CrThing;

static CrThing cr_my[40], cr_his[8][40];
static int cr_myn, cr_hisn[8];
static uint64_t cr_hisgot[8];
typedef void (*fnDrop)(uint8_t*, const float*, const float*);

static struct
{
    uint8_t *o, *comp, *wid;
    char who[40];
    DWORD at, gone;
    int mine, empty, seen, told, real, away;
} cb2[8];

static DWORD ct_took;
static uint8_t* cb2_w;
static int wk_put(uint8_t* o, uint8_t* pawn);

static void cb2_many(void)
{
    static int done;
    if (done)
        return;
    done = 1;
    uint8_t* a = g_base + 0x2091F61;
    if (a[0] != 0x0F || a[1] != 0x85)
    {
        return;
    }
    DWORD o;
    if (!VirtualProtect(a, 6, PAGE_EXECUTE_READWRITE, &o))
        return;
    memset(a, 0x90, 6);
    VirtualProtect(a, 6, o, &o);
    FlushInstructionCache(GetCurrentProcess(), a, 6);
}

static int de_refuse(uint8_t* obj, uint8_t* f, void* parms);
static int ct_busy;
static int ct_known(uint8_t* o);

static void ct_here(uint8_t* o, float* y)
{
    float r[4] = {0};
    de_call(o, "K2_GetActorRotation", r);
    float* z = wa_loc(o);
    float a = r[1] * .00872665f;
    memset(y, 0, 48);
    y[2] = sinf(a);
    y[3] = cosf(a);
    if (z)
        memcpy(y + 4, z, 12);
    y[8] = y[9] = y[10] = 1;
}

static int ct_known(uint8_t* o)
{
    for (int i = 0; i < 8; i++)
        if (cb2[i].o == o)
            return i + 1;
    return 0;
}

static int ct_free(void)
{
    int j = 0;
    for (int i = 0; i < 8; i++)
        if (!cb2[i].o)
            return i;
    for (int i = 1; i < 8; i++)
        if (cb2[i].at < cb2[j].at)
            j = i;
    return j;
}

static uint8_t* ct_newest(uint8_t* w)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && obj_live(o) && cb_is(o, "TWDPlayerLootDrop") && actor_world(o) == w && !ct_known(o))
        {
            int old = 0;
            for (int k = 0; k < 16; k++)
                if (g_bag[k].bag == o)
                    old = 1;
            if (!old)
                return o;
        }
    }
    return NULL;
}

static void ct_dress(uint8_t* o)
{
    uint8_t q[32] = {0};
    de_call(o, "SetReplicates", q);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), b = 0;
    for (int i = 0; i < nn; i++)
    {
        uint8_t* p = ch[i >> 16];
        uint8_t* c = p ? *(uint8_t**)(p + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!c || !obj_live(c) || *(uint8_t**)(c + 0x20) != o || !cb_is(c, "MaterialBillboardComponent"))
            continue;
        memset(q, 0, 32);
        de_call(c, "SetVisibility", q);
        b++;
    }
}

static void ct_say(const char* what, int i, const float* z)
{
    char m[140];
    snprintf(m, 140, "V|I|%s|%s|%.0f|%.0f|%.0f", what, cb2[i].who, z ? z[0] : 0, z ? z[1] : 0, z ? z[2] : 0);
    tk_post(m);
}

static float ct_spot[6] = {-8876, 6034, 353, 15.4f, 18.4f, -130};
static float ct_back = 16, ct_out = 20;

static float ct_seat(int s)
{
    static const signed char k[8] = {0, 1, -1, 2, -2, 0, 1, -1};
    return k[s & 7];
}

static uint8_t* ct_copy(uint8_t* kind, float x, float y, float z)
{
    float t[9] = {x, y, z, 0, ct_spot[5], 0, 1, 1, 1};
    return kind ? tr_spawn(kind, t, 1) : NULL;
}

static uint8_t* ct_got[48];
static int ct_gotn;
static int cr_inbag(uint8_t* who, uint8_t* sl);
static int cr_small(uint8_t* o);
static uint8_t* cr_new(const CrThing* q, float x, float y, float z);
static int cr_knows(int s);

static void ct_list(uint8_t* me)
{
    int own = me == gu_pawn();
    ct_gotn = 0;
    int i = 0;
    uint8_t* o;
    while (ct_gotn < 48 && (o = gx_next(&i, CX("SDIInventoryActor", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != actor_world(me) || wk_owner(o) != me)
            continue;
        uint8_t q[16] = {0};
        uint8_t* sl = de_call(o, "GetSlot", q) ? *(uint8_t**)q : NULL;
        if (own ? !sl || !obj_alive(sl) || !cr_inbag(me, sl) : !cr_small(o) || cb_held_by(o) == me || (sl && obj_alive(sl)))
            continue;
        if (cb_is(o, "BP_Walkie-Talkie_C") || mi_is(o))
            continue;
        ct_got[ct_gotn++] = o;
    }
}

static float ct_grid[8] = {5, 0, 30, 0, 0, 0, 6.5f, 0}, ct_side = -90;

static uint8_t* ct_part(uint8_t* bag, uint8_t* src, uint8_t* mesh, int sk, const float* at, float size)
{
    if (src)
    {
        sk = cb_is(src, "SkeletalMeshComponent");
        mesh = de_member(src, sk ? "SkeletalMesh" : "StaticMesh");
    }
    if (!mesh || !obj_alive(mesh))
        return NULL;
    uint8_t* cls = de_object(sk ? "SkeletalMeshComponent" : "StaticMeshComponent");
    uint8_t* fn = ob_fn(bag, "AddComponentByClass");
    if (!cls || !fn)
        return NULL;
    __attribute__((aligned(16))) uint8_t p[256] = {0};
    ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    memcpy(p + ob_at(fn, "Class"), &cls, 8);
    memcpy(p + ob_at(fn, "RelativeTransform"), &id, 48);
    o_PE(bag, fn, p);
    uint8_t* c = *(uint8_t**)(p + ob_at(fn, "ReturnValue"));
    if (!c || !obj_alive(c))
        return NULL;
    uint8_t q[128] = {0};
    de_call(c, "SetCollisionEnabled", q);
    uint8_t* sm = ob_fn(c, sk ? "SetSkeletalMesh" : "SetStaticMesh");
    if (!sm)
        return NULL;
    memset(p, 0, 256);
    memcpy(p, &mesh, 8);
    if (sk)
        p[8] = 1;
    o_PE(c, sm, p);
    uint8_t* gm = src ? ob_fn(src, "GetMaterial") : NULL;
    uint8_t* gn = src ? ob_fn(src, "GetNumMaterials") : NULL;
    if (gn)
    {
        memset(q, 0, 64);
        o_PE(src, gn, q);
    }
    int nm = gn ? *(int32_t*)q : 0;
    for (int i = 0; gm && i < nm && i < 12; i++)
    {
        memset(q, 0, 64);
        memcpy(q, &i, 4);
        o_PE(src, gm, q);
        uint8_t* mt = *(uint8_t**)(q + ob_at(gm, "ReturnValue"));
        if (!mt)
            continue;
        memset(q, 0, 64);
        memcpy(q, &i, 4);
        memcpy(q + 8, &mt, 8);
        de_call(c, "SetMaterial", q);
    }
    float ce[3] = {0}, ex[3] = {0};
    {
        static uint8_t *k, *f;
        if (!k)
        {
            k = de_object("Default__KismetSystemLibrary");
            f = k ? de_method(k, "GetComponentBounds") : NULL;
        }
        if (f)
        {
            memset(p, 0, 256);
            *(uint8_t**)p = c;
            o_PE(k, f, p);
            memcpy(ce, p + ob_at(f, "Origin"), 12);
            memcpy(ex, p + ob_at(f, "BoxExtent"), 12);
        }
    }
    float big = ex[0] > ex[1] ? ex[0] : ex[1];
    if (ex[2] > big)
        big = ex[2];
    float s = big > .5f ? size * .5f / big : 1;
    if (s > 1)
        s = 1;
    float v3[4] = {s, s, s, 0};
    memset(q, 0, 64);
    memcpy(q, v3, 12);
    de_call(c, "SetWorldScale3D", q);
    if (p[0] || 1)
    {
        float* z = wa_loc(c == NULL ? bag : bag);
        float off[3] = {(ce[0] - z[0]) * s, (ce[1] - z[1]) * s, (ce[2] - z[2]) * s};
        uint8_t* mv = ob_fn(c, "K2_SetWorldLocation");
        if (mv)
        {
            memset(p, 0, 256);
            float to[3] = {at[0] - off[0], at[1] - off[1], at[2] - off[2]};
            memcpy(p + ob_at(mv, "NewLocation"), to, 12);
            p[ob_at(mv, "bTeleport")] = 1;
            o_PE(c, mv, p);
        }
    }
    ob_flag(c, "SetCastShadow", 0);
    return c;
}

static const char* ct_long(uint8_t* o, char* spare)
{
    static char big[150];
    big[0] = 0;
    (void)spare;
    uint32_t ix = *(uint32_t*)(o + 0x18), bl = ix >> 16;
    if (!cb_names || bl >= 8192 || !cb_names[bl])
        return big;
    uint8_t* e = cb_names[bl] + (ix & 0xFFFF) * 2;
    int l = *(uint16_t*)e >> 6;
    if ((e[0] & 1) || l > 140)
        return big;
    memcpy(big, e + 2, l);
    big[l] = 0;
    return big;
}

typedef struct
{
    char path[150];
    int sk;
} CtPic;

static CtPic ct_pics[12], ct_kept[8][12];
static int ct_picn, ct_keptn[8];

static void ct_where(uint8_t* bag, int n, float* at)
{
    float* z = wa_loc(bag);
    float a = (ct_spot[5] - ct_side) * .0174533f, f[3] = {cosf(a), sinf(a), 0}, r[3] = {-sinf(a), cosf(a), 0}, g = ct_grid[6];
    int x = n % 3, y = n / 3;
    for (int j = 0; j < 3; j++)
        at[j] = z[j] + f[j] * ct_grid[0] + r[j] * ((x - 1) * g + ct_grid[1]);
    at[2] += ct_grid[2] - y * g;
}

static void ct_tell(int b)
{
    char m[330];
    for (int i = 0; i < ct_keptn[b]; i++)
    {
        snprintf(m, 330, "V|I|pic|%s|%d|%d|%s", cb2[b].who, i, ct_kept[b][i].sk, ct_kept[b][i].path);
        tk_post(m);
    }
}

static void ct_view(uint8_t* bag)
{
    if (!wa_loc(bag))
        return;
    int n = 0;
    ct_picn = 0;
    char nm[80], all[300] = "";
    for (int i = 0; i < ct_gotn && n < 12; i++)
    {
        uint8_t* o = ct_got[i];
        if (!obj_alive(o))
            continue;
        uint8_t* c = de_member(o, "SimulatePhysicsComponent");
        if (!c || !obj_alive(c) || !(cb_is(c, "StaticMeshComponent") || cb_is(c, "SkeletalMeshComponent")))
            c = *(uint8_t**)(o + 0x138);
        if (!c || !obj_alive(c) || !(cb_is(c, "StaticMeshComponent") || cb_is(c, "SkeletalMeshComponent")))
        {
            static const char* const k[4] = {"BP_Mesh", "Mesh", "StaticMeshComponent", "SkeletalMeshComponent"};
            c = NULL;
            for (int j = 0; j < 4 && !c; j++)
            {
                uint8_t* x = de_member(o, k[j]);
                if (x && obj_alive(x) && (cb_is(x, "StaticMeshComponent") || cb_is(x, "SkeletalMeshComponent")))
                    c = x;
            }
        }
        cb_name(*(uint8_t**)(o + 0x10), nm);
        if (!c)
        {
            continue;
        }
        float at[3];
        ct_where(bag, n, at);
        {
            int sk = cb_is(c, "SkeletalMeshComponent");
            uint8_t* mh = de_member(c, sk ? "SkeletalMesh" : "StaticMesh");
            uint8_t* pk = mh && obj_alive(mh) ? *(uint8_t**)(mh + 0x20) : NULL;
            char q1[80], q2[80] = "";
            if (pk && ct_picn < 12)
            {
                snprintf(ct_pics[ct_picn].path, 150, "%s.%s", ct_long(pk, q2), cb_name(mh, q1));
                ct_pics[ct_picn++].sk = sk;
            }
        }
        if (ct_part(bag, c, NULL, 0, at, ct_grid[6] * .85f))
        {
            n++;
            int L = (int)strlen(all);
            snprintf(all + L, 300 - L, " %s", nm);
        }
    }
}

static void ct_make(uint8_t* me, int slot)
{
    static const uint8_t sig[8] = {0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x56, 0x57, 0x49};
    uint8_t* f = g_base + 0x2091E60;
    int own = me == gu_pawn();
    char nm[40] = "";
    if (!me || memcmp(f, sig, 8))
    {
        return;
    }
    uint8_t* kind = *(uint8_t**)(me + 0x54E0);
    if (!kind || tg_dead(me))
    {
        return;
    }
    de_pawn_name(me, nm);
    for (int i = 0; i < 8; i++)
        if (cb2[i].o && !strcmp(cb2[i].who, nm))
        {
            return;
        }
    _Alignas(16) float t[12] = {0,
                                0,
                                sinf(ct_spot[5] * .00872665f),
                                cosf(ct_spot[5] * .00872665f),
                                ct_spot[0] + ct_spot[3] * ct_seat(slot) - ct_back * .766f,
                                ct_spot[1] + ct_spot[4] * ct_seat(slot) + ct_back * .643f,
                                ct_spot[2],
                                0,
                                1,
                                1,
                                1,
                                0},
                       y[12];
    ct_here(me, y);
    ct_list(me);
    ct_busy = 1;
    uint8_t* o = NULL;
    if (own)
    {
        ((fnDrop)f)(me, t, y);
        o = ct_newest(actor_world(me));
    }
    else if (cr_knows(slot))
    {
        ct_gotn = 0;
        if ((o = ct_copy(kind, t[4], t[5], t[6])))
            for (int i = 0; i < cr_hisn[slot] && ct_gotn < 48; i++)
            {
                uint8_t* x = cr_his[slot][i].out ? NULL : cr_new(&cr_his[slot][i], t[4], t[5], t[6] + 30);
                if (!x)
                    continue;
                ((void (*)(uint8_t*, uint8_t*))(*(uint8_t***)x)[0x948 / 8])(x, o);
                ct_got[ct_gotn++] = x;
            }
    }
    else if (ct_gotn && (o = ct_copy(kind, t[4], t[5], t[6])))
    {
        for (int i = 0; i < ct_gotn; i++)
        {
            uint8_t** vt = *(uint8_t***)ct_got[i];
            ((void (*)(uint8_t*))vt[0x960 / 8])(ct_got[i]);
            ((void (*)(uint8_t*, uint8_t*))vt[0x948 / 8])(ct_got[i], o);
        }
    }
    ct_busy = 0;
    int e = 0;
    if (!o)
    {
        o = ct_copy(kind, t[4], t[5], t[6]);
        e = 1;
    }
    if (!o)
    {
        return;
    }
    int j = ct_free();
    memset(&cb2[j], 0, sizeof cb2[j]);
    cb2[j].o = o;
    cb2[j].mine = own;
    cb2[j].real = !own;
    cb2[j].empty = e;
    cb2[j].at = GetTickCount();
    snprintf(cb2[j].who, 40, "%s", nm);
    ct_dress(o);
    ct_picn = 0;
    if (!e)
        ct_view(o);
    memcpy(ct_kept[j], ct_pics, sizeof ct_pics);
    ct_keptn[j] = ct_picn;
    ct_say("at", j, t + 4);
}

static int ct_wait(uint8_t* bag)
{
    if (!ct_known(bag) || !rm_ishere(RM_CARTER))
        return 0;
    int need;
    if (!rm_count(RM_CARTER, &need, NULL))
        return 0;
    if (!rm_exit)
        rm_exit = 1;
    return 1;
}

static int ct_take(uint8_t* bag, uint8_t* by)
{
    int i = ct_known(bag) - 1;
    if (i < 0)
        return -1;
    uint8_t* me = gu_pawn();
    if (!cb2[i].mine || by != me || cb2[i].gone)
    {
        static DWORD t;
        if (GetTickCount() - t > 1500)
        {
            t = GetTickCount();
        }
        return 0;
    }
    if (ct_wait(bag))
    {
        return 0;
    }
    cb2[i].gone = ct_took = GetTickCount();
    ct_say("gone", i, NULL);
    if (cb2[i].comp && obj_alive(cb2[i].comp))
        ob_flag(cb2[i].comp, "SetVisibility", 0);
    if (!cb2[i].empty)
        return 1;
    uint8_t p[32] = {0};
    *(uint8_t**)p = me;
    de_call(bag, "BP_PickedUp", p);
    return 2;
}

static void ct_label(int i, uint8_t* me)
{
    static float ct_top = 40;
    uint8_t* o = cb2[i].o;
    static uint8_t* seen;
    if (seen != o)
    {
        seen = o;
        float* z = wa_loc(o);
        uint8_t* m = de_member(o, "BP_Mesh");
        uint8_t* k = de_object("Default__KismetSystemLibrary");
        uint8_t* f = k ? de_method(k, "GetComponentBounds") : NULL;
        if (m && obj_alive(m) && f && z)
        {
            uint8_t b[128] = {0};
            *(uint8_t**)b = m;
            o_PE(k, f, b);
            float c = ((float*)(b + ob_at(f, "Origin")))[2], e = ((float*)(b + ob_at(f, "BoxExtent")))[2];
            if (e > 2 && e < 60)
                ct_top = c + e - z[2] + 6;
        }
    }
    if (!cb2[i].comp)
    {
        static uint8_t* wc;
        if (!wc)
            wc = de_object("WidgetComponent");
        uint8_t* cls = de_load("/Game/TWDMP/WBP_MPTag.WBP_MPTag_C");
        uint8_t* lib = de_object("Default__WidgetBlueprintLibrary");
        uint8_t* pc = gu_pc();
        uint8_t* fn = ob_fn(o, "AddComponentByClass");
        uint8_t* cr = lib ? ob_fn(lib, "Create") : NULL;
        if (!wc || !cls || !pc || !fn || !cr)
            return;
        __attribute__((aligned(16))) uint8_t p[256] = {0};
        ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
        memcpy(p + ob_at(fn, "Class"), &wc, 8);
        p[ob_at(fn, "bManualAttachment")] = 1;
        memcpy(p + ob_at(fn, "RelativeTransform"), &id, 48);
        o_PE(o, fn, p);
        uint8_t* c = *(uint8_t**)(p + ob_at(fn, "ReturnValue"));
        if (!c || !obj_alive(c))
            return;
        cb2[i].comp = c;
        uint8_t q[64] = {0};
        de_call(c, "SetCollisionEnabled", q);
        int bm = cb_prop(c, "BlendMode");
        if (bm)
            c[bm] = 2;
        float dsz[2] = {640, 180};
        memcpy(q, dsz, 8);
        de_call(c, "SetDrawSize", q);
        ob_flag(c, "SetCastShadow", 0);
        ob_flag(c, "SetTwoSided", 1);
        memset(p, 0, 256);
        memcpy(p + ob_at(cr, "WorldContextObject"), &o, 8);
        memcpy(p + ob_at(cr, "WidgetType"), &cls, 8);
        memcpy(p + ob_at(cr, "OwningPlayer"), &pc, 8);
        o_PE(lib, cr, p);
        uint8_t* w = *(uint8_t**)(p + ob_at(cr, "ReturnValue"));
        if (!w)
            return;
        cb2[i].wid = w;
        memset(q, 0, 64);
        memcpy(q, &w, 8);
        de_call(c, "SetWidget", q);
        hm_text(de_member(w, "TagName"), cb2[i].who);
    }
    uint8_t* c = cb2[i].comp;
    if (!obj_alive(c))
        return;
    uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
    float* z = wa_loc(o);
    if (!cm || !z)
        return;
    float cam[4] = {0};
    de_call(cm, "GetCameraLocation", cam);
    float d[3] = {cam[0] - z[0], cam[1] - z[1], cam[2] - z[2] - ct_top};
    float r = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    int show = r < 700 && g_me.tags;
    if (wa_bit(c, "bVisible") != show)
        ob_flag(c, "SetVisibility", show);
    if (!show)
        return;
    uint8_t* mv = ob_fn(c, "K2_SetWorldLocationAndRotation");
    if (!mv)
        return;
    uint8_t p[256] = {0};
    float at[3] = {z[0], z[1], z[2] + ct_top},
          rt[3] = {atan2f(d[2], sqrtf(d[0] * d[0] + d[1] * d[1])) * 57.29578f, atan2f(d[1], d[0]) * 57.29578f, 0};
    memcpy(p + ob_at(mv, "NewLocation"), at, 12);
    memcpy(p + ob_at(mv, "NewRotation"), rt, 12);
    p[ob_at(mv, "bTeleport")] = 1;
    o_PE(c, mv, p);
    int nl = (int)strlen(cb2[i].who);
    float s = .1f * (nl > 7 ? 7.f / nl : 1), sc[4] = {s, s, s, 0};
    de_call(c, "SetWorldScale3D", sc);
}

static char cr_h[12][170];
static int cr_inbag(uint8_t* who, uint8_t* sl);
static int cr_hn, cr_on, cr_mine;
static DWORD cr_t0;

static struct
{
    char who[40];
    char held[12][170];
    int n, st, got;
    DWORD at;
} cr_p[8];

static int cr_type(uint8_t* o)
{
    int a = cb_prop(o, "TWDInventoryData");
    return a ? o[a] : 99;
}

static int cr_small(uint8_t* o)
{
    return cr_type(o) <= 2 && !cb_is(o, "TWDIngredient") && !cb_is(o, "BP_Walkie-Talkie_C");
}

static void cr_note(uint8_t* me)
{
    int i = 0, c = 0;
    uint8_t* o;
    cr_myn = 0;
    cr_mine = 1;
    cr_t0 = 0;
    while (cr_myn < 40 && (o = gx_next(&i, CX("SDIInventoryActor", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != actor_world(me) || wk_owner(o) != me || !cr_small(o) || mi_is(o))
            continue;
        char pa[230], cn[80];
        pa[0] = 0;
        hi_path(o, pa, cn);
        if (strncmp(pa, "/Game/", 6) || strlen(pa) > 148)
            continue;
        uint8_t q[16] = {0};
        uint8_t* sl = de_call(o, "GetSlot", q) ? *(uint8_t**)q : NULL;
        CrThing* t = &cr_my[cr_myn++];
        float* w = hi_wear(o, 0);
        snprintf(t->path, 150, "%s", pa);
        t->w = w ? *w : -1;
        t->out = cb_held_by(o) == me || !sl || !obj_alive(sl) || !cr_inbag(me, sl);
        c += t->out;
    }
}

static void cr_hold(void)
{
    uint8_t* me = gu_pawn();
    cr_hn = 0;
    if (!me)
        return;
    if (!g_solo_host)
    {
        cr_note(me);
        return;
    }
    int i = 0;
    uint8_t* o;
    uint8_t* l[4];
    int n = 0;
    while (n < 4 && (o = gx_next(&i, CX("SDIInventoryActor", 1))))
        if (obj_alive(o) && actor_world(o) == actor_world(me) && cb_held_by(o) == me && cr_small(o))
            l[n++] = o;
    for (i = 0; i < n; i++)
    {
        cb_name(*(uint8_t**)(l[i] + 0x10), cr_h[cr_hn]);
        int in = wk_put(l[i], me);
        if (!in)
        {
            char pa[230], cn[80];
            float* w = hi_wear(l[i], 0);
            pa[0] = 0;
            hi_path(l[i], pa, cn);
            if (!pa[0] || strlen(pa) > 150)
                continue;
            snprintf(cr_h[cr_hn], 170, "+%s@%.1f", pa, w ? *w : -1.f);
            uint8_t z[16] = {0};
            de_call(l[i], "K2_DestroyActor", z);
        }
        cr_hn++;
    }
}

static int cr_send(uint8_t* o, const float* z)
{
    static int cr_n;
    float cr_a = (float)((cr_n++ * 17) % 80 - 40);
    uint8_t p[256] = {0};
    de_call(o, "DropFromInventory", p);
    uint8_t* f = de_method(o, "TeleportHeldActor");
    if (!f)
        return 0;
    memset(p, 0, 256);
    float t[12] = {0, 0, 0, 1, z[0] + .766f * ct_out + .643f * cr_a, z[1] - .643f * ct_out + .766f * cr_a, z[2] + rand() % 12, 0,
                   1, 1, 1, 0};
    float a = (rand() % 628) * .005f;
    t[2] = sinf(a);
    t[3] = cosf(a);
    memcpy(p + gu_at(f, "Transform"), t, 48);
    p[gu_at(f, "bDropIfHeld")] = 1;
    p[gu_at(f, "bStartPhysics")] = 1;
    o_PE(o, f, p);
    uint8_t* c = de_member(o, "SimulatePhysicsComponent");
    if (c && obj_alive(c))
    {
        uint8_t q[16] = {1};
        de_call(c, "SetSimulatePhysics", q);
    }
    return 1;
}

static int cr_inbag(uint8_t* who, uint8_t* sl)
{
    uint8_t* bag = de_member(who, "Backpack");
    if (!bag || !obj_alive(bag))
        return 1;
    if (de_member(sl, "Owner") == bag || de_member(bag, "QuickInventorySlot") == sl)
        return 1;
    static const char* const n[2] = {"InventorySlots", "LargeSlots"};
    for (int j = 0; j < 2; j++)
    {
        int q = cb_prop(bag, n[j]);
        uint8_t** v = q ? *(uint8_t***)(bag + q) : NULL;
        int c = q ? *(int32_t*)(bag + q + 8) : 0;
        for (int i = 0; v && i < c && i < 200; i++)
            if (v[i] == sl)
                return 1;
    }
    return 0;
}

static float cr_box[3];
static char cr_left[40];
static DWORD cr_left_t;

static void cr_spill(uint8_t* me, DWORD now)
{
    if (!cr_left_t || now - cr_left_t < 3500)
        return;
    cr_left_t = 0;
    uint8_t *l[8], *who = NULL, *o, *m[48];
    int k = cb_players(me, l), i = 0, n = 0;
    char b[40];
    for (int q = 0; q < k; q++)
        if (de_pawn_name(l[q], b) && !strcmp(b, cr_left))
            who = l[q];
    if (!who || !cr_box[0])
        return;
    while (n < 48 && (o = gx_next(&i, CX("SDIInventoryActor", 1))))
    {
        uint8_t q[16] = {0};
        if (!obj_alive(o) || actor_world(o) != actor_world(me) || wk_owner(o) != who || !cr_small(o) || cb_held_by(o) ||
            wa_bit(o, "bRepInsideInventory") || (de_call(o, "GetSlot", q) && *(uint8_t**)q))
            continue;
        m[n++] = o;
    }
    for (i = 0; i < n; i++)
        cr_send(m[i], cr_box);
}

static void cr_out(uint8_t* who, int s)
{
    uint8_t* lv = de_alive_of("Map_FQ_Scenario_Prelude_C");
    uint8_t* a = lv ? el_mem(lv, "Prelude_Drop_Player_Items_ExecuteUbergraph_Map_FQ_Scenario_Prelude_RefProperty") : NULL;
    float* z = a && obj_alive(a) ? wa_loc(a) : NULL;
    if (!z)
    {
        return;
    }
    memcpy(cr_box, z, 12);
    uint8_t* l[96];
    int n = 0, i = 0, c = 0;
    uint8_t* o;
    while (n < 96 && (o = gx_next(&i, CX("SDIInventoryActor", 1))))
        if (obj_alive(o) && actor_world(o) == actor_world(who) && wk_owner(o) == who && cr_small(o))
            l[n++] = o;
    if (who != gu_pawn())
    {
        if (!cr_knows(s))
        {
            return;
        }
        for (i = 0; i < n; i++)
            if (!mi_is(l[i]))
            {
                uint8_t p[256] = {0};
                de_call(l[i], "DropFromInventory", p);
                memset(p, 0, 16);
                de_call(l[i], "K2_DestroyActor", p);
            }
        for (i = 0; i < cr_hisn[s]; i++)
            if (cr_his[s][i].out && (o = cr_new(&cr_his[s][i], z[0], z[1], z[2] + 20)))
            {
                cr_send(o, z);
                c++;
            };
        return;
    }
    for (i = 0; i < n; i++)
    {
        uint8_t p[16] = {0};
        char k[80];
        int out = cb_held_by(l[i]) == who;
        if (!out && who == gu_pawn())
        {
            uint8_t q[16] = {0};
            uint8_t* sl = de_call(l[i], "GetSlot", q) ? *(uint8_t**)q : NULL;
            if (!sl)
                out = 1;
            char a1[80] = "-", a2[80] = "-", a3[80] = "-";
            if (sl && obj_alive(sl))
            {
                uint8_t* so = de_member(sl, "Owner");
                uint8_t* sp = de_member(*(uint8_t**)(sl + 0x138), "AttachParent");
                if (so && obj_alive(so))
                    cb_name(*(uint8_t**)(so + 0x10), a2);
                if (sp && obj_alive(sp))
                    cb_name(*(uint8_t**)(sp + 0x20) ? *(uint8_t**)(*(uint8_t**)(sp + 0x20) + 0x10) : sp, a3);
                out = !cr_inbag(who, sl);
            };
            (void)p;
        }
        cb_name(*(uint8_t**)(l[i] + 0x10), k);
        if (!out)
            for (int h = 0; h < cr_p[s].n; h++)
                if (!strcmp(cr_p[s].held[h], k))
                {
                    out = 1;
                    cr_p[s].held[h][0] = 0;
                    break;
                }
        if (out)
        {
            int ok = cr_send(l[i], z);
            c += ok;
        }
    }
    for (int h = 0; h < cr_p[s].n; h++)
        if (cr_p[s].held[h][0] == '+')
        {
            char pa[170];
            snprintf(pa, 170, "%s", cr_p[s].held[h] + 1);
            cr_p[s].held[h][0] = 0;
            char* d = strchr(pa, '@');
            float w = d ? (float)atof(d + 1) : -1;
            if (d)
                *d = 0;
            uint8_t* k = strncmp(pa, "/Game/", 6) ? NULL : de_load(pa);
            float t[9] = {z[0], z[1], z[2] + 20, 0, 0, 0, 1, 1, 1};
            uint8_t* x = k ? tr_spawn(k, t, 0) : NULL;
            if (x && !cb_is(x, "SDIInventoryActor"))
            {
                uint8_t e[16] = {0};
                de_call(x, "K2_DestroyActor", e);
                x = NULL;
            }
            if (x)
            {
                if (w > 0)
                    hi_setwear(x, w);
                cr_send(x, z);
                c++;
            };
        }
}

static void cr_report(uint8_t* me, DWORD now)
{
    static DWORD t;
    if (!g_client || !cr_mine)
        return;
    if (!cr_t0)
        cr_t0 = now;
    if (now - cr_t0 > 90000)
    {
        cr_mine = 0;
        return;
    }
    if (now - t < 4000)
        return;
    t = now;
    char nm[40] = "", m[330];
    if (!de_pawn_name(me, nm))
        return;
    for (int i = 0; i < 8; i++)
        if (cb2[i].o && cb2[i].mine)
        {
            cr_mine = 0;
            return;
        }
    if (!cr_myn)
    {
        snprintf(m, 330, "V|I|own|%s|0|0|0|0|-", nm);
        tk_post(m);
    }
    for (int i = 0; i < cr_myn; i++)
    {
        snprintf(m, 330, "V|I|own|%s|%d|%d|%d|%.1f|%s", nm, i, cr_myn, cr_my[i].out, cr_my[i].w, cr_my[i].path);
        tk_post(m);
    }
}

static uint8_t* cr_new(const CrThing* q, float x, float y, float z)
{
    uint8_t* k = strncmp(q->path, "/Game/", 6) || strstr(q->path, "..") ? NULL : de_load(q->path);
    float t[9] = {x, y, z, 0, 0, 0, 1, 1, 1};
    uint8_t* o = k ? tr_spawn(k, t, 0) : NULL;
    if (!o)
        return NULL;
    if (!cb_is(o, "SDIInventoryActor"))
    {
        uint8_t e[16] = {0};
        de_call(o, "K2_DestroyActor", e);
        return NULL;
    }
    if (q->w > 0)
        hi_setwear(o, q->w);
    return o;
}

static int cr_knows(int s)
{
    if (s < 0 || !cr_p[s].got)
        return 0;
    for (int i = 0; i < cr_hisn[s]; i++)
        if (!(cr_hisgot[s] >> i & 1))
            return 0;
    return 1;
}

static void cr_clean(uint8_t* me, DWORD now)
{
    static uint8_t* w;
    static DWORD at, t;
    static int gone;
    if (!g_client)
        return;
    uint8_t* v = actor_world(me);
    if (v != w)
    {
        w = v;
        at = now;
        gone = 0;
    }
    if (now - at < 2500 || now - at > 14000 || now - t < 500)
        return;
    t = now;
    static int ro;
    int i = 0, n = 0, real = 0;
    uint8_t *o, *l[128];
    while ((o = gx_next(&i, CX("SDIInventoryActor", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != v || wk_owner(o) != me)
            continue;
        if (!ro)
            ro = cb_prop(o, "Role");
        if (o[ro] != 3)
        {
            real += cb_is(o, "BP_Backpack_C");
            continue;
        }
        if (n < 128 && cb_held_by(o) != me && cr_small(o) && !mi_is(o))
            l[n++] = o;
    }
    if (!real || !n)
        return;
    for (i = 0; i < n; i++)
        if (obj_alive(l[i]))
        {
            uint8_t p[256] = {0};
            de_call(l[i], "DropFromInventory", p);
            memset(p, 0, 16);
            de_call(l[i], "K2_DestroyActor", p);
        }
    gone += n;
}

static void cr_start(void)
{
    uint8_t* me = gu_pawn();
    char nm[40] = "";
    if (!me)
        return;
    de_pawn_name(me, nm);
    if (!g_hosting)
        return;
    cr_t0 = GetTickCount();
    memset(cr_p, 0, sizeof cr_p);
    memset(cr_hisgot, 0, sizeof cr_hisgot);
    memset(cr_hisn, 0, sizeof cr_hisn);
    cr_on = 1;
    snprintf(cr_p[0].who, 40, "%s", nm);
    for (int i = 0; i < cr_hn; i++)
        memcpy(cr_p[0].held[i], cr_h[i], 170);
    cr_p[0].n = cr_hn;
}

static int cr_slot(const char* who)
{
    for (int i = 0; i < 8; i++)
    {
        if (!strcmp(cr_p[i].who, who))
            return i;
        if (!cr_p[i].who[0])
        {
            snprintf(cr_p[i].who, 40, "%s", who);
            return i;
        }
    }
    return -1;
}

static void bx_tick(uint8_t* me)
{
    static DWORD t;
    DWORD now = GetTickCount();
    cr_report(me, now);
    cr_clean(me, now);
    if (g_hosting)
        cr_spill(me, now);
    if (!cr_on || now - t < 300)
        return;
    t = now;
    if (now - cr_t0 > 90000 || !g_hosting)
    {
        cr_on = 0;
        return;
    }
    uint8_t* l[8];
    int k = cb_players(me, l);
    for (int i = 0; i < k && i < 8; i++)
    {
        char nm[40] = "";
        float* z = wa_loc(l[i]);
        if (!z || !de_pawn_name(l[i], nm))
            continue;
        int s = cr_slot(nm);
        if (s < 0 || cr_p[s].st > 1)
            continue;
        if (!cr_p[s].at)
        {
            float dx = z[0] - (float)ST_X, dy = z[1] - (float)ST_Y;
            if (dx * dx + dy * dy < 1500.f * 1500.f)
                cr_p[s].at = now;
            continue;
        }
        if (cr_p[s].st == 0 && now - cr_p[s].at > (l[i] == me ? 500u : cr_knows(s) ? 2500u : 25000u))
        {
            cr_p[s].st = 1;
            cr_p[s].at = now;
            cr_out(l[i], s);
            continue;
        }
        if (cr_p[s].st == 1 && now - cr_p[s].at > 1200)
        {
            cr_p[s].st = 2;
            ct_make(l[i], s);
        }
    }
}

static void ct_hear(char** f, int n)
{
    if (!strcmp(f[2], "own"))
    {
        if (!g_hosting || n < 9 || strlen(f[3]) > 39 || !cr_on)
            return;
        int s = cr_slot(f[3]), i = atoi(f[4]), k = atoi(f[5]);
        if (s < 0 || cr_p[s].st || k < 0 || k > 40 || i < 0 || i >= 40)
            return;
        if (!cr_p[s].got)
        {
            cr_p[s].got = 1;
            cr_hisn[s] = k;
        }
        if (i < cr_hisn[s])
        {
            snprintf(cr_his[s][i].path, 150, "%s", f[8]);
            cr_his[s][i].out = atoi(f[6]);
            cr_his[s][i].w = (float)atof(f[7]);
            cr_hisgot[s] |= 1ull << i;
        }
        return;
    }
    uint8_t* me = gu_pawn();
    if (!me || n < 4 || strlen(f[3]) > 39)
        return;
    char nm[40] = "";
    de_pawn_name(me, nm);
    int own = !strcmp(nm, f[3]);
    if (own && (!g_client || !strcmp(f[2], "gone") || (ct_took && GetTickCount() - ct_took < 9000)))
        return;
    if (g_hosting && n >= 7)
    {
        char m[330];
        snprintf(m, 330, "V|I|%s|%s|%s|%s|%s", f[2], f[3], f[4], f[5], f[6]);
        tk_post(m);
    }
    int i = -1;
    for (int k = 0; k < 8; k++)
        if (cb2[k].o && !strcmp(cb2[k].who, f[3]))
            i = k;
    if (!strcmp(f[2], "gone"))
    {
        if (i < 0 || cb2[i].gone || cb2[i].mine)
            return;
        cb2[i].gone = GetTickCount();
        if (cb2[i].comp && obj_alive(cb2[i].comp))
            ob_flag(cb2[i].comp, "SetVisibility", 0);
        uint8_t* l[8];
        int k = cb_players(me, l);
        uint8_t* by = me;
        char b[40];
        for (int q = 0; q < k; q++)
            if (de_pawn_name(l[q], b) && !strcmp(b, f[3]))
                by = l[q];
        uint8_t p[32] = {0};
        *(uint8_t**)p = by;
        uint8_t* gf = cb2[i].real && !cb2[i].empty ? de_method(cb2[i].o, "GiveContentsTo") : NULL;
        if (gf)
        {
            if (by == me)
            {
                cb2[i].gone = 0;
                return;
            }
            o_PE(cb2[i].o, gf, p);
            cr_left_t = GetTickCount();
            snprintf(cr_left, 40, "%s", f[3]);
            return;
        }
        if (obj_alive(cb2[i].o))
            de_call(cb2[i].o, "BP_PickedUp", p);
        return;
    }
    if (!strcmp(f[2], "pic"))
    {
        int k = n >= 7 ? atoi(f[4]) : -1;
        if (i < 0 || k < 0 || k > 11 || cb2[i].gone || !obj_alive(cb2[i].o) || (cb2[i].seen >> k & 1) || strncmp(f[6], "/Game/", 6) ||
            strlen(f[6]) > 145)
            return;
        cb2[i].seen |= 1 << k;
        uint8_t* mh = de_load_asset(f[6]);
        int sk = atoi(f[5]);
        if (!mh || !cb_is(mh, sk ? "SkeletalMesh" : "StaticMesh"))
            return;
        float at[3];
        ct_where(cb2[i].o, k, at);
        ct_part(cb2[i].o, NULL, mh, sk, at, ct_grid[6] * .85f);
        return;
    }
    if (strcmp(f[2], "at") || n < 7 || i >= 0 || !rm_ishere(RM_CARTER))
        return;
    float x = (float)atof(f[4]), y = (float)atof(f[5]), z = (float)atof(f[6]);
    if (!(fabsf(x + 8700) < 1500) || !(fabsf(y - 6000) < 1500) || !(fabsf(z - 400) < 600))
        return;
    uint8_t* o = ct_copy(*(uint8_t**)(me + 0x54E0), x, y, z);
    if (!o)
    {
        return;
    }
    int j = ct_free();
    memset(&cb2[j], 0, sizeof cb2[j]);
    cb2[j].o = o;
    cb2[j].at = GetTickCount();
    snprintf(cb2[j].who, 40, "%s", f[3]);
    if (own)
        cb2[j].mine = cb2[j].empty = cb2[j].away = 1;
    ct_dress(o);
}

static int ct_reach(uint8_t* bag, uint8_t* me)
{
    static int was[2];
    if (g_is_flat)
        return 0;
    float* z = wa_loc(bag);
    if (!z)
        return 0;
    int hit = 0;
    (void)me;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = sc_hand(d);
        if (!h)
            continue;
        uint8_t g[16] = {0}, l[16] = {0};
        de_call(h, "GetGripInputValue", g);
        de_call(h, "GetGripActor", l);
        int dn = *(float*)g > .6f, up = dn && !was[d];
        was[d] = dn;
        if (!up || *(uint8_t**)l)
            continue;
        float v[3];
        uint8_t mq[16] = {0};
        uint8_t* m = de_call(h, "GetMotionController", mq) ? *(uint8_t**)mq : NULL;
        if (m && !obj_alive(m))
            m = NULL;
        if (!m || !sc_vec(m, "K2_GetComponentLocation", v))
            continue;
        float x = v[0] - z[0], y = v[1] - z[1], q = v[2] - z[2] - 18;
        if (sqrtf(x * x + y * y + q * q) < 24)
            hit = 1;
    }
    return hit;
}

static void ct2_tick(void)
{
    static DWORD t, s;
    DWORD now = GetTickCount();
    if (now - t < 30)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || (!g_hosting && !g_client))
        return;
    cb2_many();
    bx_tick(me);
    uint8_t* w = actor_world(me);
    if (w != cb2_w)
    {
        cb2_w = w;
        memset(cb2, 0, sizeof cb2);
        ct_took = 0;
        return;
    }
    int say = now - s > 2500;
    if (say)
        s = now;
    for (int i = 0; i < 8; i++)
    {
        if (!cb2[i].o)
            continue;
        if (!obj_alive(cb2[i].o))
        {
            if (cb2[i].mine && !cb2[i].gone)
            {
                ct_took = now;
                ct_say("gone", i, NULL);
            }
            cb2[i].o = NULL;
            continue;
        }
        if (cb2[i].gone)
        {
            if (now - cb2[i].gone > 4000)
            {
                if (g_hosting && !cb2[i].empty && (cb2[i].mine || cb2[i].real))
                {
                    int k = 0, q = 0;
                    uint8_t* o;
                    while ((o = gx_next(&q, CX("SDIInventoryActor", 1))))
                    {
                        if (!obj_alive(o) || actor_world(o) != w)
                            continue;
                        uint8_t g[16] = {0};
                        if (de_call(o, "GetInventoryOwner", g) && *(uint8_t**)g == cb2[i].o)
                            k++;
                    }
                    if (k)
                    {
                        cb2[i].gone = 0;
                        continue;
                    }
                }
                uint8_t p[16] = {0};
                de_call(cb2[i].o, "K2_DestroyActor", p);
                cb2[i].o = NULL;
            }
            continue;
        }
        ct_label(i, me);
        if (cb2[i].mine && ct_reach(cb2[i].o, me))
        {
            uint8_t p[32] = {0};
            *(uint8_t**)p = me;
            uint8_t* gf = de_method(cb2[i].o, "GiveContentsTo");
            if (gf && !de_refuse(cb2[i].o, gf, p))
                o_PE(cb2[i].o, gf, p);
            continue;
        }
        if ((!cb2[i].mine && !cb2[i].real) || !say)
            continue;
        float *z = wa_loc(cb2[i].o), *a = wa_loc(me);
        if (!z || !a)
            continue;
        if (!cb2[i].away)
        {
            ct_say("at", i, z);
            if (cb2[i].told < 12 && now - cb2[i].at > 2000)
            {
                cb2[i].told++;
                if (cb2[i].told % 2)
                    ct_tell(i);
            }
        }
        if (cb2[i].real)
            continue;
        if ((z[0] - a[0]) * (z[0] - a[0]) + (z[1] - a[1]) * (z[1] - a[1]) > 4500.f * 4500.f)
        {
            if (cb2[i].empty)
            {
                cb2[i].gone = ct_took = now;
                ct_say("gone", i, NULL);
                continue;
            }
            uint8_t p[32] = {0};
            *(uint8_t**)p = me;
            de_call(cb2[i].o, "GiveContentsTo", p);
        }
    }
}
