// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int ob_byte(uint8_t* o, const char* n);
static int ob_bool(uint8_t* o, int bm);
static void ob_flag(uint8_t* o, const char* fn, int v);

static int vf_skip(uint8_t* o, uint8_t* f)
{
    static const char* k_n[] = {"UpdatePlayerVitals",
                                "HandleAddBloodSplatter",
                                "AddSmallNotification",
                                "OnNewNotification",
                                "NotifyItemStored",
                                "ShowSaveGameNotification",
                                "ShowActiveTutorial",
                                "HandleShowActiveTutorial",
                                "HandleUpdateObjectInteract",
                                "HandleRefreshObjectInteractPrompts",
                                "HandleUpdateHUDQuickInvUI",
                                "UpdateSkipStatus",
                                "AddTutorialNotification",
                                "UpdateBandagingProgress",
                                "UpdateGutsProgress",
                                "OnFactionReactionChanged",
                                "OnFactionReputationChanged",
                                "EventOnRecipeUnlocked",
                                "OnSaveNote"};
    static uint32_t id[24];
    static int n;
    static uint8_t* seen[24];
    static uint32_t nm0;
    uint32_t nm = *(uint32_t*)(f + 0x18);
    (void)seen;
    (void)nm0;
    if ((!g_hosting && !g_client) || g_solo || !cb_names)
        return 0;
    if (!n)
    {
        static DWORD t;
        DWORD now = GetTickCount();
        if (now - t < 1000)
            return 0;
        t = now;
        uint8_t* c = de_alive_of("BP_BaseVR3HMDCameraActor_C");
        if (!c)
            return 0;
        for (int i = 0; i < (int)(sizeof k_n / sizeof k_n[0]); i++)
        {
            uint8_t* q = de_method(c, k_n[i]);
            id[i] = q ? *(uint32_t*)(q + 0x18) : 0;
        }
        n = (int)(sizeof k_n / sizeof k_n[0]);
    }
    int hit = 0;
    for (int i = 0; i < n; i++)
        if (id[i] == nm)
            hit = 1;
    if (!hit || !cb_is(o, "BP_BaseVR3HMDCameraActor_C"))
        return 0;
    uint8_t* w = de_member(o, "PlayerCharacter");
    uint8_t* me = gu_pawn();
    if (!w || !me || w == me)
        return 0;
    static int said;
    if (said++ < 8)
    {
    }
    return 1;
}

static int vf_widgets(uint8_t* o, uint8_t** out, int max)
{
    int n = 0;
    for (uint8_t* c = *(uint8_t**)(o + 0x10); c && n < max; c = *(uint8_t**)(c + 0x40))
    {
        char a[80];
        if (!strcmp(cb_name(c, a), "Actor"))
            break;
        for (uint8_t* p = *(uint8_t**)(c + 0x50); p && n < max; p = *(uint8_t**)(p + 0x20))
        {
            if (*(int32_t*)(p + 0x3C) != 8)
                continue;
            uint8_t* v = *(uint8_t**)(o + *(int32_t*)(p + 0x4C));
            if (!v || !obj_alive(v) || !cb_is(v, "UserWidget"))
                continue;
            int dup = 0;
            for (int i = 0; i < n; i++)
                if (out[i] == v)
                    dup = 1;
            if (!dup)
                out[n++] = v;
        }
    }
    return n;
}

static int vf_other;
static void* (*o_CamFx)(uint8_t*, float);
static uint8_t (*o_MpcF)(void*, uint64_t, float);
static uint8_t (*o_MpcV)(void*, uint64_t, void*);

static void* h_CamFx(uint8_t* o, float dt)
{
    uint8_t* pc = g_solo || (!g_hosting && !g_client) ? NULL : gu_pc();
    uint8_t* w = pc ? *(uint8_t**)(o + 0x260) : NULL;
    if (!w || w == pc)
        return o_CamFx(o, dt);
    vf_other = 1;
    void* r = o_CamFx(o, dt);
    vf_other = 0;
    return r;
}

