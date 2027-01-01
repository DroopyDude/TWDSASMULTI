// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t* gx_next(int* i, CxF* f)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int k = cx_at(f, *i); k < nn; k = cx_at(f, k + 1))
    {
        uint8_t* q = ch[k >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(k & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !f)
            continue;
        int id = k < CX_SLOTS ? cx_id[k] : 0;
        if ((!id || f->m[id] != 1) && !cx_fits(f, o))
            continue;
        *i = k + 1;
        return o;
    }
    *i = nn;
    return NULL;
}

static int gx_count(uint8_t* p, const char* cls)
{
    uint8_t* c = de_load(cls);
    uint8_t* f = p ? de_find("GetInventoryOfType", "SDIInventoryHolderInterface") : NULL;
    if (!c || !f)
        return 0;
    uint8_t q[128] = {0};
    int a = ob_parm(f, "InvClass"), r = ob_parm(f, "ReturnValue");
    if (a < 0)
        a = 0;
    if (r < 0)
        return 0;
    memcpy(q + a, &c, 8);
    o_PE(p, f, q);
    return *(int32_t*)(q + r);
}

static void gx_patricia(uint8_t* me)
{
    static uint8_t* done;
    if (g_client)
        return;
    int i = 0;
    uint8_t* n = gx_next(&i, CX("BP_ExileOrder_NPC_Patricia_TM2_C", 0));
    if (!n || actor_world(n) != actor_world(me) || n == done)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l), near2 = 0, have = 0;
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    for (int j = 0; j < k; j++)
        if (tk_near(l[j], n, 900))
            near2 = 1;
    if (!near2)
        return;
    for (int j = 0; j < k; j++)
    {
        int c = gx_count(l[j], "/Game/DLC2/Blueprints/Interactables/Props/TowerMission2/BP_T2_Mission_Scissors.BP_T2_Mission_Scissors_C");
        if (c > have)
            have = c;
    }
    if (have < 5)
        return;
    uint8_t* gi = de_alive_of("TWDGameInstance");
    uint64_t r[4] = {0};
    if (!gi || !de_call(gi, "GetGameProgression", r) || !r[0])
        return;
    uint8_t* gp = (uint8_t*)r[0];
    r[0] = 0;
    if (!de_call(gp, "GetCurrentLevelExileOrderEvent", r) || !r[0])
        return;
    uint8_t* ev = (uint8_t*)r[0];
    uint8_t z[64] = {0};
    de_call(ev, "IsAssigned", z);
    if (z[0])
    {
        done = n;
        return;
    }
    memset(z, 0, 64);
    uint8_t* f = de_method(n, "GrantOrderInJournal");
    if (!f)
        return;
    uint8_t q[256] = {0};
    o_PE(n, f, q);
    done = n;
}

static void gx_carter(uint8_t* me)
{
    static struct
    {
        uint8_t* o;
        float in, out;
        int shut;
    } k[8];

    static int kn;
    int i = 0;
    uint8_t* o;
    char a[80], b[80];
    int shut = st_closed();
    while ((o = gx_next(&i, CX("TWDCharacter", 1))))
    {
        if (actor_world(o) != actor_world(me))
            continue;
        cb_name(o, a);
        cb_name(*(uint8_t**)(o + 0x10), b);
        if ((!strstr(a, "Carter") && !strstr(b, "Carter")) || strstr(a, "Guard"))
            continue;
        int s = -1;
        for (int j = 0; j < 8; j++)
            if (k[j].o == o)
                s = j;
        if (s < 0)
        {
            float p[8] = {0}, q[8] = {0};
            if (!de_call(o, "GetDialogueRange", p) || p[0] < 1)
                continue;
            de_call(o, "GetDialogueExitRange", q);
            s = kn++ & 7;
            k[s].o = o;
            if (strstr(a, "Prelude"))
                g_fc_npc = o;
            k[s].in = p[0] < 250 ? 250 : p[0];
            k[s].out = 700;
            const char* const vn[2] = {"DialogueRangeVolume", "DialogueExitRangeVolume"};
            for (int v = 0; v < 2 && strstr(a, "Prelude"); v++)
            {
                int vo = cb_prop(o, vn[v]);
                if (vo && *(uint8_t**)(o + vo))
                {
                    *(uint8_t**)(o + vo) = NULL;
                }
            }
            k[s].shut = -1;
        }
        if (k[s].shut == shut)
            continue;
        k[s].shut = shut;
        float x[8] = {shut ? 1 : k[s].in}, y[8] = {shut ? 2 : k[s].out}, z[8] = {0};
        de_call(o, "SetDialogueRange", x);
        de_call(o, "SetDialogueExitRange", y);
        de_call(o, "GetDialogueExitRange", z);
    }
}

