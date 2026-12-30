// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define AB_ODDS 10
static int ab_odds = AB_ODDS;
#define AB_SUB "BP_Tower_03_Subtask_J_C"
#define AB_SUBP "/Game/Blueprints/Tasks/DLCTasks/TowerMissions/Mission_03/BP_Tower_03_Subtask_J.BP_Tower_03_Subtask_J_C"

typedef struct
{
    const char *task, *map, *must, *away;
    int done;
} AbJob;

static const AbJob ab_job[] = {
    {"BP_Task_Tower_01", "BourbonSt", "Tower1_9_", "Tower1_0_ Tower1_2_ Tower1_9_ Tower1_10_", 0},
    {"BP_Tower_02_Task", "BourbonSt", "02_Subtask_G_", "02_Subtask_A_ 02_Subtask_C_ 02_Subtask_G_ 02_Subtask_H_", 0},
    {"BP_Mission_2_Task", "FQ_Hotel", "2_Subtask_I_", "2_Subtask_A_ 2_Subtask_A1_ 2_Subtask_G_ 2_Subtask_I_", 0},
    {"BP_Mission_4_Task", "BY_School1", "4_Subtask_I_", "4_Subtask_A_", 1},
    {"BP_HisWillBeDone_Task", "FQ_Hotel", "v2_K_", "v2_A_ v2_H_ v2_K_ v2_N_", 0},
};

static struct
{
    uint8_t *w, *axe, *kill, *sold[12], *fire[6], *light, *snd, *loaded;
    int on, dice, job, open, rolled, bad, lit, n, music, saw, shown, left, made, wave, ns;
    float sk[4][4];
    DWORD came, ready, from, chosen, t, wt, st, tell, seen, lost, boom, stood;
    float bz[3], was[3], hp[8][3], hv[8][2];
    DWORD ht, hs[4];
    int hold, back;
} ab;

static int ab_force, ab_force_now, ab_was = -1, ab_esc, ab_done, ab_key;

static uint8_t* ab_sub(uint8_t* task)
{
    uint8_t** d;
    int n = tj_subs(task, &d);
    char a[90];
    for (int i = 0; i < n; i++)
        if (d[i] && obj_alive(d[i]) && !strcmp(cb_name(*(uint8_t**)(d[i] + 0x10), a), AB_SUB))
            return d[i];
    return NULL;
}

static void ab_words(uint8_t* s)
{
    static uint8_t* done[8];
    static int k;
    for (int i = 0; i < 8; i++)
        if (done[i] == s && ((uint8_t**)(s + 0x28))[1])
            return;
    uint8_t t[32] = {0};
    if (!gu_text("Escape", t))
        return;
    memcpy(s + 0x28, t, 0x18);
    done[k++ & 7] = s;
}

static uint8_t* ab_make(uint8_t* task)
{
    uint8_t* s = ab_sub(task);
    if (s)
        return s;
    char a[90];
    if (!strcmp(cb_name(*(uint8_t**)(task + 0x10), a), "BP_Tower_03_Task_C"))
        return NULL;
    int o = cb_prop(task, "Subtasks");
    uint8_t *c = de_load(AB_SUBP), *g = de_object("Default__GameplayStatics"), *f = g ? de_method(g, "SpawnObject") : NULL;
    if (!c || !f || !o)
        return NULL;
    uint8_t p[64] = {0};
    memcpy(p + ob_at(f, "ObjectClass"), &c, 8);
    memcpy(p + ob_at(f, "Outer"), &task, 8);
    o_PE(g, f, p);
    s = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!s || !obj_alive(s))
        return NULL;
    int n = *(int32_t*)(task + o + 8);
    if (n < 0 || n >= TJ_S)
        return NULL;
    uint8_t** v = (uint8_t**)ck_malloc((n + 1) * 8);
    if (!v)
        return NULL;
    if (n)
        memcpy(v, *(uint8_t***)(task + o), n * 8);
    v[n] = s;
    *(uint8_t***)(task + o) = v;
    *(int32_t*)(task + o + 8) = n + 1;
    *(int32_t*)(task + o + 12) = n + 1;
    ab_words(s);
    return s;
}

static void ab_journal(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    int n;
    uint8_t** a = (uint8_t**)tj_list(&n);
    char c[90];
    for (int i = 0; a && i < n; i++)
    {
        if (!a[i] || !obj_alive(a[i]) || !strcmp(cb_name(*(uint8_t**)(a[i] + 0x10), c), "BP_Tower_03_Task_C"))
            continue;
        uint8_t* s = ab_sub(a[i]);
        if (s)
            ab_words(s);
    }
}

static void ab_root(uint8_t* c)
{
    if (!c)
        return;
    int32_t ix = *(int32_t*)(c + 0xC);
    InterlockedOr((volatile LONG*)((*(uint8_t***)(g_base + 0x69D5090))[ix >> 16] + (size_t)(ix & 0xFFFF) * 0x18 + 8), 1 << 30);
}

