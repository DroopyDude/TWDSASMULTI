// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void lm_num(uint8_t* c, const char* fn, float v);
static void lm_bit(uint8_t* c, const char* fn, int v);
static int lm_flag(uint8_t* o, const char* n, int v);
#define RD_LIGHT 5.f
#define RD_P "/Game/Environment/Building/Downtown/Tower/Interior/SM_DT_TowerInterior_Elevator_"
static const float rd_c[3][4] = {{11166.2f, 4825.1f, 1350.6f, -70}, {245, -339.9f, 13100, -180}, {285.2f, -2616, 16130, 90}};
static const float rd_g[4][4] = {{0}, {-19.6f, -338.5f, 13100, 180}, {286.6f, -2338.1f, 16130, 90}, {-186.5f, -2338.1f, 16130, 90}};

typedef struct
{
    const char* m;
    int g;
    float l[3], sy, slide;
    int solid;
} RdP;

static uint8_t* el_mem(uint8_t* o, const char* name);
static int el_need, el_n;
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
#define RD_COLS 4
#define RD_ROWS 10
static const float rd_by[RD_COLS] = {-189.f, -180.6f, -172.f, -163.3f},
                   rd_bz[RD_ROWS] = {104.4f, 111.8f, 119.3f, 126.8f, 134.3f, 141.8f, 149.3f, 156.6f, 164.1f, 171.8f};
static uint8_t *rd_o[2][RD_N], *rd_w, *rd_snd, *rd_lamp[2];
static int rd_st, rd_fl, rd_to, rd_did, rd_down, rd_visit = -1, rd_ear = 1, rd_open_now, rd_all, rd_last;
static DWORD rd_t, rd_free, rd_came;
static float rd_open[3];

static struct
{
    int on, in;
    DWORD t;
} rd_call[3];

static struct
{
    uint8_t* p;
    DWORD t;
} rd_seen[8];

static uint8_t* rd_old[48];
static int rd_no;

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