static void gx_hands(uint8_t* me)
{
    static int at;
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("TWDPlayerHand", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != actor_world(me))
            continue;
        if (!at)
        {
            at = cb_prop(o, "EquippedHandWeapon");
            if (!at)
            {
                at = -1;
            }
        }
        if (at < 0)
            return;
        uint8_t* g = *(uint8_t**)(o + at);
        if (!g)
            continue;
        if (IsBadReadPtr(g, 0x40) || !obj_live(g) || !obj_alive(g))
        {
            *(uint8_t**)(o + at) = NULL;
        }
    }
}

static void gx_numbers(void)
{
    int i = 0;
    uint8_t* o;
    static int hp, said;
    while ((o = gx_next(&i, CX("BP_Food_FirstAidKit_C", 0))))
    {
        if (!hp)
            hp = cb_prop(o, "HealPercent");
        if (!hp)
            return;
        float* h = (float*)(o + hp);
        if (*h == 1.f)
        {
            *h = .6f;
        }
    }
}

static void gx_swap(uint8_t* o, const char* name, float was, float now)
{
    int a = cb_prop(o, name);
    if (!a)
        return;
    for (int k = 0; k < 12; k += 4)
    {
        float* v = (float*)(o + a + k);
        if (*v > was - .01f && *v < was + .01f)
        {
            *v = now;
            static int said;
            char n[80];
            if (said++ < 10)
                cb_name(o, n);
            return;
        }
    }
}

static void gx_gloves(void)
{
    int i = 0;
    uint8_t* o;
    char a[80];
    while ((o = gx_next(&i, CX("BP_SapGlove_C", 1))))
    {
        cb_name(*(uint8_t**)(o + 0x10), a);
        int worn = !strncmp(a, "BP_CrappySapGlove", 17);
        if (!worn && strncmp(a, "BP_SapGloveRight", 16) && strncmp(a, "BP_SapGloveLeft", 15))
            continue;
        gx_swap(o, "WeaponHitDurabilityCost", worn ? 7.f : 2.5f, worn ? 5.f : 3.5f);
        gx_swap(o, "WeaponHitStaminaCost", worn ? 8.f : 3.3f, worn ? 6.f : 4.5f);
    }
}

static void gx_bound(uint8_t* c, float* lo, float* hi)
{
    uint8_t* f = de_method(c, "GetLocalBounds");
    uint8_t p[64] = {0};
    memset(lo, 0, 12);
    memset(hi, 0, 12);
    if (!f)
        return;
    o_PE(c, f, p);
    memcpy(lo, p + ob_at(f, "Min"), 12);
    memcpy(hi, p + ob_at(f, "Max"), 12);
}

static uint8_t* gx_sm;
static float gx_sk;

static uint8_t* gx_ink(uint8_t* mesh)
{
    static uint8_t* ink;
    static int at;
    static DWORD t;
    if (!at)
        at = cb_prop(mesh, "StaticMaterials");
    if (!at)
        return NULL;
    uint8_t** sl = *(uint8_t***)(mesh + at);
    if (*(int32_t*)(mesh + at + 8) < 1 || !sl)
        return NULL;
    if (ink && sl[0] == ink && obj_live(ink))
        return ink;
    DWORD now = GetTickCount();
    if (t && now - t < 3000)
        return NULL;
    t = now;
    uint8_t *me = gu_pawn(), *src = de_load_asset("/Game/Interactables/Weapons/Axe/MI_Axe_02.MI_Axe_02"),
            *lib = de_object("Default__KismetMaterialLibrary"), *f = lib ? de_method(lib, "CreateDynamicMaterialInstance") : NULL;
    if (!me || !src || !f)
        return NULL;
    uint8_t p[128] = {0};
    memcpy(p + ob_at(f, "WorldContextObject"), &me, 8);
    memcpy(p + ob_at(f, "Parent"), &src, 8);
    o_PE(lib, f, p);
    uint8_t* d = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    if (!d || !obj_alive(d))
        return NULL;
    char a[120];
    uint8_t* ow = *(uint8_t**)(d + 0x20);
    if (!ow || !strstr(cb_name(ow, a), "Transient"))
    {
        return NULL;
    }
    static const char* const n[3][2] = {{"Diffuse", "D"}, {"MetallicRoughnessAO", "M"}, {"NormalTex", "N"}};
    uint8_t *sf = de_method(d, "SetTextureParameterValue"), *nf = de_method(d, "SetScalarParameterValue");
    int ok = 0;
    for (int i = 0; sf && i < 3; i++)
    {
        snprintf(a, sizeof a, "/Game/TWDMP/Shell/T_MPShell_%s.T_MPShell_%s", n[i][1], n[i][1]);
        uint8_t* x = de_load_asset(a);
        if (!x)
            continue;
        uint8_t q[64] = {0};
        uint64_t nm = gu_name(n[i][0]);
        memcpy(q + ob_at(sf, "ParameterName"), &nm, 8);
        memcpy(q + ob_at(sf, "Value"), &x, 8);
        o_PE(d, sf, q);
        ok++;
    }
    if (nf)
    {
        uint8_t q[64] = {0};
        uint64_t nm = gu_name("BloodAmount");
        memcpy(q + ob_at(nf, "ParameterName"), &nm, 8);
        o_PE(d, nf, q);
    }
    if (ok < 3)
        return NULL;
    sl[0] = d;
    ink = d;
    return d;
}

