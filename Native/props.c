// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define PR_C 40

typedef struct
{
    uint8_t* c;
    uint32_t h;
    int fx;
    float l[3], r[3];
    int st;
    int sent;
} PrPart;

typedef struct
{
    uint32_t h;
    int at, k, mask, sent;
    float v;
} PrVar;

#define PR_V 40

typedef struct
{
    uint8_t *a, *cls;
    PrPart p[PR_C];
    int n;
    PrVar v[PR_V];
    int m;
    DWORD t, full, held;
    uint32_t id;
} PrItem;

static PrItem pr_m[6];

typedef struct
{
    uint32_t h;
    float l[3], r[3];
    int st, on;
} PrWant;

typedef struct
{
    char who[40], cls[64];
    int world;
    uint32_t id;
    PrWant w[PR_C];
    int n;

    struct
    {
        uint32_t h;
        float v;
    } x[PR_V];

    int m;
    uint8_t* a;
    PrItem it;
    DWORD t;
} PrShow;

static PrShow pr_s[12];
static int pr_rl, pr_rr;

static uint32_t pr_hash(const char* s)
{
    uint32_t h = 2166136261u;
    for (; *s; s++)
        h = (h ^ (uint8_t)*s) * 16777619u;
    return h;
}

static int pr_kind(uint8_t* c)
{
    char n[80];
    if (cb_is(c, "ParticleSystemComponent") || cb_is(c, "NiagaraComponent"))
        return 1;
    if (cb_is(c, "LightComponentBase"))
        return 2;
    cb_name(*(uint8_t**)(c + 0x10), n);
    if (!strcmp(n, "SceneComponent") || cb_is(c, "StaticMeshComponent") || cb_is(c, "TextRenderComponent"))
        return 0;
    return -1;
}

static int pr_state(uint8_t* c, int k)
{
    int v = wa_bit(c, "bVisible") == 1 && wa_bit(c, "bHiddenInGame") != 1;
    if (k == 1)
        v |= (fo_flag(c, "IsActive") == 1) << 1;
    return v;
}

static float pr_get(uint8_t* a, const PrVar* v)
{
    return v->k == 1 ? (float)((a[v->at] & v->mask) != 0) : v->k == 2 ? (float)a[v->at] : *(float*)(a + v->at);
}

static void pr_vars(PrItem* t, uint8_t* a)
{
    static const char* const no[14] = {"K2Node", "CallFunc", "Temp",     "Ammo",   "Held",  "Drop",   "Spawn",
                                       "Timer",  "Damage",   "Tutorial", "Health", "Sound", "Haptic", "Glow"};
    char n[90], ty[60];
    t->m = 0;
    for (uint8_t* c = *(uint8_t**)(a + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
    {
        if (strncmp(cb_name(c, n), "BP_", 3))
            break;
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p) && t->m < PR_V; p = *(uint8_t**)(p + 0x20))
        {
            cb_name(p + 0x10, n);
            int bad = 0;
            for (int i = 0; i < 14; i++)
                if (strstr(n, no[i]))
                    bad = 1;
            if (bad || *(int32_t*)(p + 0x38) != 1)
                continue;
            uint64_t k = **(uint64_t**)(p + 8);
            uint8_t tt[0x20] = {0};
            memcpy(tt + 0x18, &k, 8);
            cb_name(tt, ty);
            int kd = !strcmp(ty, "BoolProperty")                                  ? 1
                     : !strcmp(ty, "ByteProperty") || !strcmp(ty, "EnumProperty") ? 2
                     : !strcmp(ty, "FloatProperty")                               ? 3
                                                                                  : 0;
            if (!kd)
                continue;
            PrVar* v = &t->v[t->m++];
            v->h = pr_hash(n);
            v->k = kd;
            v->at = *(int32_t*)(p + 0x4C) + (kd == 1 ? p[0x79] : 0);
            v->mask = p[0x7A];
            v->sent = 0;
            v->v = pr_get(a, v);
        }
    }
}

