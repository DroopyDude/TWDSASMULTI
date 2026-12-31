// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define SG_N 24

typedef struct
{
    char who[40];
    uint32_t id;
    int fl;
    float p[3], q[4], el;
    uint8_t *a, *w;
    DWORD heard, lit;
} SgOne;

static SgOne sg_o[SG_N];

static struct
{
    uint8_t* a;
    uint32_t id;
    int fl, mouth, gone;
    float p[3];
    DWORD t, lit;
} sg_m[8];

static struct
{
    char who[40];
    int lit, open, left;
    DWORD t;
} sg_p[8];

static float sg_size = 1;
static void sg_shows(uint8_t* o, int on);

typedef struct
{
    uint8_t *c, *w;
    int on;
    DWORD t;
    float at[3], dir[3], spin, turn, big;
} SgPuff;

static struct
{
    uint8_t* pawn;
    int n;
    DWORD t;
} sg_q[4];

static SgPuff sg_w[14];
static uint8_t *sg_own, *sg_ownw;
static int sg_wn;

static int sg_sheet(SgPuff* e, int k)
{
    static uint8_t* tex[3];
    char path[60];
    snprintf(path, 60, "/Game/TWDMP/T_MPSmoke%d.T_MPSmoke%d", k % 3, k % 3);
    if (!gu_keep(path, &tex[k % 3]))
        return 0;
    uint8_t *pc = gu_pc(), *wc = de_object("WidgetComponent"), *lib = de_object("Default__WidgetBlueprintLibrary"),
            *gs = de_object("Default__GameplayStatics"), *im = de_object("Image"), *cls = de_load("/Game/TWDMP/WBP_MPTag.WBP_MPTag_C");
    uint8_t *cr = lib ? ob_fn(lib, "Create") : NULL, *so = gs ? ob_fn(gs, "SpawnObject") : NULL, *fn = ob_fn(sg_own, "AddComponentByClass");
    if (!pc || !wc || !im || !cls || !cr || !so || !fn)
        return 0;
    __attribute__((aligned(16))) uint8_t p[256] = {0};
    ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    memcpy(p + ob_at(fn, "Class"), &wc, 8);
    p[ob_at(fn, "bManualAttachment")] = 1;
    memcpy(p + ob_at(fn, "RelativeTransform"), &id, 48);
    o_PE(sg_own, fn, p);
    uint8_t* c = *(uint8_t**)(p + ob_at(fn, "ReturnValue"));
    if (!c || !obj_alive(c))
        return 0;
    uint8_t q[64] = {0};
    ob_flag(c, "SetVisibility", 0);
    de_call(c, "SetCollisionEnabled", q);
    int bm = cb_prop(c, "BlendMode"), rd = cb_prop(c, "RedrawTime");
    if (bm)
        c[bm] = 2;
    if (rd)
        *(float*)(c + rd) = .5f;
    float ds[2] = {256, 256};
    memcpy(q, ds, 8);
    de_call(c, "SetDrawSize", q);
    ob_flag(c, "SetCastShadow", 0);
    ob_flag(c, "SetTwoSided", 1);
    memset(p, 0, 256);
    memcpy(p + ob_at(cr, "WorldContextObject"), &pc, 8);
    memcpy(p + ob_at(cr, "WidgetType"), &cls, 8);
    memcpy(p + ob_at(cr, "OwningPlayer"), &pc, 8);
    o_PE(lib, cr, p);
    uint8_t* w = *(uint8_t**)(p + ob_at(cr, "ReturnValue"));
    uint8_t* tree = w ? de_member(w, "WidgetTree") : NULL;
    int ro = tree ? cb_prop(tree, "RootWidget") : 0;
    if (!ro)
        return 0;
    memset(p, 0, 256);
    memcpy(p + ob_at(so, "ObjectClass"), &im, 8);
    memcpy(p + ob_at(so, "Outer"), &tree, 8);
    o_PE(gs, so, p);
    uint8_t* g = *(uint8_t**)(p + ob_at(so, "ReturnValue"));
    if (!g)
        return 0;
    *(uint8_t**)(tree + ro) = g;
    memset(q, 0, 64);
    memcpy(q, &tex[k % 3], 8);
    de_call(g, "SetBrushFromTexture", q);
    memset(q, 0, 64);
    memcpy(q, &w, 8);
    de_call(c, "SetWidget", q);
    e->c = c;
    e->w = w;
    e->on = 0;
    return 1;
}