static uint8_t h_MpcF(void* o, uint64_t n, float v)
{
    return vf_other ? 1 : o_MpcF(o, n, v);
}

static uint8_t h_MpcV(void* o, uint64_t n, void* v)
{
    return vf_other ? 1 : o_MpcV(o, n, v);
}

static void vf_hooks(void)
{
    static const uint8_t a[17] = {0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x56, 0x57, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x49, 0x8D, 0x6B, 0x98},
                         b[15] = {0x40, 0x53, 0x55, 0x56, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x8B, 0x41, 0x30, 0x48, 0x8B, 0xF1},
                         c[14] = {0x48, 0x89, 0x5C, 0x24, 0x20, 0x48, 0x89, 0x54, 0x24, 0x10, 0x55, 0x57, 0x41, 0x56};
    hook_fn("ScreenEffects", 0x2084C70, a, 17, (void*)h_CamFx, (void**)&o_CamFx);
    hook_fn("EffectNumber", 0x40D0520, b, 15, (void*)h_MpcF, (void**)&o_MpcF);
    hook_fn("EffectColour", 0x40D06F0, c, 14, (void*)h_MpcV, (void**)&o_MpcV);
}

static void vf_screens(void)
{
    static DWORD t, wait;
    DWORD now = GetTickCount();
    if (now - t < 500)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    if (n < 2)
        return;
    static int op, oh;
    uint8_t** cam = g_sk[SK_CAM];
    int cams = g_skn[SK_CAM];
    (void)wait;
    uint8_t* mw[24];
    int mn = 0;
    for (int i = 0; i < cams; i++)
        if (obj_alive(cam[i]))
        {
            if (!op)
            {
                op = cb_prop(cam[i], "PlayerCharacter");
                oh = cb_prop(cam[i], "bPlayerHealthUIEnabled");
            }
            if (op && *(uint8_t**)(cam[i] + op) == me)
                mn += vf_widgets(cam[i], mw + mn, 24 - mn);
        }
    if (!mn || !op)
        return;
    static int said;
    for (int i = 0; i < cams; i++)
    {
        uint8_t* o = cam[i];
        if (!obj_alive(o))
            continue;
        uint8_t* w = *(uint8_t**)(o + op);
        if (w == me || !w || !cb_in(l, n, w))
            continue;
        if (oh)
            o[oh] = 0;
        uint8_t* q[24];
        int k = vf_widgets(o, q, 24);
        for (int j = 0; j < k; j++)
        {
            int mine = 0;
            for (int m = 0; m < mn; m++)
                if (mw[m] == q[j])
                    mine = 1;
            if (mine)
                continue;
            uint8_t v[16] = {0};
            de_call(q[j], "GetVisibility", v);
            if (v[0] == 1)
                continue;
            v[0] = 1;
            de_call(q[j], "SetVisibility", v);
            if (said++ < 12)
            {
            }
        }
    }
}

static void vf_born(uint8_t* o)
{
    uint8_t* me = gu_pawn();
    if (!me || g_solo || !cb_is(o, "BP_BaseVR3HMDCameraActor_C"))
        return;
    int op = cb_prop(o, "PlayerCharacter");
    if (!op || *(uint8_t**)(o + op) == me)
        return;
    int mine = 0;
    for (int i = 0; i < g_skn[SK_CAM]; i++)
    {
        uint8_t* c = g_sk[SK_CAM][i];
        if (c != o && obj_alive(c) && *(uint8_t**)(c + op) == me)
            mine = 1;
    }
    if (!mine)
        return;
    uint8_t* q[24];
    int k = vf_widgets(o, q, 24);
    for (int j = 0; j < k; j++)
    {
        uint8_t v[16] = {0};
        v[0] = 1;
        de_call(q[j], "SetVisibility", v);
    };
}

