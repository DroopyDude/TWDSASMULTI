// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    char n[40];
    int st, want, home;
    DWORD t, seen, up;
} GsP;

static GsP gs_p[8];
static int gs_over, gs_wave, gs_num, gs_me, gs_pick, gs_dirty, gs_testn;
static uint8_t* gs_w;
static uint8_t* gs_pw[8];
static int gs_pn;
static float gs_at[3];
static DWORD gs_att;

static int gs_on(void)
{
    return g_trial && (g_hosting || g_client) && !g_solo;
}

static int gs_going(void)
{
    return gs_away && GetTickCount() - gs_away < 45000;
}

static int gs_is(void* p)
{
    if (!p)
        return 0;
    for (int i = 0; i < gs_pn; i++)
        if (gs_pw[i] == p)
            return 1;
    return 0;
}

static GsP* gs_get(const char* n, int make)
{
    int e = -1;
    for (int i = 0; i < 8; i++)
    {
        if (gs_p[i].n[0] && !strcmp(gs_p[i].n, n))
            return &gs_p[i];
        if (!gs_p[i].n[0] && e < 0)
            e = i;
    }
    if (!make || e < 0)
        return NULL;
    memset(&gs_p[e], 0, sizeof gs_p[e]);
    snprintf(gs_p[e].n, 40, "%s", n);
    return &gs_p[e];
}

static int gs_state(const char* n)
{
    GsP* e = gs_on() ? gs_get(n, 0) : NULL;
    return e ? e->st : 0;
}

static void gs_up(GsP* e)
{
    e->up = GetTickCount() | 1;
    e->want = 0;
    EnterCriticalSection(&g_lb_cs);
    int i = 0;
    while (i < 8 && strcmp(g_revive[i], e->n))
        i++;
    if (i == 8)
        for (i = 0; i < 8; i++)
            if (!g_revive[i][0])
            {
                snprintf(g_revive[i], 28, "%.27s", e->n);
                break;
            }
    LeaveCriticalSection(&g_lb_cs);
}

static int gs_ask(const char* n)
{
    if (!gs_on())
        return 1;
    GsP* e = gs_get(n, 0);
    if (!e || !e->st)
        return 1;
    if (e->up && GetTickCount() - e->up < 2500)
        return 1;
    if (gs_over)
        return 0;
    e->want = 1;
    return 0;
}

static void gs_send(void)
{
    char m[500];
    int k = snprintf(m, sizeof m, "V|T|g|%d|%d|%d|", gs_over, gs_wave, gs_num);
    for (int i = 0; i < 8; i++)
        if (gs_p[i].n[0])
            k += snprintf(m + k, sizeof m - k, "%s:%d;", gs_p[i].n, gs_p[i].st);
    tk_post(m);
}

static void gs_hear(char** f, int n)
{
    if (!g_client || n < 7)
        return;
    gs_over = atoi(f[3]);
    gs_wave = atoi(f[4]);
    gs_num = atoi(f[5]);
    char s[420];
    snprintf(s, sizeof s, "%s", f[6]);
    int seen[8] = {0};
    char* sv = NULL;
    for (char* p = strtok_s(s, ";", &sv); p; p = strtok_s(NULL, ";", &sv))
    {
        char* c = strrchr(p, ':');
        if (!c)
            continue;
        *c = 0;
        GsP* e = gs_get(p, 1);
        if (!e)
            continue;
        e->st = atoi(c + 1);
        seen[e - gs_p] = 1;
    }
    for (int i = 0; i < 8; i++)
        if (!seen[i])
            gs_p[i].n[0] = 0;
}

static void gs_stop(uint8_t* gm)
{
    static const wchar_t* const fn[] = {L"CE_StopWave",   L"CE_BeginWave",  L"CE_BeginWave1", L"CE_BeginWave2",
                                        L"CE_StartWave3", L"CE_StartWave4", L"CE_StartWave5", L"CE_StartWave6",
                                        L"CE_StartWave7", L"CE_StartWave8", L"CE_StartWave9", L"CE_StartWave10"};
    uint8_t* s = de_object("Default__KismetSystemLibrary");
    uint8_t* f = s ? de_method(s, "K2_ClearTimer") : NULL;
    if (!f)
        return;
    for (int i = 0; i < 12; i++)
    {
        uint8_t p[64] = {0};
        FStr t = {(wchar_t*)fn[i], (int32_t)wcslen(fn[i]) + 1, (int32_t)wcslen(fn[i]) + 1};
        memcpy(p + ob_at(f, "Object"), &gm, 8);
        memcpy(p + ob_at(f, "FunctionName"), &t, sizeof t);
        o_PE(s, f, p);
    };
}

