// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    uint8_t *sync, *pawn, *comp, *wid, *trk;
    char name[40];
    int hp, vis, los, bad, part, coins, gho;
    DWORD t;
} TgTag;

static TgTag g_tag[8];
static uint8_t* g_tag_cls;

static void nt_vis(TgTag* t, int v)
{
    if (t->vis == v || !t->comp || !obj_alive(t->comp))
        return;
    t->vis = v;
    ob_flag(t->comp, "SetVisibility", v);
}

static void nt_paint(TgTag* t)
{
    static const float col[5][4] = {
        {.62f, .045f, .03f, 1}, {.82f, .38f, .03f, 1}, {.12f, .42f, .08f, 1}, {.07f, .27f, .55f, 1}, {.36f, .10f, .42f, 1}};
    int k = 0;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int n = cb_players(me, l);
    for (int i = 0; i < n; i++)
    {
        char o[40];
        if (l[i] && l[i] != t->pawn && obj_alive(l[i]) && de_pawn_name(l[i], o) && strcmp(o, t->name) < 0)
            k++;
    }
    uint8_t* h = de_member(t->trk, "PBAR_CurrentHealth");
    uint8_t* s = de_member(t->trk, "PBAR_CurrentStamina");
    if (!h || !s || !obj_alive(h) || !obj_alive(s))
    {
        return;
    }
    int o = cb_prop(h, "WidgetStyle");
    if (!o)
        return;
    uint8_t *a = h + o + 0x90, *b = s + o + 0x90;
    uint8_t *ra = *(uint8_t**)(a + 0x48), *rb = *(uint8_t**)(b + 0x48);
    char x[80] = "-", y[80] = "-";
    if (ra && obj_alive(ra))
        cb_name(ra, x);
    if (rb && obj_alive(rb))
        cb_name(rb, y);
    if (!strcmp(x, "-") || !strcmp(y, "-"))
        return;
    memcpy(a + 0x20, b + 0x20, 0x4C);
    uint8_t q[64] = {0};
    memcpy(q, col[k % 5], 16);
    de_call(h, "SetFillColorAndOpacity", q);
}

static int nt_make(TgTag* t)
{
    static uint8_t* wc;
    if (!wc)
        wc = de_object("WidgetComponent");
    if (!g_tag_cls || !obj_alive(g_tag_cls))
        g_tag_cls = de_load("/Game/TWDMP/WBP_MPTag.WBP_MPTag_C");
    static uint8_t* lib;
    if (!lib)
        lib = de_object("Default__WidgetBlueprintLibrary");
    if (g_tag_cls)
    {
        int32_t ix = *(int32_t*)(g_tag_cls + 0xC);
        uint8_t* it = (*(uint8_t***)(g_base + 0x69D5090))[ix >> 16] + (size_t)(ix & 0xFFFF) * 0x18;
        *(int32_t*)(it + 8) |= 1 << 30;
    }
    uint8_t* pc = gu_pc();
    if (!wc || !g_tag_cls || !lib || !pc)
    {
        return 0;
    }
    uint8_t* fn = ob_fn(t->sync, "AddComponentByClass");
    __attribute__((aligned(16))) uint8_t p[256] = {0};
    ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    if (!fn)
        return 0;
    memcpy(p + ob_at(fn, "Class"), &wc, 8);
    p[ob_at(fn, "bManualAttachment")] = 1;
    memcpy(p + ob_at(fn, "RelativeTransform"), &id, 48);
    o_PE(t->sync, fn, p);
    uint8_t* c = *(uint8_t**)(p + ob_at(fn, "ReturnValue"));
    if (!c || !obj_alive(c))
        return 0;
    t->comp = c;
    uint8_t q[64] = {0};
    de_call(c, "SetCollisionEnabled", q);
    int bm = cb_prop(c, "BlendMode");
    if (bm)
        c[bm] = 2;
    memset(q, 0, 64);
    float dsz[2] = {640, 230};
    memcpy(q, dsz, 8);
    de_call(c, "SetDrawSize", q);
    ob_flag(c, "SetCastShadow", 0);
    ob_flag(c, "SetTwoSided", 1);
    uint8_t* cr = ob_fn(lib, "Create");
    memset(p, 0, 256);
    if (!cr)
        return 0;
    memcpy(p + ob_at(cr, "WorldContextObject"), &t->sync, 8);
    memcpy(p + ob_at(cr, "WidgetType"), &g_tag_cls, 8);
    memcpy(p + ob_at(cr, "OwningPlayer"), &pc, 8);
    o_PE(lib, cr, p);
    t->wid = *(uint8_t**)(p + ob_at(cr, "ReturnValue"));
    if (!t->wid)
    {
        return 0;
    }
    memset(q, 0, 64);
    memcpy(q, &t->wid, 8);
    de_call(c, "SetWidget", q);
    hm_text(de_member(t->wid, "TagName"), t->name);
    static uint8_t* tc;
    if (!tc || !obj_alive(tc))
        tc = de_object("WBP_HealthStaminaTracker_C");
    uint8_t* hold = de_member(t->wid, "TagHold");
    if (tc && hold)
    {
        memset(p, 0, 256);
        memcpy(p + ob_at(cr, "WorldContextObject"), &t->sync, 8);
        memcpy(p + ob_at(cr, "WidgetType"), &tc, 8);
        memcpy(p + ob_at(cr, "OwningPlayer"), &pc, 8);
        o_PE(lib, cr, p);
        t->trk = *(uint8_t**)(p + ob_at(cr, "ReturnValue"));
        if (t->trk)
        {
            nt_paint(t);
            memset(q, 0, 64);
            memcpy(q, &t->trk, 8);
            de_call(hold, "AddChild", q);
        }
    }
    t->vis = -1;
    t->hp = -1;
    t->coins = -2;
    return 1;
}