static void vf_bodies(void)
{
    uint8_t* me = gu_pawn();
    if (!me || g_solo)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    static int om, bv = -2;
    for (int i = 0; i < n; i++)
    {
        if (l[i] == me || !obj_alive(l[i]))
            continue;
        if (!om)
            om = cb_prop(l[i], "Mesh");
        uint8_t* m = om ? *(uint8_t**)(l[i] + om) : NULL;
        if (!m || !obj_alive(m))
            continue;
        if (bv == -2)
            bv = ob_byte(m, "bVisible");
        if (!ob_bool(m, bv))
            continue;
        ob_flag(m, "SetVisibility", 0);
    }
}

static void vf_leavers(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 500)
        return;
    t = now;
    if (!g_hosting)
        return;
    char gone[40] = "";
    lb_init();
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    char pn[8][40];
    for (int i = 0; i < n; i++)
        if (!de_pawn_name(l[i], pn[i]))
            pn[i][0] = 0;
    EnterCriticalSection(&g_lb_cs);
    for (int i = 0; i < g_lb_n; i++)
        if (g_lb[i].pu[0] == 0 && g_lb[i].seen && now - g_lb[i].seen > 12000)
        {
            char d[28];
            lb_disp(i, d, sizeof d);
            if (!strcmp(d, my_disp()))
                continue;
            int in = 0;
            for (int q = 0; q < n; q++)
                if (!strcmp(pn[q], d))
                    in = 1;
            if (!in)
                continue;
            snprintf(gone, 40, "%s", d);
            for (int k = i; k + 1 < g_lb_n; k++)
                g_lb[k] = g_lb[k + 1];
            g_lb_n--;
            break;
        }
    LeaveCriticalSection(&g_lb_cs);
    if (gone[0])
    {
        leaver_add(gone);
        note_push(gone, "Left the Server.");
    }
    for (int j = 0; j < 8; j++)
        if (g_leaver[j][0])
        {
            if (now - g_leaver_t[j] < 2500)
                continue;
            int back = 0;
            EnterCriticalSection(&g_lb_cs);
            for (int i = 0; i < g_lb_n; i++)
            {
                char d[28];
                lb_disp(i, d, sizeof d);
                if (!strcmp(d, g_leaver[j]))
                    back = 1;
            }
            LeaveCriticalSection(&g_lb_cs);
            for (int i = 0; i < n && !back; i++)
            {
                char nm[40];
                if (l[i] == me || !obj_alive(l[i]) || !de_pawn_name(l[i], nm) || strcmp(nm, g_leaver[j]))
                    continue;
                uint8_t* pc = de_member(l[i], "Controller");
                uint8_t z[64] = {0};
                if (pc)
                    de_call(pc, "K2_DestroyActor", z);
                if (obj_alive(l[i]))
                {
                    memset(z, 0, 64);
                    de_call(l[i], "K2_DestroyActor", z);
                }
            }
            g_leaver[j][0] = 0;
        }
}

static float* wa_loc(uint8_t* o);
static void cl_gone(uint8_t* a);
static int cl_is(uint8_t* o);

static int fl_spare(uint8_t* me, uint8_t* o)
{
    if (*(int32_t*)(o + 0x1C) < 1000000)
        return 0;
    uint8_t* l[8];
    int k = cb_players(me, l), all = k > 0;
    for (int i = 0; i < k; i++)
    {
        uint8_t *a = de_member(l[i], "Flashlight"), *s = de_member(l[i], "FlashlightInventorySlot"),
                *b = s && obj_alive(s) ? de_member(s, "CurrentInventory") : NULL;
        if (a == o || b == o)
            return 0;
        if (!a && !b)
            all = 0;
    }
    return all;
}

