// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int gu_at(uint8_t* f, const char* n)
{
    int o = de_off(f, n);
    if (o < 0)
    {
        return 200;
    }
    return o;
}

static void gu_wide(const char* s, wchar_t* w, int n)
{
    MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    w[n - 1] = 0;
}

static int gu_text(const char* s, uint8_t* out)
{
    uint8_t* k = de_object("Default__KismetTextLibrary");
    uint8_t* f = de_method(k, "Conv_StringToText");
    if (!f)
        return 0;
    wchar_t w[300];
    gu_wide(s, w, 300);
    uint8_t p[256] = {0};
    FStr v = {w, (int32_t)wcslen(w) + 1, (int32_t)wcslen(w) + 1};
    memcpy(p + gu_at(f, "InString"), &v, sizeof v);
    o_PE(k, f, p);
    memcpy(out, p + *(uint16_t*)(f + 0xB8), 0x18);
    return 1;
}

static uint64_t gu_name(const char* s)
{
    uint8_t* k = de_object("Default__KismetStringLibrary");
    uint8_t* f = de_method(k, "Conv_StringToName");
    if (!f)
        return 0;
    wchar_t w[200];
    gu_wide(s, w, 200);
    uint8_t p[256] = {0};
    FStr v = {w, (int32_t)wcslen(w) + 1, (int32_t)wcslen(w) + 1};
    memcpy(p, &v, sizeof v);
    o_PE(k, f, p);
    uint64_t r;
    memcpy(&r, p + *(uint16_t*)(f + 0xB8), 8);
    return r;
}

static uint8_t* gu_pc(void)
{
    static uint8_t* pc;
    if (!pc || !obj_alive(pc))
        pc = de_my_pc();
    return pc;
}

static uint8_t* gu_pawn(void)
{
    uint8_t* pc = gu_pc();
    uint8_t* p = pc ? de_member(pc, "Pawn") : NULL;
    return p && obj_alive(p) ? p : NULL;
}

static uint8_t* gu_hmd(void)
{
    static uint8_t* h;
    if (h && obj_alive(h))
        return h;
    uint8_t* pc = gu_pc();
    uint8_t* cam = pc ? de_member(pc, "PlayerCameraManager") : NULL;
    if (!cam)
        return NULL;
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    h = NULL;
    for (int i = cx_at(CX("TWDHMDCameraActor", 1), 0); chunks && i < n; i = cx_at(CX("TWDHMDCameraActor", 1), i + 1))
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && obj_live(o) && cb_is(o, "TWDHMDCameraActor") && de_member(o, "Owner") == cam)
        {
            h = o;
            break;
        }
    }
    return h;
}

static uint8_t* gu_keep(const char* path, uint8_t** slot)
{
    static int tries;
    if ((!*slot || !obj_alive(*slot)) && tries++ < 20)
        *slot = de_load_asset(path);
    return *slot;
}

static uint8_t* g_beep_ev;
static volatile LONG g_beep_want;

static void gu_beeps(void)
{
    if (!InterlockedExchange(&g_beep_want, 0))
        return;
    uint8_t* pc = gu_pc();
    uint8_t* e =
        pc ? gu_keep(
                 "/Game/WwiseAudio/Events/Interactables_01/WalkieTalkie/AKe_Play_Int_Walkie_Talkie_Beep.AKe_Play_Int_Walkie_Talkie_Beep",
                 &g_beep_ev)
           : NULL;
    if (!e)
        return;
    uint8_t p[256] = {0};
    *(uint8_t**)p = e;
    int r = de_call(pc, "PostUIAkEvent", p);
}

static int g_gu_load;
static DWORD g_gu_when;
static uint8_t* g_gu_world;

static int gu_pawn_ready(void)
{
    DWORD d = GetTickCount() - g_gu_when;
    if (d < 1500)
        return 0;
    if (d > 60000)
        return 1;
    uint8_t* p = gu_pawn();
    return p && (g_hosting || g_client) && actor_world(p) != g_gu_world;
}