static void nt_mine(uint8_t* me, DWORD now)
{
    static DWORD t;
    if (now - t < 150)
        return;
    t = now;
    EvVit e;
    memset(&e, 0, sizeof e);
    if (!de_pawn_name(me, e.n))
        return;
    e.n[39] = 0;
    float k = vt_f(me, "GetCurrentPeakMaxStamina"), c = vt_f(me, "GetCurrentStamina"), m = vt_f(me, "GetCurrentStaminaMax");
    if (k < 1)
        return;
    c = c / k;
    m = m / k;
    if (c < 0)
        c = 0;
    if (c > 1)
        c = 1;
    if (m < 0)
        m = 0;
    if (m > 1)
        m = 1;
    e.v[0] = (uint8_t)(c * 255 + .5f);
    e.v[1] = (uint8_t)(m * 255 + .5f);
    ev_vm = e;
    ev_vmt = now;
}

static void nt_bar(TgTag* t, const char* n, const char* fn, float v)
{
    uint8_t* b = de_member(t->trk, n);
    uint8_t q[32] = {0};
    memcpy(q, &v, 4);
    if (b && obj_alive(b))
        de_call(b, fn, q);
}

static void nt_stam(TgTag* t, DWORD now)
{
    for (int i = 0; i < 8; i++)
        if (ev_vs[i].n[0] && !strcmp(ev_vs[i].n, t->name) && now - ev_vt[i] < 3000)
        {
            float c = ev_vs[i].v[0] / 255.f, m = ev_vs[i].v[1] / 255.f;
            nt_bar(t, "PBAR_CurrentStamina", "SetPercent", c);
            nt_bar(t, "PBAR_BuffedStamina", "SetPercent", c);
            nt_bar(t, "PBAR_Hunger", "SetPercent", 1 - m);
            nt_bar(t, "Slider_Hunger", "SetValue", m);
            return;
        }
}

