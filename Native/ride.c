// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void lm_num(uint8_t* c, const char* fn, float v);
static void lm_bit(uint8_t* c, const char* fn, int v);
static int lm_flag(uint8_t* o, const char* n, int v);
#define RD_LIGHT 1.6f
#define RD_P "/Game/Environment/Building/Downtown/Tower/Interior/SM_DT_TowerInterior_Elevator_"
static const float rd_c[3][4] = {{11166.2f, 4825.1f, 1350.6f, -70}, {245, -339.9f, 13100, -180}, {285.2f, -2616, 16130, 90}};
static const float rd_g[4][4] = {{0}, {-19.6f, -338.5f, 13100, 180}, {286.6f, -2338.1f, 16130, 90}, {-186.5f, -2338.1f, 16130, 90}};
static const float rd_b[3][3] = {{174.6f, -189, 104.4f}, {174.6f, -189, 141.8f}, {174.6f, -176.2f, 182.3f}};

typedef struct
{
    const char* m;
    int g;
    float l[3], sy, slide;
    int solid;
} RdP;

static const RdP rd_p[] = {
    {"Car_Floor", 0, {0, 0, 0}, 1, 0, 1},
    {"Car_Ceiling", 0, {0, 0, 0}, 1, 0, 1},
    {"Car_Wall01", 0, {0, 0, 0}, 1, 0, 1},
    {"Car_Wall02", 0, {0, 0, 0}, 1, 0, 1},
    {"Car_Wall03", 0, {0, 0, 0}, 1, 0, 1},
    {"Car_Wall04", 0, {0, 0, 0}, 1, 0, 1},
    {"Car_ButtonPanel", 0, {0, 0, 0}, 1, 0, 0},
    {"Car_Display", 0, {0, 0, 0}, 1, 0, 0},
    {"Car_DoorLeft01", 0, {14, 0, 0}, 1, -40, 1},
    {"Car_DoorLeft02", 0, {1, 0, 0}, 1, -108, 1},
    {"Car_DoorRight01", 0, {14, 0, 0}, 1, 40, 1},
    {"Car_DoorRight02", 0, {1, 0, 0}, 1, 108, 1},
    {"Car_Button", 0, {175, -189, 104.4f}, 1.4f, 0, 0},
    {"Car_Button", 0, {175, -189, 141.8f}, 1.4f, 0, 0},
    {"Car_Button", 0, {174.8f, -176.2f, 182.3f}, 1.4f, 0, 0},
    {"DoorLeft", 1, {0, 0, 0}, 1, 97, 1},
    {"DoorRight", 1, {0, 0, 0}, 1, -97, 1},
    {"CallButtonPanel", 1, {1, 226, 150}, 1, 0, 0},
    {"CallButtonUp", 1, {1, 226, 150}, 1, 0, 0},
    {"CallButtonDown", 1, {1, 226, 150}, 1, 0, 0},
    {"Doorframe", 2, {0, 0, 0}, 1, 0, 1},
    {"DoorLeft", 2, {11.7f, .9f, 0}, .95f, 97, 1},
    {"DoorRight", 2, {12.8f, 2, 0}, .95f, -97, 1},
    {"DoorSign", 2, {.1f, 6.4f, 348.5f}, 1, 0, 0},
    {"CallButtonPanel", 2, {17, 212.9f, 160.3f}, 1, 0, 0},
    {"CallButtonUp", 2, {17, 212.9f, 160.3f}, 1, 0, 0},
    {"CallButtonDown", 2, {17, 212.9f, 160.3f}, 1, 0, 0},
    {"CallButtonPanel", 2, {17, 258.1f, 160.6f}, 1, 0, 0},
    {"CallButtonUp", 2, {17, 258.1f, 160.6f}, 1, 0, 0},
    {"CallButtonDown", 2, {17, 258.1f, 160.6f}, 1, 0, 0},
    {"Doorframe", 3, {0, 0, 0}, 1, 0, 1},
    {"DoorLeft", 3, {12, 1.1f, 0}, .95f, 0, 1},
    {"DoorRight", 3, {10.7f, 2.3f, 0}, .95f, 0, 1},
    {"DoorSign", 3, {.1f, -8.2f, 348.5f}, 1, 0, 0},
};
#define RD_N ((int)(sizeof rd_p / sizeof rd_p[0]))
static const float rd_cb[3][3] = {{0}, {2, 226, 150}, {19, 212.9f, 160.3f}};
static uint8_t *rd_o[RD_N], *rd_car, *rd_w, *rd_snd;
static int rd_st, rd_fl, rd_to, rd_did, rd_down;
static DWORD rd_t;
static float rd_open, rd_T[4];
static int rd_q = -1, rd_say, rd_hn;
static float rd_oz;
static uint8_t* rd_h[40];