static void rd_put(int f, int all)
{
    if (f < 1 || f > 2)
        return;
    float op = rd_open[f];
    op = op * op * (3 - 2 * op);
    for (int i = 0; i < RD_N; i++)
    {
        const RdP* a = &rd_p[i];
        int gf = a->g == 1 ? 1 : a->g ? 2 : 0;
        if ((gf && gf != f) || (!all && !a->slide))
            continue;
        uint8_t* o = rd_o[gf ? 0 : f - 1][i];
        if (!o)
            continue;
        const float* T = a->g ? rd_g[a->g] : rd_c[f];
        float p = a->g == 3 ? 0 : op;
        float l[3] = {a->l[0] - (a->g == 2 && a->slide ? (p > .06f ? 10.f : p * 166) : 0), a->l[1] + a->slide * p, a->l[2]}, v[3];
        rd_at(T, l, v);
        rd_move(o, v, T[3]);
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
    rd_at(rd_c[rd_ear], l, v);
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

static void rd_look(float yaw)
{
    uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
    float r[4] = {0};
    if (!cm || !obj_alive(cm) || !de_call(cm, "GetCameraRotation", r))
        return;
    rd_turn(yaw - r[1]);
}

static void rd_hide(uint8_t* o)
{
    uint8_t p[16] = {1};
    de_call(o, "SetActorHiddenInGame", p);
    memset(p, 0, 16);
    de_call(o, "SetActorEnableCollision", p);
}

static void rd_light(uint8_t* me, int f)
{
    uint8_t* k = de_object("PointLight");
    uint8_t* o = k ? gu_spawn(me, k) : NULL;
    uint8_t* c = o ? de_member(o, "PointLightComponent") : NULL;
    if (!c)
        c = o ? de_member(o, "LightComponent") : NULL;
    rd_lamp[f - 1] = o;
    if (!c)
    {
        return;
    }
    lm_flag(c, "bUseInverseSquaredFalloff", 0);
    int io = cb_prop(c, "Intensity");
    if (io)
        *(float*)(c + io) = 1;
    lm_bit(c, "SetMobility", 2);
    lm_bit(o, "SetReplicates", 0);
    lm_bit(c, "SetCastShadows", 0);
    lm_num(c, "SetIntensity", RD_LIGHT);
    lm_num(c, "SetAttenuationRadius", 420);
    lm_num(c, "SetLightFalloffExponent", 2);
    lm_num(c, "SetTemperature", 4300);
    lm_bit(c, "SetUseTemperature", 1);
    uint8_t p[16] = {1, 1, 1};
    de_call(c, "SetLightingChannels", p);
    {
        float l[3] = {0, 0, 255}, v[3];
        rd_at(rd_c[f], l, v);
        rd_move(o, v, 0);
    }
}

static uint8_t* rd_part(const RdP* a, const float* T)
{
    uint8_t* sc = de_object("StaticMeshActor");
    char p[220];
    snprintf(p, 220, RD_P "%s.SM_DT_TowerInterior_Elevator_%s", a->m, a->m);
    uint8_t* m = de_load_asset(p);
    float v[3];
    rd_at(T, a->l, v);
    float t[9] = {v[0], v[1], v[2], 0, T[3], 0, 1, a->sy, 1};
    uint8_t* o = sc && m ? tr_spawn(sc, t, 1) : NULL;
    uint8_t* k = o ? de_member(o, "StaticMeshComponent") : NULL;
    if (!k)
    {
        return NULL;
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
    return o;
}

static uint8_t* rd_box(const float* c, const float* s)
{
    static uint8_t* m;
    if (!m || !obj_alive(m))
        m = de_load_asset("/Engine/BasicShapes/Cube.Cube");
    uint8_t* sc = de_object("StaticMeshActor");
    float t[9] = {c[0], c[1], c[2], 0, 0, 0, s[0] / 100, s[1] / 100, s[2] / 100};
    uint8_t* o = sc && m ? tr_spawn(sc, t, 1) : NULL;
    uint8_t* k = o ? de_member(o, "StaticMeshComponent") : NULL;
    if (!k)
        return NULL;
    uint8_t q[32] = {0};
    q[0] = 2;
    de_call(k, "SetMobility", q);
    memset(q, 0, 32);
    *(uint8_t**)q = m;
    de_call(k, "SetStaticMesh", q);
    memset(q, 0, 32);
    uint64_t nm = gu_name("BlockAll");
    memcpy(q, &nm, 8);
    de_call(k, "SetCollisionProfileName", q);
    memset(q, 0, 16);
    q[0] = 1;
    de_call(o, "SetActorHiddenInGame", q);
    return o;
}

static uint8_t* rd_piece(const char* mesh, const char* mat, const float* t)
{
    uint8_t* m = de_load_asset(mesh);
    uint8_t* x = de_load_asset(mat);
    uint8_t* sc = de_object("StaticMeshActor");
    uint8_t* o = sc && m ? tr_spawn(sc, t, 1) : NULL;
    uint8_t* k = o ? de_member(o, "StaticMeshComponent") : NULL;
    if (!k)
        return NULL;
    uint8_t q[32] = {0};
    q[0] = 2;
    de_call(k, "SetMobility", q);
    memset(q, 0, 32);
    *(uint8_t**)q = m;
    de_call(k, "SetStaticMesh", q);
    memset(q, 0, 32);
    uint64_t nm = gu_name("NoCollision");
    memcpy(q, &nm, 8);
    de_call(k, "SetCollisionProfileName", q);
    memset(q, 0, 32);
    de_call(k, "SetCastShadow", q);
    if (x)
    {
        memset(q, 0, 32);
        *(uint8_t**)(q + 8) = x;
        de_call(k, "SetMaterial", q);
    }
    return o;
}

static void rd_gold(const float* T)
{
    float l[3] = {173.7f, -176.2f, 182.3f}, v[3];
    rd_at(T, l, v);
    float t[9] = {v[0], v[1], v[2], 90, T[3], 0, .036f, .036f, .012f};
    uint8_t* o =
        rd_piece("/Engine/BasicShapes/Cylinder.Cylinder", "/Game/Environment/Prop/Decor_01/Statues/M_Metal_Gold_Inst.M_Metal_Gold_Inst", t);
}

static void rd_build(uint8_t* me)
{
    int n = 0, all = 0;
    for (int i = 0; i < RD_N; i++)
        for (int f = 1; f < 3; f++)
        {
            const RdP* a = &rd_p[i];
            if (a->g && f > 1)
                continue;
            all++;
            uint8_t* o = rd_part(a, a->g ? rd_g[a->g] : rd_c[f]);
            rd_o[f - 1][i] = o;
            n += o != NULL;
        }
    rd_light(me, 1);
    rd_light(me, 2);
    rd_gold(rd_c[1]);
    rd_gold(rd_c[2]);
    rd_open[1] = rd_open[2] = 0;
    rd_put(1, 1);
    rd_put(2, 1);
}

static int rd_clean(void)
{
    int i = 0;
    uint8_t* o;
    char a[100];
    while ((o = gx_next(&i, CX("StaticMeshActor", 1))))
    {
        if (!obj_live(o) || actor_world(o) != rd_w || rd_no >= 48)
            continue;
        uint8_t* c = de_member(o, "StaticMeshComponent");
        uint8_t* m = c ? de_member(c, "StaticMesh") : NULL;
        if (!m)
            continue;
        cb_name(m, a);
        if (!strstr(a, "Elevator"))
            continue;
        int mine = 0;
        for (int k = 0; k < RD_N; k++)
            if (rd_o[0][k] == o || rd_o[1][k] == o)
                mine = 1;
        for (int k = 0; k < rd_no; k++)
            if (rd_old[k] == o)
                mine = 1;
        if (mine)
            continue;
        float* z = wa_loc(o);
        int pent = strstr(a, "Elevators_Merged") != NULL;
        if (pent || strstr(a, "Elevator_Car_") ||
            ((strstr(a, "Elevator_DoorLeft") || strstr(a, "Elevator_DoorRight")) && z && fabsf(z[2] - 13100) < 40 &&
             fabsf(z[0] + 19.6f) < 40 && fabsf(z[1] + 338) < 200))
        {
            rd_hide(o);
            rd_old[rd_no++] = o;
            if (pent)
                rd_all |= 1;
            if (strstr(a, "Car_Floor"))
                rd_all |= 2;
        }
    }
    i = 0;
    while ((o = gx_next(&i, CX("BP_PullApart_Elevator_Doors_C", 1))))
    {
        int had = 0;
        for (int k = 0; k < rd_no; k++)
            if (rd_old[k] == o)
                had = 1;
        if (had || !obj_live(o) || actor_world(o) != rd_w || rd_no >= 48)
            continue;
        rd_hide(o);
        rd_old[rd_no++] = o;
        rd_all |= 4;
    }
    return (rd_all & 3) == 3;
}

static int rd_car(const float* z)
{
    return !z ? 0 : rd_inside(rd_c[1], z) ? 1 : rd_inside(rd_c[2], z) ? 2 : 0;
}

static int rd_story(const float* z)
{
    return z && z[2] < 13000 && z[2] > 7000 && fabsf(z[0] - rd_c[1][0]) < 400 && fabsf(z[1] - rd_c[1][1]) < 400;
}

static void rd_face(uint8_t* me)
{
    float* z = wa_loc(me);
    int c = rd_car(z);
    if (!c && rd_story(z))
        c = 3;
    if (!c)
    {
        static DWORD t;
        static int out;
        DWORD now = GetTickCount();
        if (rd_last && !out)
        {
            out = 1;
            t = now;
        }
        if (out && now - t > 400)
        {
            rd_last = 0;
            out = 0;
        }
        return;
    }
    if (rd_st == 1 && c < 3 && (rd_last == 3 || !rd_last))
    {
        rd_look(rd_c[c][3]);
        rd_last = c;
        rd_ear = c;
    }
    if (rd_last && c != rd_last && c < 3)
    {
        float a = rd_c[rd_last == 3 ? 1 : rd_last][3], b = rd_c[c][3];
        if (a != b)
            rd_turn(b - a);
        if (rd_snd && rd_ear != c)
        {
            rd_ear = c;
            rd_quiet();
            rd_sound("Loop", 1);
        }
        rd_ear = c;
    }
    rd_last = c;
}

static int kz_loose(uint8_t* o, uint8_t* w);
static int kz_move(uint8_t* o, const float* v, const float* r);
static DWORD rd_hop;

static void rd_swap(uint8_t* me, int a, int b)
{
    rd_hop = GetTickCount();
    uint8_t* l[8];
    int k = cb_players(me, l), n = 0;
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    const float *A = rd_c[a], *B = rd_c[b];
    float d = B[3] - A[3];
    for (int i = 0; i < k; i++)
    {
        float* q = wa_loc(l[i]);
        if (!q || !rd_inside(A, q))
            continue;
        float u[3], v[3];
        rd_in(A, q, u);
        if (u[0] > 150)
            u[0] = 150;
        rd_at(B, u, v);
        int r = wa_put(l[i], v[0], v[1], v[2]);
        n++;
    }
    int i = 0, c = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("SDIInventoryActor", 1))))
    {
        float* q = obj_live(o) && actor_world(o) == rd_w ? wa_loc(o) : NULL;
        if (!q || !rd_inside(A, q) || !kz_loose(o, rd_w))
            continue;
        float u[3], v[3], r[4] = {0};
        rd_in(A, q, u);
        rd_at(B, u, v);
        v[2] += 2;
        de_call(o, "K2_GetActorRotation", r);
        r[1] += d;
        kz_move(o, v, r);
        c++;
    };
}