static void gu_load(int on)
{
    if (on)
    {
        g_gu_when = GetTickCount();
        uint8_t* p = cb_names ? gu_pawn() : NULL;
        g_gu_world = p ? actor_world(p) : NULL;
    }
    if (g_gu_load == on)
        return;
    uint8_t* gi = de_alive_of("TWDGameInstance");
    uint8_t* f = gi ? de_method(gi, on ? "BeginLoadingScreen" : "EndLoadingScreen") : NULL;
    if (!f)
        return;
    g_gu_load = on;
    static wchar_t w[] = L"Multiplayer";
    FStr v = {w, 12, 12};
    uint8_t p[256] = {0};
    if (on)
        memcpy(p, &v, sizeof v);
    o_PE(gi, f, p);
}

static uint8_t* wk_cls;

static struct
{
    uint8_t* o;
    char who[40];
    int dressed;
    DWORD loose;
} wk_t[24];

static struct
{
    char who[40];
    DWORD since, gave;
} wk_p[8];

static int wk_is(uint8_t* o)
{
    return wk_cls && o && *(uint8_t**)(o + 0x10) == wk_cls;
}

static uint8_t* wk_owner(uint8_t* o)
{
    uint8_t* h = cb_held_by(o);
    if (h && obj_alive(h) && cb_is(h, "Pawn"))
        return h;
    uint8_t p[16] = {0};
    de_call(o, "GetInventoryOwner", p);
    uint8_t* w = *(uint8_t**)p;
    if (!w || !obj_alive(w))
        return NULL;
    for (int i = 0; i < 4 && w && !cb_is(w, "Pawn"); i++)
    {
        uint8_t q[16] = {0};
        if (!de_call(w, "GetInventoryOwner", q))
            w = de_member(w, "Owner");
        else
            w = *(uint8_t**)q;
        if (w && !obj_alive(w))
            w = NULL;
    }
    return w && cb_is(w, "Pawn") ? w : NULL;
}

static uint8_t* wk_part(uint8_t* own, const char* n)
{
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    size_t l = strlen(n);
    if (!own)
        return NULL;
    for (int i = 0; i < nn; i++)
    {
        uint8_t* k = ch[i >> 16];
        uint8_t* c = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (c && *(uint8_t**)(c + 0x20) == own && !strncmp(cb_name(c, a), n, l))
            return c;
    }
    return NULL;
}

static void wk_back(uint8_t* o)
{
    static int b, m, t;
    if (!t)
    {
        uint8_t* c = *(uint8_t**)(o + 0x10);
        for (; c && !b; c = *(uint8_t**)(c + 0x40))
            for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            {
                char n[80];
                if (!strcmp(cb_name(p + 0x10, n), "bReturnOnDrop"))
                {
                    b = *(int32_t*)(p + 0x4C) + p[0x79];
                    m = p[0x7A];
                }
            }
        t = cb_prop(o, "PlayerDropReturnTime");
    }
    if (!b || !t)
        return;
    o[b] |= m;
    *(float*)(o + t) = 3.f;
}

static void wk_grip(void)
{
    static const char* const n[2] = {"SDIPointGripLeft01", "SDIPointGripRight01"};
    static const float at[2][6] = {{-1.1914f, -.5555f, 6.3726f, 11.0214f, -9.3733f, -5.0229f},
                                   {2.8686f, -1.3564f, 6.5057f, 5.2952f, 194.1516f, 1.9004f}};
    int done = 0;
    for (int i = 0; i < 2; i++)
    {
        uint8_t* b = wk_part(wk_cls, n[i]);
        if (!b)
            continue;
        int l = cb_prop(b, "RelativeLocation"), r = cb_prop(b, "RelativeRotation"), h = cb_prop(b, "HandPoseInfo");
        if (!l || !r || !h)
            continue;
        memcpy(b + l, at[i], 12);
        memcpy(b + r, at[i] + 3, 12);
        b[h] = 1;
        done++;
    }
    uint8_t* d = *(uint8_t**)(wk_cls + 0x118);
    if (d)
        wk_back(d);
}

