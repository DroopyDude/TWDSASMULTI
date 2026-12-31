// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef void (*fnExec)(void*, void*, void*);
static fnExec o_IsPaused;

static volatile LONG g_revive_busy;

static int de_session(void)
{
    return g_hosting || g_client;
}

static uint8_t* de_find(const char* fn, const char* outer)
{
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    if (!cb_names || !chunks)
        return NULL;
    CxF* cf = CX("Class", 2);
    for (int i = cx_at(cf, 0); i < n; i = cx_at(cf, i + 1))
    {
        uint8_t* c = chunks[i >> 16];
        uint8_t* o = c ? *(uint8_t**)(c + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || _stricmp(cb_name(o, a), outer) || !*(uint8_t**)(o + 0x10) ||
            !strstr(cb_name(*(uint8_t**)(o + 0x10), a), "Class"))
            continue;
        for (uint8_t* f = *(uint8_t**)(o + 0x48); !CB_BAD(f); f = *(uint8_t**)(f + 0x28))
            if (!_stricmp(cb_name(f, a), fn))
                return f;
    }
    return NULL;
}

static uint8_t* de_method(uint8_t* obj, const char* name)
{
    char a[80];
    uint8_t* c = CB_BAD(obj) ? NULL : *(uint8_t**)(obj + 0x10);
    if (CB_BAD(c))
        return NULL;
    int hit;
    QkE* e = qk_at(c, qk_hash(name, 3), &hit);
    if (hit && !e->f && qk_good(e))
        return NULL;
    if (hit && e->f)
    {
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        uint8_t* q = ch && e->fi < *(uint32_t*)(g_base + 0x69D50A4) ? ch[e->fi >> 16] : NULL;
        if (q && *(uint8_t**)(q + (size_t)(e->fi & 0xFFFF) * 0x18) == e->f && *(uint64_t*)(e->f + 0x18) == e->fn)
            return e->f;
    }
    for (int i = 0; !CB_BAD(c) && i < 40; i++, c = *(uint8_t**)(c + 0x40))
        for (uint8_t* f = *(uint8_t**)(c + 0x48); !CB_BAD(f); f = *(uint8_t**)(f + 0x28))
            if (!_stricmp(cb_name(f, a), name))
            {
                if (e)
                {
                    e->f = f;
                    e->fn = *(uint64_t*)(f + 0x18);
                    e->fi = *(uint32_t*)(f + 0xC);
                    e->t = 0;
                }
                return f;
            }
    if (e)
    {
        e->f = NULL;
        e->t = GetTickCount() | 1;
    }
    return NULL;
}

static int de_call(uint8_t* obj, const char* name, void* parms)
{
    uint8_t* f = de_method(obj, name);
    if (!f)
        return 0;
    o_PE(obj, f, parms);
    return 1;
}

static uint8_t* de_member(uint8_t* obj, const char* name)
{
    int o = obj ? cb_prop(obj, name) : 0;
    return o ? *(uint8_t**)(obj + o) : NULL;
}

static uint8_t* de_settings(uint8_t* pc)
{
    uint8_t* w = actor_world(pc);
    uint8_t* l = w ? *(uint8_t**)(w + 0x30) : NULL;
    return l ? *(uint8_t**)(l + 0x258) : NULL;
}

static fnPC o_PauseToggle, o_PauseMenu;
static uint8_t* g_menu_pc;
static uint8_t* g_menu_owner;
static DWORD g_menu_t;
static int g_auto_held;

static int pz_auto(void* ret)
{
    uint32_t a = (uint32_t)((uint8_t*)ret - g_base);
    return a == 0x20AD9B6 || a == 0x20ADA87 || a == 0x20AF449 || a == 0x20AF52A || a == 0x20AF5DE || a == 0x20ADA8F || a == 0x20AF5EB;
}

static void h_PauseToggle(uint8_t* pc)
{
    int self = pz_auto(__builtin_return_address(0));
    if (!de_session())
    {
        g_local_pause = 0;
        o_PauseToggle(pc);
        return;
    }
    if (self && g_local_pause)
    {
        g_auto_held = 1;
        return;
    }
    g_auto_held = 0;
    if (self && !g_is_flat && GetTickCount() - g_pp_last < 1200)
    {
        g_auto_held = 1;
        return;
    }
    static DWORD last;
    DWORD now = GetTickCount(), gap = now - last;
    last = now;
    if (gap < 300)
        return;
    if (g_local_pause && g_menu_pc == pc && GetTickCount() - g_menu_t < 1500)
        return;
    g_local_pause = !g_local_pause;
}