static void gx_wrap(uint8_t* o)
{
    static int so;
    if (!so)
        so = cb_prop(o, "StaticMesh");
    uint8_t* sm = so ? *(uint8_t**)(o + so) : NULL;
    uint8_t* m = sm && obj_live(sm) ? gx_ink(sm) : NULL;
    uint8_t* f = de_method(o, "SetMaterial");
    if (!m || !f)
        return;
    uint8_t q[64] = {0};
    memcpy(q + ob_at(f, "Material"), &m, 8);
    o_PE(o, f, q);
}

static void gx_turn(const float* r, const float* v, float* o)
{
    float d = .01745329f, sp = sinf(r[0] * d), cp = cosf(r[0] * d), sy = sinf(r[1] * d), cy = cosf(r[1] * d), sr = sinf(r[2] * d),
          cr = cosf(r[2] * d);
    float x[3] = {cp * cy, cp * sy, sp}, y[3] = {sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp},
          z[3] = {-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp};
    for (int i = 0; i < 3; i++)
        o[i] = v[0] * x[i] + v[1] * y[i] + v[2] * z[i];
}

static int gx_bare(uint8_t* m)
{
    static int om, pp;
    if (!om)
        om = cb_prop(m, "OverrideMaterials");
    if (!om)
        return 0;
    uint8_t** l = *(uint8_t***)(m + om);
    if (*(int32_t*)(m + om + 8) < 1 || !l || !l[0] || !obj_live(l[0]))
        return 1;
    if (!pp)
        pp = cb_prop(l[0], "Parent");
    if (!pp)
        return 0;
    uint8_t* p = *(uint8_t**)(l[0] + pp);
    char a[80];
    return !p || !obj_live(p) || strcmp(cb_name(p, a), "MI_Axe_02");
}

static void gx_fit(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 60)
        return;
    t = now;
    if (!gx_sm || gx_sk <= 0 || !obj_live(gx_sm))
        return;
    static int so, sc;

    static struct
    {
        uint8_t* m;
        int n;
    } tr[16];

    static int ti;
    for (int i = 0; i < g_skn[SK_PROP]; i++)
    {
        uint8_t* o = g_sk[SK_PROP][i];
        if (!obj_alive(o) || !cb_is(o, "BP_GrenadeLauncher_AmmoProp_C"))
            continue;
        uint8_t* m = de_member(o, "AmmoMesh");
        if (!m || !obj_alive(m))
            continue;
        if (!so)
        {
            so = cb_prop(m, "StaticMesh");
            sc = cb_prop(m, "RelativeScale3D");
        }
        if (!so || !sc || *(uint8_t**)(m + so) != gx_sm)
            continue;
        int k = 0;
        while (k < 16 && tr[k].m != m)
            k++;
        if (k == 16)
        {
            k = ti;
            ti = (ti + 1) & 15;
            tr[k].m = m;
            tr[k].n = 0;
        }
        if (tr[k].n < 3 && gx_bare(m))
        {
            tr[k].n++;
            gx_wrap(m);
        }
        float* s = (float*)(m + sc);
        if (fabsf(s[0] - gx_sk) < .02f && fabsf(s[1] - gx_sk) < .02f && fabsf(s[2] - gx_sk) < .02f)
            continue;
        static int said;
        if (said++ < 6)
            plog("A grenade shell had the wrong size (%.2f %.2f %.2f), put back to %.2f", s[0], s[1], s[2], gx_sk);
        float n[16] = {gx_sk, gx_sk, gx_sk};
        de_call(m, "SetRelativeScale3D", n);
    }
}