static void wk_class(void)
{
    if (wk_cls && obj_alive(wk_cls))
        return;
    static DWORD tr;
    DWORD now = GetTickCount();
    if (!cb_names || !gu_pc() || now - tr < 5000)
        return;
    tr = now;
    wk_cls = de_load("/Game/DLC2/Blueprints/Interactables/Props/WalkieTalkie/BP_Walkie-Talkie.BP_Walkie-Talkie_C");
    if (!wk_cls)
        return;
    int32_t ix = *(int32_t*)(wk_cls + 0xC);
    uint8_t* it = (*(uint8_t***)(g_base + 0x69D5090))[ix >> 16] + (size_t)(ix & 0xFFFF) * 0x18;
    *(int32_t*)(it + 8) |= 1 << 30;
    wk_grip();
}

static void wk_dress(uint8_t* o)
{
    wk_back(o);
    uint8_t* k = de_object("Default__KismetSystemLibrary");
    uint8_t* f = de_method(k, "SetTextPropertyByName");
    const char* t[3][2] = {{"DisplayName", "Droopy's Walkie"},
                           {"Description", "Hold the button to talk. Release the button to listen. - Droopy"},
                           {"FlavorText", " "}};
    for (int i = 0; f && i < 3; i++)
    {
        if (!cb_prop(o, t[i][0]))
            continue;
        uint8_t p[256] = {0};
        *(uint8_t**)(p + gu_at(f, "Object")) = o;
        uint64_t nm = gu_name(t[i][0]);
        memcpy(p + gu_at(f, "PropertyName"), &nm, 8);
        gu_text(t[i][1], p + gu_at(f, "Value"));
        o_PE(k, f, p);
    }
    static uint8_t* tex;
    uint8_t* m = de_member(o, "WalkieTalkieMesh");
    uint8_t* c = m ? de_method(m, "CreateDynamicMaterialInstance") : NULL;
    gu_keep("/Game/TWDMP/T_MPWalkieWhite.T_MPWalkieWhite", &tex);
    int done = 0;
    char n1[80] = "", n2[80] = "", n3[80] = "", n4[80] = "";
    if (c && tex)
    {
        uint8_t p[256] = {0};
        o_PE(m, c, p);
        uint8_t* d = *(uint8_t**)(p + *(uint16_t*)(c + 0xB8));
        uint8_t* s = d ? de_method(d, "SetTextureParameterValue") : NULL;
        uint8_t* r = d ? de_method(d, "K2_GetTextureParameterValue") : NULL;
        uint64_t nm = gu_name("Diffuse");
        if (r)
        {
            uint8_t q[256] = {0};
            memcpy(q + gu_at(r, "ParameterName"), &nm, 8);
            o_PE(d, r, q);
            uint8_t* x = *(uint8_t**)(q + *(uint16_t*)(r + 0xB8));
            if (x)
                cb_name(x, n1);
        }
        if (s)
        {
            uint8_t q[256] = {0};
            memcpy(q + gu_at(s, "ParameterName"), &nm, 8);
            *(uint8_t**)(q + gu_at(s, "Value")) = tex;
            o_PE(d, s, q);
        }
        if (r)
        {
            uint8_t q[256] = {0};
            memcpy(q + gu_at(r, "ParameterName"), &nm, 8);
            o_PE(d, r, q);
            uint8_t* x = *(uint8_t**)(q + *(uint16_t*)(r + 0xB8));
            if (x)
                cb_name(x, n2);
            done = x == tex;
        }
        uint8_t* gm = de_method(m, "GetMaterial");
        if (gm)
        {
            uint8_t q[64] = {0};
            o_PE(m, gm, q);
            uint8_t* x = *(uint8_t**)(q + *(uint16_t*)(gm + 0xB8));
            if (x)
            {
                uint8_t* pr = de_member(x, "Parent");
                if (pr)
                    cb_name(pr, n4);
            }
        }
    }
}