static void rd_at(const float* T, const float* l, float* v)
{
    float a = T[3] * .0174533f, c = cosf(a), s = sinf(a);
    v[0] = T[0] + l[0] * c - l[1] * s;
    v[1] = T[1] + l[0] * s + l[1] * c;
    v[2] = T[2] + l[2];
}

static void rd_in(const float* T, const float* v, float* l)
{
    float a = T[3] * .0174533f, c = cosf(a), s = sinf(a), x = v[0] - T[0], y = v[1] - T[1];
    l[0] = x * c + y * s;
    l[1] = -x * s + y * c;
    l[2] = v[2] - T[2];
}

static int rd_inside(const float* T, const float* v)
{
    float l[3];
    rd_in(T, v, l);
    return l[0] > -195 && l[0] < 235 && fabsf(l[1]) < 218 && l[2] > -30 && l[2] < 330;
}

static void rd_move(uint8_t* o, const float* v, float yaw)
{
    static uint8_t* f;
    static int a, b;
    if (!o || !obj_alive(o))
        return;
    if (!f)
    {
        f = de_method(o, "K2_SetActorLocationAndRotation");
        if (!f)
            return;
        a = ob_at(f, "NewLocation");
        b = ob_at(f, "NewRotation");
    }
    uint8_t p[512] = {0};
    float r[3] = {0, yaw, 0};
    memcpy(p + a, v, 12);
    memcpy(p + b, r, 12);
    o_PE(o, f, p);
}

static uint8_t* rd_lamp;

static void rd_put(int all)
{
    if (all && rd_lamp && obj_alive(rd_lamp))
    {
        float l[3] = {0, 0, 255}, v[3];
        rd_at(rd_T, l, v);
        rd_move(rd_lamp, v, 0);
    }
    for (int i = 0; i < RD_N; i++)
    {
        const RdP* a = &rd_p[i];
        if (!rd_o[i] || (!all && !a->slide) || (all == 2 && a->g))
            continue;
        const float* T = a->g ? rd_g[a->g] : rd_T;
        float op = a->g == 0 || a->g == rd_fl ? rd_open : 0;
        op = op * op * (3 - 2 * op);
        float l[3] = {a->l[0] - (a->g == 2 && a->slide ? (op > .06f ? 10.f : op * 166) : 0), a->l[1] + a->slide * op, a->l[2]}, v[3];
        rd_at(T, l, v);
        rd_move(rd_o[i], v, T[3]);
    }
}

static void rd_sound(const char* n, int loop)
{
    char p[200];
    snprintf(p, 200, "/Game/WwiseAudio/Events/SFX/Ch2/TM4/AKe_Play_SX_TM4_Elevator_%s.AKe_Play_SX_TM4_Elevator_%s", n, n);
    uint8_t* e = de_load_asset(p);
    uint8_t* g = de_object("Default__AkGameplayStatics");
    uint8_t* f = g ? de_method(g, loop ? "SpawnAkComponentAtLocation" : "PostEventAtLocation") : NULL;
    if (!e || !f)
    {
        return;
    }
    _Alignas(16) uint8_t q[256] = {0};
    float l[3] = {190, 0, 200}, v[3];
    rd_at(rd_T, l, v);
    *(uint8_t**)(q + ob_at(f, "WorldContextObject")) = gu_pawn();
    *(uint8_t**)(q + ob_at(f, "AkEvent")) = e;
    memcpy(q + ob_at(f, "Location"), v, 12);
    if (loop)
        q[ob_at(f, "AutoPost")] = 1;
    o_PE(g, f, q);
    int r = ob_at(f, "ReturnValue");
    if (loop)
        rd_snd = *(uint8_t**)(q + r);
}