static void gx_seat(uint8_t* old, uint8_t* mesh)
{
    static float want[3], k;
    static uint8_t *fo, *fm;
    static int so, sl, sr, sc;
    if (fo != old || fm != mesh || !k)
    {
        static const float a[3] = {-.98f, -.98f, 0}, b[3] = {.98f, .98f, 5.44f}, c[3] = {-2.2f, -2.2f, -4.71f}, d[3] = {2.2f, 2.2f, 4.71f};
        static const float s0[3] = {3, 3, 2}, r0[3] = {0, -90, 90};
        float w = (b[0] - a[0]) * 3, h = (b[2] - a[2]) * 2, m[3], v[3];
        k = w / (d[0] - c[0]);
        if (k * (d[2] - c[2]) > h * 1.05f)
            k = h * 1.05f / (d[2] - c[2]);
        for (int i = 0; i < 3; i++)
            m[i] = (a[i] + b[i]) * .5f * s0[i] - (c[i] + d[i]) * .5f * k;
        gx_turn(r0, m, v);
        want[0] = -25 + v[0];
        want[1] = v[1];
        want[2] = .5f + v[2];
        fo = old;
        fm = mesh;
    }
    int i = 0;
    uint8_t* o;
    char a[80];
    while ((o = gx_next(&i, CX("BP_GrenadeLauncher_C", 1))))
    {
        if (!obj_alive(o) || !strncmp(cb_name(o, a), "Default__", 9))
            continue;
        uint8_t* m = de_member(o, "BP_Temp_Shell");
        if (!m || !obj_alive(m))
            continue;
        if (!so)
        {
            so = cb_prop(m, "StaticMesh");
            sl = cb_prop(m, "RelativeLocation");
            sr = cb_prop(m, "RelativeRotation");
            sc = cb_prop(m, "RelativeScale3D");
        }
        if (!so || !sl || !sc)
            return;
        if (*(uint8_t**)(m + so) != mesh)
        {
            uint8_t p[16] = {0};
            memcpy(p, &mesh, 8);
            de_call(m, "SetStaticMesh", p);
        }
        if (gx_bare(m))
            gx_wrap(m);
        float *l = (float*)(m + sl), *s = (float*)(m + sc);
        if (fabsf(s[0] - k) > .01f || fabsf(s[1] - k) > .01f || fabsf(s[2] - k) > .01f)
        {
            float n[4] = {k, k, k};
            de_call(m, "SetRelativeScale3D", n);
        }
        if (fabsf(l[0] - want[0]) > .05f || fabsf(l[1] - want[1]) > .05f || fabsf(l[2] - want[2]) > .05f)
        {
            uint8_t* f = de_method(m, "K2_SetRelativeLocation");
            _Alignas(16) uint8_t p[256] = {0};
            if (f)
            {
                memcpy(p + ob_at(f, "NewLocation"), want, 12);
                o_PE(m, f, p);
            }
        }
    }
}

static void gx_shells(void)
{
    int i = 0;
    if (!gx_next(&i, CX("BP_GrenadeLauncher", 2)))
        return;
    static uint8_t *old, *mesh;
    static int bad;
    if (bad > 2)
        return;
    if (!mesh || !obj_live(mesh))
        mesh = de_load_asset("/Game/TWDMP/Shell/SM_MPShell.SM_MPShell");
    if (!old || !obj_live(old))
        old = de_load_asset("/Game/ZZZLegacy/IBFPSStarterPack/Meshes/Ammo/SM_ammo_12ga.SM_ammo_12ga");
    if (!mesh || !old)
    {
        bad++;
        return;
    }
    gx_ink(mesh);
    gx_seat(old, mesh);
    i = 0;
    uint8_t* o;
    char a[80];
    while ((o = gx_next(&i, CX("StaticMeshComponent", 1))))
    {
        static int so;
        if (!so)
            so = cb_prop(o, "StaticMesh");
        if (!so || *(uint8_t**)(o + so) != old)
            continue;
        uint8_t* u = *(uint8_t**)(o + 0x20);
        if (!u)
            continue;
        int cls = !strncmp(cb_name(u, a), "BP_GrenadeLauncher", 18) && strstr(cb_name(*(uint8_t**)(u + 0x10), a), "GeneratedClass");
        if (!cls && strncmp(cb_name(*(uint8_t**)(u + 0x10), a), "BP_GrenadeLauncher", 18))
            continue;
        char n[80];
        if (!strncmp(cb_name(o, n), "BP_Temp_Shell", 13))
            continue;
        int def = cls || !strncmp(cb_name(u, n), "Default__", 9);
        cb_name(u, n);
        int sc = cb_prop(o, "RelativeScale3D");
        if (!sc)
            continue;
        float l0[3], h0[3], l1[3], h1[3], s0[3];
        memcpy(s0, o + sc, 12);
        gx_bound(o, l0, h0);
        uint8_t p[128] = {0};
        memcpy(p, &mesh, 8);
        de_call(o, "SetStaticMesh", p);
        if (*(uint8_t**)(o + so) != mesh)
        {
            if (!def)
                continue;
            *(uint8_t**)(o + so) = mesh;
        }
        gx_bound(o, l1, h1);
        int ax = 0;
        float w0[3], w1[3];
        for (int k = 0; k < 3; k++)
        {
            w0[k] = (h0[k] - l0[k]) * s0[k];
            w1[k] = h1[k] - l1[k];
            if (w0[k] > w0[ax])
                ax = k;
        }
        float d0 = w0[(ax + 1) % 3], k1 = w1[0] > .1f && d0 > .1f ? d0 / w1[0] : 1.21f;
        if (w0[ax] > .1f && k1 * w1[2] > w0[ax] * 1.05f && w1[2] > .1f)
            k1 = w0[ax] * 1.05f / w1[2];
        gx_wrap(o);
        float s1[4] = {k1, k1, k1};
        gx_sm = mesh;
        gx_sk = k1;
        if (def)
            memcpy(o + sc, s1, 12);
        else
        {
            memset(p, 0, 128);
            memcpy(p, s1, 12);
            de_call(o, "SetRelativeScale3D", p);
        }
    }
}

