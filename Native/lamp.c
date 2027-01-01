// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int gs_is(void* p);

static struct
{
    char who[40];
    uint8_t *lamp, *pawn, *w;
    float r[3], a[2], cr[3], ca[2], in;
    int uv, was;
    DWORD heard, look;
} lm[8];

static void lm_num(uint8_t* c, const char* fn, float v)
{
    uint8_t p[32] = {0};
    *(float*)p = v;
    de_call(c, fn, p);
}

static void lm_bit(uint8_t* c, const char* fn, int v)
{
    uint8_t p[32] = {0};
    p[0] = (uint8_t)v;
    de_call(c, fn, p);
}

static uint8_t* lm_torch;

static uint8_t* lm_mine(uint8_t* me)
{
    static DWORD t;
    static uint8_t* w;
    static int told;
    DWORD now = GetTickCount();
    if (w != me)
    {
        w = me;
        lm_torch = NULL;
        told = 0;
        t = 0;
    }
    if (lm_torch && !obj_alive(lm_torch))
        lm_torch = NULL;
    if (!lm_torch && now - t > 1000)
    {
        t = now;
        uint8_t* s = de_member(me, "FlashlightInventorySlot");
        uint8_t* f = s && obj_alive(s) ? de_member(s, "CurrentInventory") : NULL;
        if (!f || !obj_alive(f) || !cb_is(f, "BP_Flashlight_C"))
            f = de_member(me, "Flashlight");
        if (f && obj_alive(f) && cb_is(f, "BP_Flashlight_C"))
            lm_torch = f;
        if (!lm_torch)
            for (int i = 0; i < g_skn[SK_LIGHT] && !lm_torch; i++)
                if (obj_alive(g_sk[SK_LIGHT][i]) && cb_held_by(g_sk[SK_LIGHT][i]) == me)
                    lm_torch = g_sk[SK_LIGHT][i];
    }
    uint8_t* c = lm_torch ? de_member(lm_torch, "SpotLight") : NULL;
    return c && obj_alive(c) ? c : NULL;
}

static void lm_hear(char** f)
{
    char me[40] = "";
    uint8_t* p = gu_pawn();
    if (p)
        de_pawn_name(p, me);
    if (!strcmp(me, f[2]) || strlen(f[2]) > 39)
        return;
    int k = -1;
    for (int i = 0; i < 8 && k < 0; i++)
        if (!strcmp(lm[i].who, f[2]))
            k = i;
    for (int i = 0; i < 8 && k < 0; i++)
        if (!lm[i].who[0] || GetTickCount() - lm[i].heard > 60000)
        {
            k = i;
            memset(&lm[k], 0, sizeof lm[k]);
            snprintf(lm[k].who, 40, "%s", f[2]);
        }
    if (k < 0)
        return;
    lm[k].in = (float)atof(f[3]);
    lm[k].uv = atoi(f[4]);
    for (int i = 0; i < 3; i++)
    {
        float v = (float)atof(f[5 + i]);
        if (!(fabsf(v) < 400))
            return;
        lm[k].r[i] = v;
    }
    lm[k].a[0] = (float)atof(f[8]);
    lm[k].a[1] = (float)atof(f[9]);
    lm[k].heard = GetTickCount();
    if (g_hosting)
    {
        char m[200];
        snprintf(m, 200, "V|G|%s|%s|%s|%s|%s|%s|%s|%s", f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9]);
        tk_post(m);
    }
}

