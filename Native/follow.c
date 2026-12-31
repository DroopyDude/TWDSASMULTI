// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void hi_euler(const float* q, float* r);
static int sc_vec(uint8_t* o, const char* fn, float* v);

static int fo_flag(uint8_t* o, const char* fn)
{
    uint8_t* f = de_method(o, fn);
    if (!f)
        return -1;
    uint8_t p[64] = {0};
    o_PE(o, f, p);
    return p[*(uint16_t*)(f + 0xB8)] != 0;
}

static void fo_spot(uint8_t* c, float* v)
{
    uint8_t p[64] = {0};
    de_call(c, "K2_GetComponentLocation", p);
    memcpy(v, p, 12);
}

static void fo_tick(void)
{
    static DWORD t, say;
    static int fixed, told;
    DWORD now = GetTickCount();
    static int part;
    if (!g_client || !cb_names || now - t < 40)
        return;
    t = now;
    part = (part + 1) % 6;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    float* c = wa_loc(me);
    if (!c)
        return;
    int log = now - say > 5000;
    int shown = 0;
    if (log)
        say = now;
    for (int kd = 0; kd < 2; kd++)
    {
        int k = kd ? SK_NPC : SK_WALKER;
        for (int i = 0; i < g_skn[k]; i++)
        {
            if (i % 6 != part)
                continue;
            uint8_t* o = g_sk[k][i];
            if (!obj_alive(o) || actor_world(o) != w || wa_bit(o, "bHidden") == 1 || ws_on(o))
                continue;
            uint8_t* ms = de_member(o, "Mesh");
            uint8_t* mv = de_member(o, "CharacterMovement");
            float* z = wa_loc(o);
            if (!ms || !mv || !z)
                continue;
            float m[3];
            fo_spot(ms, m);
            float dx = m[0] - z[0], dy = m[1] - z[1], off = sqrtf(dx * dx + dy * dy);
            int sim = fo_flag(ms, "IsAnySimulatingPhysics"), on = fo_flag(mv, "IsComponentTickEnabled"),
                an = fo_flag(ms, "IsComponentTickEnabled"), at = fo_flag(o, "IsActorTickEnabled"), fr = wa_bit(o, "bSignificanceFreeze");
            int ct = cb_prop(o, "CustomTimeDilation"), sm = cb_prop(mv, "NetworkSmoothingMode"), bo = cb_prop(o, "BaseTranslationOffset");
            float dl = sqrtf((z[0] - c[0]) * (z[0] - c[0]) + (z[1] - c[1]) * (z[1] - c[1])) / 100;
            if ((log && dl < 30 && shown < 3 && told < 60) || (off > 60 && told < 60))
            {
                shown++;
                told++;
            }
            if (fo_flag(o, "IsDead") == 1)
                continue;
            if (sm && mv[sm])
            {
                mv[sm] = 0;
                if (off > 5)
                    off = 999;
            }
            {
                static int br;
                if (!br)
                    br = cb_prop(o, "BaseRotationOffset");
                float* rl = (float*)(ms + 0x124);
                if (br && bo && sim != 1 && fo_flag(o, "IsRagdollActive") != 1 && !fo_flag(ms, "IsSimulatingPhysics") && (!sm || !mv[sm]))
                {
                    float e[3], *b = (float*)(o + bo);
                    hi_euler((float*)(o + br), e);
                    float d = fmodf(rl[4] - e[1] + 540.f, 360.f) - 180.f, x = rl[0] - b[0], y = rl[1] - b[1];
                    float wr[3] = {0}, ar[3] = {0};
                    int stale = 0;
                    if (sc_vec(ms, "K2_GetComponentRotation", wr) && sc_vec(o, "K2_GetActorRotation", ar))
                    {
                        float g = fmodf(wr[1] - ar[1] - rl[4] + 1260.f, 360.f) - 180.f;
                        stale = fabsf(g) > 2 || off > 4;
                    }
                    uint8_t* f = stale || fabsf(d) > 1.5f || fabsf(rl[3] - e[0]) > 3 || fabsf(rl[5] - e[2]) > 3 || fabsf(x) + fabsf(y) > 3
                                     ? de_method(ms, "K2_SetRelativeLocationAndRotation")
                                     : NULL;
                    if (f)
                    {
                        uint8_t p[256] = {0};
                        float at[3] = {b[0], b[1], rl[2]};
                        memcpy(p + ob_at(f, "NewLocation"), at, 12);
                        memcpy(p + ob_at(f, "NewRotation"), e, 12);
                        int tp = ob_parm(f, "bTeleport");
                        if (tp > 0)
                            p[tp] = 1;
                        if (stale)
                        {
                            float n[3] = {e[0], e[1] + 2, e[2]};
                            uint8_t z2[256];
                            memcpy(z2, p, 256);
                            memcpy(z2 + ob_at(f, "NewRotation"), n, 12);
                            o_PE(ms, f, z2);
                        }
                        o_PE(ms, f, p);
                    }
                }
            }
            if (off > 60 && bo)
            {
                uint8_t* f = de_method(ms, "K2_SetRelativeLocation");
                if (f)
                {
                    uint8_t p[256] = {0};
                    memcpy(p + ob_at(f, "NewLocation"), o + bo, 12);
                    int tp = ob_parm(f, "bTeleport");
                    if (tp > 0)
                        p[tp] = 1;
                    o_PE(ms, f, p);
                    fo_spot(ms, m);
                }
            }
        }
    }
}

static void (*o_Revive)(void*, float*);

static void h_Revive(void* sm, float* at)
{
    if ((g_hosting && !g_solo) || g_client)
    {
        return;
    }
    o_Revive(sm, at);
}