static void fl_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 500)
        return;
    t = now;
    if (!cb_names || (!g_client && !g_hosting) || g_solo)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;

    static struct
    {
        uint8_t* o;
        int n, off;
    } g[24];

    uint8_t* w = actor_world(me);
    uint8_t* s = de_member(me, "FlashlightInventorySlot");
    uint8_t* mine = s && obj_alive(s) ? de_member(s, "CurrentInventory") : NULL;
    for (int i = 0; i < g_skn[SK_LIGHT]; i++)
    {
        uint8_t* o = g_sk[SK_LIGHT][i];
        if (!obj_alive(o) || actor_world(o) != w || cl_is(o))
            continue;
        int k = -1;
        for (int j = 0; j < 24; j++)
            if (g[j].o == o)
                k = j;
        for (int j = 0; j < 24 && k < 0; j++)
            if (!g[j].o || !obj_alive(g[j].o))
            {
                k = j;
                memset(&g[j], 0, sizeof g[j]);
                g[j].o = o;
            }
        if (k < 0)
            continue;
        uint8_t p[16] = {0};
        de_call(o, "GetAttachParentActor", p);
        uint8_t* h = cb_held_by(o);
        int ghost = o != mine && !*(uint8_t**)p && !(h && obj_alive(h));
        if (!ghost && o != mine && !(h && obj_alive(h)))
        {
            uint8_t lp[32] = {0};
            de_call(o, "K2_GetActorLocation", lp);
            float* q3 = (float*)lp;
            uint8_t* l[8];
            int np = cb_players(me, l), close = 0;
            for (int j = 0; j < np; j++)
            {
                float* c = wa_loc(l[j]);
                if (c && fabsf(c[0] - q3[0]) < 220 && fabsf(c[1] - q3[1]) < 220)
                    close = 1;
            }
            ghost = !close;
        }
        g[k].n = ghost ? g[k].n + 1 : 0;
        if (g_hosting && g[k].n >= 12 && fl_spare(me, o))
        {
            cl_gone(o);
            memset(&g[k], 0, sizeof g[k]);
            continue;
        }
        int want = g[k].n >= 2;
        if (want == g[k].off && !(want && wa_bit(o, "bHidden") != 1))
            continue;
        g[k].off = want;
        uint8_t q[16] = {0};
        q[0] = (uint8_t)want;
        de_call(o, "SetActorHiddenInGame", q);
    }
}

static uint8_t* vf_up(uint8_t* o, const char* fn)
{
    uint8_t* f = de_method(o, fn);
    if (!f)
        return NULL;
    uint8_t p[64] = {0};
    o_PE(o, f, p);
    uint8_t* r = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    return r && obj_alive(r) ? r : NULL;
}