static void rd_begin(int to)
{
    if (rd_st != 2 || to == rd_fl || to < 0 || to > 2)
        return;
    rd_to = to;
    rd_st = 3;
    rd_t = GetTickCount();
    rd_did = 0;
    float* z = wa_loc(gu_pawn());
    int c = rd_car(z);
    rd_ear = c ? c : rd_fl;
}

static void rd_ground(int open);

static void rd_hear(int to, int go)
{
    if (!g_client || to < 0 || to > 2)
        return;
    if (go == 2 || go == 3)
    {
        rd_ground(go == 3);
        return;
    }
    if (!to && go != 1)
        return;
    if (rd_visit != 1)
    {
        rd_visit = 1;
    }
    if (go == 5)
    {
        if (rd_st < 2)
            rd_fl = to;
    }
    else if (go == 6)
    {
        if (rd_st < 2)
            rd_fl = to;
        rd_open_now = 1;
    }
    else if (go == 1)
    {
        if (rd_st < 2)
        {
            rd_open_now = 1;
            return;
        }
        if (rd_st == 2)
            rd_begin(to);
    }
    else if (!go)
    {
        if (rd_st < 2)
        {
            rd_fl = to;
            rd_open_now = 1;
        }
        else if (rd_st == 2 && rd_fl != to)
        {
            rd_open[rd_fl] = 0;
            rd_put(rd_fl, 0);
            rd_fl = to;
        }
    }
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
    for (int i = cx_at(CX("LevelScriptActor", 1), 0); i < nn; i = cx_at(CX("LevelScriptActor", 1), i + 1))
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

static void rd_tell(int a, int b)
{
    if (!g_hosting)
        return;
    char m[40];
    snprintf(m, 40, "V|Z|%d|%d", a, b);
    tk_post(m);
}

static int rd_everyone(uint8_t* me, const float* T, int* in)
{
    uint8_t* l[8];
    int k = cb_players(me, l), al = 0;
    *in = 0;
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    for (int j = 0; j < k; j++)
    {
        float* e = wa_loc(l[j]);
        if (!e || tg_dead(l[j]))
            continue;
        al++;
        if (rd_inside(T, e))
            ++*in;
    }
    return al;
}

static void rd_ask(int to, int in)
{
    if (to < 0 || to > 2 || rd_st < 2)
        return;
    if (rd_st == 2 ? to == rd_fl : to == rd_to)
        return;
    if (!rd_call[to].on)
        rd_call[to].t = GetTickCount();
    rd_call[to].on = 1;
    if (in && rd_st == 2)
        rd_call[to].in = 1;
}

static void tw_note(const char* s);

static void rd_plan(uint8_t* me, DWORD now)
{
    if (g_client || rd_st != 2 || rd_open[rd_fl] < 1)
        return;
    if (!rd_free)
        rd_free = now;
    int in, al = rd_everyone(me, rd_c[rd_fl], &in), o = 3 - rd_fl;
    if (rd_call[0].on)
    {
        rd_call[0].on = rd_call[0].in = 0;
        if (in < al)
        {
            char m[90];
            snprintf(m, 90, "All players must be in the elevator: %d/%d", in, al);
            tw_note(m);
        }
        else
        {
            rd_tell(0, 1);
            rd_begin(0);
            return;
        }
    }
    if (!rd_call[o].on)
        return;
    DWORD f = (int)(rd_call[o].t - rd_free) > 0 ? rd_call[o].t : rd_free;
    if (!rd_call[o].in && now - f < (in ? 10000u : 900u))
        return;
    rd_call[o].on = rd_call[o].in = 0;
    rd_tell(o, 1);
    rd_begin(o);
}

static void cp_all(const float* c, const char* why);

static void rd_mark(int f)
{
    if (!g_hosting || f < 1 || f > 2)
        return;
    static const float l[3] = {420, 0, 96};
    float c[4];
    rd_at(rd_c[f], l, c);
    c[3] = rd_c[f][3];
    cp_all(c, "elevator arrived");
}

static int ex_level(const char* part);

static void rd_boot(uint8_t* me, DWORD now)
{
    static DWORD up, say;
    static int n;
    static uint8_t* lv;
    uint8_t* l[8];
    if (rd_st == 0)
    {
        rd_st = 1;
        tw_first = 1;
        rd_t = now;
        n = 0;
        lv = NULL;
        if (rd_fl < 1)
            rd_fl = !g_client && tw_next == 2 ? 2 : 1;
        if (!g_client)
            tw_next = 0;
        rd_build(me);
        rd_ear = rd_fl;
        run_cmd(rd_w, L"r.AllowPrecomputedVisibility 0");
    }
    if (!lv || !obj_alive(lv))
        lv = de_alive_of("Map_DT_Tower_Interior_DES_C");
    if (lv && actor_world(lv) == rd_w)
    {
        static const char* const t[3] = {"Timeline_0", "Timeline_1", "Timeline_2"};
        for (int i = 0; i < 3; i++)
        {
            uint8_t* q = el_mem(lv, t[i]);
            uint8_t p[16] = {0};
            if (q && obj_alive(q))
                de_call(q, "Stop", p);
        }
    }
    if (!n || (now - up > 600 && (rd_all & 3) != 3))
    {
        up = now;
        n++;
        rd_clean();
    }
    if (!rd_snd && !rd_did && now - rd_t > 600)
    {
        rd_did = 1;
        rd_sound("Loop", 1);
    }
    if (g_client)
    {
        if ((rd_open_now && now - rd_t > 1500) || now - rd_t > 60000)
            goto up;
        return;
    }
    if (g_hosting && now - say > 1000)
    {
        say = now;
        rd_tell(rd_fl, 5);
    }
    {
        int in, al = rd_everyone(me, rd_c[rd_fl], &in), k = cb_players(me, l);
        DWORD e = now - rd_t;
        int all = !g_hosting || k >= el_need || e > 25000;
        if (e < 5500 || (in < al && e < 40000) || !all)
            return;
        if (((rd_all & 1) == 0 || ex_level("TowerMission0")) && e < 45000)
            return;
    }
    rd_tell(rd_fl, 6);
up:
    rd_quiet();
    rd_sound("Bell", 0);
    rd_sound("DoorOpen", 0);
    rd_st = 2;
    rd_free = 0;
    rd_mark(rd_fl);
}

static void rd_bring(uint8_t* me, DWORD now)
{
    if (g_client || rd_st < 1)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    int f = rd_st == 3 && rd_did > 3 && rd_to ? rd_to : rd_fl;
    for (int i = 0; i < k && i < 8; i++)
    {
        float* q = wa_loc(l[i]);
        int s = -1, z = 0;
        for (int j = 0; j < 8; j++)
        {
            if (rd_seen[j].p == l[i])
                s = j;
            else if (!rd_seen[j].p || !obj_alive(rd_seen[j].p))
                z = j;
        }
        if (s < 0)
        {
            s = z;
            rd_seen[s].p = l[i];
            rd_seen[s].t = now;
        }
        if (!q || now - rd_seen[s].t > 60000 && !rd_story(q))
            continue;
        int old = q[2] > 13000 && q[2] < 14600 && now - rd_t < 20000 && rd_st == 1 && rd_fl == 2 && rd_inside(rd_c[1], q);
        if (!rd_story(q) && !old)
            continue;
        rd_hop = now;
        float a[3] = {i & 1 ? 45.f : -45.f, i & 2 ? 45.f : -45.f, 96}, v[3];
        if (k == 1)
            a[0] = a[1] = 0;
        rd_at(rd_c[f], a, v);
        int r = wa_put(l[i], v[0], v[1], v[2]);
    }
}

static void rd_kill(uint8_t* p)
{
    uint8_t* g = de_object("Default__GameplayStatics");
    uint8_t* f = g ? de_method(g, "ApplyDamage") : NULL;
    if (!f)
        return;
    uint8_t on[16] = {1};
    de_call(p, "SetCanBeDamaged", on);
    _Alignas(16) uint8_t q[128] = {0};
    float d = 5000;
    uint8_t* ty = de_member(p, "FallDamageTypeClass");
    *(uint8_t**)(q + ob_at(f, "DamagedActor")) = p;
    memcpy(q + ob_at(f, "BaseDamage"), &d, 4);
    *(uint8_t**)(q + ob_at(f, "DamageCauser")) = p;
    *(uint8_t**)(q + ob_at(f, "DamageTypeClass")) = ty;
    o_PE(g, f, q);
}

static void rd_drop(uint8_t* me, DWORD now)
{
    static struct
    {
        uint8_t* p;
        float top;
        DWORD t;
    } d[8];

    if (g_client || rd_st < 2)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    static int fm;
    uint8_t* f = NULL;
    for (int i = 0; i < k && i < 8; i++)
    {
        float* q = wa_loc(l[i]);
        if (!q || tg_dead(l[i]))
        {
            d[i].p = NULL;
            continue;
        }
        if (d[i].p != l[i] || now - rd_hop < 1500)
        {
            d[i].p = l[i];
            d[i].top = q[2];
            d[i].t = now;
            continue;
        }
        uint8_t* mv = de_member(l[i], "CharacterMovement");
        if (mv && !fm)
            fm = cb_prop(mv, "MovementMode");
        int fall = mv && fm && mv[fm] == 3;
        float h = d[i].top - q[2];
        if (!fall || q[2] > d[i].top)
        {
            if (h > 1100 && d[i].t && now - d[i].t < 15000 || q[2] < 12600)
            {
                rd_kill(l[i]);
            }
            d[i].top = q[2];
            d[i].t = now;
        }
        else if (h > 3200)
        {
            rd_kill(l[i]);
            d[i].top = q[2];
        }
        (void)f;
    }
}

static uint8_t* rd_lw;
static DWORD rd_lt;

static void rd_lost(uint8_t* me, const float* T, float low, DWORD now)
{
    if (!g_client || rd_lw == actor_world(me))
        return;
    float* z = wa_loc(me);
    if (!z)
        return;
    static DWORD ok;
    if (rd_inside(T, z) || (low > 0 && z[2] > low))
    {
        if (!ok)
            ok = now;
        if (now - ok > 5000)
        {
            rd_lw = actor_world(me);
            ok = 0;
        }
        return;
    }
    ok = 0;
    if (now - rd_lt < 1500)
        return;
    rd_lt = now;
    char m2[40];
    if (!de_pawn_name(me, m2))
        return;
    char m[80];
    snprintf(m, 80, "V|N|%s|9", m2);
    tk_post(m);
}

static void wd_tick(uint8_t* me, uint8_t* w);

static void rd_tick(uint8_t* me, uint8_t* w, DWORD now)
{
    static DWORD lt, ck;
    if (w != rd_w)
    {
        if (rd_w && rd_visit == 1)
            run_cmd(w, L"r.AllowPrecomputedVisibility 1");
        rd_w = w;
        rd_st = 0;
        memset(rd_o, 0, sizeof rd_o);
        rd_snd = NULL;
        rd_fl = 0;
        memset(rd_open, 0, sizeof rd_open);
        rd_lamp[0] = rd_lamp[1] = NULL;
        memset(rd_call, 0, sizeof rd_call);
        memset(rd_seen, 0, sizeof rd_seen);
        rd_no = rd_all = rd_open_now = rd_last = rd_did = 0;
        rd_free = 0;
        rd_came = now;
        char n[80];
        cb_name(w, n);
        rd_visit = strstr(n, "Master_DT_Tower") ? -1 : 0;
    }
    float dt = (now - lt) * .001f;
    lt = now;
    if (dt > .1f)
        dt = .1f;
    if (rd_visit < 0 && !g_client && now - ck > 60)
    {
        ck = now;
        if (ck_story(152) == 1)
            rd_visit = 1;
        else if (now - rd_came > 15000)
            rd_visit = 0;
    }
    if (rd_visit != 1)
        return;
    if (rd_st < 2)
        rd_boot(me, now);
    if (rd_st > 0 && now - rd_t < 40000)
        rd_lost(me, rd_c[rd_fl ? rd_fl : 1], 12800, now);
    rd_bring(me, now);
    rd_face(me);
    rd_drop(me, now);
    if (rd_st < 2)
        return;
    if (rd_st == 2)
    {
        for (int f = 1; f < 3; f++)
            if (rd_open[f] != (f == rd_fl))
            {
                rd_open[f] += f == rd_fl ? dt / 1.6f : -dt / 1.4f;
                if (rd_open[f] > 1)
                    rd_open[f] = 1;
                if (rd_open[f] < 0)
                    rd_open[f] = 0;
                rd_put(f, 0);
            }
        rd_plan(me, now);
        static DWORD s;
        if (g_hosting && rd_st == 2 && now - s > 3000)
        {
            s = now;
            rd_tell(rd_fl, 0);
        }
        return;
    }
    DWORD e = now - rd_t;
    int fr = rd_did > 3 ? rd_to : rd_fl;
    float* z = wa_loc(me);
    int in = rd_car(z);
    if (e > 350 && rd_did < 1)
    {
        rd_did = 1;
        rd_sound("DoorClose", 0);
    }
    if (e > 350 && rd_did < 4 && rd_open[rd_fl] > 0)
    {
        rd_open[rd_fl] -= dt / 1.4f;
        if (rd_open[rd_fl] < 0)
            rd_open[rd_fl] = 0;
        rd_put(rd_fl, 0);
    }
    if (e > 2000 && rd_did < 2)
    {
        rd_did = 2;
        rd_sound("Start", 0);
        rd_sound("Loop", 1);
    }
    (void)fr;
    if (rd_to == 0)
    {
        if (e > 4600 && rd_did < 3)
        {
            rd_did = 3;
            rd_down = 1;
            if (!g_client)
            {
                tw_mode = 0;
                ex_go(13);
            }
        }
        return;
    }
    if (e > 4300 && rd_did < 4)
    {
        rd_did = 4;
        int a = rd_fl;
        rd_open[a] = 0;
        rd_put(a, 0);
        if (!g_client)
            rd_swap(me, a, rd_to);
        rd_fl = rd_to;
        if (!in && rd_ear != rd_to)
        {
            rd_ear = rd_to;
            rd_quiet();
            rd_sound("Loop", 1);
        }
        rd_face(me);
    }
    if (e > 6700 && rd_did == 4)
    {
        rd_did = 5;
        rd_quiet();
    }
    if (e > 7000 && rd_did == 5)
    {
        rd_did = 6;
        rd_sound("Bell", 0);
        rd_sound("DoorOpen", 0);
        rd_st = 2;
        rd_free = 0;
        rd_mark(rd_fl);
    }
}

static int rd_key(void)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId() && ((GetAsyncKeyState('E') & 0x8000) || (GetAsyncKeyState(VK_LBUTTON) & 0x8000));
}