static int tg_zone(uint8_t* p)
{
    char n[80];
    uint8_t* w = p ? actor_world(p) : NULL;
    float* z = p ? wa_loc(p) : NULL;
    if (!w || !z)
        return 0;
    cb_name(w, n);
    if (strstr(n, "DT_Tower"))
        return z[2] < 13000 ? 1 : z[2] < 15000 ? 2 : z[2] < 16050 ? 3 : 4;
    if (strstr(n, "Hub"))
    {
        float x = z[0] - 10879, y = z[1] + 19871;
        return x * x + y * y < 8.1e7f ? 6 : 5;
    }
    return 0;
}

static int tm_seen(const char* who);
static int ht_on(const char* who);

static void nt_coin(TgTag* t)
{
    uint8_t* x = de_member(t->wid, "TagCoins");
    if (!x || !obj_alive(x))
    {
        return;
    }
    int c = g_trial ? tm_seen(t->name) : -1;
    if (c == t->coins)
        return;
    t->coins = c;
    uint8_t q[16] = {0};
    q[0] = c < 0 ? 1 : 3;
    de_call(x, "SetVisibility", q);
    if (c >= 0)
    {
        char s[40];
        snprintf(s, 40, c == 1 ? "%d Bitecoin" : "%d Bitecoins", c);
        hm_text(x, s);
    }
}

static int gs_state(const char* n);

static void nt_ghost(TgTag* t)
{
    int g = gs_state(t->name) == 2;
    if (t->gho == g + 1)
        return;
    t->gho = g + 1;
    uint8_t* n = de_member(t->wid, "TagName");
    if (!n || !obj_alive(n))
        return;
    static float was[4];
    static int got;
    int o = cb_prop(n, "ColorAndOpacity");
    if (!got && o)
    {
        memcpy(was, n + o, 16);
        got = 1;
    }
    uint8_t q[64] = {0};
    static const float red[4] = {.85f, .02f, .01f, 1};
    memcpy(q, g ? red : was, 16);
    de_call(n, "SetColorAndOpacity", q);
}