static void pr_parts(PrItem* t, uint8_t* a)
{
    memset(t, 0, sizeof *t);
    t->a = a;
    t->cls = *(uint8_t**)(a + 0x10);
    static uint8_t* sc;
    if (!sc)
        sc = de_object("SceneComponent");
    uint8_t* f = de_method(a, "K2_GetComponentsByClass");
    if (!sc || !f)
        return;
    if (!pr_rl)
    {
        uint8_t* r = *(uint8_t**)(a + 0x138);
        if (!r)
            return;
        pr_rl = cb_prop(r, "RelativeLocation");
        pr_rr = cb_prop(r, "RelativeRotation");
        if (!pr_rl || !pr_rr)
        {
            pr_rl = 0;
            return;
        }
    }
    _Alignas(16) uint8_t p[64] = {0};
    memcpy(p, &sc, 8);
    o_PE(a, f, p);
    uint8_t* rv = p + *(uint16_t*)(f + 0xB8);
    uint8_t** d = *(uint8_t***)rv;
    int n = *(int32_t*)(rv + 8);
    uint8_t* root = *(uint8_t**)(a + 0x138);
    char s[90];
    for (int i = 0; d && i < n && i < 200 && t->n < PR_C; i++)
    {
        uint8_t* c = d[i];
        if (!c || c == root || !obj_alive(c))
            continue;
        int k = pr_kind(c);
        if (k < 0)
            continue;
        cb_name(c, s);
        if (strstr(s, "Hand") || strstr(s, "Grip") || strstr(s, "Highlight") || strstr(s, "Slot") || strstr(s, "Icon") ||
            strstr(s, "Tutorial"))
            continue;
        PrPart* q = &t->p[t->n++];
        q->c = c;
        q->h = pr_hash(s);
        q->fx = k;
        memcpy(q->l, c + pr_rl, 12);
        memcpy(q->r, c + pr_rr, 12);
        q->st = pr_state(c, k);
    }
    pr_vars(t, a);
}

static uint8_t* pr_take(uint8_t* me, int d)
{
    uint8_t* o = hn_item(me, d);
    return o && obj_alive(o) && cb_is(o, "SDIHeldActor") && !cb_is(o, "Pawn") ? o : NULL;
}

static int pr_skip(const char* c)
{
    return !strncmp(c, "BP_Prop_Cigarette", 17) || !strcmp(c, "BP_Prop_Crafted_Flare_C") || !strncmp(c, "BP_Map", 6) ||
           strstr(c, "Flashlight") || strstr(c, "Recipe") || strstr(c, "Backpack");
}

static void pr_mine(uint8_t* me, const char* my, DWORD now)
{
    uint8_t* have[4] = {0};
    int k = 0;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* o = pr_take(me, d);
        if (o && (!k || have[0] != o))
            have[k++] = o;
    }
    uint8_t* l = sg_held(me, 1);
    if (l && l != have[0] && l != have[1] && k < 3)
        have[k++] = l;
    char cn[80];
    for (int i = 0; i < k; i++)
    {
        int s = -1, e = 0;
        for (int j = 0; j < 6; j++)
        {
            if (pr_m[j].a == have[i])
                s = j;
            if (!pr_m[j].a || pr_m[j].held < pr_m[e].held)
                e = j;
        }
        if (pr_skip(cb_name(*(uint8_t**)(have[i] + 0x10), cn)))
            continue;
        if (s < 0)
        {
            s = e;
            pr_parts(&pr_m[s], have[i]);
            uint32_t id = ni_of(have[i]);
            pr_m[s].id = id;
        }
        pr_m[s].held = now;
    }
    for (int j = 0; j < 6; j++)
    {
        PrItem* t = &pr_m[j];
        if (!t->a)
            continue;
        if (!obj_alive(t->a) || now - t->held > 1500)
        {
            t->a = NULL;
            continue;
        }
        int full = now - t->full > 3500, q = 0, c = 0;
        char m[1050];
        cb_name(t->cls, cn);
        q = snprintf(m, 1050, "V|j|%s|%.60s|%u|", my, cn, t->id);
        for (int i = 0; i < t->n && q < 960 && c < 14; i++)
        {
            PrPart* p = &t->p[i];
            if (!obj_alive(p->c))
                continue;
            float l[3], r[3];
            memcpy(l, p->c + pr_rl, 12);
            memcpy(r, p->c + pr_rr, 12);
            int st = pr_state(p->c, p->fx), ch = st != p->st || hn_gap(l, p->l) > .06f;
            for (int x = 0; x < 3; x++)
                if (fabsf(r[x] - p->r[x]) > 1.2f)
                    ch = 1;
            if (!ch && !(full && p->sent))
                continue;
            memcpy(p->l, l, 12);
            memcpy(p->r, r, 12);
            p->st = st;
            p->sent = 1;
            q += snprintf(m + q, 1050 - q, "%X:%d:%.2f:%.2f:%.2f:%.0f:%.0f:%.0f;", p->h, st, l[0], l[1], l[2], r[0], r[1], r[2]);
            c++;
        }
        for (int i = 0; i < t->m && q < 1000; i++)
        {
            PrVar* v = &t->v[i];
            float x = pr_get(t->a, v);
            int ch = v->k == 3 ? fabsf(x - v->v) > (fabsf(v->v) > 10 ? fabsf(v->v) * .02f : .02f) : x != v->v;
            if (!ch && !(full && v->sent))
                continue;
            if (!(fabsf(x) < 1e6f))
                continue;
            v->v = x;
            v->sent = 1;
            q += snprintf(m + q, 1050 - q, "~%X:%.3g;", v->h, x);
            c++;
        }
        if (full)
            t->full = now;
        if (c)
        {
            tk_post(m);
        }
    }
}