static void gs_host(DWORD now)
{
    static int was, none;
    static DWORD et, st;
    uint8_t* me = gu_pawn();
    uint8_t* gm = tr_gm();
    if (!me || !gm || tr_step != 3 || gs_going())
        return;
    int kn = cb_prop(gm, "Wave Num"), ka = cb_prop(gm, "Wave Active");
    if (!kn || !ka)
        return;
    static uint8_t* hw;
    if (hw != tr_world)
    {
        hw = tr_world;
        was = none = 0;
        et = 0;
    }
    gs_num = *(int32_t*)(gm + kn);
    int on = gm[ka] != 0;
    gs_wave = on;
    uint8_t* l[8];
    int n = cb_players(me, l), up = 0, all = 0, busy = 0;
    char nm[40];
    for (int i = 0; i < n; i++)
    {
        if (!l[i] || !obj_alive(l[i]) || !de_pawn_name(l[i], nm) || !nm[0])
            continue;
        GsP* e = gs_get(nm, 0);
        int dead = tg_dead(l[i]);
        all++;
        if (!e)
        {
            e = gs_get(nm, 1);
            if (!e)
                continue;
            gs_dirty = 1;
            if (gs_over || (on && gs_num > 0 && now - tr_t0 > 9000))
            {
                e->st = 2;
                if (dead)
                    gs_up(e);
                plog("%s joined during a wave and waits as a ghost", nm);
            }
        }
        e->seen = now;
        if (e->up && !dead)
        {
            e->up = 0;
            gs_dirty = 1;
        }
        if (e->up && dead && now - e->up > 3500)
            gs_up(e);
        if (dead && !e->up && e->st != 1)
        {
            e->st = 1;
            e->t = now;
            e->want = 0;
            gs_dirty = 1;
        }
        if (e->st == 1 && !dead)
        {
            e->st = 0;
            gs_dirty = 1;
        }
        if (e->st == 1 && e->want && !gs_over)
        {
            if (on)
            {
                e->st = 2;
                plog("%s waits as a ghost", nm);
            }
            else
            {
                e->st = 0;
                plog("%s is back", nm);
            }
            gs_dirty = 1;
            gs_up(e);
        }
        if (e->up)
            busy = e->st != 2;
        if (!e->st && !dead)
            up++;
    }
    for (int i = 0; i < 8; i++)
        if (gs_p[i].n[0] && now - gs_p[i].seen > 3000)
        {
            gs_p[i].n[0] = 0;
            gs_dirty = 1;
        }
    if (!gs_over && was && !on && up)
        for (int i = 0; i < 8; i++)
            if (gs_p[i].n[0] && gs_p[i].st == 2)
            {
                gs_p[i].st = 0;
                gs_dirty = 1;
                plog("%s is back after the wave", gs_p[i].n);
            }
    if (!gs_over && !was && on)
        for (int i = 0; i < 8; i++)
            if (gs_p[i].n[0] && gs_p[i].st == 1)
            {
                gs_p[i].st = 0;
                gs_dirty = 1;
                gs_up(&gs_p[i]);
                plog("%s is back for the new wave", gs_p[i].n);
            }
    was = on;
    if (!gs_over && all && !up && !busy)
    {
        if (!et)
            et = now | 1;
        if (now - et > 2000)
        {
            et = 0;
            if (gs_num > 0)
            {
                gs_over = 1;
                gs_dirty = 1;
                plog("Everybody died, waiting for the host");
                gs_stop(gm);
            }
            else if (now - tr_t0 > 4000)
                for (int i = 0; i < 8; i++)
                    if (gs_p[i].n[0] && gs_p[i].st)
                    {
                        gs_p[i].st = 0;
                        gs_dirty = 1;
                        gs_up(&gs_p[i]);
                    }
        }
    }
    else
        et = 0;
    if (gs_dirty || now - st > 1500)
    {
        gs_dirty = 0;
        st = now;
        if (g_hosting)
            gs_send();
    }
}

static struct
{
    uint8_t* c;
    uint64_t id;
    uint8_t r[32], ty;
} gs_c[160];

static int gs_cn;

