// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void (*o_Mood)(uint8_t*, float);
static int npm_at, npm_say;

typedef struct
{
    uint8_t* o;
    uint32_t id;
    int seen, sent;
    float vis, bar, col[4], want[5];
    DWORD t, st;
} MbOne;

static MbOne npm_one[48];

static MbOne* npm_slot(uint8_t* o, uint32_t id, int make)
{
    int e = -1;
    for (int i = 0; i < 48; i++)
    {
        if (npm_one[i].o == o && (!id || npm_one[i].id == id))
            return &npm_one[i];
        if (!npm_one[i].o || !obj_alive(npm_one[i].o))
        {
            npm_one[i].o = NULL;
            e = i;
        }
        else if (e < 0 || (npm_one[e].o && npm_one[i].t < npm_one[e].t))
            e = i;
    }
    if (!make)
        return NULL;
    memset(&npm_one[e], 0, sizeof npm_one[e]);
    npm_one[e].o = o;
    npm_one[e].id = id;
    return &npm_one[e];
}

static int npm_shown(uint8_t* o)
{
    if (!o)
        return 0;
    for (int i = 0; i < 48; i++)
        if (npm_one[i].o == o && npm_one[i].seen && npm_one[i].want[0] > 0)
            return 1;
    return 0;
}

static uint8_t* npm_paint(uint8_t* o)
{
    uint8_t* c = *(uint8_t**)(o + 0x5298);
    if (!c || !obj_alive(c))
        return NULL;
    uint8_t p[32] = {0};
    uint8_t* f = de_method(c, "GetMaterial");
    if (!f)
        return NULL;
    o_PE(c, f, p);
    uint8_t* m = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    return m && obj_alive(m) && cb_is(m, "MaterialInstanceDynamic") ? m : NULL;
}

static int npm_ok(uint8_t* o)
{
    static uint8_t *yes[24], *no[24];
    static int y, n;
    uint8_t* c = *(uint8_t**)(o + 0x10);
    for (int i = 0; i < y && i < 24; i++)
        if (yes[i] == c)
            return 1;
    for (int i = 0; i < n && i < 24; i++)
        if (no[i] == c)
            return 0;
    int r = cb_prop(o, "ThreatMeterIconComponent") == 0x5298 && cb_prop(o, "StatusIconState") == 0x52A0;
    if (r)
        yes[y++ % 24] = c;
    else
        no[n++ % 24] = c;
    return r;
}

static uint8_t* npm_eyes(uint8_t* o)
{
    uint32_t* w = (uint32_t*)(o + 0x5558);
    return (int32_t)w[0] < 0 || !w[1] ? NULL : ((uint8_t * (*)(void*))(g_base + 0x26232A0))(w);
}

static void npm_watch(uint8_t* me, DWORD now)
{
    static DWORD t;
    if (now - t < 200)
        return;
    t = now;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 2)
        return;
    uint8_t* w = actor_world(me);
    static int part;
    part ^= 1;
    for (int i = part; i < g_skn[SK_NPC]; i += 2)
    {
        uint8_t* o = g_sk[SK_NPC][i];
        if (!obj_alive(o) || actor_world(o) != w || cb_is(o, "TWDPlayerCharacter") || !npm_ok(o) || tg_dead(o))
            continue;
        float* z = wa_loc(o);
        if (!z)
            continue;
        uint8_t *was = npm_eyes(o), *best = NULL;
        float bd = 1e9f, wd = 1e9f;
        int alive = 0;
        for (int j = 0; j < k; j++)
        {
            if (!obj_alive(l[j]) || tg_dead(l[j]))
                continue;
            float d = hn_gap(wa_loc(l[j]), z);
            if (l[j] == was)
            {
                wd = d;
                alive = 1;
            }
            if (d < bd)
            {
                bd = d;
                best = l[j];
            }
        }
        if (!best || best == was)
            continue;
        if (alive && (bd > wd * .75f || (wd < 1500 && *(float*)(o + 0x53D0) > .6f && *(float*)(o + 0x53CC) > 0)))
            continue;
        ((void (*)(void*, void*))(g_base + 0x2623150))(o + 0x5558, best);
        static int said;
        if (said++ < 40)
        {
        }
    }
}

