// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define FZ_MAX 16

typedef struct
{
    char who[40];
    int id, st, own, told;
    uint8_t *a, *w;
    float p[3], el;
    DWORD heard, first, when;
} FzNet;

static FzNet fz_n[FZ_MAX];

static struct
{
    uint8_t* a;
    int id, st;
    float p[3];
    DWORD t;
} fz_m[FZ_MAX];

static uint8_t* fz_lit[FZ_MAX];
static int fz_li;

static int fz_ours(uint8_t* a)
{
    for (int i = 0; i < FZ_MAX; i++)
        if (fz_lit[i] == a)
            return 1;
    return 0;
}

static void fz_note(uint8_t* a)
{
    if (!fz_ours(a))
    {
        fz_lit[fz_li] = a;
        fz_li = (fz_li + 1) % FZ_MAX;
    }
}

static int fz_state(uint8_t* a)
{
    if (wa_bit(a, "bIsLit") == 1)
        return 2;
    if (wa_bit(a, "bVfxStarted") == 1 && wa_bit(a, "bIsExploded") != 1)
        return 1;
    return 0;
}

static int fz_at(uint8_t* a, float* p)
{
    HiTf t;
    if (!hi_tf(a, "GetTransform", &t))
        return 0;
    memcpy(p, t.p, 12);
    return 1;
}

static float fz_age(uint8_t* a)
{
    uint8_t* f = de_method(a, "ElapsedTimeLit");
    uint8_t p[64] = {0};
    if (!f)
        return 0;
    o_PE(a, f, p);
    float v = *(float*)(p + *(uint16_t*)(f + 0xB8));
    return v > 0 && v < 600 ? v : 0;
}

static void fz_burn(uint8_t* a, int st, float el)
{
    uint8_t p[32] = {0};
    if (st == 1 && wa_bit(a, "bVfxStarted") != 1)
    {
        fz_note(a);
        de_call(a, "StartFuseVFX", p);
        return;
    }
    if (st != 2 || wa_bit(a, "bIsExploded") == 1)
        return;
    fz_note(a);
    de_call(a, "BP_Explode", p);
    int o = cb_prop(a, "Flare_Explode_Timestamp");
    if (o && el > .5f)
    {
        *(float*)(a + o) -= el;
        memset(p, 0, 32);
        de_call(a, "DelayAndDestroyOnExplode", p);
    }
}