static void de_link_all(void);

static void de_menu_open(uint8_t* any)
{
    (void)any;
    uint8_t* pc = g_menu_pc;
    if (!pc || GetTickCount() - g_menu_t < 450)
        return;
    g_menu_pc = NULL;
    if (!obj_alive(pc) || !g_local_pause)
        return;
    uint8_t* ws = de_settings(pc);
    uint8_t* ui = *(uint8_t**)(pc + 0x2F08);
    if (!ws || (ui && obj_alive(ui)))
        return;
    de_link_all();
    int32_t ix = *(int32_t*)(pc + 0xC);
    uint8_t* it = (*(uint8_t***)(g_base + 0x69D5090))[ix >> 16] + (size_t)(ix & 0xFFFF) * 0x18;
    int32_t wk[2] = {ix, *(int32_t*)(it + 0x10)};
    void** p = (void**)(ws + 0x3C0);
    void* was = *p;
    *p = cb_ptr(pc, "PlayerState", &g_o_ps);
    ((void (*)(int32_t*, void*))(g_base + 0x20B3530))(wk, actor_world(pc));
    *p = was;
    ui = *(uint8_t**)(pc + 0x2F08);
    uint8_t* view = *(uint8_t**)(pc + 0x2F10);
}

static void h_PauseMenu(uint8_t* pc)
{
    if (de_session() && pz_auto(__builtin_return_address(0)) && g_auto_held)
        return;
    uint8_t* ws = de_session() ? de_settings(pc) : NULL;
    if (!ws)
    {
        o_PauseMenu(pc);
        return;
    }
    void** p = (void**)(ws + 0x3C0);
    void* was = *p;
    *p = g_local_pause ? cb_ptr(pc, "PlayerState", &g_o_ps) : NULL;
    g_menu_owner = pc;
    o_PauseMenu(pc);
    *p = was;
    uint8_t* ui = *(uint8_t**)(pc + 0x2F08);
    if (!g_local_pause || (ui && obj_alive(ui)))
        g_menu_pc = NULL;
    else if (g_menu_pc != pc)
    {
        g_menu_pc = pc;
        g_menu_t = GetTickCount();
    }
}

static void h_IsPaused(void* ctx, void* stack, void* res)
{
    o_IsPaused(ctx, stack, res);
    if (g_local_pause && de_session())
        *(uint8_t*)res = 1;
}

static DWORD WINAPI revive_thread(void* u)
{
    (void)u;
    for (int i = 0; i < 20 && g_client; i++)
    {
        SOCKET s = mp_connect();
        char rep[8] = {0};
        int ok = 0;
        if (s != INVALID_SOCKET)
        {
            char line[110];
            int l = snprintf(line, sizeof line, "REVIVE %s %s\n", g_join_code, g_player_id);
            ok = sock_all(s, line, l, 1) && recv(s, rep, sizeof rep - 1, 0) > 0 && !strncmp(rep, "OK", 2);
            closesocket(s);
        }
        if (ok)
        {
            plog("The host brought you back");
            break;
        }
        Sleep(500);
    }
    InterlockedExchange(&g_revive_busy, 0);
    return 0;
}

static void lobby_revive_msg(SOCKET c, const char* req)
{
    char code[16] = {0}, id[64] = {0}, dn[28] = "";
    const char* rep = "NO\n";
    sscanf(req, "%15s %63s", code, id);
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    if (g_code[0] && !_stricmp(code, g_code))
        for (int i = 0; i < g_lb_n; i++)
            if (!strcmp(g_lb[i].id, id))
                lb_disp(i, dn, sizeof dn);
    if (dn[0])
    {
        for (int i = 0; i < 8; i++)
            if (!g_revive[i][0] || !strcmp(g_revive[i], dn))
            {
                snprintf(g_revive[i], 28, "%s", dn);
                rep = "OK\n";
                break;
            }
    }
    LeaveCriticalSection(&g_lb_cs);
    send(c, rep, 3, 0);
}

