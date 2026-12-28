// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static char hm_arm[60];
static DWORD hm_t;
static int hm_what;

static int hm_host(void)
{
    return g_hosting || (g_solo && g_solo_host);
}

static int hm_ok(int what, const char* id)
{
    DWORD now = GetTickCount();
    if (hm_what == what && !strcmp(hm_arm, id) && now - hm_t < 5000 && now - hm_t > 250)
    {
        hm_what = 0;
        hm_arm[0] = 0;
        return 1;
    }
    hm_what = what;
    snprintf(hm_arm, 60, "%s", id);
    hm_t = now;
    return 0;
}

static int hm_leave(void)
{
    return hm_ok(1, "leave");
}

static void hm_remove(int i, int ban)
{
    if (!hm_host())
        return;
    char id[60] = "";
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    if (i >= 0 && i < g_lb_n)
        snprintf(id, 60, "%s", g_lb[i].id);
    LeaveCriticalSection(&g_lb_cs);
    if (!id[0])
        return;
    if (!hm_ok(ban ? 3 : 2, id))
        return;
    int at = -1;
    EnterCriticalSection(&g_lb_cs);
    for (int k = 0; k < g_lb_n; k++)
        if (!strcmp(g_lb[k].id, id))
            at = k;
    LeaveCriticalSection(&g_lb_cs);
    if (at >= 0)
        lobby_remove(at, ban);
}

static void hm_text(uint8_t* tb, const char* s)
{
    uint8_t p[64] = {0};
    if (tb && obj_alive(tb) && gu_text(s, p))
        de_call(tb, "SetText", p);
}

static void hm_btn(uint8_t* w, const char* n, const char* s)
{
    uint8_t* b = de_member(w, n);
    if (b)
        hm_text(de_member(b, "TextBlock_MainText"), s);
}

static void hm_vis(uint8_t* w, const char* n, int v)
{
    uint8_t* b = de_member(w, n);
    uint8_t p[16] = {0};
    p[0] = (uint8_t)v;
    if (b)
        de_call(b, "SetVisibility", p);
}

static void hm_tick(void)
{
    static DWORD t;
    static uint8_t* w;
    static uint8_t* seen;
    DWORD now = GetTickCount();
    if (now - t < 250)
        return;
    t = now;
    if (!g_menu_open || !cb_names)
    {
        w = NULL;
        seen = NULL;
        return;
    }
    if (!w || !obj_alive(w))
    {
        w = de_alive_of("WBP_MPMenu_C");
        if (!w)
            return;
    }
    if (seen != w)
    {
        seen = w;
        de_vr_check(gu_pc());
        uint8_t* a = de_alive_of("BP_MPMenu_C");
        if (g_is_flat && a)
        {
            float s[3] = {1.45f, 1.45f, 1.45f};
            uint8_t p[32] = {0};
            memcpy(p, s, 12);
            de_call(a, "SetActorScale3D", p);
        }
        if (!hm_host())
        {
            hm_vis(w, "BtnSettings", 1);
            uint8_t* pg = de_member(w, "Pages");
            uint8_t p[16] = {0};
            if (pg)
                de_call(pg, "SetActiveWidgetIndex", p);
        }
    }
    char s[160], nm[4][40];
    int n = 0, armed = hm_what && now - hm_t < 5000;
    char ids[4][60];
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    for (; hm_host() && n < g_lb_n && n < 4; n++)
    {
        lb_disp(n, nm[n], 40);
        snprintf(ids[n], 60, "%s", g_lb[n].id);
    }
    LeaveCriticalSection(&g_lb_cs);
    if (hm_host())
        snprintf(s, 160, "You are hosting Server %d.%s%s", g_slot,
                 "  Server Code: ", g_code[0] ? (g_me.streamer ? "HIDDEN" : g_code) : "-");
    else
        snprintf(s, 160, "You are in a friend's server.");
    hm_text(de_member(w, "StatusText"), s);
    hm_btn(w, "BtnLeave", armed && hm_what == 1 ? "Are you sure?" : hm_host() ? "Close Server" : "Leave Server");
    if (hm_host())
    {
        snprintf(s, 160, "%d of %d players", g_lb_n + 1, g_ss[sc_slot()].maxp);
        hm_text(de_member(w, "PlayersText"), s);
        char r[24];
        for (int i = 0; i < 4; i++)
        {
            snprintf(r, 24, "PRow%d", i);
            hm_vis(w, r, i < n ? 0 : 1);
            if (i >= n)
                continue;
            snprintf(r, 24, "PName%d", i);
            hm_text(de_member(w, r), nm[i]);
            snprintf(r, 24, "BtnMKick%d", i);
            hm_btn(w, r, armed && hm_what == 2 && !strcmp(hm_arm, ids[i]) ? "Sure?" : "Kick");
            snprintf(r, 24, "BtnMBan%d", i);
            hm_btn(w, r, armed && hm_what == 3 && !strcmp(hm_arm, ids[i]) ? "Sure?" : "Ban");
        }
    }
    else
    {
        uint8_t* me = gu_pawn();
        uint8_t* l[8];
        int k = me ? cb_players(me, l) : 0;
        snprintf(s, 160, "%d player%s in this map", k, k == 1 ? "" : "s");
        hm_text(de_member(w, "PlayersText"), s);
        for (int i = 0; i < 4; i++)
        {
            char r[24];
            char pn[40];
            snprintf(r, 24, "PRow%d", i);
            int on = i < k && de_pawn_name(l[i], pn);
            hm_vis(w, r, on ? 0 : 1);
            if (!on)
                continue;
            snprintf(r, 24, "PName%d", i);
            hm_text(de_member(w, r), pn);
            snprintf(r, 24, "BtnMKick%d", i);
            hm_vis(w, r, 1);
            snprintf(r, 24, "BtnMBan%d", i);
            hm_vis(w, r, 1);
        }
    }
}