static void pr_hear(char** f, int n)
{
    uint8_t* me = gu_pawn();
    char my[40] = "";
    if (me)
        de_pawn_name(me, my);
    if (n < 6 || !my[0] || !strcmp(my, f[2 + 0]) || strlen(f[2]) > 39 || strlen(f[3]) > 63)
        return;
    if (g_hosting)
    {
        char m[1090];
        snprintf(m, 1090, "V|%c|%s|%s|%s|%s", f[1][0], f[2], f[3], f[4], f[5]);
        tk_post(m);
    }
    uint32_t id = (uint32_t)strtoul(f[4], NULL, 10);
    int s = -1, e = 0;
    DWORD now = GetTickCount();
    for (int i = 0; i < 12; i++)
    {
        if (pr_s[i].who[0] && pr_s[i].world == (f[1][0] == 'y') && pr_s[i].id == id && (pr_s[i].world || !strcmp(pr_s[i].who, f[2])) &&
            !strcmp(pr_s[i].cls, f[3]))
            s = i;
        if (!pr_s[i].who[0] || pr_s[i].t < pr_s[e].t)
            e = i;
    }
    if (s < 0)
    {
        s = e;
        memset(&pr_s[s], 0, sizeof pr_s[s]);
        snprintf(pr_s[s].who, 40, "%s", f[2]);
        snprintf(pr_s[s].cls, 64, "%s", f[3]);
        pr_s[s].id = id;
        pr_s[s].world = f[1][0] == 'y';
    }
    PrShow* v = &pr_s[s];
    v->t = now;
    char* p = f[5];
    while (*p)
    {
        if (*p == '~')
        {
            unsigned h;
            float x;
            if (sscanf(p + 1, "%X:%f", &h, &x) == 2 && fabsf(x) < 1e6f)
            {
                int k = -1;
                for (int i = 0; i < v->m; i++)
                    if (v->x[i].h == h)
                        k = i;
                if (k < 0 && v->m < PR_V)
                    k = v->m++;
                if (k >= 0)
                {
                    v->x[k].h = h;
                    v->x[k].v = x;
                }
            }
            p = strchr(p, ';');
            if (!p)
                break;
            p++;
            continue;
        }
        PrWant w = {0};
        unsigned h;
        if (sscanf(p, "%X:%d:%f:%f:%f:%f:%f:%f", &h, &w.st, w.l, w.l + 1, w.l + 2, w.r, w.r + 1, w.r + 2) == 8)
        {
            int ok = 1;
            for (int x = 0; x < 3; x++)
                if (!(fabsf(w.l[x]) < 5000) || !(fabsf(w.r[x]) < 4000))
                    ok = 0;
            w.h = h;
            w.on = 1;
            int k = -1;
            for (int i = 0; i < v->n; i++)
                if (v->w[i].h == h)
                    k = i;
            if (k < 0 && v->n < PR_C)
                k = v->n++;
            if (ok && k >= 0)
                v->w[k] = w;
        }
        p = strchr(p, ';');
        if (!p)
            break;
        p++;
    }
}