static int de_said_yes(void* stack)
{
    uint8_t* loc = *(uint8_t**)((uint8_t*)stack + 0x28);
    return loc && loc[0];
}

static void de_menu_close(uint8_t* menu)
{
    uint8_t no[8] = {0};
    uint8_t* box = de_member(menu, "NonVRContainer");
    int a = g_local_pause && g_menu_owner && obj_alive(g_menu_owner) ? de_call(g_menu_owner, "HandlePause", no) : 0;
    int b = box ? de_call(box, "SetNonVRContainerEnabled", no) : 0;
}

static fnExec o_ReviveYes, o_RestartYes;

static void h_ReviveYes(void* ctx, void* stack, void* res)
{
    if (!de_session() || !de_said_yes(stack))
    {
        o_ReviveYes(ctx, stack, res);
        return;
    }
    if (g_hosting)
    {
        EnterCriticalSection(&g_lb_cs);
        for (int i = 0; i < 8; i++)
            if (!g_revive[i][0])
            {
                snprintf(g_revive[i], 28, "%s", my_disp());
                break;
            }
        LeaveCriticalSection(&g_lb_cs);
    }
    else if (!InterlockedExchange(&g_revive_busy, 1))
        CreateThread(NULL, 0, revive_thread, NULL, 0, NULL);
    de_menu_close((uint8_t*)ctx);
}

static void h_RestartYes(void* ctx, void* stack, void* res)
{
    if (!de_session() || !de_said_yes(stack))
    {
        o_RestartYes(ctx, stack, res);
        return;
    }
    if (g_hosting)
    {
        g_restart_req = 1;
        plog("Restarting from the last save");
    }
    de_menu_close((uint8_t*)ctx);
}

static uint8_t* de_object_find(const char* name);
#define lk_note de_object_find
static int de_loads;

static uint8_t* de_object(const char* name)
{
    static struct
    {
        char n[60];
        uint8_t* o;
    } c[64];

    static int k;
    for (int i = 0; i < 64; i++)
        if (c[i].o && !strcmp(c[i].n, name))
        {
            if (obj_alive(c[i].o))
                return c[i].o;
            c[i].o = NULL;
        }
    uint32_t nh = 2166136261u;
    for (const char* q = name; *q; q++)
        nh = (nh ^ (uint8_t)*q) * 16777619u;

    static struct
    {
        uint32_t h;
        DWORD t;
        int l;
    } no[64];

    int ni = nh & 63;
    DWORD nw = GetTickCount();
    if (no[ni].h == nh && no[ni].l == de_loads && nw - no[ni].t < 250)
        return NULL;
    uint8_t* o = lk_note(name);
    if (!o)
    {
        no[ni].h = nh;
        no[ni].t = nw;
        no[ni].l = de_loads;
    }
    if (o)
    {
        int i = k++ % 64;
        snprintf(c[i].n, 60, "%s", name);
        c[i].o = o;
    }
    return o;
}

static uint8_t* de_object_find(const char* name)
{
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    CxF* cf = !strncmp(name, "Default__", 9) ? cx_f(name + 9, 0) : CX("Class", 2);
    for (int i = cx_at(cf, 0); cb_names && chunks && i < n; i = cx_at(cf, i + 1))
    {
        uint8_t* c = chunks[i >> 16];
        uint8_t* it = c ? c + (size_t)(i & 0xFFFF) * 0x18 : NULL;
        uint8_t* o = it ? *(uint8_t**)it : NULL;
        if (o && obj_live(o) && !_stricmp(cb_name(o, a), name) &&
            (!strncmp(name, "Default__", 9) || strstr(cb_name(*(uint8_t**)(o + 0x10), a), "Class")))
        {
            InterlockedOr((volatile LONG*)(it + 8), 1 << 30);
            return o;
        }
    }
    return NULL;
}

static uint8_t* de_load(const char* path);

static uint8_t* de_flat_class(void)
{
    static uint8_t* c;
    if (!c)
    {
        c = de_object("BP_BaseVR3PlayerCharacter_NonVRTest_C");
    }
    return c;
}