static void ab_known(void)
{
    static const char* const p[5] = {"TowerMissions/Mission_01/BP_Task_Tower_01", "TowerMissions/Mission_02/BP_Tower_02_Task",
                                     "GerikMissions/Mission2-OffOnTheWrongFoot/BP_Mission_2_Task",
                                     "GerikMissions/Mission4-ThingsThatGoBoom/BP_Mission_4_Task",
                                     "GerikMissions/Mission5-HisWillBeDone/BP_HisWillBeDone_Task"};
    static int i, got;
    static uint8_t* c;
    if (i > 5)
        return;
    if (!c)
    {
        c = de_load(AB_SUBP);
        if (!c)
        {
            i = 9;
            return;
        }
        ab_root(c);
        return;
    }
    if (i == 5)
    {
        i = 9;
        return;
    }
    char s[260];
    const char* n = strrchr(p[i], '/') + 1;
    snprintf(s, 260, "/Game/Blueprints/Tasks/DLCTasks/%s.%s_C", p[i], n);
    i++;
    uint8_t* k = de_load(s);
    uint8_t* d = k ? tb_cdo(k) : NULL;
    int o = d ? cb_prop(d, "SubtaskBlueprints") : 0;
    if (!o)
    {
        return;
    }
    ab_root(k);
    int m = *(int32_t*)(d + o + 8);
    uint8_t** a = *(uint8_t***)(d + o);
    if (m < 1 || m > 38 || !a)
        return;
    for (int j = 0; j < m; j++)
        if (a[j] == c)
            return;
    uint8_t** b = (uint8_t**)ck_malloc((m + 1) * 8);
    if (!b)
        return;
    memcpy(b, a, m * 8);
    b[m] = c;
    *(uint8_t***)(d + o) = b;
    *(int32_t*)(d + o + 8) = *(int32_t*)(d + o + 12) = m + 1;
    got++;
}

static uint8_t* ab_task(const char* name)
{
    int n;
    uint8_t** a = (uint8_t**)tj_list(&n);
    char c[90];
    size_t l = strlen(name);
    for (int i = 0; a && i < n; i++)
        if (a[i] && obj_alive(a[i]) && !strncmp(cb_name(*(uint8_t**)(a[i] + 0x10), c), name, l))
            return a[i];
    return NULL;
}

static int ab_in(const char* list, const char* cls)
{
    char b[200];
    snprintf(b, 200, "%s", list);
    for (char* s = strtok(b, " "); s; s = strtok(NULL, " "))
        if (strstr(cls, s))
            return 1;
    return 0;
}

static int ab_ready(const AbJob* j, uint8_t* task)
{
    uint8_t** d;
    int n = tj_subs(task, &d), must = 0, busy = 0;
    char c[90];
    for (int i = 0; i < n; i++)
    {
        if (!d[i] || !obj_alive(d[i]))
            continue;
        int st = d[i][0x58];
        cb_name(*(uint8_t**)(d[i] + 0x10), c);
        if (!strcmp(c, AB_SUB))
            continue;
        if (strstr(c, j->must))
            must = j->done ? st == 2 : st > 0;
        if (st == 1 && !ab_in(j->away, c))
            busy++;
    }
    return must && !busy;
}

static void ab_state(int job, int st)
{
    uint8_t* k = ab_task(ab_job[job].task);
    uint8_t* s = k ? ab_make(k) : NULL;
    if (!s)
    {
        return;
    }
    uint8_t z[32] = {0};
    if (st == 1)
    {
        s[0x58] = 0;
        de_call(s, "Start", z);
    }
    if (st == 2 && s[0x58] != 2)
        tj_pc("CompleteSubtask", *(uint8_t**)(k + 0x10), *(uint8_t**)(s + 0x10), 0);
}

static int ab_people(uint8_t** l)
{
    uint8_t* me = gu_pawn();
    int k = me ? cb_players(me, l) : 0;
    if (k < 1 && me)
    {
        l[0] = me;
        k = 1;
    }
    return k;
}

static float ab_near(const float* z, uint8_t** who)
{
    uint8_t* l[8];
    int k = ab_people(l);
    float b = 1e9f;
    for (int i = 0; i < k; i++)
    {
        float* c = wa_loc(l[i]);
        if (!c || tg_dead(l[i]))
            continue;
        float d = hn_gap(c, z);
        if (d < b)
        {
            b = d;
            if (who)
                *who = l[i];
        }
    }
    return b;
}

static int ab_clear(const float* a, const float* b)
{
    float h[3], n[3];
    uint8_t* c;
    if (!tb_ray(actor_world(gu_pawn()), a, b, h, n, &c))
        return 1;
    return hn_gap(h, b) < 170;
}

static int ab_seen(const float* z, float tall)
{
    uint8_t* l[8];
    int k = ab_people(l);
    uint8_t* me = gu_pawn();
    for (int i = 0; i < k; i++)
    {
        float* c = wa_loc(l[i]);
        if (!c)
            continue;
        float e[3] = {c[0], c[1], c[2] + 70}, d = hn_gap(e, z);
        if (d > 14000)
            continue;
        float to[3] = {z[0] - e[0], z[1] - e[1], 0}, m = hypotf(to[0], to[1]), yaw = 0;
        uint8_t* cm = l[i] == me ? de_member(gu_pc(), "PlayerCameraManager") : NULL;
        uint8_t r[32] = {0};
        if (cm)
        {
            float q[8] = {0};
            de_call(cm, "GetCameraLocation", q);
            if (q[0] || q[1])
                memcpy(e, q, 12);
            de_call(cm, "GetCameraRotation", r);
        }
        else
            de_call(l[i], "GetBaseAimRotation", r);
        yaw = ((float*)r)[1] * .0174533f;
        float dot = m > 1 ? (to[0] * cosf(yaw) + to[1] * sinf(yaw)) / m : 1;
        if (dot < (cm ? .1f : -.35f))
            continue;
        float a[3] = {z[0], z[1], z[2] + 60}, b[3] = {z[0], z[1], z[2] + tall};
        if (ab_clear(e, a) || ab_clear(e, b))
            return 1;
    }
    return 0;
}

static int ab_open_sky(const float* z)
{
    float a[3] = {z[0], z[1], z[2] + 60}, b[3] = {z[0], z[1], z[2] + 6000}, h[3], n[3];
    uint8_t* c;
    return !tb_ray(actor_world(gu_pawn()), a, b, h, n, &c);
}