static void gs_solid1(uint8_t* c, int on)
{
    if (!cb_is(c, "PrimitiveComponent") || cb_is(c, "WidgetComponent"))
        return;
    int e = -1;
    for (int i = 0; i < gs_cn && e < 0; i++)
        if (gs_c[i].c == c && gs_c[i].id == sm_id(c))
            e = i;
    if (on == (e >= 0))
        return;
    uint8_t q[16] = {0};
    uint8_t* g = de_method(c, "GetCollisionResponseToChannel");
    uint8_t* s = de_method(c, "SetCollisionResponseToChannel");
    if (!g || !s)
        return;
    int gr = *(uint16_t*)(g + 0xB8);
    if (on)
    {
        if (gs_cn >= 160)
            return;
        if (de_call(c, "GetCollisionEnabled", q) && !q[0])
            return;
        e = gs_cn++;
        gs_c[e].c = c;
        gs_c[e].id = sm_id(c);
        uint8_t w[16] = {0};
        de_call(c, "GetCollisionObjectType", w);
        gs_c[e].ty = w[0];
        if (w[0] > 2)
        {
            memset(w, 0, 16);
            w[0] = 2;
            de_call(c, "SetCollisionObjectType", w);
        }
        for (int i = 0; i < 32; i++)
        {
            uint8_t p[16] = {0};
            p[0] = (uint8_t)i;
            o_PE(c, g, p);
            gs_c[e].r[i] = p[gr];
            if (i > 1 && p[gr])
            {
                uint8_t z[16] = {0};
                z[0] = (uint8_t)i;
                o_PE(c, s, z);
            }
        }
        return;
    }
    for (int i = 2; i < 32; i++)
        if (gs_c[e].r[i])
        {
            uint8_t z[16] = {0};
            z[0] = (uint8_t)i;
            z[1] = gs_c[e].r[i];
            o_PE(c, s, z);
        }
    if (gs_c[e].ty > 2)
    {
        uint8_t w[16] = {0};
        w[0] = gs_c[e].ty;
        de_call(c, "SetCollisionObjectType", w);
    }
    gs_c[e] = gs_c[--gs_cn];
}

static void gs_kids(uint8_t* c, uint8_t* own, int on, int d)
{
    static int ca;
    if (!c || !obj_alive(c) || d > 10)
        return;
    if (!ca)
        ca = cb_prop(c, "AttachChildren");
    if (*(uint8_t**)(c + 0x20) == own)
        gs_solid1(c, on);
    if (!ca)
        return;
    uint8_t** l = *(uint8_t***)(c + ca);
    int n = *(int32_t*)(c + ca + 8);
    for (int i = 0; l && i < n && i < 100; i++)
        if (l[i] && obj_alive(l[i]) && *(uint8_t**)(l[i] + 0x20) == own)
            gs_kids(l[i], own, on, d + 1);
}

static void gs_solid(uint8_t* pw, int on)
{
    gs_kids(*(uint8_t**)(pw + 0x138), pw, on, 0);
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = hi_hand(pw, d);
        if (h && obj_alive(h))
            gs_kids(*(uint8_t**)(h + 0x138), h, on, 0);
    }
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* s = g_sk[SK_SYNC][i];
        if (obj_alive(s) && de_member(s, "OwnerChar") == pw)
            gs_kids(*(uint8_t**)(s + 0x138), s, on, 0);
    }
}

static uint8_t* tn_tex(uint8_t* m, const char* n);
static void tn_setx(uint8_t* m, const char* n, uint8_t* x);

static struct
{
    uint8_t* c;
    uint64_t id;
    int n, off;
} gs_m[160];

static int gs_mn, gs_kind;

static uint8_t* gs_at2(uint8_t* c, uint8_t* g, int i)
{
    uint8_t p[32] = {0};
    *(int32_t*)p = i;
    o_PE(c, g, p);
    uint8_t* m = *(uint8_t**)(p + *(uint16_t*)(g + 0xB8));
    return m && obj_live(m) ? m : NULL;
}

static uint8_t* gs_pic(uint8_t* m)
{
    static const char* const n[] = {"Diffuse",    "BaseColor",  "Base Color",   "Albedo",
                                    "DiffuseTex", "DiffuseMap", "BaseColorMap", "Base_Color"};
    if (!m)
        return NULL;
    if (cb_is(m, "MaterialInstanceDynamic"))
        for (int i = 0; i < 8; i++)
        {
            uint8_t* x = tn_tex(m, n[i]);
            if (x && obj_live(x))
                return x;
        }
    for (int d = 0; m && d < 6 && obj_live(m) && cb_is(m, "MaterialInstance"); d++)
    {
        int o = cb_prop(m, "TextureParameterValues"), po = cb_prop(m, "Parent");
        uint8_t* a = o ? *(uint8_t**)(m + o) : NULL;
        int c = o ? *(int32_t*)(m + o + 8) : 0;
        for (int i = 0; a && i < c && i < 40; i++)
        {
            char b[80];
            uint8_t t[0x20] = {0};
            memcpy(t + 0x18, a + i * 40, 8);
            cb_name(t, b);
            uint8_t* x = *(uint8_t**)(a + i * 40 + 16);
            for (int k = 0; k < 8; k++)
                if (!strcmp(b, n[k]) && x && obj_live(x))
                    return x;
        }
        m = po ? *(uint8_t**)(m + po) : NULL;
    }
    return NULL;
}