static uint8_t* wk_tx(uint8_t* mat)
{
    uint8_t* r = mat ? de_method(mat, "K2_GetTextureParameterValue") : NULL;
    if (!r)
        return NULL;
    uint8_t q[256] = {0};
    uint64_t nm = gu_name("Diffuse");
    memcpy(q + gu_at(r, "ParameterName"), &nm, 8);
    o_PE(mat, r, q);
    return *(uint8_t**)(q + *(uint16_t*)(r + 0xB8));
}

static void wk_paint(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1000 || !wk_cls)
        return;
    t = now;
    static uint8_t* tex;
    gu_keep("/Game/TWDMP/T_MPWalkieWhite.T_MPWalkieWhite", &tex);
    if (!tex)
        return;
    uint8_t* w = actor_world(gu_pawn());
    if (!w)
        return;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(cx_f(cb_name(wk_cls, (char[80]){0}), 0), 0); i < nn; i = cx_at(cx_f(cb_name(wk_cls, (char[80]){0}), 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || *(uint8_t**)(o + 0x10) != wk_cls || !obj_live(o) || actor_world(o) != w)
            continue;
        uint8_t* m = de_member(o, "WalkieTalkieMesh");
        if (!m || !obj_live(m))
            continue;
        uint8_t p[64] = {0};
        if (!de_call(m, "GetNumMaterials", p))
            continue;
        int k = *(int32_t*)p;
        if (k > 6)
            k = 6;
        for (int s = 0; s < k; s++)
        {
            uint8_t* gm = de_method(m, "GetMaterial");
            uint8_t e[64] = {0};
            memcpy(e, &s, 4);
            if (!gm)
                break;
            o_PE(m, gm, e);
            uint8_t* x = *(uint8_t**)(e + *(uint16_t*)(gm + 0xB8));
            if (!x || !obj_live(x))
                continue;
            char a[80], b[80] = "-";
            cb_name(x, a);
            uint8_t* pr = cb_is(x, "MaterialInstance") ? de_member(x, "Parent") : NULL;
            if (pr)
                cb_name(pr, b);
            if (!strcmp(a, "WorldGridMaterial"))
                continue;
            if (!strcmp(b, "WorldGridMaterial"))
            {
                uint8_t z[64] = {0};
                memcpy(z, &s, 4);
                de_call(m, "SetMaterial", z);
                continue;
            }
            if (cb_is(x, "MaterialInstanceDynamic") && wk_tx(x) == tex)
                continue;
            uint8_t* c = de_method(m, "CreateDynamicMaterialInstance");
            if (!c)
                break;
            uint8_t y[256] = {0};
            memcpy(y, &s, 4);
            o_PE(m, c, y);
            uint8_t* d = *(uint8_t**)(y + *(uint16_t*)(c + 0xB8));
            uint8_t* st = d ? de_method(d, "SetTextureParameterValue") : NULL;
            if (!st)
                continue;
            uint64_t nm = gu_name("Diffuse");
            uint8_t v[256] = {0};
            memcpy(v + gu_at(st, "ParameterName"), &nm, 8);
            *(uint8_t**)(v + gu_at(st, "Value")) = tex;
            o_PE(d, st, v);
        }
    }
}

static int wk_put(uint8_t* o, uint8_t* pawn)
{
    uint8_t p[256] = {0};
    *(uint8_t**)p = pawn;
    int a = de_call(o, "GiveTo", p);
    uint8_t* bag = de_member(pawn, "Backpack");
    uint8_t q[256] = {0};
    *(uint8_t**)q = o;
    q[9] = 1;
    int b = bag && obj_alive(bag) ? de_call(bag, "AutoPlaceInventory", q) : 0;
    return q[10];
}