static int ab_path(const float* z)
{
    static uint8_t *ns, *f;
    if (!ns || !obj_alive(ns))
    {
        ns = de_object("Default__NavigationSystemV1");
        f = ns ? de_method(ns, "FindPathToLocationSynchronously") : NULL;
    }
    uint8_t *who = NULL, *me = gu_pawn();
    ab_near(z, &who);
    float* w = who ? wa_loc(who) : NULL;
    if (!f || !w || !me)
        return 1;
    float a[3] = {z[0], z[1], z[2] - 60}, b[3] = {w[0], w[1], w[2] - 80};
    uint8_t p[128] = {0};
    memcpy(p + ob_at(f, "WorldContextObject"), &me, 8);
    memcpy(p + ob_at(f, "PathStart"), a, 12);
    memcpy(p + ob_at(f, "PathEnd"), b, 12);
    o_PE(ns, f, p);
    uint8_t* r = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!r || !obj_alive(r) || fo_flag(r, "IsValid") != 1)
        return 0;
    return fo_flag(r, "IsPartial") == 1 ? 0 : 1;
}

static int ab_spot(float* out, float min, float max, int outside)
{
    uint8_t* base = de_object("SDIActorSpawner");
    uint8_t* me = gu_pawn();
    if (!base || !me)
        return 0;
    static float v[400][3];
    int n = 0, i = 0;
    uint8_t *o, *w = actor_world(me);
    char a[80];
    while ((o = gx_next(&i, CX("SDIActorSpawner", 1))) && n < 400)
    {
        if (!obj_live(o) || !sc_isspot(o, base) || actor_world(o) != w)
            continue;
        uint8_t** tg;
        int nt = sc_arr(o, "SpawnTags", &tg), ai = 0;
        for (int j = 0; j < nt && j < 6; j++)
            if (!strncmp(cb_name((uint8_t*)tg + j * 8 - 0x18, a), "AI", 2))
                ai = 1;
        float* z = ai ? wa_loc(o) : NULL;
        if (!z)
            continue;
        float d = ab_near(z, NULL);
        if (d < min || d > max)
            continue;
        memcpy(v[n++], z, 12);
    }
    for (int k = 0; k < 16 && n; k++)
    {
        int j = rand() % n;
        float* z = v[j];
        if ((outside && !ab_open_sky(z)) || ab_seen(z, 150) || (max < 13000 && k < 10 && !ab_path(z)))
        {
            memcpy(v[j], v[--n], 12);
            continue;
        }
        memcpy(out, z, 12);
        return 1;
    }
    return 0;
}

static void ab_hunt(uint8_t* o, uint8_t* who, uint8_t** keep)
{
    uint8_t* c = de_member(o, "Controller");
    if (!c || !obj_alive(c) || !who)
        return;
    uint8_t* k = keep && *keep && obj_alive(*keep) ? *keep : NULL;
    int at = 0;
    if (k)
    {
        at = cb_prop(k, "KillTarget");
        if (at && *(uint8_t**)(k + at) == who)
            return;
    }
    uint8_t *cl = de_load("/Game/Blueprints/Characters/AI/AIAssignments/BP_KillAssignment.BP_KillAssignment_C"),
            *g = de_object("Default__GameplayStatics"), *f = de_method(g, "SpawnObject"), *sa = de_method(c, "SetAssignment");
    if (!cl || !f || !sa)
    {
        return;
    }
    uint8_t p[64] = {0};
    memcpy(p + ob_at(f, "ObjectClass"), &cl, 8);
    memcpy(p + ob_at(f, "Outer"), &o, 8);
    o_PE(g, f, p);
    k = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!k)
        return;
    at = cb_prop(k, "KillTarget");
    if (at)
        *(uint8_t**)(k + at) = who;
    uint8_t q[64] = {0};
    memcpy(q + 8, &k, 8);
    o_PE(c, sa, q);
    if (keep)
        *keep = k;
}

static void ab_go(uint8_t* o, uint8_t* who, float stop)
{
    uint8_t *c = de_member(o, "Controller"),
            *cl = de_load("/Game/Blueprints/Characters/AI/AIAssignments/BP_GotoAssignment.BP_GotoAssignment_C"),
            *g = de_object("Default__GameplayStatics"), *f = de_method(g, "SpawnObject"),
            *sa = c && obj_alive(c) ? de_method(c, "SetAssignment") : NULL;
    if (!who || !cl || !f || !sa)
        return;
    uint8_t p[64] = {0};
    memcpy(p + ob_at(f, "ObjectClass"), &cl, 8);
    memcpy(p + ob_at(f, "Outer"), &o, 8);
    o_PE(g, f, p);
    uint8_t* k = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!k)
        return;
    static int a, r;
    if (!a)
    {
        a = cb_prop(k, "DestinationActor");
        r = cb_prop(k, "SuccessRadius");
    }
    if (a)
        *(uint8_t**)(k + a) = who;
    if (r)
        *(float*)(k + r) = stop;
    uint8_t q[64] = {0};
    memcpy(q + 8, &k, 8);
    o_PE(c, sa, q);
}