static void hm_solo(uint8_t* pc)
{
    uint8_t* o = de_alive_of("BP_MPMenu_C");
    if (o && g_menu_open)
    {
        uint8_t z[64] = {0};
        g_menu_open = 0;
        sc_mouse(0);
        sc_point();
        de_call(o, "K2_DestroyActor", z);
        return;
    }
    uint8_t* me = gu_pawn();
    uint8_t* c = me && pc ? de_load("/Game/TWDMP/BP_MPMenu.BP_MPMenu_C") : NULL;
    o = c ? gu_spawn(me, c) : NULL;
    if (o)
        g_menu_open = 1;
}

static void hm_opening(uint8_t* pc)
{
    static const char* const k[] = {"OculusTouch_Left_Menu_Click", "MixedReality_Left_Menu_Click", "ValveIndex_Left_System_Click",
                                    "Vive_Left_Menu_Click",        "PicoTouch_Left_Menu_Click",    "P"};
    static int was, down;
    static DWORD at;
    DWORD now = GetTickCount();
    if (!pc)
        return;
    if (g_solo != was)
    {
        if (was == 1 && g_menu_open)
            hm_solo(pc);
        was = g_solo;
        down = 0;
    }
    if (g_solo != 1 || !g_solo_host || !cb_names)
        return;
    uint8_t* f = de_method(pc, "IsInputKeyDown");
    if (!f)
        return;
    int d = 0;
    for (int i = 0; i < 6 && !d; i++)
    {
        static uint64_t nm[6];
        if (!nm[i])
            nm[i] = gu_name(k[i]);
        uint8_t p[64] = {0};
        memcpy(p, &nm[i], 8);
        o_PE(pc, f, p);
        d = p[*(uint16_t*)(f + 0xB8)] != 0;
    }
    if (!d && g_is_flat && (GetAsyncKeyState('P') & 0x8000))
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        d = pid == GetCurrentProcessId();
    }
    if (d == down)
        return;
    down = d;
    if (d)
    {
        at = now;
        return;
    };
    if (now - at > MENU_HOLD_MS || now - g_pp_last < 600 || g_local_pause || pc_paused(pc))
        return;
    hm_solo(pc);
}

static void wk_let(void)
{
    DWORD now = GetTickCount();
    static DWORD up;
    if (!g_walkie || g_is_flat || !cb_names)
    {
        up = 0;
        return;
    }
    int down = 0;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = sc_hand(d);
        uint8_t* f = h ? de_method(h, "GetInteractInputValue") : NULL;
        if (!f)
            return;
        for (int k = 0; k < 2; k++)
        {
            uint8_t p[16] = {0};
            p[0] = (uint8_t)k;
            o_PE(h, f, p);
            if (*(float*)(p + *(uint16_t*)(f + 0xB8)) > .25f)
                down = 1;
        }
    }
    if (down)
    {
        up = 0;
        return;
    }
    if (!up)
    {
        up = now;
        return;
    }
    if (now - up > 60)
    {
        up = 0;
        g_walkie = 0;
    }
}