static int rv_stay(uint8_t* o, uint8_t* f)
{
    static uint64_t n;
    if (f[0xB4] != 1)
        return 0;
    if (!n)
    {
        if (!cb_names)
            return 0;
        n = gu_name("Revive");
        if (!n)
            return 0;
    }
    if (*(uint64_t*)(f + 0x18) != n || !o || g_solo || !cb_is(o, "TWDSpawnManager"))
        return 0;
    return 1;
}

static void rv_link(void)
{
    static uint8_t* done;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    if ((!g_hosting && !g_client) || !cb_names)
        return;
    uint8_t* o = de_alive_of("TWDSpawnManager");
    if (!o)
        return;
    uint8_t** vt = *(uint8_t***)o;
    if ((uint8_t*)vt == done || vt[205] == (uint8_t*)h_Revive)
        return;
    if (o_Revive && vt[205] != (uint8_t*)o_Revive)
        return;
    DWORD old;
    if (!VirtualProtect(&vt[205], 8, PAGE_READWRITE, &old))
        return;
    o_Revive = (void (*)(void*, float*))vt[205];
    vt[205] = (uint8_t*)h_Revive;
    VirtualProtect(&vt[205], 8, old, &old);
    done = (uint8_t*)vt;
}

typedef struct
{
    uint8_t* o;
    uint8_t* par;
    float rel[6];
    int have, dead;
    DWORD t;
} fo_rig;

static void fo_say(const char* w, uint8_t* o, uint8_t* m)
{
    {
        uint8_t* an = de_member(m, "AnimScriptInstance");
        uint8_t p[32] = {0}, q[32] = {0};
        if (an && obj_alive(an))
        {
            de_call(an, "IsAnyMontagePlaying", p);
            de_call(an, "GetCurrentActiveMontage", q);
        }
        uint8_t* mo = *(uint8_t**)q;
    }
    float v[3], *z = wa_loc(o);
    fo_spot(m, v);
    uint8_t* par = de_member(m, "AttachParent");
    int gr = cb_prop(m, "GlobalAnimRateScale"), am = cb_prop(m, "AnimationMode"), pr = cb_prop(m, "CollisionProfileName");
    uint8_t* ai = de_member(m, "AnimScriptInstance");
    (void)pr;
    float* q = (float*)(m + 0x124);
}

static void fo_rigs(void)
{
    static fo_rig r[8];
    static DWORD t;
    DWORD now = GetTickCount();
    if ((!g_hosting && !g_client) || g_solo || !cb_names || now - t < 200)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    for (int i = 0; i < n && i < 8; i++)
    {
        uint8_t* o = l[i];
        if (o == me || !obj_alive(o))
            continue;
        uint8_t* m = de_member(o, "Mesh");
        if (!m || !obj_alive(m))
            continue;
        fo_rig* f = NULL;
        for (int k = 0; k < 8 && !f; k++)
            if (r[k].o == o)
                f = &r[k];
        if (!f)
        {
            for (int k = 0; k < 8 && !f; k++)
                if (!r[k].o || !obj_alive(r[k].o))
                    f = &r[k];
            if (!f)
                continue;
            memset(f, 0, sizeof *f);
            f->o = o;
            f->t = now;
        }
        int dead = tg_dead(o);
        if (dead)
        {
            if (!f->dead)
            {
                f->dead = 1;
                fo_say("died", o, m);
            }
            f->t = now;
            continue;
        }
        if (!f->dead)
        {
            if (now - f->t < 3000)
                continue;
            if (!f->have)
            {
                f->have = 1;
                fo_say("standing", o, m);
            }
            f->par = de_member(m, "AttachParent");
            memcpy(f->rel, m + 0x124, 24);
            continue;
        }
        if (now - f->t < 700)
            continue;
        f->dead = 0;
        f->t = now;
        fo_say("back", o, m);
        if (!f->have)
            continue;
        uint8_t* an = de_member(m, "AnimScriptInstance");
        uint8_t* ms = an && obj_alive(an) ? de_method(an, "Montage_Stop") : NULL;
        if (ms)
        {
            uint8_t p[64] = {0};
            *(float*)(p + ob_at(ms, "InBlendOutTime")) = .15f;
            o_PE(an, ms, p);
        }
        {
            uint8_t p[64] = {0};
            int br = an && obj_alive(an) ? cb_prop(an, "bRequestDeath") : 0;
            de_call(o, "StopAnimMontage", p);
            if (br)
                an[br] = 0;
        }
        uint8_t z[64] = {0};
        de_call(m, "SetSimulatePhysics", z);
        memset(z, 0, 64);
        de_call(m, "SetAllBodiesSimulatePhysics", z);
        memset(z, 0, 64);
        de_call(m, "SetAllBodiesPhysicsBlendWeight", z);
        if (f->par && obj_alive(f->par) && de_member(m, "AttachParent") != f->par)
        {
            uint8_t p[64] = {0};
            uint8_t* g = de_method(m, "K2_AttachToComponent");
            if (g)
            {
                *(uint8_t**)(p + ob_at(g, "Parent")) = f->par;
                o_PE(m, g, p);
            }
        }
        uint8_t* g = de_method(m, "K2_SetRelativeLocationAndRotation");
        if (g)
        {
            uint8_t p[256] = {0};
            memcpy(p + ob_at(g, "NewLocation"), f->rel, 12);
            memcpy(p + ob_at(g, "NewRotation"), f->rel + 3, 12);
            int tp = ob_parm(g, "bTeleport");
            if (tp > 0)
                p[tp] = 1;
            o_PE(m, g, p);
        }
        fo_say("put right", o, m);
    }
}