static uint8_t* ab_reach(uint8_t* who)
{
    static uint8_t *ns, *f, *spot;
    uint8_t* me = gu_pawn();
    float* w = who ? wa_loc(who) : NULL;
    if (!ns || !obj_alive(ns))
    {
        ns = de_object("Default__NavigationSystemV1");
        f = ns ? de_method(ns, "K2_ProjectPointToNavigation") : NULL;
    }
    if (!f || !w || !me)
        return who;
    static const float ex[3] = {900, 900, 450};
    uint8_t p[160] = {0};
    memcpy(p + ob_at(f, "WorldContextObject"), &me, 8);
    memcpy(p + ob_at(f, "Point"), w, 12);
    memcpy(p + ob_at(f, "QueryExtent"), ex, 12);
    o_PE(ns, f, p);
    if (!p[ob_at(f, "ReturnValue")])
        return who;
    float z[3];
    memcpy(z, p + ob_at(f, "ProjectedLocation"), 12);
    if (hypotf(z[0] - w[0], z[1] - w[1]) < 90)
        return who;
    z[2] += 90;
    if (!spot || !obj_alive(spot) || actor_world(spot) != actor_world(me))
    {
        float t[9] = {z[0], z[1], z[2], 0, 0, 0, 1, 1, 1};
        uint8_t* c = de_object("TargetPoint");
        spot = c ? tr_spawn(c, t, 0) : NULL;
        uint8_t* rc = spot ? de_member(spot, "RootComponent") : NULL;
        if (rc)
        {
            uint8_t q[16] = {2};
            de_call(rc, "SetMobility", q);
        }
    }
    if (!spot)
        return who;
    wa_put(spot, z[0], z[1], z[2]);
    return spot;
}

static void ab_push(DWORD now)
{
    static DWORD t;
    static int j;
    if (now - t < 600)
        return;
    t = now;
    j = (j + 1) % 13;
    uint8_t* o = j == 12 ? ab.axe : ab.sold[j];
    if (!o || !obj_alive(o) || tg_dead(o))
        return;
    if (j < 12 && wa_bit(o, "bAlwaysSignificant") != 1)
        return;
    float *z = wa_loc(o), v[8] = {0};
    uint8_t* who = NULL;
    float d = z ? ab_near(z, &who) : 0, stop = j == 12 ? 600 : 1300;
    if (!who || d < stop + 300)
        return;
    de_call(o, "GetVelocity", v);
    if (hypotf(v[0], v[1]) > 30)
        return;
    uint8_t* to = ab_reach(who);
    ab_go(o, to, to == who ? stop : j == 12 ? 250 : 600);
}

static uint8_t* ab_born(uint8_t* cls, const float* z)
{
    float t[9] = {z[0], z[1], z[2] + 25, 0, (float)(rand() % 360), 0, 1, 1, 1};
    uint8_t* o = tr_spawn(cls, t, 0);
    if (o && !de_member(o, "Controller"))
    {
        uint8_t q[16] = {0};
        de_call(o, "SpawnDefaultController", q);
    }
    return o;
}

static void ab_axeman(void)
{
    float z[3];
    uint8_t* c = de_load("/Game/Blueprints/Characters/BP_TWD_Axeman.BP_TWD_Axeman_C");
    if (!c || (!ab_spot(z, 3500, 12000, 1) && !ab_spot(z, 2500, 60000, 1)))
    {
        return;
    }
    ab.axe = ab_born(c, z);
    ab.kill = NULL;
    if (!ab.axe)
        return;
    uint8_t* m = pe_mind(ab.axe);
    int h = m ? cb_prop(m, "bHostileToPlayer") : 0;
    if (h)
        lm_flag(m, "bHostileToPlayer", 1);
    lm_flag(ab.axe, "bCanThrowGrenade", 1);
    uint8_t q[16] = {1};
    de_call(ab.axe, "SetDefaultBarksAllowed", q);
    memset(q, 0, 16);
    de_call(ab.axe, "EnableNarrativeBarks", q);
    ab.lost = GetTickCount();
}

static void ab_wake(uint8_t* o)
{
    lm_flag(o, "bAlwaysSignificant", 1);
}

static int ab_move(void)
{
    int s = -1;
    float b = 5500, z[3];
    for (int i = 0; i < 12; i++)
    {
        uint8_t* o = ab.sold[i];
        if (!o || !obj_alive(o) || tg_dead(o))
            continue;
        float* c = wa_loc(o);
        float d = c ? ab_near(c, NULL) : 0;
        if (d > b && d < 1e8f && !ab_seen(c, 150))
        {
            b = d;
            s = i;
        }
    }
    if (s < 0 || !ab_spot(z, 2200, 4800, 0))
        return 0;
    uint8_t *o = ab.sold[s], *who = NULL;
    if (!wa_put(o, z[0], z[1], z[2] + 25))
        return 0;
    ab_wake(o);
    if (rand() % 3 == 0 && ab.axe && obj_alive(ab.axe))
        who = ab.axe;
    else
        ab_near(z, &who);
    ab_hunt(o, who, NULL);
    return 1;
}

static void ab_soldier(void)
{
    float z[3];
    int first = ab.wave <= 1;
    if (!(first ? ab_spot(z, 2200, 1e8f, 0) : ab_spot(z, 2200, 4800, 0)) && !ab_spot(z, 1500, 9000, 0))
        return;
    int s = -1;
    for (int i = 0; i < 12; i++)
        if (!ab.sold[i])
            s = i;
    if (s < 0)
        return;
    int elite = ab.made % 5 == 4;
    uint8_t* c = de_load(elite ? "/Game/Blueprints/Characters/BP_TWD_Enemy_Elite.BP_TWD_Enemy_Elite_C"
                               : "/Game/Blueprints/Characters/BP_TWD_EnemySurvivor.BP_TWD_EnemySurvivor_C");
    uint8_t* o = c ? ab_born(c, z) : NULL;
    if (!o || !obj_alive(o))
        return;
    if (!elite)
    {
        uint8_t* a = de_load("/Game/Blueprints/Characters/Archetypes/BP_Archetype_Tower_Soldier.BP_Archetype_Tower_Soldier_C");
        uint8_t p[16] = {0};
        memcpy(p, &a, 8);
        if (a)
            de_call(o, "SetArchetype", p);
    }
    uint8_t* m = pe_mind(o);
    uint8_t* f = m && ab.axe && obj_alive(ab.axe) ? de_method(m, "SetPersonalReactionOverride") : NULL;
    if (f)
    {
        uint8_t p[64] = {0};
        memcpy(p, &ab.axe, 8);
        o_PE(m, f, p);
    }
    uint8_t* who = NULL;
    if (ab.made & 1 && ab.axe && obj_alive(ab.axe))
        who = ab.axe;
    else
        ab_near(z, &who);
    ab_hunt(o, who, NULL);
    if (!first)
        ab_wake(o);
    ab.sold[s] = o;
    ab.made++;
    char n[80];
    if (who == ab.axe ? "the Axeman" : who)
        cb_name(who, n);
}