static void rd_quiet(void)
{
    if (rd_snd && obj_alive(rd_snd))
    {
        uint8_t p[32] = {0};
        de_call(rd_snd, "Stop", p);
    }
    rd_snd = NULL;
}

static void rd_shake(void)
{
    uint8_t* c = de_load("/Game/Blueprints/Interactables/Weapons/Melee/FirstPerson/BP_FP_Sever_CameraShake01.BP_FP_Sever_CameraShake01_C");
    uint8_t* f = de_method(gu_pc(), "PlaySDICameraShake");
    if (!c || !f)
        return;
    uint8_t p[64] = {0};
    *(uint8_t**)p = c;
    o_PE(gu_pc(), f, p);
}

static void rd_fade(float a, float b, float d)
{
    uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
    uint8_t* f = cm && obj_alive(cm) ? de_method(cm, "StartCameraFade") : NULL;
    if (!f)
        return;
    uint8_t p[96] = {0};
    *(float*)(p + ob_at(f, "FromAlpha")) = a;
    *(float*)(p + ob_at(f, "ToAlpha")) = b;
    *(float*)(p + ob_at(f, "Duration")) = d;
    float c[4] = {0, 0, 0, 1};
    memcpy(p + ob_at(f, "Color"), c, 16);
    p[ob_at(f, "bHoldWhenFinished")] = b > 0;
    o_PE(cm, f, p);
}

static void rd_turn(float d)
{
    uint8_t* pc = gu_pc();
    uint8_t* me = gu_pawn();
    if (!pc || !me)
        return;
    float r[4] = {0};
    de_call(pc, "GetControlRotation", r);
    r[1] += d;
    uint8_t p[64] = {0};
    memcpy(p, r, 12);
    de_call(pc, "SetControlRotation", p);
    if (!g_is_flat)
    {
        uint8_t q[64] = {0};
        de_call(me, "K2_GetActorRotation", q);
        float* a = (float*)q;
        a[1] += d;
        memset(p, 0, 64);
        memcpy(p, a, 12);
        p[12] = 1;
        de_call(me, "K2_SetActorRotation", p);
    }
}

static void rd_hide(uint8_t* o)
{
    uint8_t p[16] = {1};
    de_call(o, "SetActorHiddenInGame", p);
    memset(p, 0, 16);
    de_call(o, "SetActorEnableCollision", p);
}

static int el_tl_busy(void);

static int rd_find(void)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), h = 0;
    char a[100];
    rd_car = NULL;
    uint8_t* hid[40];
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        int sm = cb_is(o, "StaticMeshActor");
        if (!sm && !cb_is(o, "BP_PullApart_Elevator_Doors_C"))
            continue;
        if (actor_world(o) != rd_w)
            continue;
        if (!sm)
        {
            if (h < 40)
                hid[h++] = o;
            continue;
        }
        uint8_t* c = de_member(o, "StaticMeshComponent");
        uint8_t* m = c ? de_member(c, "StaticMesh") : NULL;
        if (!m)
            continue;
        cb_name(m, a);
        if (!strstr(a, "Elevator"))
            continue;
        float* z = wa_loc(o);
        if (strstr(a, "Car_Floor"))
            rd_car = o;
        if (strstr(a, "Elevators_Merged") || strstr(a, "Elevator_Car_") ||
            ((strstr(a, "Elevator_DoorLeft") || strstr(a, "Elevator_DoorRight")) && z && fabsf(z[2] - 13100) < 40 &&
             fabsf(z[0] + 19.6f) < 40 && fabsf(z[1] + 338) < 200))
        {
            if (h < 40)
                hid[h++] = o;
        }
    }
    if (!rd_car)
        return 0;
    float* z = wa_loc(rd_car);
    if (!z || z[2] < 13169)
        return 0;
    {
        static float lz;
        static uint8_t* lc;
        static DWORD lw;
        DWORD nw = GetTickCount();
        if (lc != rd_car || lz != z[2])
        {
            lc = rd_car;
            lz = z[2];
            lw = nw;
        }
        if (nw - lw < 1500 || el_tl_busy())
            return 0;
    }
    {
        static float mz;
        static DWORD mw;
        uint8_t* me = gu_pawn();
        float* q = me ? wa_loc(me) : NULL;
        DWORD nw = GetTickCount();
        if (q && fabsf(q[0] - rd_c[1][0]) < 260 && fabsf(q[1] - rd_c[1][1]) < 260 && q[2] < 14600)
        {
            if (fabsf(q[2] - mz) > 3)
            {
                mz = q[2];
                mw = nw;
            }
            if (nw - mw < 1500)
                return 0;
        }
    }
    int pent = 0;
    for (int i = 0; i < h; i++)
    {
        uint8_t* c = de_member(hid[i], "StaticMeshComponent");
        uint8_t* m = c ? de_member(c, "StaticMesh") : NULL;
        if (m && strstr(cb_name(m, a), "Merged"))
            pent = 1;
    }
    if (!pent)
    {
        static DWORD s;
        if (GetTickCount() - s > 5000)
        {
            s = GetTickCount();
        }
        return 0;
    }
    rd_hn = h;
    memcpy(rd_h, hid, sizeof hid);
    return 1;
}