static void pr_put(PrPart* p, const PrWant* w, float k)
{
    float l[3], r[3];
    memcpy(l, p->c + pr_rl, 12);
    memcpy(r, p->c + pr_rr, 12);
    float d = hn_gap(l, w->l), a = 0;
    float nl[3], nr[3];
    for (int i = 0; i < 3; i++)
    {
        float x = w->r[i] - r[i];
        while (x > 180)
            x -= 360;
        while (x < -180)
            x += 360;
        if (fabsf(x) > a)
            a = fabsf(x);
        nr[i] = r[i] + x * k;
        nl[i] = l[i] + (w->l[i] - l[i]) * k;
    }
    if (d > .03f || a > .6f)
    {
        uint8_t* f = de_method(p->c, "K2_SetRelativeLocationAndRotation");
        if (f)
        {
            uint8_t q[512] = {0};
            memcpy(q + ob_at(f, "NewLocation"), nl, 12);
            memcpy(q + ob_at(f, "NewRotation"), nr, 12);
            q[ob_at(f, "bTeleport")] = 1;
            o_PE(p->c, f, q);
        }
    }
    int st = pr_state(p->c, p->fx);
    if (((st ^ w->st) & 1) && ih_find(*(uint8_t**)(p->c + 0x20)) < 0)
    {
        uint8_t q[16] = {0};
        q[0] = w->st & 1;
        de_call(p->c, "SetVisibility", q);
        memset(q, 0, 16);
        q[0] = !(w->st & 1);
        de_call(p->c, "SetHiddenInGame", q);
    }
    if (p->fx == 1 && ((st ^ w->st) & 2))
    {
        uint8_t q[16] = {0};
        q[0] = 1;
        if (w->st & 2)
            de_call(p->c, "Activate", q);
        else
            de_call(p->c, "Deactivate", q + 1);
    }
}

static const char* const pw_c[20] = {"BP_CartridgeConsole_C",
                                     "BP_SodaMachineDoor_C",
                                     "BP_MilitaryCase_C",
                                     "BP_PawnShopDrawer_C",
                                     "BP_May_Dropoff_C",
                                     "BP_SecertBookcaseDoor_C",
                                     "BP_FloodSelectionLever_C",
                                     "BP_Pump_Generator_01_C",
                                     "BP_Pump_Generator_02_C",
                                     "BP_Pump_Generator_03_C",
                                     "BP_Car_Interactive_C",
                                     "BP_CaseyPuzzleAssembled_C",
                                     "BP_Whiskeyquest_MusicDevice_C",
                                     "BP_Generic_Button_C",
                                     "BP_Safe_Button_C",
                                     "BP_Bus_Radio_C",
                                     "BP_Bus_Radio_Microphone_Stand_C",
                                     "BP_Penthouse_ControlBox_01_C",
                                     "BP_UnlockableKeyhole_C",
                                     "BP_Prop_MotionDetector_Base_C"};

static struct
{
    uint8_t* a;
    uint32_t h;
} pw_a[96];

static int pw_n;
static PrItem pw_m[10];

static struct
{
    uint8_t* a;
    uint32_t h;
} pw_b[96];

static int pw_bn, pw_k;

static void pw_step(uint8_t* w)
{
    char n[140];
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, cx_f(pw_c[pw_k], 1))) && pw_bn < 96)
    {
        float* z = obj_alive(o) && actor_world(o) == w ? wa_loc(o) : NULL;
        if (!z)
            continue;
        snprintf(n, 140, "%s %d %d %d", pw_c[pw_k], (int)floorf(z[0] / 6 + .5f), (int)floorf(z[1] / 6 + .5f), (int)floorf(z[2] / 6 + .5f));
        pw_b[pw_bn].a = o;
        pw_b[pw_bn++].h = pr_hash(n);
    }
    if (++pw_k < 20)
        return;
    memcpy(pw_a, pw_b, sizeof pw_a);
    pw_n = pw_bn;
    pw_bn = pw_k = 0;
}

