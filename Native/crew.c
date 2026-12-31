// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define CR_MAX 260
#define CR_EXTRA 60

static struct
{
    uint8_t *o, *copy[4];
    uint8_t* path;
    int kind;
    int placed, want, made, tries, beh;
    float at[3];
    DWORD seen;
} cr[CR_MAX];

static int cr_n, cr_acc, cr_acw, cr_total;
static uint8_t* cr_world;
static DWORD cr_came;

static uint8_t* cr_prop(uint8_t* o, const char* n)
{
    char a[80];
    int hit;
    QkE* e = qk_at(*(uint8_t**)(o + 0x10), qk_hash(n, 7), &hit);
    if (hit && e->v)
        return (uint8_t*)(uintptr_t)e->v;
    for (uint8_t* c = *(uint8_t**)(o + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!strcmp(cb_name(p + 0x10, a), n))
            {
                qk_val(e, (int64_t)(uintptr_t)p, 0);
                return p;
            }
    return NULL;
}

static int cr_set(uint8_t* from, uint8_t* to, const char* n, int size)
{
    int k = cb_prop(from, n);
    if (!k || cb_prop(to, n) != k)
        return 0;
    memcpy(to + k, from + k, size);
    return 1;
}

static void cr_bits(uint8_t* from, uint8_t* to)
{
    char a[80];
    for (uint8_t* c = *(uint8_t**)(from + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        {
            cb_name(p + 0x10, a);
            if (strncmp(a, "BP_Is", 5) && strcmp(a, "AggressivelyDefendCombatVolumes") && strcmp(a, "bNeverSignificant"))
                continue;
            int at = *(int32_t*)(p + 0x4C) + p[0x79];
            uint8_t m = p[0x7A];
            if (at < 0x30 || !m)
                continue;
            to[at] = (uint8_t)((to[at] & ~m) | (from[at] & m));
        }
}

static int cr_from(uint8_t* o)
{
    static int f;
    if (!f)
        f = cb_prop(o, "SpawnedFrom");
    return f && *(int32_t*)(o + f + 4) != 0;
}

static int ab_owns(uint8_t* o);

static int cr_fits(uint8_t* o, int* placed)
{
    if (ab_owns(o))
        return 0;
    char c[80], n[256];
    cb_name(*(uint8_t**)(o + 0x10), c);
    if (strncmp(c, "BP_TWD_Enemy", 12) || strstr(c, "Story") || strstr(c, "Beggar") || strstr(c, "Shakedown"))
        return 0;
    *placed = wa_bit(o, "bNetStartup") == 1;
    if (*placed)
    {
        if (!gr_name(o, n, 256) || (strncmp(n, "BP_", 3) && strncmp(n, "Enemy_", 6) && strncmp(n, "TowerG_", 7)) || strstr(n, "Cower") ||
            strstr(n, "Pump") || strstr(n, "Helper") || strstr(n, "Story"))
            return 0;
    }
    else if (cr_from(o))
        return 0;
    if (wa_bit(o, "bThreatMeterEnabled") == 0 || wa_bit(o, "bHidden") == 1)
        return 0;
    uint8_t* s = de_member(o, "OverrideSkin");
    if (s)
    {
        cb_name(*(uint8_t**)(o + 0x10), c);
        char dn[100];
        snprintf(dn, 100, "Default__%s", c);
        uint8_t* df = de_object(dn);
        if (!df || de_member(df, "OverrideSkin") != s)
            return 0;
    }
    uint8_t* r = de_member(o, "TargetRanks");
    if (r && obj_alive(r) && strstr(cb_name(r, c), "ExcludePlayer"))
        return 0;
    static int fa;
    if (!fa)
        fa = cb_prop(o, "Faction");
    if (fa && o[fa] == 2)
        return 0;
    uint8_t* ab = de_member(o, "ArchetypeBlueprint");
    if (ab && obj_alive(ab) &&
        (strstr(cb_name(ab, c), "Exile") || strstr(c, "Trader") || strstr(c, "Beggar") || strstr(c, "Shakedown") || strstr(c, "Cower") ||
         strstr(c, "Civ")))
        return 0;
    int d = cb_prop(o, "DialogueMap");
    if (d && *(int32_t*)(o + d + 8) > 0)
        return 0;
    return !tg_dead(o);
}

static int cr_open(uint8_t* o, const float* from, const float* to)
{
    static uint8_t *ns, *f;
    if (!ns || !obj_alive(ns))
    {
        ns = de_object("Default__NavigationSystemV1");
        f = ns ? de_method(ns, "NavigationRaycast") : NULL;
    }
    if (!f)
        return 1;
    uint8_t p[128] = {0};
    float a[3] = {from[0], from[1], from[2] - 88}, b[3] = {to[0], to[1], to[2]};
    memcpy(p + ob_at(f, "WorldContextObject"), &o, 8);
    memcpy(p + ob_at(f, "RayStart"), a, 12);
    memcpy(p + ob_at(f, "RayEnd"), b, 12);
    o_PE(ns, f, p);
    return !(p[*(uint16_t*)(f + 0xB8)] & 1);
}

static int cr_spot(uint8_t* o, float* out)
{
    static uint8_t *ns, *f;
    if (!ns || !obj_alive(ns))
    {
        ns = de_object("Default__NavigationSystemV1");
        f = ns ? de_method(ns, "K2_GetRandomReachablePointInRadius") : NULL;
    }
    float* z = wa_loc(o);
    if (!f || !z)
        return 0;
    float best = 0;
    int ok = 0;
    for (int i = 0; i < 26; i++)
    {
        uint8_t p[128] = {0};
        *(uint8_t**)(p + ob_at(f, "WorldContextObject")) = o;
        memcpy(p + ob_at(f, "Origin"), z, 12);
        *(float*)(p + ob_at(f, "Radius")) = i < 10 ? 330.f : i < 18 ? 550.f : 200.f;
        o_PE(ns, f, p);
        if (!p[ob_at(f, "ReturnValue")])
            continue;
        float v[3];
        memcpy(v, p + ob_at(f, "RandomLocation"), 12);
        if (fabsf(v[2] + 92 - z[2]) > 70)
            continue;
        if (!cr_open(o, z, v))
            continue;
        float d = sqrtf(powf(v[0] - z[0], 2) + powf(v[1] - z[1], 2));
        if (d < 85)
            continue;
        float near1 = d;
        for (int j = 0; j < cr_n; j++)
        {
            for (int c = -1; c < 4; c++)
            {
                uint8_t* x = c < 0 ? cr[j].o : cr[j].copy[c];
                if (!x || !obj_alive(x) || x == o)
                    continue;
                float* q = wa_loc(x);
                if (!q || fabsf(q[2] - z[2]) > 150)
                    continue;
                float e = sqrtf(powf(q[0] - v[0], 2) + powf(q[1] - v[1], 2));
                if (e < near1)
                    near1 = e;
            }
        }
        if (near1 > 70 && near1 > best)
        {
            best = near1;
            out[0] = v[0];
            out[1] = v[1];
            out[2] = v[2] + 96;
            ok = 1;
            if (near1 > 130)
                break;
        }
    }
    return ok;
}

static uint8_t* cr_make(uint8_t* o, const float* at)
{
    uint8_t* g = de_object("Default__GameplayStatics");
    uint8_t* f = de_method(g, "BeginDeferredActorSpawnFromClass");
    uint8_t* e = de_method(g, "FinishSpawningActor");
    if (!f || !e)
        return NULL;
    _Alignas(16) uint8_t p[256] = {0}, q[256] = {0};
    uint8_t r[32] = {0};
    de_call(o, "K2_GetActorRotation", r);
    float h = (((float*)r)[1] + (float)(rand() % 50 - 25)) * .0087266f,
          t[12] = {0, 0, sinf(h), cosf(h), at[0], at[1], at[2], 0, 1, 1, 1, 0};
    *(uint8_t**)(p + ob_at(f, "WorldContextObject")) = o;
    *(uint8_t**)(p + ob_at(f, "ActorClass")) = *(uint8_t**)(o + 0x10);
    memcpy(p + ob_at(f, "SpawnTransform"), t, 48);
    p[ob_at(f, "CollisionHandlingOverride")] = 2;
    o_PE(g, f, p);
    uint8_t* n = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!n)
        return NULL;
    cr_set(o, n, "ArchetypeBlueprint", 8);
    cr_set(o, n, "OverrideSkin", 8);
    cr_set(o, n, "DefaultBehavior", 1);
    cr_set(o, n, "PathObject", 8);
    cr_set(o, n, "PatrolPath", 8);
    cr_set(o, n, "GuardPoint", 8);
    cr_set(o, n, "GuardLeashMaxDistance", 4);
    cr_set(o, n, "Faction", 1);
    cr_set(o, n, "BarkRange", 4);
    cr_set(o, n, "AggroMeterAlertHoldTime", 4);
    cr_set(o, n, "AggroMeterAlertFadeTime", 4);
    cr_set(o, n, "MaxHealth", 4);
    cr_set(o, n, "TargetRanks", 8);
    cr_bits(o, n);
    int l = cb_prop(n, "GuardLeashMaxDistance");
    if (l && *(float*)(n + l) > 0 && *(float*)(n + l) < 400)
        *(float*)(n + l) += 200;
    *(uint8_t**)(q + ob_at(e, "Actor")) = n;
    memcpy(q + ob_at(e, "SpawnTransform"), t, 48);
    o_PE(g, e, q);
    if (!obj_alive(n))
        return NULL;
    static const char* const v[2][2] = {{"CombatVolumes", "SetCombatVolumes"}, {"StandGroundVolumes", "SetStandGroundVolumes"}};
    for (int i = 0; i < 2; i++)
    {
        int k = cb_prop(o, v[i][0]);
        if (!k || *(int32_t*)(o + k + 8) < 1)
            continue;
        uint8_t a[32] = {0};
        memcpy(a, o + k, 16);
        de_call(n, v[i][1], a);
    }
    if (!de_member(n, "Controller"))
    {
        uint8_t z[16] = {0};
        de_call(n, "SpawnDefaultController", z);
    }
    return n;
}

static int cr_walks(uint8_t* o)
{
    char c[80], n[256];
    cb_name(*(uint8_t**)(o + 0x10), c);
    if (strncmp(c, "BP_TWD_", 7) || !strstr(c, "Walker") || wa_bit(o, "bNetStartup") != 1 || wa_bit(o, "bHidden") == 1 ||
        !gr_name(o, n, 256) || strncmp(n, "BP_TWD_", 7))
        return 0;
    uint8_t* k = de_member(o, "Controller");
    return k && obj_alive(k) && !sm_obj(o, "GetAttachParentActor") && !tg_dead(o);
}

static int cr_share(int kind, int pct)
{
    int* a = kind == 2 ? &cr_acw : &cr_acc;
    int w = 0;
    *a += pct - 100;
    while (*a >= 100 && w < 4)
    {
        w++;
        *a -= 100;
    }
    if (*a < 0)
        *a = 0;
    return w;
}

static int cr_zombies(void)
{
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    return sc_walkers(me ? cb_players(me, l) : 2);
}

static void cr_find(void)
{
    static int lvl;
    static DWORD lt;
    if (GetTickCount() - lt > 5000)
    {
        lt = GetTickCount();
        lvl = 0;
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char a[80];
        for (int i = cx_at(CX("LevelScriptActor", 1), 0); i < nn && !lvl; i = cx_at(CX("LevelScriptActor", 1), i + 1))
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (o && obj_live(o) && cb_is(o, "LevelScriptActor") && actor_world(o) == cr_world &&
                gr_level(cb_name(*(uint8_t**)(o + 0x10), a)))
                lvl = 1;
        }
    }
    DWORD now = GetTickCount();
    int pct = sc_people(), nw = 0, pl = 0;
    static int was, wasw;
    int pw2 = cr_zombies();
    if (pct != was || pw2 != wasw)
    {
        was = pct;
        wasw = pw2;
        cr_acc = cr_acw = 0;
        for (int j = 0; j < cr_n; j++)
        {
            int k = cr_share(cr[j].kind, cr[j].kind == 2 ? pw2 : pct);
            cr[j].want = k > cr[j].made ? k : cr[j].made;
            cr[j].tries = 0;
        }
    }
    int nz = 0;
    for (int i = 0; i < g_skn[SK_WALKER]; i++)
    {
        uint8_t* o = g_sk[SK_WALKER][i];
        if (!obj_alive(o) || actor_world(o) != cr_world)
            continue;
        int k = -1;
        for (int j = 0; j < cr_n && k < 0; j++)
        {
            if (cr[j].o == o)
                k = j;
            for (int c = 0; c < 4; c++)
                if (cr[j].copy[c] == o)
                    k = j;
        }
        if (k >= 0 || cr_n >= CR_MAX || !cr_walks(o))
            continue;
        memset(&cr[cr_n], 0, sizeof cr[0]);
        cr[cr_n].o = o;
        cr[cr_n].kind = 2;
        cr[cr_n].placed = 1;
        cr[cr_n].seen = now;
        float* z = wa_loc(o);
        if (z)
            memcpy(cr[cr_n].at, z, 12);
        cr[cr_n].want = cr_share(2, pw2);
        cr_n++;
        nz++;
    }
    for (int i = 0; i < g_skn[SK_NPC]; i++)
    {
        uint8_t* o = g_sk[SK_NPC][i];
        if (!obj_alive(o) || actor_world(o) != cr_world)
            continue;
        int k = -1;
        for (int j = 0; j < cr_n && k < 0; j++)
        {
            if (cr[j].o == o)
                k = j;
            for (int c = 0; c < 4; c++)
                if (cr[j].copy[c] == o)
                    k = j;
        }
        if (k >= 0 || cr_n >= CR_MAX)
            continue;
        int placed = 0;
        if (!cr_fits(o, &placed) || (!placed && !lvl))
            continue;
        memset(&cr[cr_n], 0, sizeof cr[0]);
        cr[cr_n].o = o;
        cr[cr_n].placed = placed;
        cr[cr_n].seen = now;
        float* z = wa_loc(o);
        if (z)
            memcpy(cr[cr_n].at, z, 12);
        int b = cb_prop(o, "DefaultBehavior");
        cr[cr_n].beh = b ? o[b] : 0;
        cr[cr_n].path = de_member(o, "PathObject");
        cr[cr_n].want = cr_share(1, pct);
        cr_n++;
        nw++;
        pl += placed;
    }
}

static void cr_mirror(int i)
{
    uint8_t* o = cr[i].o;
    if (!obj_alive(o))
        return;
    float* z = wa_loc(o);
    if (!z)
        return;
    float d = sqrtf(powf(z[0] - cr[i].at[0], 2) + powf(z[1] - cr[i].at[1], 2) + powf(z[2] - cr[i].at[2], 2));
    memcpy(cr[i].at, z, 12);
    if (!cr[i].made || cr[i].kind == 2)
        return;
    int b = cb_prop(o, "DefaultBehavior");
    uint8_t* pa = de_member(o, "PathObject");
    int ch = (b && o[b] != cr[i].beh) || pa != cr[i].path;
    if (!ch && d < 900)
        return;
    if (b)
        cr[i].beh = o[b];
    cr[i].path = pa;
    for (int c = 0; c < 4; c++)
    {
        uint8_t* n = cr[i].copy[c];
        if (!n || !obj_alive(n) || tg_dead(n))
            continue;
        if (d >= 900)
        {
            float at[3];
            if (cr_spot(o, at))
                wa_put(n, at[0], at[1], at[2]);
        }
        if (ch)
        {
            cr_set(o, n, "DefaultBehavior", 1);
            cr_set(o, n, "PathObject", 8);
        }
    };
}

static void cr_list(void)
{
    int al = 0, ca = 0;
    for (int i = 0; i < cr_n; i++)
    {
        if (obj_alive(cr[i].o) && !tg_dead(cr[i].o))
            al++;
        for (int c = 0; c < 4; c++)
            if (cr[i].copy[c] && obj_alive(cr[i].copy[c]) && !tg_dead(cr[i].copy[c]))
                ca++;
    };
}

static void cr_tick(void)
{
    static DWORD t, f;
    DWORD now = GetTickCount();
    if (now - t < 250)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || !g_hosting || g_solo)
        return;
    uint8_t* w = actor_world(me);
    if (w != cr_world)
    {
        cr_world = w;
        cr_came = now;
        cr_n = 0;
        cr_acc = cr_acw = 0;
        cr_total = 0;
        f = now;
        return;
    }
    if (now - cr_came < 5000)
        return;
    if (now - f > 1000)
    {
        f = now;
        cr_find();
        for (int i = 0; i < cr_n; i++)
            cr_mirror(i);
        if (cr_total)
        {
            static DWORD lt;
            if (now - lt > 30000)
            {
                lt = now;
                cr_list();
            }
        }
    }
    if (cr_total >= CR_EXTRA)
        return;
    for (int i = 0; i < cr_n; i++)
    {
        if (cr[i].made >= cr[i].want || cr[i].tries > 5 || now - cr[i].seen < 1500)
            continue;
        uint8_t* o = cr[i].o;
        if (!obj_alive(o) || tg_dead(o))
        {
            cr[i].want = cr[i].made;
            continue;
        }
        cr[i].tries++;
        float at[3];
        if (!cr_spot(o, at))
        {
            continue;
        }
        uint8_t* n = cr_make(o, at);
        char c[80];
        if (n)
        {
            cr[i].copy[cr[i].made++] = n;
            cr[i].tries = 0;
            cr_total++;
        }
        static int said;
        if (said++ < 90)
            cb_name(*(uint8_t**)(o + 0x10), c);
        return;
    }
}