static void rd_build(void)
{
    uint8_t* sc = de_object("StaticMeshActor");
    int n = 0;
    if (!sc)
        return;
    for (int i = 0; i < RD_N; i++)
    {
        const RdP* a = &rd_p[i];
        char p[220];
        snprintf(p, 220, RD_P "%s.SM_DT_TowerInterior_Elevator_%s", a->m, a->m);
        uint8_t* m = de_load_asset(p);
        const float* T = a->g ? rd_g[a->g] : rd_T;
        float v[3];
        rd_at(T, a->l, v);
        int bt = !strcmp(a->m, "Car_Button");
        float t[9] = {v[0], v[1], v[2], 0, T[3], 0, 1, a->sy, bt ? a->sy : 1};
        uint8_t* o = m ? tr_spawn(sc, t, 1) : NULL;
        uint8_t* k = o ? de_member(o, "StaticMeshComponent") : NULL;
        if (!k)
        {
            continue;
        }
        uint8_t q[32] = {0};
        q[0] = 2;
        de_call(k, "SetMobility", q);
        memset(q, 0, 32);
        *(uint8_t**)q = m;
        de_call(k, "SetStaticMesh", q);
        memset(q, 0, 32);
        uint64_t nm = gu_name(a->solid ? "BlockAll" : "NoCollision");
        memcpy(q, &nm, 8);
        de_call(k, "SetCollisionProfileName", q);
        if (bt)
        {
            uint8_t* mi = de_load_asset("/Game/Environment/Building/Downtown/Tower/Interior/"
                                        "MI_DT_TowerInterior_Elevator_Car_ON.MI_DT_TowerInterior_Elevator_Car_ON");
            uint8_t z[32] = {0};
            *(uint8_t**)(z + 8) = mi;
            if (mi)
                de_call(k, "SetMaterial", z);
        }
        rd_o[i] = o;
        n++;
    }
}

static uint8_t* rd_lamp;

static void rd_light(uint8_t* me)
{
    uint8_t* k = de_object("PointLight");
    uint8_t* o = k ? gu_spawn(me, k) : NULL;
    uint8_t* c = o ? de_member(o, "PointLightComponent") : NULL;
    if (!c)
        c = o ? de_member(o, "LightComponent") : NULL;
    rd_lamp = o;
    if (!c)
    {
        return;
    }
    lm_bit(c, "SetMobility", 2);
    lm_bit(o, "SetReplicates", 0);
    lm_flag(c, "bUseInverseSquaredFalloff", 0);
    int io = cb_prop(c, "Intensity");
    if (io)
        *(float*)(c + io) = 1;
    lm_bit(c, "SetCastShadows", 0);
    lm_num(c, "SetIntensity", RD_LIGHT);
    lm_num(c, "SetAttenuationRadius", 330);
    lm_num(c, "SetTemperature", 4300);
    lm_bit(c, "SetUseTemperature", 1);
    uint8_t p[16] = {1, 1, 1};
    de_call(c, "SetLightingChannels", p);
}

static void rd_begin(int to)
{
    if (rd_st != 2 || to == rd_fl)
        return;
    rd_to = to;
    rd_st = 3;
    rd_t = GetTickCount();
    rd_did = 0;
    rd_sound("Button", 0);
}

static void rd_ground(int open);