static void gs_part(uint8_t* c, int i, int show)
{
    uint8_t* f = de_method(c, "ShowMaterialSection");
    if (!f)
        return;
    for (int l = 0; l < 4; l++)
    {
        uint8_t p[32] = {0};
        *(int32_t*)(p + ob_at(f, "MaterialID")) = i;
        *(int32_t*)(p + ob_at(f, "SectionIndex")) = i;
        p[ob_at(f, "bShow")] = (uint8_t)show;
        *(int32_t*)(p + ob_at(f, "LODIndex")) = l;
        o_PE(c, f, p);
    }
}

static void gs_num2(uint8_t* m, const char* n, float v)
{
    uint8_t* f = de_method(m, "SetScalarParameterValue");
    if (!f)
        return;
    uint64_t nm = gu_name(n);
    uint8_t p[64] = {0};
    memcpy(p + ob_at(f, "ParameterName"), &nm, 8);
    memcpy(p + ob_at(f, "Value"), &v, 4);
    o_PE(m, f, p);
}

static void gs_col(uint8_t* m, const char* n, float r, float g, float b)
{
    uint8_t* f = de_method(m, "SetVectorParameterValue");
    if (!f)
        return;
    uint64_t nm = gu_name(n);
    uint8_t p[64] = {0};
    float v[4] = {r, g, b, 1};
    memcpy(p + ob_at(f, "ParameterName"), &nm, 8);
    memcpy(p + ob_at(f, "Value"), v, 16);
    o_PE(m, f, p);
}

static void gs_slot(uint8_t* c, uint8_t* s, int i, uint8_t* m)
{
    uint8_t z[32] = {0};
    *(int32_t*)z = i;
    memcpy(z + ob_at(s, "Material"), &m, 8);
    o_PE(c, s, z);
}

static uint8_t* gs_base(int k)
{
    static uint8_t* b[3];
    static const char* const n[3] = {"/Engine/Engine_MI_Shaders/M_Shader_SimpleTranslucent.M_Shader_SimpleTranslucent",
                                     "/Game/Materials/M_Fresnel_Translucent.M_Fresnel_Translucent",
                                     "/Engine/ArtTools/RenderToTexture/Textures/127grey.127grey"};
    if (b[k] && obj_live(b[k]))
        return b[k];
    b[k] = de_load_asset(n[k]);
    tb_hold(b[k]);
    return b[k];
}

static void gs_paint1(uint8_t* c, int on)
{
    if (!cb_is(c, "MeshComponent") || cb_is(c, "WidgetComponent"))
        return;
    int e = -1;
    for (int i = 0; i < gs_mn && e < 0; i++)
        if (gs_m[i].c == c && gs_m[i].id == sm_id(c))
            e = i;
    uint8_t *g = de_method(c, "GetMaterial"), *s = de_method(c, "SetMaterial");
    if (!g || !s)
        return;
    if (!on)
    {
        if (e < 0)
            return;
        int n = gs_m[e].n;
        for (int i = 0; i < n; i++)
        {
            uint8_t* w = gs_at2(c, g, n + i);
            gs_slot(c, s, i, w);
            gs_slot(c, s, n + i, NULL);
            if (gs_m[e].off >> i & 1)
                gs_part(c, i, 1);
        }
        gs_m[e] = gs_m[--gs_mn];
        return;
    }
    uint8_t *b = gs_base(gs_kind), *grey = gs_base(2), *mk = de_method(c, "CreateDynamicMaterialInstance");
    uint8_t q[32] = {0};
    if (!b || !mk || !de_call(c, "GetNumMaterials", q))
        return;
    int n = e >= 0 ? gs_m[e].n : *(int32_t*)q;
    if (n < 1 || n > 16)
        return;
    if (e < 0)
    {
        if (gs_mn >= 160)
            return;
        e = gs_mn++;
        gs_m[e].c = c;
        gs_m[e].id = sm_id(c);
        gs_m[e].n = n;
        gs_m[e].off = 0;
    }
    for (int i = 0; i < n; i++)
    {
        uint8_t* was = gs_at2(c, g, i);
        static int pa;
        if (was && !pa && cb_is(was, "MaterialInstance"))
            pa = cb_prop(was, "Parent");
        int mine = was && pa && cb_is(was, "MaterialInstanceDynamic") &&
                   (*(uint8_t**)(was + pa) == gs_base(0) || *(uint8_t**)(was + pa) == gs_base(1));
        if (mine && *(uint8_t**)(was + pa) == b)
            continue;
        if (mine)
            was = gs_at2(c, g, n + i);
        else
            gs_slot(c, s, n + i, was);
        uint8_t* pic = gs_pic(was);
        char pn[80] = "-";
        uint8_t* pr = was && pa && cb_is(was, "MaterialInstance") ? *(uint8_t**)(was + pa) : NULL;
        if (pr)
            cb_name(pr, pn);
        if (strstr(pn, "_Legs_Base"))
            pic = grey;
        uint8_t y[64] = {0};
        *(int32_t*)(y + ob_at(mk, "ElementIndex")) = i;
        memcpy(y + ob_at(mk, "SourceMaterial"), &b, 8);
        o_PE(c, mk, y);
        uint8_t* d = *(uint8_t**)(y + *(uint16_t*)(mk + 0xB8));
        if (!d)
            continue;
        if (gs_kind == 0)
        {
            tn_setx(d, "Diffuse", pic ? pic : grey);
            tn_setx(d, "OpacityMask", grey);
            if (!pic && !(gs_m[e].off >> i & 1) && cb_is(c, "SkinnedMeshComponent"))
            {
                gs_m[e].off |= 1 << i;
                gs_part(c, i, 0);
            }
        }
        else
        {
            gs_col(d, "Base", .55f, .66f, .74f);
            gs_col(d, "Emissive", .25f, .42f, .55f);
            gs_num2(d, "Fill", .25f);
            gs_num2(d, "Opacity", .45f);
        }
        static int said;
        char x[80], z[80];
        if (said++ < 90)
        {
            cb_name(c, x);
            if (was)
                cb_name(was, z);
        }
    }
}