static void sg_ready(uint8_t* me, DWORD now)
{
    static DWORD t, came;
    static int bad;
    uint8_t* w = actor_world(me);
    if (w != sg_ownw || (sg_own && !obj_alive(sg_own)))
    {
        memset(sg_w, 0, sizeof sg_w);
        sg_wn = 0;
        sg_own = NULL;
        sg_ownw = w;
        came = now;
        bad = 0;
    }
    if (sg_wn >= 14 || bad > 6 || now - came < 6000 || now - t < 150)
        return;
    t = now;
    if (!sg_own)
    {
        uint8_t* tp = de_object("TargetPoint");
        float* z = wa_loc(me);
        float f[9] = {0, 0, 0, 0, 0, 0, 1, 1, 1};
        if (tp && z)
        {
            memcpy(f, z, 12);
            sg_own = tr_spawn(tp, f, 1);
            if (sg_own)
                sg_shows(sg_own, 1);
        }
        if (!sg_own)
        {
            bad++;
            return;
        }
    }
    if (sg_sheet(&sg_w[sg_wn], sg_wn))
        sg_wn++;
    else
        bad++;
}

static float sg_rnd(void)
{
    static uint32_t s = 2463534242u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (s & 0xFFFF) / 32768.f - 1;
}

static void sg_drift(DWORD now)
{
    static DWORD was;
    if (now == was)
        return;
    was = now;
    uint8_t* cm = NULL;
    float cam[4] = {0};
    for (int i = 0; i < sg_wn; i++)
    {
        SgPuff* e = &sg_w[i];
        if (!e->on)
            continue;
        if (!e->c || !obj_alive(e->c))
        {
            e->on = 0;
            continue;
        }
        float a = (now - e->t) / 1700.f;
        if (a >= 1)
        {
            e->on = 0;
            ob_flag(e->c, "SetVisibility", 0);
            continue;
        }
        if (!cm)
        {
            cm = gu_pc() ? de_member(gu_pc(), "PlayerCameraManager") : NULL;
            if (!cm || !obj_alive(cm))
                return;
            de_call(cm, "GetCameraLocation", cam);
        }
        float s = a * 1.7f, go = 70 * (1 - expf(-2.4f * s)), l[3];
        for (int j = 0; j < 3; j++)
            l[j] = e->at[j] + e->dir[j] * go;
        l[2] += 7 * s * s;
        float d[3] = {cam[0] - l[0], cam[1] - l[1], cam[2] - l[2]}, h = sqrtf(d[0] * d[0] + d[1] * d[1]),
              r[3] = {atan2f(d[2], h) * 57.29578f, atan2f(d[1], d[0]) * 57.29578f, e->spin + e->turn * s},
              k = (8 + 50 * (1 - expf(-1.9f * s))) * e->big * sg_size / 256.f,
              o = (a < .07f ? a / .07f : powf(1 - (a - .07f) / .93f, 1.5f)) * (e->on & 4 ? .95f : 1.9f), near1 = v_len(d);
        if (near1 < 38)
            o *= near1 < 10 ? 0 : (near1 - 10) / 28;
        uint8_t* mv = ob_fn(e->c, "K2_SetWorldLocationAndRotation");
        if (!mv)
            return;
        uint8_t p[256] = {0};
        memcpy(p + ob_at(mv, "NewLocation"), l, 12);
        memcpy(p + ob_at(mv, "NewRotation"), r, 12);
        p[ob_at(mv, "bTeleport")] = 1;
        o_PE(e->c, mv, p);
        float sc[4] = {k, k, k, 0}, tint[4] = {.78f, .78f, .78f, o};
        de_call(e->c, "SetWorldScale3D", sc);
        uint8_t q[32] = {0};
        memcpy(q, tint, 16);
        de_call(e->c, "SetTintColorAndOpacity", q);
        if (e->on & 1)
        {
            e->on = (e->on & 4) | 2;
            ob_flag(e->c, "SetVisibility", 1);
        }
    }
}

static uint8_t* sg_cls(void)
{
    static uint8_t* c;
    if (!c || !obj_live(c))
        c = de_load("/Game/Blueprints/Interactables/Props/BP_Prop_Cigarette.BP_Prop_Cigarette_C");
    return c;
}

static void sg_quat(const float* r, float* q)
{
    float a = r[0] * .0087266f, b = r[1] * .0087266f, c = r[2] * .0087266f, sp = sinf(a), cp = cosf(a), sy = sinf(b), cy = cosf(b),
          sr = sinf(c), cr2 = cosf(c);
    q[0] = cr2 * sp * sy - sr * cp * cy;
    q[1] = -cr2 * sp * cy - sr * cp * sy;
    q[2] = cr2 * cp * sy - sr * sp * cy;
    q[3] = cr2 * cp * cy + sr * sp * sy;
}