static void gx_flee(uint8_t* me)
{
    static struct
    {
        uint8_t* c;
        float run, dash;
    } k[32];

    static int r, d, sp;
    static DWORD t;
    DWORD now = GetTickCount();
    if (g_client || now - t < 1200)
        return;
    t = now;
    int i = 0;
    uint8_t* o;
    uint8_t* l[8];
    int n = cb_players(me, l);
    if (n < 1)
    {
        l[0] = me;
        n = 1;
    }
    uint8_t* who = NULL;
    while ((o = gx_next(&i, CX("TWDWeaponChainsaw", 1))))
    {
        if (actor_world(o) != actor_world(me))
            continue;
        for (int j = 0; j < n; j++)
            if (tk_near(l[j], o, 170))
                who = l[j];
    }
    float cap = 0;
    if (who)
    {
        uint8_t* m = de_member(who, "CharacterMovement");
        if (!m)
            return;
        if (!sp)
            sp = cb_prop(m, "MaxSprintSpeed");
        if (sp)
            cap = *(float*)(m + sp) * .9f;
        static uint8_t* told;
        if (told != who)
        {
            told = who;
        }
        if (cap < 200)
            return;
    }
    i = 0;
    while ((o = gx_next(&i, CX("BP_TWD_EnemySurvivor_C", 1))))
    {
        if (actor_world(o) != actor_world(me))
            continue;
        uint8_t* m = de_member(o, "CharacterMovement");
        if (!m)
            continue;
        if (!r)
        {
            r = cb_prop(m, "MaxRunSpeed");
            d = cb_prop(m, "MaxDashSpeed");
            if (!r || !d)
                return;
        }
        int s = -1, e = -1;
        for (int j = 0; j < 32; j++)
        {
            if (k[j].c == o)
                s = j;
            else if (!k[j].c || !obj_live(k[j].c))
                e = j;
        }
        int on = who && tk_near(who, o, 1800);
        if (on)
        {
            uint8_t z[8] = {0};
            int kn = de_call(o, "ShouldRunFromChainsaws", z);
            on = z[0];
        }
        if (on && s < 0 && e >= 0)
        {
            k[e].c = o;
            k[e].run = *(float*)(m + r);
            k[e].dash = *(float*)(m + d);
            if (k[e].run > cap)
                *(float*)(m + r) = cap;
            if (k[e].dash > cap)
                *(float*)(m + d) = cap;
        }
        if (!on && s >= 0)
        {
            *(float*)(m + r) = k[s].run;
            *(float*)(m + d) = k[s].dash;
            k[s].c = NULL;
        }
    }
}

static int gx_move(uint8_t* o, const float* to)
{
    uint8_t* r = de_member(o, "RootComponent");
    if (r)
    {
        uint8_t m[16] = {0};
        m[0] = 2;
        de_call(r, "SetMobility", m);
    }
    int i = 0;
    uint8_t* c;
    while ((c = gx_next(&i, CX("StaticMeshComponent", 1))))
        if (*(uint8_t**)(c + 0x20) == o)
        {
            uint8_t m[16] = {0};
            m[0] = 2;
            de_call(c, "SetMobility", m);
        }
    uint8_t* f = de_method(o, "K2_SetActorLocation");
    if (!f)
        return 0;
    uint8_t p[512] = {0};
    memcpy(p, to, 12);
    p[ob_at(f, "bTeleport")] = 1;
    o_PE(o, f, p);
    float* z = wa_loc(o);
    return z && fabsf(z[0] - to[0]) < 3 && fabsf(z[1] - to[1]) < 3;
}