static const char* const ab_off[6] = {"Fire_Licks_Top003", "Light", "Smk_Loop_Core002", "Smoke002", "Ember_Burst", "Ambient_Ember"};
static int ab_look = 0x1F;

static void ab_thin(uint8_t* c, int mask)
{
    uint8_t* f = de_method(c, "SetEmitterEnable");
    if (!f)
        return;
    for (int i = 0; i < 6; i++)
    {
        if (!(mask >> i & 1))
            continue;
        uint8_t p[32] = {0};
        uint64_t n = gu_name(ab_off[i]);
        memcpy(p + ob_at(f, "EmitterName"), &n, 8);
        p[ob_at(f, "bNewEnableState")] = 0;
        o_PE(c, f, p);
    }
}

static uint8_t* ab_flames(const float* at, float yaw, float w)
{
    uint8_t *s = de_load_asset("/Game/BHM/VFX/Particle_Systems/Fire/NS_VFX_FireDumpsterMaster.NS_VFX_FireDumpsterMaster"),
            *l = de_object("Default__NiagaraFunctionLibrary"), *f = l ? de_method(l, "SpawnSystemAtLocation") : NULL;
    uint8_t* me = gu_pawn();
    if (!s || !f || !me)
    {
        return NULL;
    }
    _Alignas(16) uint8_t p[256] = {0};
    float r[3] = {0, yaw, 0}, k[3] = {w, w, w};
    memcpy(p + ob_at(f, "WorldContextObject"), &me, 8);
    memcpy(p + ob_at(f, "SystemTemplate"), &s, 8);
    memcpy(p + ob_at(f, "Location"), at, 12);
    memcpy(p + ob_at(f, "Rotation"), r, 12);
    memcpy(p + ob_at(f, "Scale"), k, 12);
    p[ob_at(f, "bAutoDestroy")] = 1;
    o_PE(l, f, p);
    uint8_t* c = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!c)
        return NULL;
    lm_bit(c, "SetCastShadow", 0);
    uint8_t q[16] = {1};
    de_call(c, "Activate", q);
    ab_thin(c, ab_look);
    return c;
}

static void ab_burn(const float* z, float yaw)
{
    if (ab.lit)
        return;
    float c = cosf(yaw * .0174533f), s = sinf(yaw * .0174533f);
    int got = 0;
    for (int i = 0; i < 2; i++)
    {
        float d = i ? 95 : -95, at[3] = {z[0] + c * d, z[1] + s * d, z[2] + 28};
        ab.fire[i] = ab_flames(at, yaw, 1);
        got += ab.fire[i] != NULL;
    }
    uint8_t* lc = de_object("PointLight");
    float t[9] = {z[0], z[1], z[2] + 170, 0, 0, 0, 1, 1, 1};
    uint8_t* l = lc ? tr_spawn(lc, t, 1) : NULL;
    uint8_t* k = l ? de_member(l, "PointLightComponent") : NULL;
    if (k)
    {
        lm_bit(k, "SetMobility", 2);
        lm_bit(k, "SetCastShadows", 0);
        lm_flag(k, "bUseInverseSquaredFalloff", 0);
        lm_num(k, "SetLightFalloffExponent", 4);
        lm_num(k, "SetAttenuationRadius", 750);
        lm_num(k, "SetIntensity", 5);
        float q[4] = {1, .36f, .08f, 1};
        uint8_t p[32] = {0};
        memcpy(p, q, 16);
        p[16] = 1;
        de_call(k, "SetLightColor", p);
    }
    ab.light = l;
    uint8_t *ev = de_load_asset(
                "/Game/WwiseAudio/Events/Ambience/General/PointSource/AKe_Play_Env_Gen_Fire_Medium.AKe_Play_Env_Gen_Fire_Medium"),
            *ak = de_object("Default__AkGameplayStatics"), *a = ak ? de_method(ak, "SpawnAkComponentAtLocation") : NULL;
    if (ev && a)
    {
        uint8_t* me = gu_pawn();
        _Alignas(16) uint8_t p[256] = {0};
        memcpy(p + ob_at(a, "WorldContextObject"), &me, 8);
        memcpy(p + ob_at(a, "AkEvent"), &ev, 8);
        memcpy(p + ob_at(a, "Location"), z, 12);
        p[ob_at(a, "AutoPost")] = 1;
        o_PE(ak, a, p);
        ab.snd = *(uint8_t**)(p + ob_at(a, "ReturnValue"));
    }
    ab.lit = 1;
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("BP_Map_C|BP_Map_UI_C", 0))))
    {
        if (!obj_alive(o) || actor_world(o) != actor_world(gu_pawn()) || !cb_is(o, "Actor"))
            continue;
        float* q = wa_loc(o);
        if (!q || hn_gap(q, z) > 700)
            continue;
        lm_bit(o, "SetActorHiddenInGame", 1);
        lm_bit(o, "SetActorEnableCollision", 0);
    }
}