static int rd_near(float y, float z, float r)
{
    int b = -1;
    float d = r * r;
    for (int i = 0; i < RD_COLS; i++)
        for (int j = 0; j < RD_ROWS; j++)
        {
            float a = (rd_by[i] - y) * (rd_by[i] - y) + (rd_bz[j] - z) * (rd_bz[j] - z);
            if (a < d)
            {
                d = a;
                b = i || j ? 1 : 0;
            }
        }
    float a = (-176.2f - y) * (-176.2f - y) + (182.3f - z) * (182.3f - z);
    return a < d ? 2 : b;
}

static int rd_push(uint8_t* me, const float* T)
{
    static int down[2], key;
    float l[3];
    if (!T)
    {
        return -1;
    }
    if (g_is_flat)
    {
        int k = rd_key(), hit = k && !key;
        key = k;
        if (!hit)
            return -1;
        uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
        if (!cm || !obj_alive(cm))
            return -1;
        float cam[4] = {0}, r[4] = {0}, d[3], g[3];
        de_call(cm, "GetCameraLocation", cam);
        de_call(cm, "GetCameraRotation", r);
        float cp = cosf(r[0] * .0174533f);
        d[0] = cam[0] + cp * cosf(r[1] * .0174533f);
        d[1] = cam[1] + cp * sinf(r[1] * .0174533f);
        d[2] = cam[2] + sinf(r[0] * .0174533f);
        rd_in(T, cam, l);
        rd_in(T, d, g);
        float x = g[0] - l[0];
        if (x < .05f)
            return -1;
        float t = (174.5f - l[0]) / x;
        if (t < 5 || t > 260)
            return -1;
        return rd_near(l[1] + (g[1] - l[1]) * t, l[2] + (g[2] - l[2]) * t, 5.2f);
    }
    int out = -1;
    for (int h = 0; h < 2; h++)
    {
        float c[4] = {0};
        if (!hv_tip(h, c))
            continue;
        rd_in(T, c, l);
        int b = l[0] > 150 && l[0] < 200 ? rd_near(l[1], l[2], 5.f) : -1;
        if (b >= 0 && l[0] > 168.f && !down[h])
        {
            down[h] = 1;
            out = b;
        }
        else if (l[0] < 163.f || b < 0)
            down[h] = 0;
    }
    return out;
}