static void npm_send(uint8_t* me, DWORD now)
{
    static DWORD t;
    if (now - t < 100)
        return;
    t = now;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 2)
        return;
    uint8_t* w = actor_world(me);
    for (int i = 0; i < g_skn[SK_NPC]; i++)
    {
        uint8_t* o = g_sk[SK_NPC][i];
        if (!obj_alive(o) || actor_world(o) != w || cb_is(o, "TWDPlayerCharacter") || !npm_ok(o))
            continue;
        float vis = o[0x53CA] && !tg_dead(o) ? *(float*)(o + 0x53CC) : 0, bar = *(float*)(o + 0x53D0);
        MbOne* s = npm_slot(o, 0, 0);
        if (vis <= 0 && (!s || !s->sent))
            continue;
        if (!s)
        {
            uint32_t id = ni_of(o);
            if (!id)
                continue;
            s = npm_slot(o, id, 1);
        }
        if (s->sent && vis > 0 && fabsf(vis - s->vis) < .1f && fabsf(bar - s->bar) < .03f && now - s->st < 1500)
            continue;
        float c[4] = {1, 1, 1, 1};
        uint8_t* m = vis > 0 ? npm_paint(o) : NULL;
        uint8_t* f = m ? de_method(m, "K2_GetVectorParameterValue") : NULL;
        if (f)
        {
            uint8_t p[64] = {0};
            static uint64_t nm;
            if (!nm)
                nm = gu_name("InnerIconColor");
            memcpy(p, &nm, 8);
            o_PE(m, f, p);
            memcpy(c, p + *(uint16_t*)(f + 0xB8), 16);
        }
        s->vis = vis;
        s->bar = bar;
        s->st = s->t = now;
        s->sent = vis > 0;
        char b[160];
        snprintf(b, 160, "V|e|%u|%.2f|%.2f|%.2f,%.2f,%.2f,%.2f", s->id, vis, bar, c[0], c[1], c[2], c[3]);
        tk_post(b);
    }
}

static void npm_hear(char** f, int n)
{
    if (!g_client || n < 6)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint32_t id = (uint32_t)strtoul(f[2], NULL, 10);
    uint8_t* o = ni_get(actor_world(me), id);
    if (!o || !obj_alive(o) || cb_is(o, "TWDPlayerCharacter") || !npm_ok(o))
        return;
    MbOne* s = npm_slot(o, id, 1);
    s->want[0] = (float)atof(f[3]);
    s->bar = (float)atof(f[4]);
    sscanf(f[5], "%f,%f,%f,%f", &s->col[0], &s->col[1], &s->col[2], &s->col[3]);
    s->t = GetTickCount();
    s->seen = 1;
}

static uint8_t* volatile npm_pc;
static uint8_t* (*o_Pc)(void*);

static uint8_t* h_Pc(void* w)
{
    uint8_t* p = npm_pc;
    if (p && GetCurrentThreadId() == g_main_tid)
        return p;
    return o_Pc(w);
}

static uint8_t* npm_for(uint8_t* o)
{
    if (!g_hosting || g_solo || GetCurrentThreadId() != g_main_tid || !o || !obj_alive(o) || !npm_ok(o))
        return NULL;
    uint8_t* w = npm_eyes(o);
    if (!w || !obj_alive(w) || w == gu_pawn())
        return NULL;
    uint8_t* c = *(uint8_t**)(w + 0x298);
    return c && obj_alive(c) && *(uint8_t**)(c + 0x290) == w && cb_is(c, "TWDPlayerController") ? c : NULL;
}

static void (*o_Mind)(uint8_t*);

static void h_Mind(uint8_t* m)
{
    uint8_t* was = npm_pc;
    npm_pc = m ? npm_for(*(uint8_t**)(m + 0x2A8)) : NULL;
    o_Mind(m);
    npm_pc = was;
}

static void (*o_Sense)(uint8_t*, float);

static void h_Sense(uint8_t* c, float dt)
{
    uint8_t* was = npm_pc;
    npm_pc = c ? npm_for(*(uint8_t**)(c + 0x290)) : NULL;
    o_Sense(c, dt);
    npm_pc = was;
}