static void rd_hear(int to, int go)
{
    if (!g_client || to < 0 || to > 2)
        return;
    if (go == 4)
    {
        rd_say = 1;
        return;
    }
    if (go > 1)
    {
        rd_ground(go == 3);
        return;
    }
    if (go)
        rd_q = to;
    else if (rd_st == 2 && rd_fl != to && to > 0)
    {
        rd_fl = to;
        memcpy(rd_T, rd_c[to], 16);
        rd_move(rd_car, rd_T, rd_T[3]);
        rd_put(1);
    }
}

static void rd_swap(uint8_t* me)
{
    float o[4], n[4];
    memcpy(o, rd_T, 16);
    memcpy(n, rd_c[rd_to], 16);
    float* z = wa_loc(me);
    int mine = 0;
    if (!g_client)
    {
        uint8_t* l[8];
        int k = cb_players(me, l);
        if (k < 1)
        {
            l[0] = me;
            k = 1;
        }
        for (int i = 0; i < k; i++)
        {
            float* q = wa_loc(l[i]);
            if (!q || !rd_inside(o, q))
                continue;
            float a[3], v[3];
            rd_in(o, q, a);
            if (a[0] > 150)
                a[0] = 150;
            rd_at(n, a, v);
            wa_put(l[i], v[0], v[1], v[2]);
            if (l[i] == me)
                mine = 1;
        }
    }
    else
        mine = z && rd_inside(n, z);
    memcpy(rd_T, n, 16);
    rd_move(rd_car, n, n[3]);
    rd_fl = rd_to;
    rd_put(1);
    if (mine)
        rd_turn(n[3] - o[3]);
    if (rd_snd)
    {
        rd_quiet();
        rd_sound("Loop", 1);
    };
}

static void rd_ground(int open)
{
    uint8_t* sc = NULL;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t* w = actor_world(gu_pawn());
    uint8_t p[32] = {0};
    uint64_t e = gu_name(open ? "RE_OpenEleDoors" : "RE_CloseEleDoors");
    int n = 0;
    for (int i = 0; i < nn; i++)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "LevelScriptActor") || actor_world(o) != w)
            continue;
        sc = o;
        memcpy(p, &e, 8);
        de_call(sc, "RemoteEvent", p);
        n++;
        break;
    };
}

static void wd_tick(uint8_t* me, uint8_t* w);