static void gs_paint(uint8_t* c, int on, int d)
{
    static int ca;
    if (!c || !obj_alive(c) || d > 12)
        return;
    if (!ca)
        ca = cb_prop(c, "AttachChildren");
    gs_paint1(c, on);
    if (!ca)
        return;
    uint8_t** l = *(uint8_t***)(c + ca);
    int n = *(int32_t*)(c + ca + 8);
    for (int i = 0; l && i < n && i < 120; i++)
        if (l[i] && obj_alive(l[i]))
            gs_paint(l[i], on, d + 1);
}

static struct
{
    uint8_t* o;
    uint64_t id;
    int lit;
} gs_t[16];

static void gs_torch1(uint8_t* o, int on)
{
    int e = -1, f = -1;
    static int hb;
    if (!o || !obj_alive(o))
        return;
    if (!hb)
        hb = ob_byte(o, "bHidden");
    for (int i = 0; i < 16; i++)
    {
        if (gs_t[i].o == o && gs_t[i].id == sm_id(o))
            e = i;
        else if (f < 0 && (!gs_t[i].o || !obj_alive(gs_t[i].o)))
            f = i;
    }
    uint8_t* c = de_member(o, "SpotLight");
    uint8_t q[16] = {0};
    if (!on)
    {
        if (e < 0)
            return;
        gs_t[e].o = NULL;
        de_call(o, "SetActorHiddenInGame", q);
        if (c && obj_alive(c))
        {
            memset(q, 0, 16);
            de_call(c, "SetHiddenInGame", q);
            q[0] = 1;
            if (gs_t[e].lit)
                de_call(c, "SetVisibility", q);
        }
        return;
    }
    if (e < 0)
    {
        if (f < 0)
            return;
        e = f;
        gs_t[e].o = o;
        gs_t[e].id = sm_id(o);
        gs_t[e].lit = c && obj_alive(c) && de_call(c, "IsVisible", q) && q[0];
        memset(q, 0, 16);
    }
    if (hb > 0 && !ob_bool(o, hb))
    {
        q[0] = 1;
        de_call(o, "SetActorHiddenInGame", q);
    }
    static int vb;
    if (c && obj_alive(c))
    {
        if (!vb)
            vb = ob_byte(c, "bVisible");
        if (vb > 0 && ob_bool(c, vb))
        {
            memset(q, 0, 16);
            de_call(c, "SetVisibility", q);
        }
    }
}

static void gs_torch(uint8_t* pw, uint8_t* me, int on)
{
    if (pw == me)
    {
        lm_mine(me);
        gs_torch1(lm_torch, on);
        return;
    }
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* s = g_sk[SK_SYNC][i];
        static int cc;
        if (!obj_alive(s) || de_member(s, "OwnerChar") != pw)
            continue;
        if (!cc)
            cc = cb_prop(s, "Clones");
        uint8_t** c = cc ? *(uint8_t***)(s + cc) : NULL;
        int n = cc ? *(int32_t*)(s + cc + 8) : 0;
        for (int k = 0; c && k < n && k < 60; k++)
            if (c[k] && obj_alive(c[k]) && cb_is(c[k], "BP_Flashlight_C"))
                gs_torch1(c[k], on);
    }
    for (int i = 0; i < g_skn[SK_LIGHT]; i++)
    {
        uint8_t* o = g_sk[SK_LIGHT][i];
        if (obj_alive(o) && actor_world(o) == tr_world && tv_mine(o, pw))
            gs_torch1(o, on);
    }
}