static struct
{
    uint8_t* bag;
    char who[40];
} g_bag[16];

static int g_bagn;

static int de_pawn_name(uint8_t* pawn, char* nm)
{
    static int o;
    uint8_t* ps = cb_ptr(pawn, "PlayerState", &o);
    nm[0] = 0;
    int no = vo_off ? vo_off : ps ? cb_prop(ps, "PlayerNamePrivate") : 0;
    return ps && no && vo_name(ps, no, nm);
}

static void de_bag_born(uint8_t* bag)
{
    if (!g_bag_for[0])
        return;
    int k = g_bagn++ % 16;
    g_bag[k].bag = bag;
    snprintf(g_bag[k].who, 40, "%s", g_bag_for);
}

static int ct_take(uint8_t* bag, uint8_t* by);

static int de_bag_ok(uint8_t* bag, uint8_t* pawn)
{
    char nm[40];
    if (!de_pawn_name(pawn, nm))
        return 1;
    for (int i = 0; i < 16; i++)
        if (g_bag[i].bag == bag && strcmp(g_bag[i].who, nm))
        {
            return 0;
        }
    return 1;
}

static void de_event2(uint8_t* f, void* parms)
{
    static uint32_t want;
    char a[80];
    uint32_t nm = *(uint32_t*)(f + 0x18);
    if (!want && !strcmp(cb_name(f, a), "GetDefaultPawnClassForController"))
        want = nm;
    if (!want || nm != want || (!g_hosting && !g_trial))
        return;
    uint8_t* pc = *(uint8_t**)parms;
    uint8_t* ps = cb_ptr(pc, "PlayerState", &g_o_ps);
    char nmb[40] = "";
    int no = vo_off ? vo_off : ps ? cb_prop(ps, "PlayerNamePrivate") : 0;
    if (g_trial && (!g_hosting || (pc && pc == gu_pc()) || !ps || !no || !vo_name(ps, no, nmb) || !strcmp(nmb, my_disp())))
    {
        uint8_t* mc =
            g_is_flat ? de_load("/Game/Blueprints/Player/NonVR/BP_BaseVR3PlayerCharacter_NonVRTest.BP_BaseVR3PlayerCharacter_NonVRTest_C")
                      : NULL;
        if (mc)
            ((uint8_t**)parms)[1] = mc;
        return;
    }
    if (!ps || !no || !vo_name(ps, no, nmb) || !strcmp(nmb, my_disp()))
        return;
    int flat = 0;
    char dn[28];
    EnterCriticalSection(&g_lb_cs);
    for (int i = 0; i < g_lb_n; i++)
    {
        lb_disp(i, dn, sizeof dn);
        if (!strcmp(dn, nmb))
            flat = g_lb[i].flat;
    }
    LeaveCriticalSection(&g_lb_cs);
    uint8_t* c = flat ? de_flat_class() : NULL;
    if (flat && !c)
        c = de_load("/Game/Blueprints/Player/NonVR/BP_BaseVR3PlayerCharacter_NonVRTest.BP_BaseVR3PlayerCharacter_NonVRTest_C");
    if (c)
        ((uint8_t**)parms)[1] = c;
}

static void de_vr_check(uint8_t* any)
{
    static uint8_t* f;
    if (!f)
        f = de_find("IsHeadMountedDisplayEnabled", "HeadMountedDisplayFunctionLibrary");
    if (!f || !any)
        return;
    uint8_t on[8] = {0};
    o_PE(any, f, on);
    int flat = !on[0];
    static int said = -1;
    if (flat != said)
    {
        said = flat;
    }
    g_is_flat = flat;
}

static void de_menu(uint8_t* menu)
{
    if (!g_client && !g_trial)
        return;
    static const char* hide[2] = {"BTNRestart", "BTNLoadCustom"};
    for (int i = 0; i < 2; i++)
    {
        uint8_t* b = de_member(menu, hide[i]);
        uint8_t v[8] = {1};
        if (b)
            de_call(b, "SetVisibility", v);
    }
}

static fnExec o_CanRevive, o_MenuBuilt, o_Emit;
static void h_Emit(void* ctx, void* stack, void* res);