static uint8_t* sg_sync(uint8_t* pawn)
{
    for (int j = 0; j < g_skn[SK_SYNC]; j++)
    {
        uint8_t* y = g_sk[SK_SYNC][j];
        if (obj_alive(y) && de_member(y, "OwnerChar") == pawn)
            return y;
    }
    return NULL;
}

static uint8_t* sg_pawn(const char* who)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    char n[40];
    for (int i = 0; i < k; i++)
        if (de_pawn_name(l[i], n) && !strcmp(n, who))
            return l[i];
    return NULL;
}

static int sg_head(uint8_t* pawn, float* at, float* q)
{
    float r[3] = {0};
    if (pawn == gu_pawn())
    {
        uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
        if (!cm || !sc_vec(cm, "GetCameraLocation", at) || !sc_vec(cm, "GetCameraRotation", r))
            return 0;
        sg_quat(r, q);
        return 1;
    }
    uint8_t* y = sg_sync(pawn);
    uint8_t* av = y ? de_member(y, "Avatar") : NULL;
    if (!av || !obj_alive(av))
        return 0;
    static uint64_t hd;
    if (!hd)
        hd = gu_name("head");
    uint8_t* f = ob_fn(av, "GetSocketLocation");
    if (!f)
        return 0;
    uint8_t p[64] = {0};
    memcpy(p, &hd, 8);
    o_PE(av, f, p);
    memcpy(at, p + ob_at(f, "ReturnValue"), 12);
    if (fabsf(at[0]) + fabsf(at[1]) < 1)
        return 0;
    uint8_t rr[64] = {0};
    f = de_method(pawn, "GetBaseAimRotation");
    if (f)
    {
        o_PE(pawn, f, rr);
        memcpy(r, rr + *(uint16_t*)(f + 0xB8), 12);
    }
    r[2] = 0;
    if (r[0] > 180)
        r[0] -= 360;
    sg_quat(r, q);
    static const float eye[3] = {9, 0, 9};
    float e[3];
    hi_turn(q, eye, 0, e);
    for (int i = 0; i < 3; i++)
        at[i] += e[i];
    return 1;
}

static uint8_t* sg_copyn(uint8_t* pawn, const char* cls, int k)
{
    uint8_t* y = sg_sync(pawn);
    char n[80];
    if (y)
        for (int i = 0; i < 8; i++)
            if (cl_v[i].o == y)
                for (int j = 0; j < cl_v[i].n; j++)
                {
                    uint8_t* c = cl_v[i].c[j];
                    if (c && obj_alive(c) && !strcmp(cb_name(*(uint8_t**)(c + 0x10), n), cls) && !k--)
                        return c;
                }
    return NULL;
}

static uint8_t* sg_copy(uint8_t* pawn, const char* cls)
{
    return sg_copyn(pawn, cls, 0);
}

static int sg_part(uint8_t* o, const char* part, float* at)
{
    uint8_t* c = o ? de_member(o, part) : NULL;
    return c && obj_alive(c) && sc_vec(c, "K2_GetComponentLocation", at);
}

static void sg_fire(uint8_t* a, int on, float el)
{
    if (!a || !obj_alive(a) || !on || wa_bit(a, "BP_Ignited") == 1)
        return;
    uint8_t p[32] = {0};
    de_call(a, "BP_Ignite", p);
    int bt = cb_prop(a, "BP_BurnTime");
    float all = bt ? *(float*)(a + bt) : 0;
    uint8_t* tl = de_member(a, "Burn Down");
    if (tl && obj_alive(tl) && all > 1 && el > 1)
    {
        memset(p, 0, 32);
        *(float*)p = el < all ? el / all : 1;
        p[5] = 1;
        de_call(tl, "SetPlaybackPosition", p);
    }
}

static void sg_puff(uint8_t* pawn)
{
    if (!pawn)
        return;
    for (int i = 0; i < 4; i++)
        if (!sg_q[i].pawn)
        {
            sg_q[i].pawn = pawn;
            sg_q[i].n = 0;
            sg_q[i].t = 0;
            return;
        }
}