static void pw_mine(uint8_t* me, const char* my, DWORD now)
{
    static DWORD lt, nt;
    static uint8_t* w;
    uint8_t* cw = actor_world(me);
    if (w == cw && now - lt > 900)
    {
        lt = now;
        pw_step(cw);
    }
    if (w != cw)
    {
        w = cw;
        lt = now;
        memset(pw_m, 0, sizeof pw_m);
        pw_bn = pw_k = 0;
        for (int i = 0; i < 20; i++)
            pw_step(cw);
    }
    float* z = wa_loc(me);
    if (!z)
        return;
    if (now - nt > 900)
    {
        nt = now;
        for (int i = 0; i < pw_n; i++)
        {
            float* c = obj_alive(pw_a[i].a) ? wa_loc(pw_a[i].a) : NULL;
            if (!c)
                continue;
            int s = -1, e = -1;
            for (int j = 0; j < 10; j++)
            {
                if (pw_m[j].a == pw_a[i].a)
                    s = j;
                if (!pw_m[j].a)
                    e = j;
            }
            float d = hn_gap(c, z);
            if (s >= 0 && d > 800)
                pw_m[s].a = NULL;
            if (s < 0 && d < 600 && e >= 0)
            {
                pr_parts(&pw_m[e], pw_a[i].a);
                pw_m[e].id = pw_a[i].h;
            }
        }
    }
    uint8_t* l[8];
    int k = cb_players(me, l);
    char cn[80];
    for (int j = 0; j < 10; j++)
    {
        PrItem* t = &pw_m[j];
        if (!t->a || !obj_alive(t->a))
        {
            t->a = NULL;
            continue;
        }
        float *c = wa_loc(t->a), d = c ? hn_gap(c, z) : 1e9f;
        int far1 = d > 350;
        for (int i = 0; i < k; i++)
            if (l[i] != me)
            {
                float* y = wa_loc(l[i]);
                if (y && c && hn_gap(y, c) < d - 5)
                    far1 = 1;
            }
        int theirs = 0;
        for (int i = 0; i < 12; i++)
            if (pr_s[i].world && pr_s[i].id == t->id && now - pr_s[i].t < 2500)
                theirs = 1;
        int full = now - t->full > 6000, q, n = 0;
        char m[1050];
        cb_name(t->cls, cn);
        q = snprintf(m, 1050, "V|y|%s|%.60s|%u|", my, cn, t->id);
        for (int i = 0; i < t->n && q < 960 && n < 14; i++)
        {
            PrPart* p = &t->p[i];
            if (!obj_alive(p->c))
                continue;
            float a[3], r[3];
            memcpy(a, p->c + pr_rl, 12);
            memcpy(r, p->c + pr_rr, 12);
            int st = pr_state(p->c, p->fx), ch = st != p->st || hn_gap(a, p->l) > .1f;
            for (int x = 0; x < 3; x++)
                if (fabsf(r[x] - p->r[x]) > 1.f)
                    ch = 1;
            if (theirs || far1)
            {
                memcpy(p->l, a, 12);
                memcpy(p->r, r, 12);
                p->st = st;
                continue;
            }
            if (!ch && !(full && p->sent))
                continue;
            if (!p->fx && fo_flag(p->c, "IsSimulatingPhysics") == 1)
                continue;
            memcpy(p->l, a, 12);
            memcpy(p->r, r, 12);
            p->st = st;
            p->sent = 1;
            q += snprintf(m + q, 1050 - q, "%X:%d:%.2f:%.2f:%.2f:%.0f:%.0f:%.0f;", p->h, st, a[0], a[1], a[2], r[0], r[1], r[2]);
            n++;
        }
        if (full)
            t->full = now;
        if (n)
        {
            tk_post(m);
        }
    }
}