static void ab_calm(DWORD now)
{
    static DWORD t;
    if (now - t < 400)
        return;
    t = now;
    for (int i = 0; i < 2; i++)
        if (ab.fire[i] && obj_alive(ab.fire[i]))
            ab_thin(ab.fire[i], ab_look);
}

static int ab_here(const float* z)
{
    return ab.on && ab.bad >= 0 && hn_gap(ab.sk[ab.bad], z) < 900;
}

static int ab_refuse(void)
{
    if (!ab.on || ab.bad < 0)
        return 0;
    uint8_t* l[8];
    int k = ab_people(l);
    for (int i = 0; i < k; i++)
    {
        float* z = wa_loc(l[i]);
        if (z && !tg_dead(l[i]) && hn_gap(ab.sk[ab.bad], z) < 650)
            return 1;
    }
    return 0;
}

static void ab_tell(int k)
{
    char m[160];
    if (!g_hosting)
        return;
    float* z = ab.sk[ab.bad < 0 ? 0 : ab.bad];
    snprintf(m, 160, "V|a|%d|%.0f|%.0f|%.0f|%.0f|%d|%d", k, z[0], z[1], z[2], z[3], ab.lit, ab.music);
    tk_post(m);
}

static void ab_song(int on)
{
    uint8_t* pc = gu_pc();
    uint8_t* e = de_load_asset(on ? "/Game/WwiseAudio/Events/Music/CH2/AKe_Play_Mus_Chase.AKe_Play_Mus_Chase"
                                  : "/Game/WwiseAudio/Events/Music/CH2/AKe_Stop_Mus_Chase.AKe_Stop_Mus_Chase");
    uint8_t p[256] = {0};
    if (!pc || !e)
        return;
    *(uint8_t**)p = e;
    de_call(pc, "PostUIAkEvent", p);
}

static void ab_hear(char** f, int n)
{
    if (!g_client || n < 9)
        return;
    int k = atoi(f[2]);
    if (!k)
    {
        if (ab.music)
            ab_song(0);
        ab.on = ab.music = 0;
        return;
    }
    ab.on = 1;
    ab.tell = GetTickCount();
    ab.bad = k > 1 ? 0 : -1;
    for (int i = 0; i < 4; i++)
        ab.sk[0][i] = (float)atof(f[3 + i]);
    int mu = atoi(f[8]);
    if (mu != ab.music)
    {
        ab.music = mu;
        ab_song(mu);
    }
    if (k > 1 && atoi(f[7]) && !ab.lit && gu_pawn())
        ab_burn(ab.sk[0], ab.sk[0][3]);
}

static void ab_boom(const float* z)
{
    memcpy(ab.bz, z, 12);
    ab.boom = GetTickCount() | 1;
}

static void ab_blast(DWORD now)
{
    if (!ab.boom || now - ab.boom < 200)
        return;
    ab.boom = 0;
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("BP_TWD_Axeman_C", 0))))
    {
        if (!obj_alive(o) || actor_world(o) != actor_world(gu_pawn()) || wa_bit(o, "bPsuedoDead") == 1)
            continue;
        float* z = wa_loc(o);
        int st = cb_prop(o, "CurStunLevel");
        if (!z || !st || hn_gap(z, ab.bz) > 550 || *(int32_t*)(o + st))
            continue;
        uint8_t p[16] = {0};
        int r = de_call(o, "AxemanMediumStun", p);
    }
}

static void ab_left(void)
{
    if (!ab.on || g_client)
        return;
    ab_state(ab.job, 2);
    ab_esc |= 1 << ab.job;
    ab_was = -1;
    ab.left = 1;
    ab.on = 0;
    ab_tell(0);
    plog("Escaped the ambush");
}

static int ab_skiffs(void)
{
    uint8_t* b[8];
    uint8_t* me = gu_pawn();
    int n = sk_find(actor_world(me), wa_loc(me), b, 8);
    ab.ns = 0;
    for (int i = 0; i < n && ab.ns < 4; i++)
    {
        HiTf t;
        if (!hi_tf(b[i], "K2_GetComponentToWorld", &t))
            continue;
        int same = 0;
        for (int j = 0; j < ab.ns; j++)
            if (hn_gap(ab.sk[j], t.p) < 1500)
                same = 1;
        if (same)
            continue;
        float r[3];
        hi_euler(t.q, r);
        memcpy(ab.sk[ab.ns], t.p, 12);
        ab.sk[ab.ns++][3] = r[1];
    }
    return ab.ns;
}

static int ab_watched(float max)
{
    for (int i = 0; i < ab.ns; i++)
    {
        float d = ab_near(ab.sk[i], NULL);
        if (d < 1500 || (d < max && ab_seen(ab.sk[i], 230)))
            return 1;
    }
    return 0;
}

static void ab_light(int i, const char* why)
{
    ab.bad = i;
    ab.chosen = GetTickCount();
    ab_burn(ab.sk[i], ab.sk[i][3]);
    ab_tell(2);
}