static void nt_tick(void)
{
    uint8_t* me = gu_pawn();
    if (!me || g_solo || (!g_hosting && !g_client))
        return;
    DWORD now = GetTickCount();
    nt_mine(me, now);
    int allow = !en_on, wsl = g_slot >= 1 && g_slot <= 6 ? g_slot : 0,
        walls = g_hosting    ? g_ss[wsl].walls
                : g_cf_valid ? g_cf[4] >> 1 & 1
                             : 1;
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* s = g_sk[SK_SYNC][i];
        if (!obj_alive(s))
            continue;
        int known = 0;
        for (int j = 0; j < 8; j++)
            if (g_tag[j].sync == s)
                known = 1;
        if (known)
            continue;
        uint8_t* pw = de_member(s, "OwnerChar");
        if (!pw || pw == me || !obj_alive(pw) || actor_world(s) != actor_world(me))
            continue;
        char nm[40];
        if (!de_pawn_name(pw, nm) || !nm[0])
            continue;
        for (int j = 0; j < 8; j++)
            if (!g_tag[j].sync || !obj_alive(g_tag[j].sync))
            {
                memset(&g_tag[j], 0, sizeof g_tag[j]);
                g_tag[j].sync = s;
                g_tag[j].pawn = pw;
                snprintf(g_tag[j].name, 40, "%s", nm);
                if (!nt_make(&g_tag[j]))
                    g_tag[j].bad = 1;
                break;
            }
    }
    uint8_t* pc = gu_pc();
    uint8_t* cm = pc ? de_member(pc, "PlayerCameraManager") : NULL;
    if (!cm || !obj_alive(cm))
        return;
    float cam[16] = {0};
    de_call(cm, "GetCameraLocation", cam);
    float crt[16] = {0};
    de_call(cm, "GetCameraRotation", crt);
    static uint64_t head;
    if (!head)
        head = gu_name("head");
    for (int j = 0; j < 8; j++)
    {
        TgTag* t = &g_tag[j];
        if (!t->sync || t->bad)
            continue;
        if (!obj_alive(t->sync) || !obj_alive(t->pawn) || !obj_alive(t->comp))
        {
            t->sync = NULL;
            continue;
        }
        if (now - t->t > 200)
        {
            t->t = now;
            nt_ghost(t);
            {
                nt_coin(t);
                int part = 3;
                if (t->part != part + 1)
                {
                    t->part = part + 1;
                    uint8_t* tn = de_member(t->wid, "TagName");
                    uint8_t q[16] = {0};
                    q[0] = 3;
                    if (tn && obj_alive(tn))
                        de_call(tn, "SetVisibility", q);
                    memset(q, 0, 16);
                    q[0] = 3;
                    if (t->trk && obj_alive(t->trk))
                        de_call(t->trk, "SetVisibility", q);
                }
            }
            float h = vt_f(t->pawn, "GetHealthValue"), m = vt_f(t->pawn, "GetCurrentMaxHealthValue");
            int hp = m > 0 ? (int)(h / m * 100 + .5f) : 100;
            if (hp < 0)
                hp = 0;
            if (hp > 100)
                hp = 100;
            t->hp = hp;
            if (t->trk && obj_alive(t->trk))
            {
                uint8_t q[64] = {0};
                memcpy(q, &t->pawn, 8);
                q[8] = 1;
                de_call(t->trk, "RefreshHealthAndStamina", q);
                nt_stam(t, now);
                static const char* off[] = {"HBOX_Statuses", "HB_KillStreak", "VB_Multiplier"};
                for (int i = 0; i < 3; i++)
                {
                    uint8_t* b = de_member(t->trk, off[i]);
                    if (b && obj_alive(b))
                        ob_flag(b, "SetVisibility", 1);
                }
            }
            uint8_t* lf = ob_fn(pc, "LineOfSightTo");
            if (lf)
            {
                uint8_t q[64] = {0};
                memcpy(q + ob_at(lf, "Other"), &t->pawn, 8);
                o_PE(pc, lf, q);
                int ok = q[ob_at(lf, "ReturnValue")];
                t->los = ok ? 4 : t->los > 0 ? t->los - 1 : 0;
            }
        }
        uint8_t* av = de_member(t->sync, "Avatar");
        if (!av || !obj_alive(av))
        {
            nt_vis(t, 0);
            continue;
        }
        float q[16] = {0};
        memcpy(q, &head, 8);
        uint8_t* sf = ob_fn(av, "GetSocketLocation");
        if (!sf)
            return;
        o_PE(av, sf, q);
        float* hp3 = (float*)((uint8_t*)q + ob_at(sf, "ReturnValue"));
        float at[3] = {hp3[0], hp3[1], hp3[2] + (ht_on(t->name) ? 37 : 25)}, d[3] = {cam[0] - at[0], cam[1] - at[1], cam[2] - at[2]};
        float r = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        int show = allow && t->hp > 0 && r > 40 && r < g_me.tagdist * 100.f && (t->los || (walls && tg_zone(me) == tg_zone(t->pawn)));
        nt_vis(t, show);
        if (!show)
            continue;
        float sc = .105f * powf(r < 250 ? 1.f : r / 250.f, .77f);
        if (!t->los && walls && r > 150)
        {
            float k = 110.f / r;
            at[0] = cam[0] - d[0] * k;
            at[1] = cam[1] - d[1] * k;
            at[2] = cam[2] - d[2] * k;
            sc *= k;
        }
        else
            at[2] += 90.f * sc;
        static uint8_t* mv;
        static int ml, mr, mt;
        if (!mv)
        {
            mv = ob_fn(t->comp, "K2_SetWorldLocationAndRotation");
            if (!mv)
                return;
            ml = ob_parm(mv, "NewLocation");
            mr = ob_parm(mv, "NewRotation");
            mt = ob_parm(mv, "bTeleport");
        }
        uint8_t p[256] = {0};
        float rot[3] = {-crt[0], crt[1] + 180.f, 0};
        memcpy(p + ml, at, 12);
        memcpy(p + mr, rot, 12);
        p[mt] = 1;
        o_PE(t->comp, mv, p);
        float s3[4] = {sc, sc, sc, 0};
        de_call(t->comp, "SetWorldScale3D", s3);
    }
}