static int rd_ring(uint8_t* me, int f)
{
    static int key, down;
    static const float s[2][2][3] = {{{2, 226, 150}, {2, 226, 150}}, {{19, 212.9f, 160.3f}, {19, 258.1f, 160.6f}}};
    float v[2][3], d[3];
    for (int i = 0; i < 2; i++)
        rd_at(rd_g[f], s[f - 1][i], v[i]);
    if (g_is_flat)
    {
        int k = rd_key(), hit = k && !key;
        key = k;
        if (!hit)
            return 0;
        uint8_t* cm = de_member(gu_pc(), "PlayerCameraManager");
        if (!cm || !obj_alive(cm))
            return 0;
        float cam[4] = {0}, r[4] = {0};
        de_call(cm, "GetCameraLocation", cam);
        de_call(cm, "GetCameraRotation", r);
        float cp = cosf(r[0] * .0174533f), g[3] = {cp * cosf(r[1] * .0174533f), cp * sinf(r[1] * .0174533f), sinf(r[0] * .0174533f)};
        for (int i = 0; i < 2; i++)
        {
            float t = 0, e = 0;
            for (int j = 0; j < 3; j++)
            {
                d[j] = v[i][j] - cam[j];
                t += d[j] * g[j];
            }
            if (t < 5 || t > 260)
                continue;
            for (int j = 0; j < 3; j++)
                e += (d[j] - g[j] * t) * (d[j] - g[j] * t);
            if (e < 14 * 14)
                return 1;
        }
        return 0;
    }
    int on = 0;
    for (int h = 0; h < 2; h++)
    {
        float c[4] = {0};
        if (!hv_tip(h, c))
            continue;
        for (int i = 0; i < 2; i++)
        {
            float e = 0;
            for (int j = 0; j < 3; j++)
                e += (v[i][j] - c[j]) * (v[i][j] - c[j]);
            if (e < 9.5f * 9.5f)
                on = 1;
        }
    }
    int hit = on && !down;
    down = on;
    return hit;
}