static uint8_t* gu_spawn(uint8_t* pawn, uint8_t* cls)
{
    uint8_t* g = de_object("Default__GameplayStatics");
    uint8_t* f = de_method(g, "BeginDeferredActorSpawnFromClass");
    uint8_t* e = de_method(g, "FinishSpawningActor");
    if (!f || !e)
        return NULL;
    _Alignas(16) uint8_t p[256] = {0};
    _Alignas(16) uint8_t q[256] = {0};
    float t[12] = {0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 0};
    uint8_t* rc = *(uint8_t**)(pawn + 0x138);
    if (rc)
        memcpy(t + 4, rc + 0x124, 12);
    t[6] += 60;
    *(uint8_t**)(p + gu_at(f, "WorldContextObject")) = pawn;
    *(uint8_t**)(p + gu_at(f, "ActorClass")) = cls;
    memcpy(p + gu_at(f, "SpawnTransform"), t, 48);
    p[gu_at(f, "CollisionHandlingOverride")] = 1;
    *(uint8_t**)(p + gu_at(f, "Owner")) = pawn;
    o_PE(g, f, p);
    uint8_t* o = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    if (!o)
        return NULL;
    *(uint8_t**)(q + gu_at(e, "Actor")) = o;
    memcpy(q + gu_at(e, "SpawnTransform"), t, 48);
    o_PE(g, e, q);
    return o;
}

static uint8_t* wk_spawn(uint8_t* pawn)
{
    return gu_spawn(pawn, wk_cls);
}

static uint8_t* g_wk_show;
static uint8_t* g_wk_lamp;
static int g_wk_show_on;

static void wk_show(void)
{
    if (!g_wk_show_on)
    {
        if (g_wk_show && obj_alive(g_wk_show))
        {
            uint8_t z[64] = {0};
            de_call(g_wk_show, "K2_DestroyActor", z);
        }
        g_wk_show = NULL;
        return;
    }
    uint8_t* me = gu_pawn();
    uint8_t* pc = gu_pc();
    if (!me || !pc || !wk_cls || !obj_alive(wk_cls))
        return;
    if (!g_wk_show || !obj_alive(g_wk_show))
    {
        g_wk_show = wk_spawn(me);
        if (!g_wk_show)
            return;
        uint8_t* m = de_member(g_wk_show, "WalkieTalkieMesh");
        uint8_t z[64] = {0};
        if (m)
            de_call(m, "SetSimulatePhysics", z);
        uint8_t y[64] = {0};
        de_call(g_wk_show, "SetActorEnableCollision", y);
        uint8_t* lc = de_object("PointLight");
        g_wk_lamp = lc ? gu_spawn(me, lc) : NULL;
        uint8_t* pl = g_wk_lamp ? de_member(g_wk_lamp, "PointLightComponent") : NULL;
        if (pl)
        {
            uint8_t q[64] = {0};
            q[0] = 2;
            de_call(pl, "SetMobility", q);
            float in = 40.f;
            memset(q, 0, 64);
            memcpy(q, &in, 4);
            de_call(pl, "SetIntensity", q);
            float ra = 200.f;
            memcpy(q, &ra, 4);
            de_call(pl, "SetAttenuationRadius", q);
        }
    }
    uint8_t* cm = de_member(pc, "PlayerCameraManager");
    if (!cm)
        return;
    float c[16] = {0}, r[16] = {0};
    if (!de_call(cm, "GetCameraLocation", c) || !de_call(cm, "GetCameraRotation", r))
        return;
    float ya = r[1] * 0.0174532925f, pi = r[0] * 0.0174532925f, d = 32.f;
    uint8_t* f = de_method(g_wk_show, "K2_SetActorLocationAndRotation");
    if (!f)
        return;
    float l[3] = {c[0] + cosf(pi) * cosf(ya) * d, c[1] + cosf(pi) * sinf(ya) * d, c[2] + sinf(pi) * d - 9.f},
          o[3] = {0, r[1] + (float)(GetTickCount() % 18000) / 50.f, 0};
    uint8_t p[512] = {0};
    memcpy(p + gu_at(f, "NewLocation"), l, 12);
    memcpy(p + gu_at(f, "NewRotation"), o, 12);
    p[gu_at(f, "bTeleport")] = 1;
    o_PE(g_wk_show, f, p);
    if (g_wk_lamp && obj_alive(g_wk_lamp))
    {
        uint8_t* fl = de_method(g_wk_lamp, "K2_SetActorLocationAndRotation");
        float ll[3] = {c[0] - sinf(ya) * 18.f, c[1] + cosf(ya) * 18.f, c[2] + 14.f};
        if (fl)
        {
            uint8_t u[512] = {0};
            memcpy(u + gu_at(fl, "NewLocation"), ll, 12);
            u[gu_at(fl, "bTeleport")] = 1;
            o_PE(g_wk_lamp, fl, u);
        }
    }
}