static void gx_tent(uint8_t* me)
{
    static uint8_t* done;
    char a[80];
    if (done == actor_world(me) || !strstr(cb_name(actor_world(me), a), "BY_School1"))
        return;
    int i = 0;
    uint8_t* o;
    const float at[3] = {1110.7f, 1280.2f, 101.7f}, to[3] = {880, 1060, 2};
    while ((o = gx_next(&i, CX("BP_LootCache", 2))))
    {
        float* z = wa_loc(o);
        if (!z || !cb_is(o, "Actor") || actor_world(o) != actor_world(me) || fabsf(z[0] - at[0]) > 40 || fabsf(z[1] - at[1]) > 40)
            continue;
        static uint8_t* first;
        static DWORD since;
        if (first != o)
        {
            first = o;
            since = GetTickCount();
            return;
        }
        if (GetTickCount() - since < 4000)
            return;
        float d[3];
        for (int k = 0; k < 3; k++)
            d[k] = to[k] - z[k];
        int ok = gx_move(o, to), n = 0;
        int j = 0;
        uint8_t* h;
        if (!g_client)
            while ((h = gx_next(&j, CX("SDIInventoryActor", 1))))
            {
                float* q = wa_loc(h);
                if (!q || actor_world(h) != actor_world(me) || fabsf(q[0] - at[0]) > 110 || fabsf(q[1] - at[1]) > 110 ||
                    fabsf(q[2] - at[2]) > 200)
                    continue;
                float w[3] = {q[0] + d[0], q[1] + d[1], q[2] + d[2] + 3};
                n += gx_move(h, w);
            }
        done = actor_world(me);
        return;
    }
}

static int my_war(uint8_t* w);
static void ec_lock(uint8_t* e, int k, int on);

static void gx_echo(uint8_t* me)
{
    static uint8_t* lv;
    static DWORD t, since;
    static int again;
    static uint8_t* sat;
    DWORD now = GetTickCount();
    if (now - t < 400)
        return;
    t = now;
    char a[80];
    if (!strstr(cb_name(actor_world(me), a), "Hub"))
        return;
    if (!lv || !obj_live(lv) || actor_world(lv) != actor_world(me))
    {
        lv = NULL;
        int i = 0;
        uint8_t* o;
        while ((o = gx_next(&i, CX("CH2_Hub_Dissidents_C", 0))))
            if (actor_world(o) == actor_world(me))
                lv = o;
        since = 0;
        again = 0;
        if (!lv)
            return;
    }
    uint8_t *e = de_member(lv, "DLC2_NPC_Echo_ExecuteUbergraph_CH2_Hub_Dissidents_RefProperty"),
            *c = de_member(lv, "DLC2_EchoChair_ExecuteUbergraph_CH2_Hub_Dissidents_RefProperty");
    if (!e || !c || !obj_alive(e) || !obj_alive(c) || tg_dead(e) || my_war(actor_world(me)))
        return;
    if (sat != e)
    {
        sat = e;
        since = 0;
        again = 0;
    }
    const float at[3] = {5700.7f, -20139.3f, -637.f};
    float *z = wa_loc(e), *q = wa_loc(c);
    if (!z || !q || fabsf(q[0] - 5700.6f) > 6 || fabsf(q[1] + 20144.5f) > 6)
    {
        since = 0;
        return;
    }
    if (!since)
    {
        since = now;
        return;
    }
    if (now - since < 1500)
        return;
    float dx = z[0] - at[0], dy = z[1] - at[1], dz = z[2] - at[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
    uint8_t* m = de_member(e, "Mesh");
    uint64_t r[4] = {0};
    uint8_t* an = m && de_call(m, "GetAnimInstance", r) ? (uint8_t*)r[0] : NULL;
    uint8_t* dt = an ? de_member(an, "BP_DataTableOfAnimationSetDataTables") : NULL;
    char b[80] = "-";
    if (dt)
        cb_name(dt, b);
    int pose = !strcmp(b, "DT_Echo_Visit1_AnimationSets");
    if (!pose && again < 4 && d < 700)
    {
        again++;
        since = now;
        uint8_t w[64] = {0};
        int k = de_call(lv, "EchoPlacesVisit1A", w);
        return;
    }
    if (!g_client && pose && d < 110)
        ec_lock(e, 0, 1);
    if (!g_client && d > 4 && d < 110)
    {
        uint8_t* f = de_method(e, "K2_SetActorLocationAndRotation");
        if (!f)
            return;
        uint8_t p[512] = {0};
        memcpy(p + ob_at(f, "NewLocation"), at, 12);
        float rot[3] = {0, -225, 0};
        memcpy(p + ob_at(f, "NewRotation"), rot, 12);
        p[ob_at(f, "bTeleport")] = 1;
        o_PE(e, f, p);
    }
}

static uint8_t* gd_c[8];
static uint8_t (*o_GdSees)(uint8_t*);

static uint8_t h_GdSees(uint8_t* brain)
{
    for (int i = 0; i < 8; i++)
        if (gd_c[i] && gd_c[i] == brain)
            return 0;
    return o_GdSees(brain);
}

static void gx_guards(uint8_t* me)
{
    int n = 0, i = 0;
    uint8_t* o;
    char a[80];
    uint8_t* k[8] = {0};
    while (n < 8 && (o = gx_next(&i, CX("BP_TWD_EnemySurvivor_C", 1))))
    {
        if (actor_world(o) != actor_world(me) || strncmp(cb_name(o, a), "Prelude_Fr_Carter_Guard", 23))
            continue;
        uint8_t* c = de_member(o, "Controller");
        if (c && obj_alive(c))
            k[n++] = c;
    }
    static int was;
    memcpy(gd_c, k, sizeof k);
    if (n != was)
    {
        was = n;
    }
}

static void gd_hooks(void)
{
    static const uint8_t p[20] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x50, 0x44, 0x8B, 0x81, 0xD0,
                                  0x09, 0x00, 0x00, 0x48, 0x8B, 0x91, 0xC8, 0x09, 0x00, 0x00};
    hook_fn("GuardSees", 0x1EEDFF0, p, sizeof p, (void*)h_GdSees, (void**)&o_GdSees);
}