static void gs_look(uint8_t* pw, uint8_t* me, int on)
{
    if (pw == me)
        return;
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* s = g_sk[SK_SYNC][i];
        if (!obj_alive(s) || de_member(s, "OwnerChar") != pw)
            continue;
        uint8_t* av = de_member(s, "Avatar");
        if (av && obj_alive(av))
            gs_paint(av, on, 0);
        static int cc;
        if (!cc)
            cc = cb_prop(s, "Clones");
        uint8_t** c = cc ? *(uint8_t***)(s + cc) : NULL;
        int n = cc ? *(int32_t*)(s + cc + 8) : 0;
        for (int k = 0; c && k < n && k < 60; k++)
            if (c[k] && obj_alive(c[k]) && !cb_is(c[k], "BP_Flashlight_C"))
                gs_paint(*(uint8_t**)(c[k] + 0x138), on, 0);
    }
    static int hb;
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("SDIInventoryActor", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != tr_world || cb_is(o, "TWDIngredient") || cb_is(o, "BP_Flashlight_C"))
            continue;
        if (!hb)
            hb = ob_byte(o, "bHidden");
        if (on && hb > 0 && ob_bool(o, hb))
            continue;
        if (tv_mine(o, pw))
            gs_paint(*(uint8_t**)(o + 0x138), on, 0);
    }
}

static void gs_drop(uint8_t* me)
{
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = hi_hand(me, d);
        uint8_t* it = h && obj_alive(h) ? hn_item(me, d) : NULL;
        if (!it || !cb_is(it, "SDIHeldActor"))
            continue;
        uint8_t* f = de_method(it, "Drop");
        uint8_t p[128] = {0};
        if (f)
            o_PE(it, f, p);
        static int said;
        char a[80];
        if (said++ < 20)
            cb_name(it, a);
    }
}

static void gs_mine(uint8_t* me, int on, DWORD now)
{
    gs_me = on;
    if (on)
    {
        if (gs_att && now - gs_att < 90000)
            wa_put(me, gs_at[0], gs_at[1], gs_at[2]);
        gs_att = 0;
        tg_say("You are a ghost. You come back after this wave.");
        plog("You are a ghost until this wave is over");
        return;
    }
    const float* s = tr_m[g_trial].s;
    wa_put(me, s[0] + rand() % 120, s[1] + rand() % 120 - 60, s[2]);
    uint8_t q[32] = {0};
    ((float*)q)[1] = s[3];
    uint8_t* pc = gu_pc();
    if (pc)
        de_call(pc, "SetControlRotation", q);
    tg_say("You are back!");
    plog("You are back in the game");
}

static void gs_hands(uint8_t* me);

static void gs_tick(void)
{
    static DWORD t, slow;

    static struct
    {
        uint8_t* p;
        int on;
    } h[8];

    DWORD now = GetTickCount();
    if (now - t < 50)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!gs_on() || !me || actor_world(me) != tr_world)
    {
        if (gs_pn || gs_w)
        {
            memset(gs_p, 0, sizeof gs_p);
            memset(h, 0, sizeof h);
            gs_pn = gs_cn = gs_mn = gs_over = gs_me = gs_pick = 0;
            gs_att = 0;
            gs_w = NULL;
        }
        return;
    }
    if (gs_w != tr_world)
    {
        gs_w = tr_world;
        gs_away = 0;
        memset(gs_p, 0, sizeof gs_p);
        memset(h, 0, sizeof h);
        gs_pn = gs_cn = gs_mn = gs_over = gs_me = gs_pick = 0;
        gs_att = 0;
        gs_wave = gs_num = 0;
    }
    if (!g_client)
    {
        static DWORD ht;
        if (now - ht >= 100)
        {
            ht = now;
            gs_host(now);
        }
    }
    uint8_t* l[8];
    int n = cb_players(me, l), k = 0, again = now - slow > 900;
    if (again)
        slow = now;
    char nm[40];
    if (tg_dead(me))
    {
        float* z = wa_loc(me);
        if (z)
        {
            memcpy(gs_at, z, 12);
            gs_att = now | 1;
        }
    }
    for (int i = 0; i < n; i++)
    {
        if (!l[i] || !obj_alive(l[i]) || !de_pawn_name(l[i], nm))
            continue;
        int on = gs_state(nm) == 2 && !tg_dead(l[i]), j = -1, e = -1;
        for (int a = 0; a < 8; a++)
        {
            if (h[a].p == l[i])
                j = a;
            if (e < 0 && (!h[a].p || !obj_alive(h[a].p)))
                e = a;
        }
        if (on)
            gs_pw[k++] = l[i];
        if (j < 0)
        {
            if (!on || e < 0)
                continue;
            j = e;
            h[j].p = l[i];
            h[j].on = 0;
        }
        if (h[j].on != on)
        {
            h[j].on = on;
            gs_pn = k;
            if (!on)
            {
                for (int a = 0; a < k; a++)
                    if (gs_pw[a] == l[i])
                        gs_pw[a] = NULL;
            }
            gs_solid(l[i], on);
            gs_look(l[i], me, on);
            gs_torch(l[i], me, on);
            if (l[i] == me)
                gs_mine(me, on, now);
        }
        else if (on)
        {
            gs_torch(l[i], me, 1);
            if (again)
            {
                gs_solid(l[i], 1);
                gs_look(l[i], me, 1);
            }
        }
        if (!g_client)
        {
            static int vb;
            uint8_t* c = de_member(l[i], "Controller");
            if (c && obj_alive(c))
            {
                if (!vb)
                    vb = ob_byte(c, "bInvisibleToAI");
                if (vb > 0 && ob_bool(c, vb) != on)
                {
                    if (on)
                        c[vb >> 8] |= (uint8_t)(vb & 255);
                    else
                        c[vb >> 8] &= (uint8_t) ~(vb & 255);
                }
            }
        }
    }
    gs_pn = k;
    if (gs_me)
    {
        gs_hands(me);
        gs_drop(me);
    }
}