static uint8_t* pr_find(PrShow* v)
{
    if (v->world)
    {
        for (int i = 0; i < pw_n; i++)
            if (pw_a[i].h == v->id && obj_alive(pw_a[i].a))
                return pw_a[i].a;
        return NULL;
    }
    uint8_t* me = gu_pawn();
    char n[80];
    {
        int k = 0;
        for (int i = 0; i < 12; i++)
            if (&pr_s[i] != v && !pr_s[i].world && pr_s[i].id < v->id && GetTickCount() - pr_s[i].t < 2500 &&
                !strcmp(pr_s[i].who, v->who) && !strcmp(pr_s[i].cls, v->cls))
                k++;
        uint8_t* q = sg_pawn(v->who);
        uint8_t* c = q ? sg_copyn(q, v->cls, k) : NULL;
        if (!c && q && k)
            c = sg_copy(q, v->cls);
        if (c)
            return c;
    }
    uint8_t* o = v->id && me ? ni_get(actor_world(me), v->id) : NULL;
    if (o && obj_alive(o) && !strcmp(cb_name(*(uint8_t**)(o + 0x10), n), v->cls) && cb_held_by(o) != me && wa_bit(o, "bHidden") != 1)
        return o;
    uint8_t* p = sg_pawn(v->who);
    if (!p)
        return NULL;
    o = sg_copy(p, v->cls);
    if (o)
        return o;
    static int il, ir;
    uint8_t* y = sg_sync(p);
    if (!y)
        return NULL;
    if (!ir)
    {
        il = cb_prop(y, "ItemL");
        ir = cb_prop(y, "ItemR");
        if (!il || !ir)
        {
            ir = 0;
            return NULL;
        }
    }
    for (int i = 0; i < 2; i++)
    {
        o = *(uint8_t**)(y + (i ? ir : il));
        if (o && obj_alive(o) && cb_held_by(o) != me && !strcmp(cb_name(*(uint8_t**)(o + 0x10), n), v->cls))
            return o;
    }
    return NULL;
}

static void pr_tick(void)
{
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || (!g_hosting && !g_client))
        return;
    static uint8_t* w;
    if (w != actor_world(me))
    {
        w = actor_world(me);
        memset(pr_m, 0, sizeof pr_m);
        memset(pr_s, 0, sizeof pr_s);
    }
    DWORD now = GetTickCount();
    static DWORD t, ft;
    int look = now - ft > 250;
    if (look)
        ft = now;
    static float fk;
    static LARGE_INTEGER lt, fq;
    LARGE_INTEGER li;
    QueryPerformanceCounter(&li);
    if (!fq.QuadPart)
        QueryPerformanceFrequency(&fq);
    float dt = lt.QuadPart ? (float)(li.QuadPart - lt.QuadPart) / fq.QuadPart : .01f;
    lt = li;
    fk = 1 - expf(-dt * 22);
    for (int i = 0; i < 12; i++)
    {
        PrShow* v = &pr_s[i];
        if (!v->who[0])
            continue;
        if (now - v->t > 9000)
        {
            v->who[0] = 0;
            v->t = 0;
            continue;
        }
        if (look)
        {
            uint8_t* o = pr_find(v);
            if (o != v->a)
            {
                v->a = o;
                if (o)
                {
                    pr_parts(&v->it, o);
                }
            }
        }
        if (!v->a || !obj_alive(v->a))
        {
            v->a = NULL;
            continue;
        }
        for (int j = 0; j < v->n; j++)
            for (int k = 0; k < v->it.n; k++)
                if (v->it.p[k].h == v->w[j].h)
                {
                    if (obj_alive(v->it.p[k].c))
                        pr_put(&v->it.p[k], &v->w[j], fk);
                    break;
                }
        if (cl_is(v->a))
            for (int j = 0; j < v->m; j++)
                for (int k = 0; k < v->it.m; k++)
                    if (v->it.v[k].h == v->x[j].h)
                    {
                        PrVar* z = &v->it.v[k];
                        if (z->k == 1)
                        {
                            if (v->x[j].v)
                                v->a[z->at] |= z->mask;
                            else
                                v->a[z->at] &= ~z->mask;
                        }
                        else if (z->k == 2)
                            v->a[z->at] = (uint8_t)v->x[j].v;
                        else
                            *(float*)(v->a + z->at) = v->x[j].v;
                        break;
                    }
    }
    if (now - t < 70)
        return;
    t = now;
    char my[40];
    if (de_pawn_name(me, my))
    {
        pr_mine(me, my, now);
        static DWORD wt;
        if (now - wt > 120)
        {
            wt = now;
            pw_mine(me, my, now);
        }
    }
}