static void lm_say(uint8_t* me)
{
    static DWORD t, full;
    static float s[6];
    static int suv;
    DWORD now = GetTickCount();
    if (now - t < 100)
        return;
    t = now;
    uint8_t* c = gs_is(me) ? NULL : lm_mine(me);
    float* z = wa_loc(me);
    if (!z)
        return;
    float v[6] = {0};
    int uv = 0;
    if (c)
    {
        uint8_t vis[16] = {0};
        de_call(c, "IsVisible", vis);
        static int io;
        if (!io)
            io = cb_prop(c, "Intensity");
        v[0] = io && vis[0] ? *(float*)(c + io) : 0;
        if (v[0] > 0)
        {
            float l[3];
            if (!lf_at(c, l))
                return;
            for (int i = 0; i < 3; i++)
                v[1 + i] = l[i] - z[i];
            uint8_t r[32] = {0};
            de_call(c, "K2_GetComponentRotation", r);
            v[4] = *(float*)r;
            v[5] = *(float*)(r + 4);
            uint8_t u[16] = {0};
            de_call(lm_torch, "IsUVMode", u);
            uv = u[0];
        }
    }
    if (v[0] > 0 && (fabsf(v[1]) > 300 || fabsf(v[2]) > 300 || fabsf(v[3]) > 300))
        return;
    int ch = (v[0] > 0) != (s[0] > 0) || uv != suv || fabsf(v[0] - s[0]) > .15f * (s[0] + 1);
    if (v[0] > 0)
        for (int i = 1; i < 6; i++)
            if (fabsf(v[i] - s[i]) > 2)
                ch = 1;
    if (!ch && !(now - full > 3000 && v[0] > 0))
        return;
    full = now;
    memcpy(s, v, sizeof s);
    suv = uv;
    char n[40], m[200];
    if (!de_pawn_name(me, n))
        return;
    snprintf(m, 200, "V|G|%s|%.2f|%d|%.0f|%.0f|%.0f|%.1f|%.1f", n, v[0], uv, v[1], v[2], v[3], v[4], v[5]);
    tk_post(m);
}