static void sg_blow(uint8_t* me, DWORD now)
{
    sg_ready(me, now);
    for (int i = 0; i < 4; i++)
    {
        if (!sg_q[i].pawn || now - sg_q[i].t < 75)
            continue;
        float at[3], q[4];
        if (!obj_alive(sg_q[i].pawn) || !sg_head(sg_q[i].pawn, at, q))
        {
            sg_q[i].pawn = NULL;
            continue;
        }
        SgPuff* e = NULL;
        for (int j = 0; j < sg_wn && !e; j++)
            if (!sg_w[j].on)
                e = &sg_w[j];
        sg_q[i].t = now;
        if (++sg_q[i].n > 6)
        {
            sg_q[i].pawn = NULL;
            continue;
        }
        if (!e)
            continue;
        float o[3] = {11, 0, -7}, d[3] = {1, sg_rnd() * .13f, -.10f + sg_rnd() * .10f}, v[3];
        hi_turn(q, o, 0, v);
        for (int j = 0; j < 3; j++)
            e->at[j] = at[j] + v[j];
        float pw = 1.1f - sg_q[i].n * .09f + sg_rnd() * .12f;
        hi_turn(q, d, 0, v);
        for (int j = 0; j < 3; j++)
            e->dir[j] = v[j] * pw;
        e->spin = sg_rnd() * 180;
        e->turn = sg_rnd() * 34;
        e->big = 1 + sg_rnd() * .22f;
        e->t = now;
        e->on = sg_q[i].pawn == me ? 5 : 1;
    }
    sg_drift(now);
}

static uint8_t* sg_held(uint8_t* me, int kind)
{
    int i = 0;
    uint8_t *o, *w = actor_world(me);
    while ((o = gx_next(&i, kind == 0   ? CX("BP_Prop_CigarettePack_C", 1)
                            : kind == 1 ? CX("BP_Prop_StickLighter_C", 1)
                                        : CX("BP_Prop_Cigarette_C", 1))))
        if (obj_alive(o) && actor_world(o) == w && !cl_is(o) && cb_held_by(o) == me)
            return o;
    return NULL;
}

static int sg_busy(uint8_t* me, uint8_t* hand)
{
    if (hn_ptr(hand, "GetGripActor", 0) || (g_is_flat && hn_item(me, 1)))
        return 1;
    for (int k = 0; k < 3; k++)
    {
        uint8_t* o = sg_held(me, k);
        if (o && hn_ptr(o, "GetPrimaryHeldHand", 0) == hand)
            return 1;
    }
    return 0;
}

static void sg_say(const char* s)
{
    if (g_hosting || g_client)
        tk_post(s);
}

static void sg_free(SgOne* e, int kill)
{
    if (e->a && kill && obj_alive(e->a))
        cl_gone(e->a);
    e->a = NULL;
}

static uint8_t* sg_real(SgOne* e)
{
    uint8_t* me = gu_pawn();
    if (!e->id || e->id >= 0x40000000u || !me)
        return NULL;
    uint8_t* o = ni_get(actor_world(me), e->id);
    return o && obj_alive(o) && cb_is(o, "BP_Prop_Cigarette_C") ? o : NULL;
}

static void sg_shows(uint8_t* o, int on)
{
    if (o && wa_bit(o, "bHidden") == on)
    {
        uint8_t p[16] = {0};
        p[0] = !on;
        de_call(o, "SetActorHiddenInGame", p);
    }
}