static void h_CanRevive(void* ctx, void* stack, void* res)
{
    o_CanRevive(ctx, stack, res);
    if (de_session() && res)
        *(uint8_t*)res = 1;
}

static void h_MenuBuilt(void* ctx, void* stack, void* res)
{
    o_MenuBuilt(ctx, stack, res);
    if (de_session())
        de_menu((uint8_t*)ctx);
}

static struct
{
    const char* fn;
    const char* outer;
    fnExec h;
    fnExec* o;
    uint8_t* f;
} g_dl[] = {
    {"IsGamePaused", "GameplayStatics", h_IsPaused, &o_IsPaused, NULL},
    {"ReviveConfirm", "WBP_DeathMenu_C", h_ReviveYes, &o_ReviveYes, NULL},
    {"RestartConfirm", "WBP_DeathMenu_C", h_RestartYes, &o_RestartYes, NULL},
    {"CanRevive", "WBP_DeathMenu_C", h_CanRevive, &o_CanRevive, NULL},
    {"Construct", "WBP_DeathMenu_C", h_MenuBuilt, &o_MenuBuilt, NULL},
    {"SpawnEmitterAtLocation", "GameplayStatics", h_Emit, &o_Emit, NULL},
};

static void de_link_all(void)
{
    for (int i = 0; i < 6; i++)
    {
        uint8_t* f = g_dl[i].f;
        if (f && obj_alive(f) && *(fnExec*)(f + 0xD8) == g_dl[i].h)
            continue;
        g_dl[i].f = f = de_find(g_dl[i].fn, g_dl[i].outer);
        if (!f || *(fnExec*)(f + 0xD8) == g_dl[i].h)
            continue;
        *g_dl[i].o = *(fnExec*)(f + 0xD8);
        *(fnExec*)(f + 0xD8) = g_dl[i].h;
    }
}

static void de_patience(void)
{
    static int done;
    if (done || !cb_names)
        return;
    uint8_t* d = de_object("Default__IpNetDriver");
    if (!d)
        return;
    int a = cb_prop(d, "InitialConnectTimeout"), b = cb_prop(d, "ConnectionTimeout");
    done = 1;
    if (!a || !b)
        return;
    float* x = (float*)(d + a);
    float* y = (float*)(d + b);
    *x = 180;
    *y = 60;
}