static void wk_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    wk_class();
    if (!cb_names || !de_session() || g_solo || !(g_af_st == 0 || g_af_st >= 3))
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    if (!wk_cls || !obj_alive(wk_cls))
        return;
    uint8_t* l[8];
    int np = cb_players(me, l);
    int has[8] = {0};
    char nm[8][40];
    for (int i = 0; i < np; i++)
        if (!de_pawn_name(l[i], nm[i]))
            nm[i][0] = 0;
    for (int i = 0; i < 24; i++)
        if (wk_t[i].o && (!obj_alive(wk_t[i].o) || !wk_is(wk_t[i].o)))
            memset(&wk_t[i], 0, sizeof wk_t[i]);
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    for (int i = cx_at(cx_f(cb_name(wk_cls, (char[80]){0}), 0), 0); chunks && i < n;
         i = cx_at(cx_f(cb_name(wk_cls, (char[80]){0}), 0), i + 1))
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || *(uint8_t**)(o + 0x10) != wk_cls || !obj_live(o) || !strncmp(cb_name(o, a), "Default__", 9))
            continue;
        int s = -1;
        for (int j = 0; j < 24; j++)
            if (wk_t[j].o == o)
                s = j;
        for (int j = 0; j < 24 && s < 0; j++)
            if (!wk_t[j].o)
            {
                s = j;
                wk_t[j].o = o;
            }
        if (s < 0)
            continue;
        if (o == g_wk_show && g_wk_show_on == 2)
            continue;
        if (!wk_t[s].dressed)
        {
            wk_t[s].dressed = 1;
            wk_dress(o);
        }
        if (o == g_wk_show)
            continue;
        uint8_t* w = wk_owner(o);
        int p = -1;
        for (int j = 0; j < np; j++)
            if (l[j] == w)
                p = j;
        if (p >= 0)
        {
            has[p]++;
            wk_t[s].loose = 0;
            if (nm[p][0])
                snprintf(wk_t[s].who, 40, "%s", nm[p]);
            if (has[p] > 1 && g_hosting)
            {
                de_call(o, "K2_DestroyActor", a);
            }
            continue;
        }
        if (!g_hosting)
            continue;
        if (!wk_t[s].loose)
        {
            wk_t[s].loose = now;
            continue;
        }
        if (now - wk_t[s].loose < 12000)
            continue;
        int q = -1;
        for (int j = 0; j < np; j++)
            if (wk_t[s].who[0] && !strcmp(nm[j], wk_t[s].who))
                q = j;
        if (q >= 0 && !has[q])
        {
            wk_put(o, l[q]);
            has[q]++;
            wk_t[s].loose = 0;
        }
        else
        {
            de_call(o, "K2_DestroyActor", a);
        }
    }
    if (!g_hosting)
        return;
    for (int i = 0; i < np; i++)
    {
        if (!nm[i][0])
            continue;
        int s = -1;
        for (int j = 0; j < 8; j++)
            if (!strcmp(wk_p[j].who, nm[i]))
                s = j;
        for (int j = 0; j < 8 && s < 0; j++)
            if (!wk_p[j].who[0] || now - wk_p[j].since > 600000)
            {
                s = j;
                memset(&wk_p[j], 0, sizeof wk_p[j]);
                snprintf(wk_p[j].who, 40, "%s", nm[i]);
            }
        if (s < 0)
            continue;
        if (has[i] || cb_fallen(l[i]))
        {
            wk_p[s].since = now;
            continue;
        }
        if (!wk_p[s].since)
        {
            wk_p[s].since = now;
            continue;
        }
        if (now - wk_p[s].since < 7000 || (wk_p[s].gave && now - wk_p[s].gave < 20000))
            continue;
        wk_p[s].gave = now;
        uint8_t* o = wk_spawn(l[i]);
        if (o)
        {
            for (int j = 0; j < 24; j++)
                if (!wk_t[j].o)
                {
                    wk_t[j].o = o;
                    snprintf(wk_t[j].who, 40, "%s", nm[i]);
                    break;
                }
            wk_put(o, l[i]);
        }
    }
}