static void sg_hear(char** f, int n)
{
    uint8_t* me = gu_pawn();
    char my[40] = "";
    if (me)
        de_pawn_name(me, my);
    if (n < 4 || !my[0] || !strcmp(my, f[3]) || strlen(f[3]) > 39)
        return;
    char k = f[2][0];
    DWORD now = GetTickCount();
    if (g_hosting)
    {
        char m[260];
        int c = snprintf(m, 260, "V");
        for (int i = 1; i < n && c < 250; i++)
            c += snprintf(m + c, 260 - c, "|%s", f[i]);
        if (c < 255)
            tk_post(m);
    }
    if (k == 'c' && n >= 8)
    {
        uint32_t id = (uint32_t)strtoul(f[4], NULL, 10);
        int fl = atoi(f[5]), s = -1;
        for (int i = 0; i < SG_N; i++)
            if (sg_o[i].who[0] && sg_o[i].id == id && !strcmp(sg_o[i].who, f[3]))
                s = i;
        if (fl & 8)
        {
            if (s >= 0)
            {
                sg_shows(sg_real(&sg_o[s]), 1);
                sg_free(&sg_o[s], 1);
                memset(&sg_o[s], 0, sizeof sg_o[s]);
            }
            return;
        }
        for (int i = 0; i < SG_N && s < 0; i++)
            if (!sg_o[i].who[0])
            {
                s = i;
                memset(&sg_o[i], 0, sizeof sg_o[i]);
                snprintf(sg_o[i].who, 40, "%s", f[3]);
                sg_o[i].id = id;
            }
        if (s < 0)
            return;
        float v[7] = {0};
        if (sscanf(f[6], "%f,%f,%f,%f,%f,%f,%f", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) < 7)
            return;
        for (int i = 0; i < 7; i++)
            if (!(fabsf(v[i]) < 1e6f))
                return;
        SgOne* e = &sg_o[s];
        e->fl = fl;
        memcpy(e->p, v, 12);
        memcpy(e->q, v + 3, 16);
        e->el = (float)atof(f[7]);
        e->heard = now;
        return;
    }
    if (k == 'p' && n >= 7)
    {
        int s = -1;
        for (int i = 0; i < 8; i++)
            if (!strcmp(sg_p[i].who, f[3]))
                s = i;
        for (int i = 0; i < 8 && s < 0; i++)
            if (!sg_p[i].who[0] || now - sg_p[i].t > 20000)
                s = i;
        if (s < 0)
            return;
        snprintf(sg_p[s].who, 40, "%s", f[3]);
        sg_p[s].lit = atoi(f[4]);
        sg_p[s].open = atoi(f[5]);
        sg_p[s].left = atoi(f[6]);
        sg_p[s].t = now;
        return;
    }
    if (k == 's')
    {
        sg_puff(sg_pawn(f[3]));
        return;
    }
    if (n < 5 || strcmp(my, f[4]))
        return;
    if (k == 't')
    {
        uint8_t* o = sg_held(me, 0);
        if (!o)
            return;
        uint8_t p[64] = {0};
        de_call(o, "BP_SpawnCigarette", p);
        uint8_t* c = *(uint8_t**)p;
        if (c && obj_alive(c))
            cl_gone(c);
        return;
    }
    if (n < 6)
        return;
    uint32_t id = (uint32_t)strtoul(f[5], NULL, 10);
    for (int i = 0; i < 8; i++)
    {
        if (!sg_m[i].a || sg_m[i].id != id || !obj_alive(sg_m[i].a))
            continue;
        if (k == 'f')
        {
            sg_fire(sg_m[i].a, 1, 0);
        }
        if (k == 'k' && cb_held_by(sg_m[i].a) != me)
        {
            cl_gone(sg_m[i].a);
            memset(&sg_m[i], 0, sizeof sg_m[i]);
        }
    }
}