static void de_patience_live(void)
{
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    char a[80], b[80];
    if (!cb_names)
        cb_find_names();
    for (int i = 0; cb_names && chunks && i < n; i++)
    {
        uint8_t* c = chunks[i >> 16];
        uint8_t* o = c ? *(uint8_t**)(c + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        uint8_t* cls = o ? *(uint8_t**)(o + 0x10) : NULL;
        if (!cls || !strstr(cb_name(cls, a), "Net") && !strstr(a, "IpConnection") && !strstr(a, "LocalPlayer") || !obj_live(o))
            continue;
        if (!strstr(a, "NetDriver"))
        {
            int ns = cb_prop(o, "CurrentNetSpeed"), ci = cb_prop(o, "ConfiguredInternetSpeed"), cl = cb_prop(o, "ConfiguredLanSpeed");
            if (ns && cl)
            {
                int* q = (int*)(o + ns);
                int w1 = *q, w2 = ci ? *(int*)(o + ci) : 0;
                if (w1 >= 400000 && w2 >= 400000)
                    continue;
                if (strstr(a, "Connection"))
                    *q = 400000;
                if (ci)
                    *(int*)(o + ci) = 400000;
                *(int*)(o + cl) = 400000;
                cb_name(o, b);
            }
            continue;
        }
        int x = cb_prop(o, "InitialConnectTimeout"), y = cb_prop(o, "ConnectionTimeout");
        if (!x || !y)
            continue;
        float* p = (float*)(o + x);
        float* q = (float*)(o + y);
        if (*p >= 180 && *q >= 60)
            continue;
        cb_name(o, b);
        *p = 180;
        *q = 60;
    }
}

static void de_link(uint8_t* self)
{
    static DWORD t;
    if (GetTickCount() - t < 5000)
        return;
    t = GetTickCount();
    if (!cb_names)
        cb_find_names();
    de_vr_check(self);
    de_patience();
    if (!de_session())
        return;
    if (g_hosting)
        de_flat_class();
    de_link_all();
}

static uint8_t* g_ghost[32];
static uint64_t gu_name(const char* s);

static void de_ghost_hands(void)
{
    static DWORD t, scan;
    DWORD now = GetTickCount();
    if (!g_is_flat || !g_client || now - t < 300)
        return;
    t = now;
    static const char* nm[] = {"HandMesh", "TrackedHandMesh", "CosmeticHandMesh"};
    char a[80], b[80];
    if (now - scan > 4000)
    {
        scan = now;
        memset(g_ghost, 0, sizeof g_ghost);
        int k = 0;
        static uint32_t id[3];
        for (int i = 0; i < 3; i++)
            if (!id[i])
                id[i] = (uint32_t)gu_name(nm[i]);
        uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
        int n = *(int32_t*)(g_base + 0x69D50A4);
        for (int i = cx_at(CX("MeshComponent", 1), 0); cb_names && chunks && i < n && k < 32; i = cx_at(CX("MeshComponent", 1), i + 1))
        {
            uint8_t* c = chunks[i >> 16];
            uint8_t* o = c ? *(uint8_t**)(c + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o)
                continue;
            uint8_t* own = *(uint8_t**)(o + 0x20);
            if (!own)
                continue;
            uint32_t ix = *(uint32_t*)(o + 0x18);
            if (ix != id[0] && ix != id[1] && ix != id[2])
                continue;
            if (!obj_alive(o) || strncmp(cb_name(*(uint8_t**)(own + 0x10), b), "BP_BaseVR3PlayerHand_", 21) ||
                !strncmp(cb_name(own, b), "Default__", 9))
                continue;
            g_ghost[k++] = o;
        }
    }
    static int said;
    for (int i = 0; i < 32 && g_ghost[i]; i++)
    {
        uint8_t v[8] = {0}, was[8] = {0};
        if (!obj_alive(g_ghost[i]))
            continue;
        de_call(g_ghost[i], "IsVisible", was);
        if (!was[0])
            continue;
        de_call(g_ghost[i], "SetVisibility", v);
        if (said++ < 12)
            cb_name(g_ghost[i], a);
    }
}

static void hook_death(void)
{
    static const uint8_t a[15] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x30};
    static const uint8_t b[18] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x01,
                                  0x48, 0x8B, 0xD9, 0xFF, 0x90, 0x60, 0x01, 0x00, 0x00};
    hook_fn("PauseToggle", 0x20B2EF0, a, sizeof a, (void*)h_PauseToggle, (void**)&o_PauseToggle);
    hook_fn("PauseMenu", 0x20B3100, b, sizeof b, (void*)h_PauseMenu, (void**)&o_PauseMenu);
}

static void ht_bag(uint8_t* pawn);

static int de_refuse(uint8_t* obj, uint8_t* f, void* parms)
{
    static uint32_t want;
    char a[80];
    uint32_t nm = *(uint32_t*)(f + 0x18);
    if (!want && !strcmp(cb_name(f, a), "GiveContentsTo"))
        want = nm;
    if (!want || nm != want || !parms || !(g_hosting || g_client))
        return 0;
    {
        int r = ct_take(obj, *(uint8_t**)parms);
        if (r == 0 || r == 2)
        {
            ((uint8_t*)parms)[*(uint16_t*)(f + 0xB8)] = r == 2;
            return 1;
        }
        if (r == 1)
            return 0;
    }
    if (!g_hosting)
        return 0;
    if (de_bag_ok(obj, *(uint8_t**)parms))
    {
        if (cb_is(obj, "TWDPlayerLootDrop"))
            ht_bag(*(uint8_t**)parms);
        return 0;
    }
    ((uint8_t*)parms)[*(uint16_t*)(f + 0xB8)] = 0;
    return 1;
}

static void vf_born(uint8_t* o);

static void de_event(void* obj, uint8_t* f, void* parms)
{
    char a[80];
    uint32_t nm = *(uint32_t*)(f + 0x18);
    static uint32_t n_beg;
    if (!n_beg && !f[0xB4] && !strcmp(cb_name(f, a), "ReceiveBeginPlay"))
        n_beg = nm;
    o_PE(obj, f, parms);
    if (n_beg && nm == n_beg)
        vf_born((uint8_t*)obj);
    if (n_beg && nm == n_beg && g_hosting && GetTickCount() - g_bag_t < 2500 && cb_is((uint8_t*)obj, "TWDPlayerLootDrop"))
    {
        de_bag_born((uint8_t*)obj);
    }
}