static uint8_t* fz_find(uint8_t* me, const float* p, int me_n)
{
    int i = 0;
    uint8_t *o, *b = NULL;
    float bd = 250;
    uint8_t* w = actor_world(me);
    while ((o = gx_next(&i, CX("BP_Prop_Crafted_Flare_C", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != w)
            continue;
        int cp = cl_is(o), tk = 0;
        for (int j = 0; j < FZ_MAX; j++)
            if (j != me_n && fz_n[j].a == o || fz_n[j].own && fz_n[j].a == o)
                tk = 1;
        if (tk)
            continue;
        uint8_t* h = cp ? NULL : cb_held_by(o);
        if (h)
            continue;
        float z[3];
        if (!fz_at(o, z))
            continue;
        float d = hn_gap(z, p) * (cp ? .5f : 1);
        if (d < bd)
        {
            bd = d;
            b = o;
        }
    }
    return b;
}

static void fz_hear(char** f)
{
    char me[40] = "";
    uint8_t* p = gu_pawn();
    if (p)
        de_pawn_name(p, me);
    if (!me[0] || !strcmp(me, f[2]) || strlen(f[2]) > 39)
        return;
    int id = atoi(f[3]), st = atoi(f[4]);
    float v[4];
    for (int i = 0; i < 4; i++)
    {
        v[i] = (float)atof(f[5 + i]);
        if (!(fabsf(v[i]) < 1e6f))
            return;
    }
    if (st < 1 || st > 3)
        return;
    DWORD now = GetTickCount();
    int k = -1;
    for (int i = 0; i < FZ_MAX && k < 0; i++)
        if (fz_n[i].who[0] && fz_n[i].id == id && !strcmp(fz_n[i].who, f[2]))
            k = i;
    for (int i = 0; i < FZ_MAX && k < 0 && st != 3; i++)
        if (!fz_n[i].who[0])
        {
            k = i;
            memset(&fz_n[k], 0, sizeof fz_n[k]);
            snprintf(fz_n[k].who, 40, "%s", f[2]);
            fz_n[k].id = id;
            fz_n[k].first = now;
        }
    if (k >= 0)
    {
        fz_n[k].st = st;
        memcpy(fz_n[k].p, v, 12);
        fz_n[k].el = v[3];
        fz_n[k].heard = now;
    }
    if (g_hosting)
    {
        char m[200];
        snprintf(m, 200, "V|l|%s|%d|%d|%.0f|%.0f|%.0f|%.1f", f[2], id, st, v[0], v[1], v[2], v[3]);
        tk_post(m);
    }
}

static void fz_say(const char* n, int id, int st, const float* p, float el)
{
    char m[200];
    snprintf(m, 200, "V|l|%s|%d|%d|%.0f|%.0f|%.0f|%.1f", n, id, st, p[0], p[1], p[2], el);
    tk_post(m);
}

static void fz_mine(uint8_t* me, DWORD now)
{
    char n[40];
    if (!de_pawn_name(me, n))
        return;
    uint8_t* w = actor_world(me);
    int i = 0;
    uint8_t* o;
    for (int j = 0; j < FZ_MAX; j++)
    {
        if (!fz_m[j].a)
            continue;
        if (obj_alive(fz_m[j].a) && actor_world(fz_m[j].a) == w && fz_state(fz_m[j].a))
            continue;
        fz_say(n, fz_m[j].id, 3, fz_m[j].p, 0);
        memset(&fz_m[j], 0, sizeof fz_m[j]);
    }
    while ((o = gx_next(&i, CX("BP_Prop_Crafted_Flare_C", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != w || fz_ours(o) || cl_is(o))
            continue;
        int st = fz_state(o);
        if (!st)
            continue;
        int k = -1;
        for (int j = 0; j < FZ_MAX && k < 0; j++)
            if (fz_m[j].a == o)
                k = j;
        for (int j = 0; j < FZ_MAX && k < 0; j++)
            if (!fz_m[j].a)
            {
                k = j;
                fz_m[k].a = o;
                fz_m[k].id = *(int32_t*)(o + 0xC);
                fz_m[k].st = 0;
            }
        if (k < 0)
            return;
        float p[3];
        if (!fz_at(o, p))
            continue;
        if (st == fz_m[k].st && now - fz_m[k].t < (hn_gap(p, fz_m[k].p) > 8 ? 200u : 2000u))
            continue;
        fz_m[k].st = st;
        fz_m[k].t = now;
        memcpy(fz_m[k].p, p, 12);
        fz_say(n, fz_m[k].id, st, p, st == 2 ? fz_age(o) : 0);
    }
}

static void fz_drop(FzNet* e)
{
    if (e->a && obj_alive(e->a) && e->w == actor_world(e->a))
    {
        uint8_t p[16] = {0};
        if (e->own)
            cl_gone(e->a);
        else if (wa_bit(e->a, "bIsLit") == 1 && fz_ours(e->a))
            de_call(e->a, "ExplosionTimerCompleted", p);
    }
    memset(e, 0, sizeof *e);
}

static void fz_put(uint8_t* a, const float* p, float k)
{
    float z[3];
    uint8_t* f = de_method(a, "K2_SetActorLocation");
    if (!f || !fz_at(a, z))
        return;
    float d = hn_gap(z, p);
    if (d < .5f)
        return;
    if (d > 400)
        k = 1;
    float v[3];
    for (int i = 0; i < 3; i++)
        v[i] = z[i] + (p[i] - z[i]) * k;
    uint8_t q[512] = {0};
    memcpy(q + ob_at(f, "NewLocation"), v, 12);
    q[ob_at(f, "bTeleport")] = 1;
    o_PE(a, f, q);
}

static void fz_tick(void)
{
    static uint8_t* world;
    static DWORD t;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || !(g_hosting || g_client))
        return;
    uint8_t* w = actor_world(me);
    DWORD now = GetTickCount();
    if (w != world)
    {
        world = w;
        memset(fz_n, 0, sizeof fz_n);
        memset(fz_m, 0, sizeof fz_m);
        memset(fz_lit, 0, sizeof fz_lit);
        return;
    }
    for (int i = 0; i < FZ_MAX; i++)
        if (fz_n[i].own && fz_n[i].a && obj_alive(fz_n[i].a))
            fz_put(fz_n[i].a, fz_n[i].p, .25f);
    if (now - t < 100)
        return;
    t = now;
    for (int i = 0; i < FZ_MAX; i++)
        if (fz_lit[i] && !obj_alive(fz_lit[i]))
            fz_lit[i] = NULL;
    fz_mine(me, now);
    for (int i = 0; i < FZ_MAX; i++)
    {
        FzNet* e = &fz_n[i];
        if (!e->who[0])
            continue;
        if (e->st == 3 || now - e->heard > 8000)
        {
            fz_drop(e);
            continue;
        }
        if (e->a && (!obj_alive(e->a) || actor_world(e->a) != w))
        {
            e->a = NULL;
            e->own = 0;
            e->first = now;
        }
        if (e->a && !e->own)
        {
            float z[3];
            if (fz_at(e->a, z) && hn_gap(z, e->p) > 700)
            {
                e->a = NULL;
                e->first = now;
            }
        }
        if ((!e->a || e->own) && now - e->when > 250)
        {
            e->when = now;
            uint8_t* b = fz_find(me, e->p, i);
            if (b)
            {
                if (e->own)
                    cl_gone(e->a);
                e->a = b;
                e->own = 0;
                e->w = w;
            }
        }
        if (!e->a && now - e->first > 2500)
        {
            e->first = now;
            uint8_t* c =
                de_load("/Game/Blueprints/Interactables/CraftingStations/GearStation/BP_Prop_Crafted_Flare.BP_Prop_Crafted_Flare_C");
            uint8_t* n = c ? cl_new(c) : NULL;
            if (n)
            {
                e->a = n;
                e->own = 1;
                e->w = w;
                fz_note(n);
                fz_put(n, e->p, 1);
            }
        }
        if (e->a)
            fz_burn(e->a, e->st, e->el + (now - e->heard) * .001f);
    }
}