static void sg_mine(uint8_t* me, const char* my, DWORD now)
{
    int i = 0;
    uint8_t *o, *w = actor_world(me);
    while ((o = gx_next(&i, CX("BP_Prop_Cigarette_C", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != w || cl_is(o))
            continue;
        uint8_t* by = cb_held_by(o);
        int mouth = wa_bit(o, "BP_bAttachedToMouth") == 1, k = -1, theirs = 0;
        for (int j = 0; j < SG_N; j++)
            if (sg_o[j].a == o)
            {
                if (by != me)
                {
                    theirs = 1;
                    break;
                }
                char m[160];
                snprintf(m, 160, "V|g|k|%s|%s|%u", my, sg_o[j].who, sg_o[j].id);
                sg_say(m);
                memset(&sg_o[j], 0, sizeof sg_o[j]);
            }
        if (theirs)
            continue;
        for (int j = 0; j < 8; j++)
            if (sg_m[j].a == o)
                k = j;
        if (k < 0 && by != me && !mouth)
            continue;
        if (k >= 0 && by && by != me && !mouth)
        {
            memset(&sg_m[k], 0, sizeof sg_m[k]);
            continue;
        }
        for (int j = 0; j < 8 && k < 0; j++)
            if (!sg_m[j].a)
            {
                k = j;
                memset(&sg_m[j], 0, sizeof sg_m[j]);
                sg_m[j].a = o;
                uint32_t id = g_hosting ? ni_of(o) : 0;
                sg_m[j].id = id ? id : 0x40000000u + *(uint32_t*)(o + 0xC);
            }
        if (k < 0)
            continue;
        int lit = wa_bit(o, "BP_Ignited") == 1;
        if (lit && !sg_m[k].lit)
            sg_m[k].lit = now | 1;
        int bt = cb_prop(o, "BP_BurnTime");
        float el = lit ? (now - sg_m[k].lit) * .001f : 0, all = bt ? *(float*)(o + bt) : 60;
        if (sg_m[k].mouth && !mouth && lit && el < all + 4)
        {
            char m[80];
            snprintf(m, 80, "V|g|s|%s", my);
            sg_puff(me);
            sg_say(m);
        }
        sg_m[k].mouth = mouth;
        int fl = lit | mouth << 1 | (by == me) << 2;
        HiTf t;
        if (!hi_tf(o, "GetTransform", &t))
            continue;
        float p[3], q[4];
        memcpy(p, t.p, 12);
        memcpy(q, t.q, 16);
        if (mouth)
        {
            float h[3], hq[4], d[3], c[4];
            if (sg_head(me, h, hq))
            {
                for (int j = 0; j < 3; j++)
                    d[j] = t.p[j] - h[j];
                hi_turn(hq, d, 1, p);
                c[0] = -hq[0];
                c[1] = -hq[1];
                c[2] = -hq[2];
                c[3] = hq[3];
                hi_mul(c, t.q, q);
            }
        }
        int ch = fl != sg_m[k].fl;
        float mv = hn_gap(p, sg_m[k].p);
        if (!ch && now - sg_m[k].t < (fl & 4 ? 1500u : mv > (mouth ? 1.5f : .6f) ? 80u : 1500u))
            continue;
        sg_m[k].fl = fl;
        sg_m[k].t = now;
        memcpy(sg_m[k].p, p, 12);
        char m[240];
        snprintf(m, 240, "V|g|c|%s|%u|%d|%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,%.3f|%.1f", my, sg_m[k].id, fl, p[0], p[1], p[2], q[0], q[1], q[2],
                 q[3], el);
        sg_say(m);
    }
    for (int j = 0; j < 8; j++)
        if (sg_m[j].a && (!obj_alive(sg_m[j].a) || actor_world(sg_m[j].a) != w))
        {
            char m[120];
            snprintf(m, 120, "V|g|c|%s|%u|8|0|0", my, sg_m[j].id);
            sg_say(m);
            memset(&sg_m[j], 0, sizeof sg_m[j]);
        }
}

static void sg_put(uint8_t* a, const float* p, const float* q, float k)
{
    HiTf t;
    uint8_t* f = de_method(a, "K2_SetActorLocationAndRotation");
    if (!f || !hi_tf(a, "GetTransform", &t))
        return;
    float v[3], r[3];
    if (hn_gap(t.p, p) > 60)
        k = 1;
    for (int i = 0; i < 3; i++)
        v[i] = t.p[i] + (p[i] - t.p[i]) * k;
    hi_euler(q, r);
    uint8_t b[512] = {0};
    memcpy(b + ob_at(f, "NewLocation"), v, 12);
    memcpy(b + ob_at(f, "NewRotation"), r, 12);
    b[ob_at(f, "bTeleport")] = 1;
    o_PE(a, f, b);
}

static void sg_others(uint8_t* me, DWORD now)
{
    uint8_t* w = actor_world(me);
    for (int i = 0; i < SG_N; i++)
    {
        SgOne* e = &sg_o[i];
        if (!e->who[0])
            continue;
        if (e->a && (!obj_alive(e->a) || e->w != w))
            e->a = NULL;
        uint8_t *pw = sg_pawn(e->who), *re = sg_real(e);
        if (!pw || now - e->heard > 9000)
        {
            sg_shows(re, 1);
            sg_free(e, 1);
            memset(e, 0, sizeof *e);
            continue;
        }
        float el = e->el + (now - e->heard) * .001f;
        if (e->fl & 4 && !(e->fl & 2))
        {
            sg_free(e, 1);
            uint8_t* c = sg_copy(pw, "BP_Prop_Cigarette_C");
            if (c)
                sg_fire(c, e->fl & 1, el);
            continue;
        }
        if (re && !(e->fl & 2))
        {
            sg_shows(re, 1);
            sg_free(e, 1);
            sg_fire(re, e->fl & 1, el);
            continue;
        }
        if (re)
            sg_shows(re, 0);
        if (!e->a)
        {
            uint8_t* c = sg_cls();
            float t[9] = {e->p[0], e->p[1], e->p[2], 0, 0, 0, 1, 1, 1};
            if (!c)
                continue;
            e->a = tr_spawn(c, t, 1);
            e->w = w;
            if (!e->a)
                continue;
            uint8_t* m = de_member(e->a, "SimulatePhysicsComponent");
            uint8_t z[16] = {0};
            if (m && obj_alive(m))
                de_call(m, "SetSimulatePhysics", z);
            if (e->fl & 2)
            {
                memset(z, 0, 16);
                de_call(e->a, "SetActorEnableCollision", z);
            }
        }
        {
            uint8_t z[16] = {0};
            z[0] = !(e->fl & 2);
            if (fo_flag(e->a, "GetActorEnableCollision") != z[0])
                de_call(e->a, "SetActorEnableCollision", z);
        }
        sg_fire(e->a, e->fl & 1, el);
        if (cb_held_by(e->a))
            continue;
        if (e->fl & 2)
        {
            float h[3], hq[4], v[3], q[4];
            if (!sg_head(pw, h, hq))
                continue;
            hi_turn(hq, e->p, 0, v);
            for (int j = 0; j < 3; j++)
                v[j] += h[j];
            hi_mul(hq, e->q, q);
            sg_put(e->a, v, q, 1);
        }
        else
            sg_put(e->a, e->p, e->q, .3f);
    }
}

static int sg_left(uint8_t* o)
{
    int c = cb_prop(o, "BP_Cigarettes");
    return c ? *(int32_t*)(o + c + 8) : 0;
}

static void sg_items(uint8_t* me, const char* my, DWORD now)
{
    static int was = -1;
    static DWORD t;
    int lit = 0, open = 0, left = -1;
    uint8_t *l = sg_held(me, 1), *o = sg_held(me, 0);
    if (l)
        lit = wa_bit(l, "BP_Ignited") == 1;
    if (o)
    {
        open = wa_bit(o, "BP_PackOpen") == 1;
        left = sg_left(o);
    }
    int v = lit | open << 1 | (left + 1) << 2;
    if (v == was && (v == 0 || now - t < 4000))
        return;
    was = v;
    t = now;
    char m[100];
    snprintf(m, 100, "V|g|p|%s|%d|%d|%d", my, lit, open, left);
    sg_say(m);
}

static void sg_theirs(void)
{
    for (int i = 0; i < 8; i++)
    {
        if (!sg_p[i].who[0])
            continue;
        uint8_t* pw = sg_pawn(sg_p[i].who);
        if (!pw)
            continue;
        uint8_t* l = sg_copy(pw, "BP_Prop_StickLighter_C");
        if (l)
        {
            uint8_t* x = de_member(l, "BP_FireFX");
            int on = x && obj_alive(x) ? fo_flag(x, "IsActive") == 1 : -1;
            if (on >= 0 && on != sg_p[i].lit)
            {
                uint8_t p[16] = {0};
                p[0] = 1;
                de_call(x, sg_p[i].lit ? "Activate" : "Deactivate", sg_p[i].lit ? p : p + 8);
            }
        }
        uint8_t* b = sg_p[i].left >= 0 ? sg_copy(pw, "BP_Prop_CigarettePack_C") : NULL;
        if (!b)
            continue;
        int c = cb_prop(b, "BP_Cigarettes");
        int32_t* n = c ? (int32_t*)(b + c + 8) : NULL;
        uint8_t** d = c ? *(uint8_t***)(b + c) : NULL;
        int k = 0;
        while (n && d && *n > sg_p[i].left && *n > 0 && *n < 20)
        {
            uint8_t p[16] = {1};
            if (d[0] && obj_alive(d[0]))
                de_call(d[0], "SetHiddenInGame", p);
            memmove(d, d + 1, (size_t)(*n - 1) * 8);
            --*n;
            k = 1;
        }
        uint8_t p[16] = {0};
        if ((wa_bit(b, "BP_PackOpen") == 1) != sg_p[i].open)
            de_call(b, sg_p[i].open ? "BP_OpenPack" : "BP_ClosePack", p);
        else if (k)
            de_call(b, "BP_UpdateCigarettes", p);
    }
}

static int sg_take(uint8_t* me, const char* my, uint8_t* hand, int right, const char* owner)
{
    uint8_t* c = sg_cls();
    float z[3], t[9] = {0, 0, 0, 0, 0, 0, 1, 1, 1};
    if (!c || !sg_part(hand, "HandMesh", z))
    {
        float* q = wa_loc(me);
        if (!q || !c)
            return 0;
        memcpy(z, q, 12);
    }
    memcpy(t, z, 12);
    uint8_t* o = tr_spawn(c, t, 0);
    if (!o)
        return 0;
    uint8_t* f = de_method(o, "GrabWithHand");
    uint8_t p[64] = {0};
    memcpy(p, &hand, 8);
    p[8] = 1;
    if (f)
        o_PE(o, f, p);
    int ok = cb_held_by(o) == me;
    if (!ok)
    {
        cl_gone(o);
        return 0;
    }
    char m[120];
    snprintf(m, 120, "V|g|t|%s|%s", my, owner);
    sg_say(m);
    for (int i = 0; i < 8; i++)
        if (!strcmp(sg_p[i].who, owner) && sg_p[i].left > 0)
            sg_p[i].left--;
    return 1;
}

static void sg_reach(uint8_t* me, const char* my)
{
    static int was[2];
    static int key;
    int k = g_is_flat ? rd_key() : 0, press = k && !key;
    key = k;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = hi_hand(me, d);
        if (!h || !obj_alive(h))
            continue;
        int up;
        if (g_is_flat)
        {
            if (!d)
                continue;
            up = press;
        }
        else
        {
            uint8_t g[16] = {0};
            de_call(h, "GetGripInputValue", g);
            int dn = *(float*)g > .6f;
            up = dn && !was[d];
            was[d] = dn;
        }
        if (!up)
            continue;
        if (sg_busy(me, h))
            continue;
        for (int i = 0; i < 8; i++)
        {
            if (!sg_p[i].who[0] || !sg_p[i].open || sg_p[i].left < 1)
                continue;
            uint8_t* pw = sg_pawn(sg_p[i].who);
            uint8_t* b = pw ? sg_copy(pw, "BP_Prop_CigarettePack_C") : NULL;
            float z[3], c[3], q[4];
            if (!b || !sg_part(b, "BP_Pack", z))
                continue;
            if (g_is_flat)
            {
                static const float fw[3] = {1, 0, 0};
                float v[3];
                if (!sg_head(me, c, q))
                    continue;
                hi_turn(q, fw, 0, v);
                float e[3] = {z[0] - c[0], z[1] - c[1], z[2] - c[2]}, l = v_len(e);
                if (l > 230 || l < 1 || (e[0] * v[0] + e[1] * v[1] + e[2] * v[2]) / l < (l < 90 ? .9f : .965f))
                    continue;
            }
            else
            {
                if (!sg_part(h, "HandMesh", c) || hn_gap(c, z) > 17)
                    continue;
            }
            sg_take(me, my, h, d, sg_p[i].who);
            return;
        }
    }
}

static void sg_flame(uint8_t* me, const char* my, DWORD now)
{
    static DWORD t, told[SG_N];
    if (now - t < 100)
        return;
    t = now;
    float z[4][3];
    int n = 0;
    for (int d = 1; d < 3; d++)
    {
        uint8_t* o = sg_held(me, d);
        if (o && wa_bit(o, "BP_Ignited") == 1 && sg_part(o, d == 2 ? "BP_BurnTip" : "BP_FireReach", z[n]))
            n++;
    }
    for (int i = 0; i < 8 && n < 4; i++)
        if (sg_m[i].a && sg_m[i].mouth && sg_m[i].lit && obj_alive(sg_m[i].a) && sg_part(sg_m[i].a, "BP_BurnTip", z[n]))
            n++;
    if (!n)
        return;
    for (int i = 0; i < SG_N; i++)
    {
        SgOne* e = &sg_o[i];
        if (!e->who[0] || (e->fl & 1) || now - told[i] < 1200)
            continue;
        uint8_t* pw = sg_pawn(e->who);
        uint8_t* c = e->a ? e->a : e->fl & 4 && pw ? sg_copy(pw, "BP_Prop_Cigarette_C") : NULL;
        float q[3];
        if (!c || !sg_part(c, "BP_BurnTip", q))
            continue;
        for (int j = 0; j < n; j++)
            if (hn_gap(q, z[j]) < 7)
            {
                told[i] = now;
                char m[140];
                snprintf(m, 140, "V|g|f|%s|%s|%u", my, e->who, e->id);
                sg_say(m);
                break;
            }
    }
}

static void sg_tick(void)
{
    uint8_t* me = gu_pawn();
    if (!cb_names || !me)
        return;
    static uint8_t* w;
    if (w != actor_world(me))
    {
        w = actor_world(me);
        memset(sg_o, 0, sizeof sg_o);
        memset(sg_m, 0, sizeof sg_m);
        memset(sg_p, 0, sizeof sg_p);
        memset(sg_q, 0, sizeof sg_q);
    }
    char my[40] = "";
    if (!de_pawn_name(me, my) || !my[0])
        strcpy(my, "-");
    DWORD now = GetTickCount();
    static DWORD t;
    sg_blow(me, now);
    sg_others(me, now);
    int net = (g_hosting || g_client) && !g_solo;
    if (net)
        sg_reach(me, my);
    if (now - t < 40)
        return;
    t = now;
    sg_mine(me, my, now);
    if (net)
    {
        sg_items(me, my, now);
        sg_theirs();
        sg_flame(me, my, now);
    }
}