static uint8_t* de_alive_of(const char* cls)
{
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    for (int i = cx_at(cx_f(cls, 1), 0); chunks && i < n; i = cx_at(cx_f(cls, 1), i + 1))
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && obj_live(o) && cb_is(o, cls) && strncmp(cb_name(o, a), "Default__", 9))
            return o;
    }
    return NULL;
}

static void de_mission(const char* map)
{
    uint8_t* gi = de_alive_of("TWDGameInstance");
    uint8_t* lib = de_object("Default__KismetStringLibrary");
    if (!gi || !lib)
    {
        return;
    }
    static wchar_t w[300];
    _snwprintf(w, 300, L"%hs", map);
    w[299] = 0;

    struct
    {
        FStr s;
        uint64_t name;
        uint64_t pad[2];
    } p = {{w, (int32_t)wcslen(w) + 1, (int32_t)wcslen(w) + 1}, 0, {0}};

    int a = de_call(lib, "Conv_StringToName", &p);
    uint64_t arg[4] = {p.name, 0, 0, 0};
    uint8_t* f = de_method(gi, "BeginMapTransition");
    int np = f ? f[0xB4] : -1, sz = f ? *(uint16_t*)(f + 0xB6) : -1;
    int b = f ? de_call(gi, "BeginMapTransition", arg) : 0;
}

static void de_travel_pause(float s)
{
    int n = g_world ? *(int32_t*)(g_world + 0x630) : 0;
    if (n > 1)
        *(float*)(g_world + 0x614) = s;
}

static uint8_t* de_my_pc(void)
{
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int n = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    for (int i = cx_at(CX("TWDPlayerController", 1), 0); chunks && i < n; i = cx_at(CX("TWDPlayerController", 1), i + 1))
    {
        uint8_t* k = chunks[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "TWDPlayerController") || !strncmp(cb_name(o, a), "Default__", 9))
            continue;
        uint8_t* pl = de_member(o, "Player");
        if (pl && obj_alive(pl) && cb_is(pl, "LocalPlayer"))
            return o;
    }
    return NULL;
}

static uint8_t* gu_pawn(void);
static uint8_t* actor_world(uint8_t* a);

static int de_arrived_dead(DWORD now)
{
    static uint8_t* w;
    static DWORD came;
    static int done;
    uint8_t* me = cb_names ? gu_pawn() : NULL;
    if (!me || !de_session())
        return 0;
    uint8_t* cw = actor_world(me);
    if (cw != w)
    {
        w = cw;
        came = now;
        done = 0;
    }
    if (done || !g_dead_me || now - came > 20000)
        return 0;
    if (now - came < 2500)
        return 1;
    done = 1;
    if (g_hosting)
    {
        EnterCriticalSection(&g_lb_cs);
        for (int i = 0; i < 8; i++)
            if (!g_revive[i][0])
            {
                snprintf(g_revive[i], 28, "%s", my_disp());
                break;
            }
        LeaveCriticalSection(&g_lb_cs);
    }
    else if (!InterlockedExchange(&g_revive_busy, 1))
        CreateThread(NULL, 0, revive_thread, NULL, 0, NULL);
    return 1;
}

static void de_menu_backup(void)
{
    static DWORD since;
    static int tried;
    DWORD now = GetTickCount();
    if (de_arrived_dead(now))
    {
        since = 0;
        return;
    }
    {
        static int was;
        static DWORD up;
        if (was && !g_dead_me)
            up = now;
        was = g_dead_me;
        if (up && now - up > 600)
        {
            up = 0;
            if (de_session() && !g_dead_me && g_menu_open && g_local_pause && g_menu_owner && obj_alive(g_menu_owner))
            {
                uint8_t no[16] = {0};
                de_call(g_menu_owner, "HandlePause", no);
            }
        }
    }
    if (!g_dead_me || !de_session() || g_local_pause || g_revive_busy)
    {
        since = 0;
        tried = 0;
        return;
    }
    if (!since)
    {
        since = now;
        return;
    }
    if (now - since < 8000 || tried)
        return;
    tried = 1;
    uint8_t* pc = de_my_pc();
    uint8_t no[8] = {0};
    if (pc)
        de_call(pc, "HandlePause", no);
}