static void h_Mood(uint8_t* o, float dt)
{
    if (g_hosting)
    {
        uint8_t* was = npm_pc;
        npm_pc = npm_for(o);
        o_Mood(o, dt);
        npm_pc = was;
        return;
    }
    if (!g_client || GetCurrentThreadId() != g_main_tid || !npm_slot(o, 0, 0))
        o_Mood(o, dt);
}

static void npm_draw(void)
{
    static LARGE_INTEGER f0, t0;
    LARGE_INTEGER n;
    if (!f0.QuadPart)
        QueryPerformanceFrequency(&f0);
    QueryPerformanceCounter(&n);
    float dt = t0.QuadPart ? (float)((n.QuadPart - t0.QuadPart) / (double)f0.QuadPart) : 0;
    t0 = n;
    if (dt > .2f)
        dt = .2f;
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    for (int i = 0; i < 48; i++)
    {
        MbOne* s = &npm_one[i];
        uint8_t* o = s->o;
        if (!o || !s->seen)
            continue;
        if (!obj_alive(o) || actor_world(o) != w)
        {
            s->o = NULL;
            continue;
        }
        float* b = (float*)(o + 0x53D0);
        if (now - s->t > 5000 || s->want[0] <= 0 || tg_dead(o))
        {
            *(float*)(o + 0x53CC) = *b = 0;
            if (o[0x53CA])
                (*(void (**)(uint8_t*))(*(uint8_t**)o + 0x1020))(o);
            s->o = NULL;
            continue;
        }
        *(float*)(o + 0x53CC) = s->want[0];
        if (!o[0x53CA])
        {
            *b = s->bar;
            (*(void (**)(uint8_t*))(*(uint8_t**)o + 0x1018))(o);
        }
        *b += (s->bar - *b) * (1 - expf(-dt / .08f));
        uint8_t* m = npm_paint(o);
        if (!m)
            continue;
        static uint64_t np, nc;
        if (!np)
        {
            np = gu_name("Progress");
            nc = gu_name("InnerIconColor");
        }
        uint8_t p[64] = {0};
        memcpy(p, &np, 8);
        memcpy(p + 8, b, 4);
        de_call(m, "SetScalarParameterValue", p);
        memset(p, 0, 64);
        memcpy(p, &nc, 8);
        uint8_t* f = de_method(m, "SetVectorParameterValue");
        if (f)
        {
            memcpy(p + ob_at(f, "Value"), s->col, 16);
            o_PE(m, f, p);
        }
    }
}

static void npm_hook(void)
{
    static const uint8_t p[16] = {0x48, 0x8B, 0xC4, 0x55, 0x57, 0x48, 0x8D, 0x68, 0xA1, 0x48, 0x81, 0xEC, 0xE8, 0x00, 0x00, 0x00};
    hook_fn("MoodBar", 0x1F33980, p, 16, (void*)h_Mood, (void**)&o_Mood);
    static const uint8_t a[16] = {0x40, 0x53, 0x57, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0x81, 0xA8, 0x02, 0x00, 0x00};
    hook_fn("MoodMind", 0x1FDDFD0, a, 16, (void*)h_Mind, (void**)&o_Mind);
    static const uint8_t b[17] = {0x48, 0x89, 0x7C, 0x24, 0x18, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x4C, 0x8B, 0xF1, 0x48, 0x85, 0xC9};
    hook_fn("MoodPlayer", 0xE8EB80, b, 17, (void*)h_Pc, (void**)&o_Pc);
    static const uint8_t c[16] = {0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x41, 0x55, 0x48, 0x8D, 0xAC, 0x24, 0x38, 0xFE, 0xFF, 0xFF};
    hook_fn("MoodSense", 0x1EE8A20, c, 16, (void*)h_Sense, (void**)&o_Sense);
}

static void npm_tick(void)
{
    static uint8_t* lw;
    uint8_t* w0 = gu_pawn() ? actor_world(gu_pawn()) : NULL;
    if (w0 && w0 != lw)
    {
        lw = w0;
        memset(npm_one, 0, sizeof npm_one);
    }
    if (!cb_names || g_solo)
        return;
    if (g_client)
    {
        npm_draw();
        return;
    }
    if (!g_hosting)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    DWORD now = GetTickCount();
    npm_watch(me, now);
    npm_send(me, now);
}