static void* (*o_GsGrip)(void*, void*, void*, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);

static void* h_GsGrip(void* a, void* b, void* c, uint64_t d, uint64_t e, uint64_t f, uint64_t g, uint64_t h, uint64_t i, uint64_t j,
                      uint64_t k)
{
    if (gs_me)
        return NULL;
    return o_GsGrip(a, b, c, d, e, f, g, h, i, j, k);
}

typedef uint64_t (*GsF)(void*, void*, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static GsF gs_f1, gs_f2;

static void gs_no(const char* w)
{
}

static uint64_t gs_g1(void* a, void* b, uint64_t c, uint64_t d, uint64_t e, uint64_t f, uint64_t g, uint64_t h)
{
    if (gs_me)
    {
        gs_no("item");
        return 0;
    }
    return gs_f1(a, b, c, d, e, f, g, h);
}

static uint64_t gs_g2(void* a, void* b, uint64_t c, uint64_t d, uint64_t e, uint64_t f, uint64_t g, uint64_t h)
{
    if (gs_me)
    {
        gs_no("slot");
        return 0;
    }
    return gs_f2(a, b, c, d, e, f, g, h);
}

static void gs_hands(uint8_t* me)
{
    static void** done;
    uint8_t* h = hi_hand(me, 1);
    if (!h || !obj_alive(h))
        return;
    void** vt = *(void***)h;
    if (vt == done)
        return;
    done = vt;
    DWORD old;
    static const int at[2] = {0x948 / 8, 0xAF0 / 8};
    GsF* o[2] = {&gs_f1, &gs_f2};
    GsF n[2] = {gs_g1, gs_g2};
    for (int i = 0; i < 2; i++)
    {
        if (vt[at[i]] == (void*)n[i] || !VirtualProtect(&vt[at[i]], 8, PAGE_READWRITE, &old))
            continue;
        *o[i] = (GsF)vt[at[i]];
        vt[at[i]] = (void*)n[i];
        VirtualProtect(&vt[at[i]], 8, old, &old);
    }
}

static void gs_hook(void)
{
    static const uint8_t p[16] = {0x48, 0x89, 0x5C, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57};
    hook_fn("GhostHands", 0x141EA20, p, 16, (void*)h_GsGrip, (void**)&o_GsGrip);
}

static void gs_wait(uint8_t* menu)
{
    if (g_hosting)
    {
        char nm[40];
        uint8_t* me = gu_pawn();
        if (me && de_pawn_name(me, nm))
            gs_ask(nm);
    }
    else if (!InterlockedExchange(&g_revive_busy, 1))
        CreateThread(NULL, 0, revive_thread, NULL, 0, NULL);
    de_menu_close(menu);
}

static int gs_arm;
static DWORD gs_armt;

static int gs_btn(uint8_t* o, int k)
{
    if (!gs_on() || (!gs_over && k > 1))
        return 0;
    if (k == 1)
    {
        if (!gs_over)
            gs_wait(o);
        return 1;
    }
    if (g_client)
        return 1;
    if (k == 2)
    {
        gs_pick = 1;
        return 1;
    }
    DWORD now = GetTickCount();
    if (gs_arm && now - gs_armt < 5000 && now - gs_armt > 250)
    {
        gs_arm = 0;
        gs_over = 0;
        gs_away = now | 1;
        lobby_close();
        plog("Server closed from the death menu");
        run_cmd(actor_world(gu_pawn()), L"disconnect");
    }
    else if (!gs_arm)
    {
        gs_arm = 1;
        gs_armt = now;
    }
    return 1;
}

static fnExec gs_o1, gs_o2, gs_o3;

static void gs_b1(void* c, void* s, void* r)
{
    if (!gs_btn(c, 1))
        gs_o1(c, s, r);
}

static void gs_b2(void* c, void* s, void* r)
{
    if (!gs_btn(c, 2))
        gs_o2(c, s, r);
}

static void gs_b3(void* c, void* s, void* r)
{
    if (!gs_btn(c, 3))
        gs_o3(c, s, r);
}

static fnExec gs_o4;

static void gs_b4(void* c, void* s, void* r)
{
    if (gs_on() && gs_over && !g_client)
    {
        gs_pick = 0;
        return;
    }
    gs_o4(c, s, r);
}

static int gs_tie(uint8_t* c, const char* n, fnExec h, fnExec* o)
{
    char a[140];
    snprintf(a, 140, "BndEvt__%s_OnPressedEventDispatcher__DelegateSignature", n);
    uint64_t v = gu_name(a);
    for (uint8_t* f = *(uint8_t**)(c + 0x48); !CB_BAD(f); f = *(uint8_t**)(f + 0x28))
        if (*(uint64_t*)(f + 0x18) == v && *(fnExec*)(f + 0xD8) != h)
        {
            *o = *(fnExec*)(f + 0xD8);
            *(fnExec*)(f + 0xD8) = h;
            return 1;
        }
    return 0;
}

static void gs_link(uint8_t* d)
{
    static uint8_t* lc;
    uint8_t* c = *(uint8_t**)(d + 0x10);
    if (c == lc)
        return;
    lc = c;
    gs_tie(c, "BTNRevive_K2Node_ComponentBoundEvent_14", gs_b1, &gs_o1);
    gs_tie(c, "BTNRestart_K2Node_ComponentBoundEvent_15", gs_b2, &gs_o2);
    gs_tie(c, "BTNLoadCustom_K2Node_ComponentBoundEvent_16", gs_b3, &gs_o3);
}

static void gs_maps(uint8_t* w)
{
    static uint8_t* lc;
    uint8_t* c = *(uint8_t**)(w + 0x10);
    if (c != lc)
    {
        lc = c;
        gs_tie(c, "WBP_ButtonBack_K2Node_ComponentBoundEvent_7", gs_b4, &gs_o4);
    }
    uint8_t* b = de_member(w, "WBP_ButtonBack");
    uint8_t q[16] = {0};
    if (b && obj_alive(b))
    {
        de_call(b, "SetVisibility", q);
        hm_text(de_member(b, "TextBlock_MainText"), "Back");
    }
}

static void gs_label(uint8_t* d, const char* b, const char* s)
{
    uint8_t* x = de_member(d, b);
    if (!x || !obj_alive(x))
        return;
    uint8_t q[16] = {0};
    q[0] = s ? 0 : 1;
    de_call(x, "SetVisibility", q);
    if (s)
        hm_text(de_member(x, "TextBlock_MainText"), s);
}

static void gs_menu(uint8_t* d, int dead)
{
    static uint8_t* was;
    static int wk;
    static DWORD t;
    DWORD now = GetTickCount();
    if (gs_arm && now - gs_armt > 5000)
        gs_arm = 0;
    int k = gs_over ? (g_client ? 3 : 2 + gs_arm * 8) : dead ? 1 : 0;
    if (!k || !d || !obj_alive(d))
        return;
    gs_link(d);
    if (was == d && wk == k && now - t < 400)
        return;
    was = d;
    wk = k;
    t = now;
    gs_label(d, "BTNRevive", k == 1 ? "Wait as Ghost" : NULL);
    gs_label(d, "BTNRestart", (k & 7) == 2 ? "Restart" : NULL);
    gs_label(d, "BTNLoadCustom", k == 2 ? "Close Server" : k == 10 ? "Are you sure?" : NULL);
    gs_label(d, "BTNQuit", (k & 7) == 2 ? "Exit to Main Menu" : "Return to Menu");
    hm_text(de_member(d, "TXT_Death"), k == 3 ? "Waiting for Host" : (k & 7) == 2 ? "EVERYONE HAS DIED." : "YOU HAVE DIED.");
}

static void gs_open(void)
{
    static DWORD t, s;
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    if (!gs_over || gs_going() || gs_w != tr_world || !me || actor_world(me) != tr_world)
    {
        s = 0;
        return;
    }
    if (!s)
        s = now | 1;
    if (now - s < 1200 || g_local_pause || now - t < 1500)
        return;
    t = now;
    uint8_t* pc = de_my_pc();
    uint8_t no[8] = {0};
    if (pc)
        de_call(pc, "HandlePause", no);
}