static int de_off(uint8_t* f, const char* name)
{
    char nm[80];
    for (uint8_t* p = f ? *(uint8_t**)(f + 0x50) : NULL; !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        if (!_stricmp(cb_name(p + 0x10, nm), name))
            return *(int32_t*)(p + 0x4C);
    return -1;
}

static int de_bit(uint8_t* o, const char* name, int on)
{
    char nm[80];
    uint8_t* c = *(uint8_t**)(o + 0x10);
    for (int i = 0; !CB_BAD(c) && i < 40; i++, c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!_stricmp(cb_name(p + 0x10, nm), name))
            {
                uint8_t* v = o + *(int32_t*)(p + 0x4C) + p[0x79];
                if (on)
                    *v |= p[0x7A];
                else
                    *v &= (uint8_t)~p[0x7B];
                return 1;
            }
    return 0;
}

static uint8_t* de_load(const char* path)
{
    de_loads++;
    uint8_t* k = de_object("Default__KismetSystemLibrary");
    uint8_t* f1 = de_method(k, "MakeSoftClassPath");
    uint8_t* f2 = de_method(k, "Conv_SoftClassPathToSoftClassRef");
    uint8_t* f3 = de_method(k, "LoadClassAsset_Blocking");
    if (!k || !f1 || !f2 || !f3)
    {
        return NULL;
    }
    static wchar_t w[260];
    _snwprintf(w, 260, L"%hs", path);
    w[259] = 0;
    uint8_t a[256] = {0}, b[256] = {0}, c[256] = {0};
    FStr s = {w, (int32_t)wcslen(w) + 1, (int32_t)wcslen(w) + 1};
    memcpy(a + de_off(f1, "PathString"), &s, sizeof s);
    o_PE(k, f1, a);
    int sp = de_off(f2, "SoftClassPath"), r1 = *(uint16_t*)(f1 + 0xB8), r2 = *(uint16_t*)(f2 + 0xB8), as = de_off(f3, "AssetClass"),
        r3 = *(uint16_t*)(f3 + 0xB8);
    if (sp < 0 || as < 0)
        return NULL;
    memcpy(b + sp, a + r1, 0x18);
    o_PE(k, f2, b);
    memcpy(c + as, b + r2, 0x28);
    o_PE(k, f3, c);
    return *(uint8_t**)(c + r3);
}

static uint8_t* de_load_asset(const char* path)
{
    de_loads++;
    uint8_t* k = de_object("Default__KismetSystemLibrary");
    uint8_t* f1 = de_method(k, "MakeSoftObjectPath");
    uint8_t* f2 = de_method(k, "Conv_SoftObjPathToSoftObjRef");
    uint8_t* f3 = de_method(k, "LoadAsset_Blocking");
    if (!f1 || !f2 || !f3)
    {
        return NULL;
    }
    static wchar_t w[260];
    _snwprintf(w, 260, L"%hs", path);
    w[259] = 0;
    uint8_t a[256] = {0}, b[256] = {0}, c[256] = {0};
    FStr s = {w, (int32_t)wcslen(w) + 1, (int32_t)wcslen(w) + 1};
    memcpy(a, &s, sizeof s);
    o_PE(k, f1, a);
    memcpy(b, a + *(uint16_t*)(f1 + 0xB8), 0x18);
    o_PE(k, f2, b);
    memcpy(c, b + *(uint16_t*)(f2 + 0xB8), 0x28);
    o_PE(k, f3, c);
    uint8_t* o = *(uint8_t**)(c + *(uint16_t*)(f3 + 0xB8));
    if (o)
    {
        int32_t ix = *(int32_t*)(o + 0xC);
        uint8_t* it = (*(uint8_t***)(g_base + 0x69D5090))[ix >> 16] + (size_t)(ix & 0xFFFF) * 0x18;
        InterlockedOr((volatile LONG*)(it + 8), 1 << 30);
    };
    return o;
}