static uint8_t* ex_mm(void);

static void gx_skiff(uint8_t* me)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (g_client || g_trial || now - t < 2000)
        return;
    t = now;
    int n;
    uint8_t** a = (uint8_t**)tj_list(&n);
    uint8_t *k = NULL, *q = NULL, *r = NULL;
    char c[80];
    static int home;
    for (int i = 0; a && i < n; i++)
        if (a[i] && obj_alive(a[i]) && !strcmp(cb_name(*(uint8_t**)(a[i] + 0x10), c), "BP_Visit1_Task_C"))
            k = a[i];
    if (!k)
        return;
    uint8_t** d;
    int m = tj_subs(k, &d);
    for (int i = 0; i < m; i++)
        if (d[i] && obj_alive(d[i]) && !strcmp(cb_name(*(uint8_t**)(d[i] + 0x10), c), "BP_Visit1_Subtask_E_C"))
            q = d[i];
        else if (d[i] && obj_alive(d[i]) && !strcmp(c, "BP_Visit1_Subtask_A_C"))
            r = d[i];
    if (!q)
        return;
    if (q[0x58] > 1)
    {
        uint8_t* mm = ex_mm();
        if (r && r[0x58] == 1 && mm && ((char (*)(void*))(g_base + 0x206C250))(mm))
        {
            if (++home > 4)
            {
                home = 0;
                tj_pc("CompleteSubtask", *(uint8_t**)(k + 0x10), *(uint8_t**)(r + 0x10), 0);
            }
        }
        else
            home = 0;
        return;
    }
    if (de_alive_of("Map_FQ_Scenario_Prelude_C"))
    {
        uint8_t* l[8];
        int pn = cb_players(me, l), j = 0, near_ = 0;
        uint8_t* o;
        while ((o = gx_next(&j, CX("BP_Map_C", 1))))
        {
            float* z = obj_alive(o) && actor_world(o) == actor_world(me) ? wa_loc(o) : NULL;
            for (int i = 0; z && i < pn; i++)
            {
                float* w = wa_loc(l[i]);
                if (w && (w[0] - z[0]) * (w[0] - z[0]) + (w[1] - z[1]) * (w[1] - z[1]) < 202500)
                    near_ = 1;
            }
        }
        if (!near_)
            return;
    }
    tj_pc("CompleteSubtask", *(uint8_t**)(k + 0x10), *(uint8_t**)(q + 0x10), 0);
    plog("The resting place can be travelled to");
}

static int rm_carter(const float* z);
static uint8_t* wk_owner(uint8_t* o);