static void rd_tick(uint8_t* me, uint8_t* w, DWORD now)
{
    if (w != rd_w)
    {
        rd_w = w;
        rd_st = 0;
        rd_car = NULL;
        memset(rd_o, 0, sizeof rd_o);
        rd_snd = NULL;
        rd_fl = 0;
        rd_open = 0;
        rd_q = -1;
        rd_say = 0;
        rd_hn = 0;
        rd_lamp = NULL;
    }
    static DWORD lt, up;
    float dt = (now - lt) * .001f;
    lt = now;
    if (dt > .1f)
        dt = .1f;
    if (tw_mode != 2)
        return;
    float* z = wa_loc(me);
    if (rd_st == 0)
    {
        if (now - up < 700)
            return;
        up = now;
        if (!rd_find())
            return;
        memcpy(rd_T, rd_c[1], 16);
        rd_oz = wa_loc(rd_car)[2];
        rd_fl = 1;
        rd_open = 0;
        rd_build();
        rd_light(me);
        rd_put(2);
        rd_st = 1;
        rd_t = now;
        rd_did = 0;
        return;
    }
    if (!obj_alive(rd_car))
        return;
    if (rd_st == 1)
    {
        DWORD e = now - rd_t;
        float o[4];
        memcpy(o, rd_T, 16);
        o[2] = rd_oz;
        int in = z && (rd_inside(o, z) || rd_inside(rd_T, z));
        if (g_client)
        {
            if (rd_did == 0 && (rd_say || e > 9000))
            {
                rd_did = 1;
                rd_t = now;
                if (in)
                    rd_fade(0, 1, .12f);
                for (int i = 0; i < rd_hn; i++)
                    if (rd_h[i] && obj_alive(rd_h[i]))
                        rd_hide(rd_h[i]);
                return;
            }
            if (rd_did == 1 && e > 900)
            {
                if (in)
                    rd_fade(1, 0, .4f);
                rd_did = 2;
            }
        }
        else
        {
            if (rd_did == 0 && e > 1600)
            {
                rd_did = 1;
                if (in)
                    rd_fade(0, 1, .25f);
                if (g_hosting)
                    tk_post("V|Z|1|4");
            }
            if (rd_did == 1 && e > 1950)
            {
                rd_did = 2;
                for (int i = 0; i < rd_hn; i++)
                    if (rd_h[i] && obj_alive(rd_h[i]))
                        rd_hide(rd_h[i]);
                uint8_t* l[8];
                int k = cb_players(me, l);
                if (k < 1)
                {
                    l[0] = me;
                    k = 1;
                }
                for (int i = 0; i < k; i++)
                {
                    float* q = wa_loc(l[i]);
                    if (!q || q[2] < 6000 || q[2] > 14600)
                        continue;
                    float u[3], v[3], c[3];
                    rd_in(rd_T, q, c);
                    if (c[0] < -195 || c[0] > 235 || fabsf(c[1]) > 218)
                        continue;
                    c[0] = c[0] > 140 ? 140 : c[0] < -120 ? -120 : c[0];
                    c[1] = c[1] > 150 ? 150 : c[1] < -150 ? -150 : c[1];
                    c[2] = 96;
                    rd_at(rd_T, c, v);
                    memcpy(u, q, 12);
                    wa_put(l[i], v[0], v[1], v[2]);
                }
            }
            if (rd_did == 2 && e > 2600)
            {
                rd_did = 3;
                if (in)
                    rd_fade(1, 0, .4f);
            }
        }
        if (g_client ? rd_did < 2 : rd_did < 3)
            return;
        rd_st = 2;
        if (tw_next == 2)
        {
            tw_next = 0;
            if (!g_client)
            {
                if (g_hosting)
                    tk_post("V|Z|2|1");
                rd_begin(2);
            }
        }
        else
        {
            rd_sound("Bell", 0);
            rd_sound("DoorOpen", 0);
        }
        return;
    }
    if (rd_st == 2)
    {
        if (rd_q >= 0)
        {
            int to = rd_q;
            rd_q = -1;
            rd_begin(to);
            return;
        }
        if (rd_open < 1)
        {
            rd_open += dt / 1.6f;
            if (rd_open > 1)
                rd_open = 1;
            rd_put(0);
        }
        static DWORD s;
        if (g_hosting && now - s > 4000)
        {
            s = now;
            char m[40];
            snprintf(m, 40, "V|Z|%d|0", rd_fl);
            tk_post(m);
        }
        return;
    }
    DWORD e = now - rd_t;
    if (e > 300 && rd_open > 0)
    {
        if (rd_did < 1)
        {
            rd_did = 1;
            rd_sound("DoorClose", 0);
        }
        rd_open -= dt / 1.4f;
        if (rd_open < 0)
            rd_open = 0;
        rd_put(0);
    }
    if (rd_did < 1 && e > 300)
        rd_did = 1;
    int in = z && rd_inside(rd_T, z);
    if (e > 2000 && rd_did < 2)
    {
        rd_did = 2;
        rd_sound("Start", 0);
        rd_sound("Loop", 1);
        if (in)
            rd_shake();
    }
    if (rd_to == 0)
    {
        if (e > 4200 && rd_did < 3)
        {
            rd_did = 3;
            rd_quiet();
            if (!g_client)
            {
                rd_down = 1;
                tw_mode = 0;
                ex_go(13);
            }
        }
        return;
    }
    if (e > 4350 && rd_did < 3)
    {
        rd_did = 3;
        if (in)
            rd_fade(0, 1, .12f);
    }
    if (rd_did < 4 && e > 3000)
    {
        int go = !g_client ? e > 4550 : z && rd_inside(rd_c[rd_to], z) ? 1 : in ? e > 7000 : e > 4550;
        if (go)
        {
            if (rd_did < 3 && in)
                rd_fade(0, 1, .01f);
            rd_swap(me);
            rd_did = 4;
            rd_fade(1, 0, .25f);
        }
        else
            return;
    }
    if (rd_did == 4 && e > 7200)
    {
        rd_did = 5;
        rd_quiet();
        rd_sound("Stop", 0);
        if (in)
            rd_shake();
    }
    if (rd_did == 5 && e > 8000)
    {
        rd_did = 6;
        rd_sound("Bell", 0);
        rd_sound("DoorOpen", 0);
        rd_st = 2;
    }
}