static int lm_flag(uint8_t* o, const char* n, int v)
{
    char a[80];
    for (uint8_t* c = *(uint8_t**)(o + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!strcmp(cb_name(p + 0x10, a), n))
            {
                uint8_t* b = o + *(int32_t*)(p + 0x4C) + p[0x79];
                if (v)
                    *b |= p[0x7A];
                else
                    *b &= (uint8_t)~p[0x7A];
                return 1;
            }
    return 0;
}

static uint8_t* lm_make(uint8_t* me)
{
    uint8_t* k = de_object("SpotLight");
    uint8_t* o = k ? gu_spawn(me, k) : NULL;
    uint8_t* c = o ? de_member(o, "SpotLightComponent") : NULL;
    if (!c)
    {
        return NULL;
    }
    int ok = lm_flag(c, "bUseInverseSquaredFalloff", 0) + lm_flag(c, "bUseTemperature", 1);
    int io = cb_prop(c, "Intensity");
    if (io)
        *(float*)(c + io) = 4;
    lm_bit(c, "SetMobility", 2);
    lm_bit(o, "SetReplicates", 0);
    {
    }
    lm_num(c, "SetIntensity", 0);
    lm_num(c, "SetOuterConeAngle", 25);
    lm_num(c, "SetInnerConeAngle", 0);
    lm_num(c, "SetAttenuationRadius", 2000);
    lm_bit(c, "SetUseInverseSquaredFalloff", 0);
    lm_num(c, "SetTemperature", 3700);
    lm_bit(c, "SetUseTemperature", 1);
    uint8_t p[16] = {1, 1, 1};
    de_call(c, "SetLightingChannels", p);
    lm_bit(c, "SetCastShadows", 1);
    return o;
}

static float lu_m;
static int lu_uv;

static void lu_hear(char** f)
{
    float m = (float)atof(f[3]);
    if (g_hosting || !(m >= 1 && m <= 10))
        return;
    lu_uv = f[2][0] == '1';
    lu_m = m;
}

#define LU_P "/Game/Interactables/Props/Flashlight/"

static void lu_num(uint8_t* c, const char* fn, const char* arg, float v)
{
    uint8_t* f = c && obj_alive(c) ? de_method(c, fn) : NULL;
    if (!f)
        return;
    uint8_t p[64] = {0};
    *(float*)(p + ob_at(f, arg)) = v;
    o_PE(c, f, p);
}

static int lu_new(uint8_t* h)
{
    static uint8_t *mesh, *mat, *an;
    static int tries;
    static DWORD lt;
    DWORD now = GetTickCount();
    uint8_t* m = de_member(h, "FlashlightMesh");
    if (!m || !obj_alive(m))
        return 0;
    if (!mesh || !obj_alive(mesh) || !mat || !obj_alive(mat) || !an || !obj_alive(an))
    {
        if (tries > 20 || now - lt < 2000)
            return 0;
        tries++;
        lt = now;
        mesh = de_load_asset(LU_P "SKM_FlashLight_UV.SKM_FlashLight_UV");
        mat = de_load_asset(LU_P "MI_FlashLight_UV_Dynamic.MI_FlashLight_UV_Dynamic");
        an = de_load(LU_P "ABP_FlashLight_UV.ABP_FlashLight_UV_C");
        if (!mesh || !mat || !an)
        {
            return 0;
        }
    }
    int o = cb_prop(h, "ImprovedIntensityMult"), dm = cb_prop(h, "FlashlightDynaMat");
    if (!o || !dm)
        return 0;
    uint8_t* sm = de_method(m, "SetSkeletalMesh");
    uint8_t* cm = de_method(m, "CreateDynamicMaterialInstance");
    uint8_t* sa = de_method(m, "SetAnimClass");
    if (!sm || !cm || !sa)
        return 0;
    uint8_t p[128] = {0};
    *(uint8_t**)(p + ob_at(sm, "NewMesh")) = mesh;
    o_PE(m, sm, p);
    memset(p, 0, 128);
    *(uint8_t**)(p + ob_at(cm, "SourceMaterial")) = mat;
    o_PE(m, cm, p);
    uint8_t* d = *(uint8_t**)(p + ob_at(cm, "ReturnValue"));
    if (d && obj_alive(d))
    {
        *(uint8_t**)(h + dm) = d;
        uint8_t q[32] = {0};
        *(int32_t*)q = 1;
        *(uint8_t**)(q + 8) = d;
        de_call(m, "SetMaterial", q);
        if (wa_bit(h, "BP_bIsGrabbed") != 1)
        {
            uint8_t* sv = de_method(d, "SetScalarParameterValue");
            if (sv)
            {
                uint8_t z[64] = {0};
                uint64_t nm = gu_name("Opacity");
                memcpy(z + ob_at(sv, "ParameterName"), &nm, 8);
                *(float*)(z + ob_at(sv, "Value")) = .4f;
                o_PE(d, sv, z);
            }
        }
    }
    memset(p, 0, 128);
    *(uint8_t**)p = an;
    o_PE(m, sa, p);
    lu_num(de_member(h, "PrimaryOnFunctionality"), "SetPlayRate", "NewRate", .37f);
    lu_num(de_member(h, "SpotLight"), "SetOuterConeAngle", "NewOuterConeAngle", 40);
    *(float*)(h + o) = 2;
    lm_flag(h, "bUVUnlocked", 1);
    return 1;
}

static void lu_tick(uint8_t* me)
{
    static DWORD t, full;
    static float sm;
    static int su = -1;
    DWORD now = GetTickCount();
    if (now - t < 1000)
        return;
    t = now;
    lm_mine(me);
    uint8_t* h = lm_torch;
    if (!h || !obj_alive(h))
        return;
    int o = cb_prop(h, "ImprovedIntensityMult"), uv = wa_bit(h, "bUVUnlocked");
    if (!o || uv < 0)
        return;
    float m = *(float*)(h + o);
    static int said;
    for (int i = 0; i < g_skn[SK_LIGHT]; i++)
    {
        uint8_t* x = g_sk[SK_LIGHT][i];
        if (x == h || !obj_alive(x) || actor_world(x) != actor_world(me) || (g_client && !lu_uv) || wa_bit(x, "bUVUnlocked") != 0)
            continue;
        int r = lu_new(x);
    }
    if (g_hosting)
    {
        if (m == sm && uv == su && now - full < 15000)
            return;
        sm = m;
        su = uv;
        full = now;
        char s[60];
        snprintf(s, 60, "V|f|%d|%.2f", uv == 1, m);
        tk_post(s);
        return;
    }
    if (!g_client)
        return;
    if (uv != 1)
    {
        int r = lu_new(h);
    }
    if (lu_m > m + .01f)
        *(float*)(h + o) = lu_m;
}

static void lm_tick(void)
{
    static DWORD last;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || !(g_hosting || g_client))
        return;
    lm_say(me);
    lu_tick(me);
    uint8_t* w = actor_world(me);
    DWORD now = GetTickCount();
    float dt = (now - last) * .001f;
    if (dt > .2f)
        dt = .2f;
    last = now;
    float e = 1 - expf(-dt * 14);
    for (int i = 0; i < 8; i++)
    {
        if (!lm[i].who[0])
            continue;
        if (lm[i].w != w)
        {
            lm[i].w = w;
            lm[i].lamp = lm[i].pawn = NULL;
            lm[i].was = 0;
        }
        if (lm[i].lamp && !obj_alive(lm[i].lamp))
            lm[i].lamp = NULL;
        if (!lm[i].pawn || !obj_alive(lm[i].pawn) || now - lm[i].look > 1000)
        {
            lm[i].look = now;
            lm[i].pawn = NULL;
            uint8_t* l[8];
            int k = cb_players(me, l);
            char n[40];
            for (int j = 0; j < k; j++)
                if (de_pawn_name(l[j], n) && !strcmp(n, lm[i].who))
                    lm[i].pawn = l[j];
        }
        int on = lm[i].in > 0 && lm[i].pawn && now - lm[i].heard < 8000 && !gs_is(lm[i].pawn) && !tg_dead(lm[i].pawn);
        if (!on && !lm[i].was)
            continue;
        if (on && !lm[i].lamp)
        {
            lm[i].lamp = lm_make(me);
            if (!lm[i].lamp)
            {
                lm[i].in = 0;
                continue;
            }
        }
        if (!lm[i].lamp)
        {
            lm[i].was = 0;
            continue;
        }
        uint8_t* c = de_member(lm[i].lamp, "SpotLightComponent");
        if (!c)
            continue;
        if (!on)
        {
            lm_num(c, "SetIntensity", 0);
            lm_bit(c, "SetVisibility", 0);
            lm[i].was = 0;
            continue;
        }
        if (!lm[i].was)
        {
            lm[i].was = 1;
            memcpy(lm[i].cr, lm[i].r, 12);
            memcpy(lm[i].ca, lm[i].a, 8);
            lm_bit(c, "SetVisibility", 1);
        }
        for (int j = 0; j < 3; j++)
            lm[i].cr[j] += (lm[i].r[j] - lm[i].cr[j]) * e;
        for (int j = 0; j < 2; j++)
        {
            float d = fmodf(lm[i].a[j] - lm[i].ca[j] + 540, 360) - 180;
            lm[i].ca[j] += d * e;
        }
        float* z = wa_loc(lm[i].pawn);
        if (!z)
            continue;
        float cp = cosf(lm[i].ca[0] * .01745f),
              v[3] = {z[0] + lm[i].cr[0] + cp * cosf(lm[i].ca[1] * .01745f) * 28,
                      z[1] + lm[i].cr[1] + cp * sinf(lm[i].ca[1] * .01745f) * 28, z[2] + lm[i].cr[2] + sinf(lm[i].ca[0] * .01745f) * 28},
              r[3] = {lm[i].ca[0], lm[i].ca[1], 0};
        uint8_t* f = de_method(lm[i].lamp, "K2_SetActorLocationAndRotation");
        if (f)
        {
            uint8_t p[512] = {0};
            memcpy(p + ob_at(f, "NewLocation"), v, 12);
            memcpy(p + ob_at(f, "NewRotation"), r, 12);
            int tp = ob_parm(f, "bTeleport");
            if (tp > 0)
                p[tp] = 1;
            o_PE(lm[i].lamp, f, p);
        }
        static float si[8];
        static int su[8];
        if (fabsf(si[i] - lm[i].in) > .01f || su[i] != lm[i].uv || lm[i].was == 1)
        {
            si[i] = lm[i].in;
            su[i] = lm[i].uv;
            lm[i].was = 2;
            lm_num(c, "SetIntensity", lm[i].in);
            uint8_t q[32] = {0};
            float* k = (float*)q;
            k[0] = lm[i].uv ? .35f : 1;
            k[1] = lm[i].uv ? .1f : 1;
            k[2] = 1;
            k[3] = 1;
            q[16] = 1;
            de_call(c, "SetLightColor", q);
            lm_bit(c, "SetUseTemperature", !lm[i].uv);
        }
    }
}