static void gx_paper(uint8_t* me)
{
    static DWORD none;
    static int gave;
    static uint8_t* w;
    if (g_client || g_solo || !g_hosting || g_trial || st_closed())
    {
        none = 0;
        return;
    }
    if (w != actor_world(me))
    {
        w = actor_world(me);
        none = 0;
        gave = 0;
    }
    char c[80];
    if (!strstr(cb_name(w, c), "FQ_Hotel") || gave > 3)
        return;
    int n;
    uint8_t **a = (uint8_t**)tj_list(&n), *k = NULL, **d;
    for (int i = 0; a && i < n; i++)
        if (a[i] && obj_alive(a[i]) && !strcmp(cb_name(*(uint8_t**)(a[i] + 0x10), c), "BP_Prelude_Task_C"))
            k = a[i];
    if (!k)
    {
        none = 0;
        return;
    }
    int got = 0, gone = 0, m = tj_subs(k, &d);
    for (int i = 0; i < m; i++)
        if (d[i] && obj_alive(d[i]))
        {
            cb_name(*(uint8_t**)(d[i] + 0x10), c);
            if (!strcmp(c, "BP_Prelude_Subtask_E_C") && d[i][0x58] > 1)
                got = 1;
            if (!strcmp(c, "BP_Prelude_Subtask_H_C") && d[i][0x58] > 1)
                gone = 1;
        }
    if (!got || gone)
    {
        none = 0;
        return;
    }
    int j = 0;
    uint8_t* o;
    while ((o = gx_next(&j, CX("BP_Mission1_Blueprints_C", 1))))
        if (obj_alive(o) && actor_world(o) == w)
        {
            uint8_t* ow = wk_owner(o);
            if (ow == me || !rm_carter(wa_loc(me)) || (ow && rm_carter(wa_loc(ow))))
            {
                none = 0;
                return;
            }
        }
    DWORD now = GetTickCount();
    if (!none)
    {
        none = now;
        return;
    }
    if (now - none < 4000)
        return;
    none = 0;
    gave++;
    uint8_t* cl = de_load("/Game/DLC2/Blueprints/Interactables/Props/BP_Mission1_Blueprints.BP_Mission1_Blueprints_C");
    o = cl ? gu_spawn(me, cl) : NULL;
    int r = o ? wk_put(o, me) : -1;
    if (o)
        plog("The blueprints for Father Carter were gone, the host has them again");
}

static uint8_t* gx_code(const char* cls, int least)
{
    char a[80];
    uint8_t* k = de_object(cls);
    if (!k)
        return NULL;
    for (uint8_t* q = *(uint8_t**)(k + 0x48); !CB_BAD(q); q = *(uint8_t**)(q + 0x28))
        if (!strncmp(cb_name(q, a), "ExecuteUbergraph", 16))
            return *(int32_t*)(q + 0x68) >= least ? *(uint8_t**)(q + 0x60) : NULL;
    return NULL;
}

static void gx_eyes(uint8_t* me)
{
    static uint8_t* at;
    static int n;
    uint8_t* w = actor_world(me);
    if (at != w)
    {
        at = w;
        n = 0;
    }
    if (!g_is_flat || n > 60)
        return;
    n++;
    uint8_t* s = gx_code("BP_PlayerWakeup_C", 2200);
    if (!s)
        return;
    n = 99;
    int32_t to;
    memcpy(&to, s + 560, 4);
    if (s[559] == 0x06 && to == 2231 && s[628] == 0x0F)
    {
        to = 628;
        memcpy(s + 560, &to, 4);
    }
}

static void gx_henri(uint8_t* me)
{
    static uint8_t* at;
    static int n;
    uint8_t* w = actor_world(me);
    if (at != w)
    {
        at = w;
        n = 0;
    }
    if (!g_is_flat || n > 60)
        return;
    n++;
    char a[80];
    if (!strstr(cb_name(w, a), "PrologueCh2"))
    {
        n = 99;
        return;
    }
    uint8_t* s = gx_code("PrologueCh2_Camp_DES_C", 6000);
    if (!s)
        return;
    n = 99;
    if (s[254] == 0x4F && s[264] == 0x19)
        memset(s + 254, 0x0B, 10);
}

static void gx_menus(uint8_t* me)
{
    if (!(g_hosting || g_client) || g_solo)
        return;
    uint8_t* pc = gu_pc();
    uint8_t* mine = pc ? *(uint8_t**)(pc + 0x2F08) : NULL;
    if (!mine || !obj_alive(mine))
        return;
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("BP_GamePausedUI_C", 1))))
    {
        if (o == mine || !obj_alive(o) || actor_world(o) != actor_world(me))
            continue;
        uint8_t p[16] = {0};
        de_call(o, "K2_DestroyActor", p);
        static int n;
        if (n++ < 10)
            plog("A second pause menu was on top of the first one, taken away");
    }
}

static void gx_tick(void)
{
    if (cb_names)
        gx_fit();
    static DWORD t;
    static int k;
    DWORD now = GetTickCount();
    if (now - t < 550 || !cb_names)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    gx_henri(me);
    gx_eyes(me);
    gx_menus(me);
    k = (k + 1) % 9;
    if (k == 0)
        gx_patricia(me);
    else if (k == 6)
        gx_tent(me);
    else if (k == 1)
    {
        gx_carter(me);
        gx_guards(me);
    }
    else if (k == 7)
        gx_echo(me);
    else if (k == 2)
    {
        gx_hands(me);
        gx_paper(me);
    }
    else if (k == 8)
        gx_flee(me);
    else if (k == 3)
    {
        gx_numbers();
        gx_skiff(me);
    }
    else if (k == 4)
        gx_gloves();
    else
        gx_shells();
}