static void ab_head(DWORD now)
{
    if (ab.lit || now - ab.ht < 250)
        return;
    float dt = ab.ht ? (now - ab.ht) * .001f : 0;
    ab.ht = now;
    uint8_t* l[8];
    int k = ab_people(l);
    for (int j = 0; j < k && j < 8; j++)
    {
        float* c = wa_loc(l[j]);
        if (!c)
            continue;
        float x = dt > 0 ? (c[0] - ab.hp[j][0]) / dt : 0, y = dt > 0 ? (c[1] - ab.hp[j][1]) / dt : 0;
        if (hypotf(x, y) > 1500)
            x = y = 0;
        ab.hv[j][0] += (x - ab.hv[j][0]) * .4f;
        ab.hv[j][1] += (y - ab.hv[j][1]) * .4f;
        memcpy(ab.hp[j], c, 12);
    }
    if (ab.back)
    {
        int b = 0;
        for (int i = 1; i < ab.ns; i++)
            if (ab_near(ab.sk[i], NULL) < ab_near(ab.sk[b], NULL))
                b = i;
        ab.back = 0;
        if (ab_near(ab.sk[b], NULL) < 2500)
        {
            ab_light(b, "they came back to it");
            return;
        }
    }
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < ab.ns; i++)
    {
        float* z = ab.sk[i];
        int head = 0;
        for (int j = 0; j < k; j++)
        {
            float *c = wa_loc(l[j]), v[2] = {ab.hv[j][0], ab.hv[j][1]};
            if (!c || tg_dead(l[j]))
                continue;
            float d = hn_gap(c, z), sp = hypotf(v[0], v[1]), to[2] = {z[0] - c[0], z[1] - c[1]}, m = hypotf(to[0], to[1]);
            if (d > 14000 || sp < 60 || m < 1 || (v[0] * to[0] + v[1] * to[1]) / (sp * m) < .5f)
                continue;
            float e[3] = {c[0] + v[0] * 2.5f, c[1] + v[1] * 2.5f, c[2] + 70}, a[3] = {z[0], z[1], z[2] + 60},
                  b[3] = {z[0], z[1], z[2] + 230};
            if (d < 6000 || ab_clear(e, a) || ab_clear(e, b))
                head = 1;
        }
        float d = ab_near(z, NULL);
        if (!head)
        {
            ab.hs[i] = 0;
        }
        else if (!ab.hs[i])
            ab.hs[i] = now;
        if (head && now - ab.hs[i] >= 750 && d > 1200 && d < bd && !ab_seen(z, 230))
        {
            best = i;
            bd = d;
        }
        if (ab.bad < 0 && d < 1200)
        {
            ab.bad = i;
            ab_tell(2);
        }
    }
    if (ab.bad >= 0)
    {
        if (!ab_seen(ab.sk[ab.bad], 230))
            ab_light(ab.bad, "nobody looks at it now");
        return;
    }
    if (best >= 0)
        ab_light(best, "they walk to it and cannot see it");
}

static void ab_start(DWORD now)
{
    if (ab_skiffs() < 2)
    {
        return;
    }
    if (!ab.back && !ab_force_now && ab_watched(9000))
    {
        ab.hold = 1;
        return;
    }
    ab.hold = 0;
    memset(ab.hs, 0, sizeof ab.hs);
    ab.on = 1;
    ab_was = ab.job;
    ab_done |= 1 << ab.job;
    ab.bad = -1;
    ab.from = now;
    ab.wt = now;
    ab_state(ab.job, 1);
    plog("The Axeman and the Tower are here");
    ab_tell(1);
}

static void ab_run(DWORD now)
{
    uint8_t* l[8];
    int k = ab_people(l);
    if (now - ab.from > 9000 && (!ab.axe || !obj_alive(ab.axe)))
    {
        static DWORD at;
        if (now - at > 2500)
        {
            at = now;
            ab_axeman();
        }
    }
    if (ab.axe && obj_alive(ab.axe))
    {
        float* z = wa_loc(ab.axe);
        uint8_t* who = NULL;
        float d = ab_near(z, &who);
        if (now - ab.seen > 2500)
        {
            ab.seen = now;
            if (who)
                ab_hunt(ab.axe, who, &ab.kill);
        }
        if (hn_gap(z, ab.was) > 250 || d < 1200)
        {
            memcpy(ab.was, z, 12);
            ab.stood = now;
        }
        if (d < 7000 || ab_seen(z, 150))
            ab.lost = now;
        if ((now - ab.lost > 45000 || now - ab.stood > 8000) && !ab_seen(z, 150))
        {
            ab.stood = now;
            float q[3];
            if (ab_spot(q, 3000, 7000, 1))
            {
                int r = wa_put(ab.axe, q[0], q[1], q[2] + 25);
            }
            ab.lost = now;
        }
        int mu = wa_bit(ab.axe, "bPlayingAggroMusic") == 1;
        if (mu != ab.music)
        {
            ab.music = mu;
            ab_tell(ab.bad >= 0 ? 2 : 1);
        }
    }
    ab_push(now);
    int alive = 0, room = 5 + k;
    if (room > 10)
        room = 10;
    for (int i = 0; i < 12; i++)
        if (ab.sold[i])
        {
            if (!obj_alive(ab.sold[i]) || tg_dead(ab.sold[i]))
                ab.sold[i] = NULL;
            else
                alive++;
        }
    if (!ab.n && ((!ab.wave && now - ab.from > 5000) || (ab.wave && now - ab.wt > 25000 && (alive <= 1 || now - ab.wt > 55000))))
    {
        ab.wave++;
        ab.n = 3 + (k > 4 ? 4 : k);
        if (ab.wave == 1)
            ab.n = room;
        ab.wt = now;
    }
    if (ab.n && now - ab.st > 900)
    {
        ab.st = now;
        if (ab.wave < 2 || !ab_move())
        {
            if (alive < room && ab.made < 60)
                ab_soldier();
        }
        ab.n--;
    }
    if (now - ab.from > 1000 || ab.back)
        ab_head(now);
    if (now - ab.tell > 2500)
    {
        ab.tell = now;
        ab_tell(ab.bad >= 0 ? 2 : 1);
    }
}

static int ab_last(uint8_t* task, uint8_t** line)
{
    uint8_t** d;
    int n = tj_subs(task, &d), other = 0;
    char c[90];
    *line = NULL;
    for (int i = 0; i < n; i++)
    {
        if (!d[i] || !obj_alive(d[i]) || d[i][0x58] != 1)
            continue;
        cb_name(*(uint8_t**)(d[i] + 0x10), c);
        if (strstr(c, "4_Subtask_I_"))
            *line = d[i];
        else if (strcmp(c, AB_SUB))
            other++;
    }
    return *line && !other;
}