static void wk_event(uint8_t* o, uint8_t* f)
{
    static uint32_t seen[48];
    static int ns;
    char a[80];
    uint32_t nm = *(uint32_t*)(f + 0x18);
    cb_name(f, a);
    int s = 0;
    for (int i = 0; i < ns; i++)
        if (seen[i] == nm)
            s = 1;
    if (!s && ns < 48)
    {
        seen[ns++] = nm;
    }
    if (!strcmp(a, "OnInteractPress"))
    {
        if (wk_owner(o) == gu_pawn())
            g_walkie = 1;
    }
    else if (!strcmp(a, "OnInteractRelease"))
        g_walkie = 0;
}

static int wk_theirs(uint8_t* o, uint8_t* pawn)
{
    if (!wk_is(o))
        return 0;
    for (int i = 0; i < 24; i++)
        if (wk_t[i].o == o && wk_t[i].who[0])
        {
            char nm[40];
            if (de_pawn_name(pawn, nm) && strcmp(nm, wk_t[i].who))
            {
                return 1;
            }
        }
    return 0;
}

static float g_mic_lvl;
static int g_deaf, g_ws_hear;

static void nz_tick(void)
{
    static DWORD t;
    static float w, s, h;
    DWORD now = GetTickCount();
    if (!g_hosting || g_solo || g_deaf || now - t < 400)
        return;
    t = now;
    if (!w)
    {
        uint8_t* d = de_object("Default__TWDAudioCaptureComponent");
        int a = d ? cb_prop(d, "SoundEventWhisperRadius") : 0, b = d ? cb_prop(d, "SoundEventSpeakRadius") : 0,
            c = d ? cb_prop(d, "SoundEventShoutRadius") : 0;
        if (!a || !b || !c)
            return;
        w = *(float*)(d + a);
        s = *(float*)(d + b);
        h = *(float*)(d + c);
    }
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* k = de_object("Default__TWDAISense_Hearing");
    uint8_t* f = de_method(k, "TWDReportNoiseEvent");
    if (!f)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    for (int i = 0; i < n; i++)
    {
        char nm[40];
        float lv = 0;
        if (!de_pawn_name(l[i], nm))
            continue;
        if (l[i] == me)
            lv = g_dead_me ? 0 : g_mic_lvl;
        else
        {
            EnterCriticalSection(&vo_cs);
            for (int j = 0; j < vo_mn; j++)
                if (!strcmp(vo_m[j].name, nm))
                    for (int q = 0; q < 8; q++)
                        if (vo_p[q].used && !strcmp(vo_p[q].ids, vo_m[j].ids))
                            lv = vo_p[q].play ? vo_p[q].lvl : 0;
            LeaveCriticalSection(&vo_cs);
        }
        float r = lv < 250 ? 0 : lv < 1000 ? w : lv < 6000 ? s : h;
        if (r <= 0)
            continue;
        uint8_t* rc = *(uint8_t**)(l[i] + 0x138);
        if (!rc)
            continue;
        uint8_t p[256] = {0};
        *(uint8_t**)p = l[i];
        memcpy(p + 8, rc + 0x124, 12);
        *(float*)(p + 0x14) = 1;
        *(uint8_t**)(p + 0x18) = l[i];
        *(float*)(p + 0x20) = r;
        o_PE(k, f, p);
        static int said;
    }
}