static void vf_slots(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 900)
        return;
    t = now;
    uint8_t *me = gu_pawn(), *pc = gu_pc();
    if (!me || !pc || (!g_hosting && !g_client))
        return;
    uint8_t *cam = vf_up(pc, "GetHMDCamera"), *w = actor_world(me), *o;
    int i = 0;
    while ((o = gx_next(&i, CX("BP_HeadInventorySlot_C|BP_InventoryBodySlot_C|BP_NotebookSlot_C", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != w)
            continue;
        uint8_t* m = de_member(o, "SlotMesh");
        if (!m || !obj_alive(m) || wa_bit(m, "bOnlyOwnerSee") == 1)
            continue;
        int whose = 0;
        uint8_t *c = *(uint8_t**)(o + 0x138), *top = o;
        for (int k = 0; k < 12 && c && obj_alive(c); k++)
        {
            uint8_t* q = *(uint8_t**)(c + 0x20);
            if (q && obj_alive(q))
                top = q;
            c = de_member(c, "AttachParent");
        }
        uint8_t *ow = vf_up(top, "GetOwner"), *in = vf_up(top, "GetInstigator");
        if (top == me || top == cam || top == pc || ow == me || ow == pc || ow == cam || in == me)
            whose = 1;
        else
        {
            float *x = wa_loc(me), *y = wa_loc(o);
            if (cb_is(top, "TWDPlayerCharacter") || cb_is(top, "BP_BaseVR3HMDCameraActor_C") ||
                (x && y && (x[0] - y[0]) * (x[0] - y[0]) + (x[1] - y[1]) * (x[1] - y[1]) > 1600 && top == o))
                whose = 2;
        }
        static int st;
        if (st++ < 30)
        {
        }
        if (whose != 2)
            continue;
        uint8_t q[16] = {1};
        de_call(m, "SetHiddenInGame", q);
        de_call(m, "SetOnlyOwnerSee", q);
    }
}

static uint64_t sm_id(uint8_t* o);

static void vf_born_ok(void)
{
    static struct
    {
        uint8_t* p;
        uint64_t id;
        DWORD t;
        int up;
    } a[8];

    static DWORD t;
    static int om, ob;
    DWORD now = GetTickCount();
    if (!g_client || !cb_names || now - t < 30)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    if (!om)
    {
        om = cb_prop(me, "CurrentMaxHealth");
        ob = cb_prop(me, "MaxHealth");
    }
    if (!om || !ob)
        return;
    uint8_t* l[8];
    int n = cb_players(me, l);
    for (int i = 0; i < n; i++)
    {
        uint8_t* p = l[i];
        if (!p || !obj_alive(p) || !cb_is(p, "TWDPlayerCharacter"))
            continue;
        int k = -1, e = 0;
        uint64_t id = sm_id(p);
        for (int j = 0; j < 8; j++)
        {
            if (a[j].p == p && a[j].id == id)
                k = j;
            if (now - a[j].t > now - a[e].t)
                e = j;
        }
        if (k < 0)
        {
            k = e;
            a[k].p = p;
            a[k].id = id;
            a[k].t = now;
            a[k].up = 0;
        }
        if (a[k].up)
            continue;
        if (now - a[k].t > 20000)
        {
            a[k].up = 1;
            continue;
        }
        float *m = (float*)(p + om), *h = (float*)(p + 0x3EC0);
        if (*m <= 0)
        {
            uint8_t z[64] = {0};
            de_call(p, "UpdateCurrentMaxHealthValue", z);
            if (*m <= 0)
                *m = *(float*)(p + ob) > 0 ? *(float*)(p + ob) : 100.f;
        }
        if (*h > 0)
        {
            if (now - a[k].t > 4000)
                a[k].up = 1;
            continue;
        }
        float keep = *h;
        *h = *m;
        if (tg_dead(p))
        {
            *h = keep;
            a[k].up = 1;
            continue;
        }
        char w[40] = "-";
        de_pawn_name(p, w);
    }
}

static void vf_tick(void)
{
    vf_born_ok();
    if (cb_names && (g_client || g_hosting))
        vf_bodies();
    fl_tick();
    if (cb_names)
        vf_slots();
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 400)
        return;
    t = now;
    if (!cb_names || (!g_client && !g_hosting) || !gu_pawn())
        return;
    vf_screens();
    vf_leavers();
    if (!g_client)
        return;
    uint8_t* me = gu_pawn();
    uint8_t* pc = gu_pc();
    if (!me || !pc)
        return;
    static uint8_t* seen;
    static int om, ob, of;
    if (!om)
    {
        om = cb_prop(me, "CurrentMaxHealth");
        ob = cb_prop(me, "MaxHealth");
        of = cb_prop(me, "Flashlight");
    }
    if (!om || !ob || !of)
        return;
    uint8_t* fl = *(uint8_t**)(me + of);
    if (fl && obj_alive(fl) && seen == me)
        return;
    uint8_t* s = de_member(me, "FlashlightInventorySlot");
    uint8_t* h = s && obj_alive(s) ? de_member(s, "CurrentInventory") : NULL;
    if (!h || !obj_alive(h) || !cb_is(h, "BP_Flashlight_C"))
        return;
    if (!fl || !obj_alive(fl))
        *(uint8_t**)(me + of) = h;
    if (!*(uint8_t**)(h + 0xE0))
        *(uint8_t**)(h + 0xE0) = pc;
    seen = me;
}