static fnExec o_Done;

static void h_Done(void* ctx, void* stack, void* res)
{
    uint8_t *me = GetCurrentThreadId() == g_main_tid && !g_client && !g_trial && cb_names ? gu_pawn() : NULL, *line = NULL, *esc = NULL;
    char m[90];
    if (me && strstr(cb_name(actor_world(me), m), "BY_School1") && !ab.on && !ab.left)
    {
        uint8_t* k = ab_task("BP_Mission_4_Task");
        if (k && ab_last(k, &line))
        {
            if (!ab.dice)
            {
                ab.dice = 1 + (!(ab_done >> 3 & 1) && rand() % 100 < ab_odds);
                ab_done |= 8;
            }
            if (ab.dice == 2 && (esc = ab_make(k)) != NULL)
                esc[0x58] = 1;
        }
    }
    o_Done(ctx, stack, res);
    if (esc && line && obj_alive(esc) && obj_alive(line) && line[0x58] < 2)
        esc[0x58] = 0;
}

static void ab_link(void)
{
    static uint8_t* f;
    static DWORD t;
    DWORD now = GetTickCount();
    if (f || now - t < 1500)
        return;
    t = now;
    f = de_find("CompleteSubtask", "TWDPlayerController");
    if (f && *(fnExec*)(f + 0xD8) != h_Done)
    {
        o_Done = *(fnExec*)(f + 0xD8);
        *(fnExec*)(f + 0xD8) = h_Done;
    }
}

static void ab_tick(void)
{
    uint8_t* me = gu_pawn();
    DWORD now = GetTickCount();
    if (!cb_names || !me || g_trial)
        return;
    uint8_t* w = actor_world(me);
    if (ab.w != w)
    {
        int f = ab_force;
        if (ab.music && g_client)
            ab_song(0);
        memset(&ab, 0, sizeof ab);
        ab.w = w;
        ab.came = now;
        ab.bad = -1;
        ab.job = -1;
        ab_force = f;
        {
            char mn[90];
            int key = sc_slot() * 4 + g_hosting * 2 + g_solo + 1;
            if (key != ab_key || strstr(cb_name(w, mn), "FrontEnd"))
            {
                ab_key = key;
                ab_was = -1;
                ab_esc = ab_done = 0;
            }
        }
        return;
    }
    ab_link();
    ab_journal();
    ab_calm(now);
    if (!g_client)
        ab_blast(now);
    if (ab.on && ab.bad >= 0)
    {
        float* z = ab.sk[ab.bad];
        float at[3] = {z[0], z[1], z[2] + 235};
        bs_run(5, me, at, "Escape another way. You've been sabotaged.", 1, bd_far(z) < 750);
    }
    else if (bs[5].on)
        bs_run(5, me, ab.bz, "", 1, 0);
    if (g_client)
        return;
    if (ab.on)
    {
        ab_run(now);
        return;
    }
    if (ab.hold)
    {
        if (now - ab.t < 400)
            return;
        ab.t = now;
        ab_start(now);
        return;
    }
    if (ab.left || now - ab.t < 700)
        return;
    ab.t = now;
    if (now - ab.came < (ab.rolled ? 4000 : 1500))
        return;
    char m[90];
    cb_name(w, m);
    uint8_t* t7 = ab_task("BP_Mission_7_Task");
    if (t7 && !ab_force)
    {
        uint8_t** d;
        int n = tj_subs(t7, &d);
        if (n && d[n - 1] && d[n - 1][0x58] == 2)
            return;
    }
    if (ab_esc)
        for (int i = 0; i < 5; i++)
            if (ab_esc >> i & 1)
            {
                uint8_t* k = ab_task(ab_job[i].task);
                if (!k || ab_sub(k))
                    continue;
                uint8_t* s = ab_make(k);
                if (s)
                {
                    s[0x58] = 2;
                }
            }
    for (int i = 0; i < (int)(sizeof ab_job / sizeof *ab_job); i++)
    {
        if (!strstr(m, ab_job[i].map))
            continue;
        uint8_t* k = ab_task(ab_job[i].task);
        if (!k)
            continue;
        uint8_t* s = ab_sub(k);
        int st = s ? s[0x58] : 0;
        if (st == 2)
            continue;
        if (ab_force == 1)
        {
            ab_force = 0;
            ab.job = i;
            ab_start(now);
            return;
        }
        if (st == 1 || (!s && ab_was == i))
        {
            ab.job = i;
            if (!ab.rolled)
            {
                ab.rolled = 1;
                ab.back = 1;
                ab_start(now);
            }
            return;
        }
        int r = ab_ready(&ab_job[i], k);
        if (ab_job[i].done)
        {
            if (!ab.loaded && k)
                ab.loaded = de_load("/Game/Blueprints/Characters/BP_TWD_Axeman.BP_TWD_Axeman_C");
            continue;
        }
        if (!r)
        {
            ab.open |= 1 << i;
            ab.ready = 0;
            if (!ab.loaded)
            {
                ab.loaded = de_load("/Game/Blueprints/Characters/BP_TWD_Axeman.BP_TWD_Axeman_C");
            }
            continue;
        }
        if (!(ab.open >> i & 1) || ab.rolled || (ab_done >> i & 1))
            continue;
        if (!ab.ready)
        {
            ab.ready = now;
            continue;
        }
        if (now - ab.ready < 8000)
            continue;
        ab.rolled = 1;
        ab_done |= 1 << i;
        ab.job = i;
        int roll = rand() % 100;
        if (roll < ab_odds)
            ab_start(now);
        return;
    }
}
