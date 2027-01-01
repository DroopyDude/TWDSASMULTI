// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void pl_at(int i);
static void np_open(void);
static void hn_tick(void);
static void sk_icons(void);
static const char* cb_name(uint8_t* obj, char* out);
static void cb_find_once(void);
typedef void (*fnPC)(uint8_t*);
typedef char (*fnExecH)(void*, void*, const wchar_t*, void*);
static fnPC o_PausePressed, o_PauseReleased;
static fnExecH o_Exec;
static uint8_t* g_pc;
static volatile int g_pp_down, g_pp_fired, g_menu_open;
static DWORD g_pp_t, g_pp_last;
#define MENU_HOLD_MS 450

static uint8_t* actor_world(uint8_t* a)
{
    uint8_t* lvl = a ? *(uint8_t**)(a + 0x20) : 0;
    static uint8_t* lc;
    if (!lvl)
        return 0;
    uint8_t* c = *(uint8_t**)(lvl + 0x10);
    if (c != lc)
    {
        char n[80];
        cb_find_once();
        if (!c || strcmp(cb_name(c, n), "Level"))
            return 0;
        lc = c;
    }
    return *(uint8_t**)(lvl + 0xB8);
}

static int run_cmd(uint8_t* world, const wchar_t* cmd)
{
    uint8_t* eng = *(uint8_t**)(g_base + 0x6CE3BA0);
    if (!eng)
        return 0;
    for (int i = 0; i < 32; i++)
        od_vt[i] = (void*)od_nop;
    g_nullar.vt = od_vt;
    fnExecH ex = o_Exec ? o_Exec : (fnExecH)(g_base + 0x43F6A50);
    return ex(eng + 0x28, world, cmd, &g_nullar);
}

static void cb_down(int on);
static void sm_tick(void);
static void rs_tick(void);
static void qi_tick(void);
static void lv_tick(void);
static int bp_quick(uint8_t* world, const wchar_t* cls, const wchar_t* var, const wchar_t* val);

static void bp_set_on(uint8_t* world, const wchar_t* cls, const wchar_t* var, const wchar_t* val)
{
    static wchar_t c[2400];
    _snwprintf(c, 2400, L"SETNOPEC %ls %ls %ls", cls, var, val);
    c[2399] = 0;
    int r = bp_quick(world, cls, var, val) || run_cmd(world, c);
}

static void bp_set(uint8_t* world, const wchar_t* var, const wchar_t* val)
{
    bp_set_on(world, L"BP_MPProbe_C", var, val);
}

static __attribute__((noinline)) int obj_live(uint8_t* o)
{
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int num = *(int32_t*)(g_base + 0x69D50A4);
    if ((uintptr_t)o < 0x10000 || ((uintptr_t)o & 7) || (uintptr_t)o >> 47 || !chunks)
        return 0;
    int idx = *(int*)(o + 0xC);
    if (idx < 0 || idx >= num)
        return 0;
    uint8_t* chunk = chunks[idx >> 16];
    if (!chunk)
        return 0;
    uint8_t* item = chunk + (size_t)(idx & 0xFFFF) * 0x18;
    if (*(uint8_t**)item != o)
        return 0;
    return (*(int*)(item + 8) & ((1 << 28) | (1 << 29))) == 0;
}

static int obj_alive(uint8_t* o)
{
    if ((uintptr_t)o < 0x10000 || ((uintptr_t)o & 7) || ((uintptr_t)o >> 47) || IsBadReadPtr(o, 0x28))
        return 0;
    return obj_live(o);
}

static volatile DWORD g_alive_t;
static DWORD g_main_tid;
static void hm_solo(uint8_t* pc);
static void hm_opening(uint8_t* pc);
static void wk_let(void);

static int pc_paused(uint8_t* pc)
{
    return obj_alive(*(uint8_t**)(pc + 0x2F08));
}

static void close_held_menu(uint8_t* pc)
{
    if (!g_menu_open)
        return;
    if (g_solo)
    {
        hm_solo(pc);
        return;
    }
    g_menu_open = 0;
    bp_set_on(actor_world(pc), L"BP_MPGameMode_C", L"MenuTap", L"True");
}

static void h_PauseToggle(uint8_t* pc);
static void h_PauseMenu(uint8_t* pc);

static void h_PausePressed(uint8_t* pc)
{
    g_pc = pc;
    g_pp_last = GetTickCount();
    if (!g_is_flat && (g_hosting || g_client) && g_local_pause && !g_dead_me)
    {
        g_pp_down = 1;
        g_pp_fired = 2;
        h_PauseToggle(pc);
        h_PauseMenu(pc);
        return;
    }
    if ((!g_hosting && !g_client && !(g_solo == 1 && g_solo_host)) || pc_paused(pc))
    {
        g_pp_down = 1;
        g_pp_fired = 1;
        close_held_menu(pc);
        o_PausePressed(pc);
        return;
    }
    g_pp_down = 1;
    g_pp_fired = 0;
    g_pp_t = GetTickCount();
}

static void h_PauseReleased(uint8_t* pc)
{
    if (!g_pp_down)
    {
        o_PauseReleased(pc);
        return;
    }
    g_pp_down = 0;
    g_pp_last = GetTickCount();
    if (g_pp_fired == 2)
        return;
    if (g_pp_fired)
    {
        o_PauseReleased(pc);
        return;
    }
    if (g_solo == 1)
    {
        hm_solo(pc);
        return;
    }
    if (!g_hosting)
    {
        if (g_client)
        {
            o_PausePressed(pc);
            o_PauseReleased(pc);
        }
        return;
    }
    bp_set_on(actor_world(pc), L"BP_MPGameMode_C", L"MenuTap", L"True");
}

static char h_Exec(void* self, void* world, const wchar_t* cmd, void* ar);
static void de_link(uint8_t* self);
static void de_menu_open(uint8_t* pc);
static void de_ghost_hands(void);
static void wk_tick(void);
static void nz_tick(void);
static void gu_beeps(void);
static void ck_taken(void);
static void wk_show(void);
static void sc_tick(void);
static void sc_point(void);
static void sc_loot(void);
static void sc_more(void);
static void tg_new(void);
static int tr_go;
static void tg_screen(void);
static void tg_ptt(void);
static void tg_page(void);
static int g_gu_load;
static int gu_pawn_ready(void);
static void vf_tick(void);
static void wa_tick(void);
static int md_cmd(const wchar_t* a);
static void md_tick(void);
static uint8_t* de_member(uint8_t* o, const char* n);
static void vx_tick(void);
static int kb_want(int mode);
static void so_put(const wchar_t* shortc, const wchar_t* skin, int none, int first);
static void kp_tick(void);
static void im_tick(void);
static int im_kept(void);
static int g_im_now;
static void nl_tick(void);
static void cf_tick(void);
static void cu_apply(void);
static void cu_tick(void);
static void mk_tick(void);
static void tg_tabs(void);
static void sl_tick(void);
static void tk_tick(void);
static int g_ws_test;
static void tj_tick(void);
static void bd_tick(void);
static void st_stress(const char* a);
static void fg_tick(void* world);
static void gr_tick(void);
static void sh_tick(void);
static void up_tick(void);
static void xe_tick(void);
static void rcp_tick(void);
static void dq_add(const char* a);
static void gr_test(const char* a);
static void tk_test(const char* a);
static void pz_tick(void);
static void wa_by(float m, int hide);
static void ob_run(void);
static void nt_tick(void);
static void sk_tick(void);
static void sk_speed(void);
static void sk_relevant(void);
static void fo_tick(void);
static void ex_tick(void);
static void fo_rigs(void);
static void rv_link(void);
static int g_far;
static int g_ob_off, g_wa_clean;
static void sh_mine(void);
static void bc_tick(void);
static int de_call(uint8_t* obj, const char* name, void* parms);
static uint8_t* gu_pc(void);
static int wa_unwound(int all);
static void wa_list(void);
static int g_wl_auto;
static void sc_panels(void);
static void hm_tick(void);
static void tk_keys(void);
static int hm_leave(void);
static void hm_remove(int i, int ban);
static void sc_show(void);
static void sc_set(const wchar_t* a);
static void sc_mouse(int on);
static int g_wk_show_on;
static void gu_load(int on);
static void de_menu_backup(void);
static void de_mission(const char* map);
static volatile int g_walkie, g_walk_on;
static LARGE_INTEGER pc_at[3];
static double pc_sum[3], pc_top[3];
static int pc_n;

static void pc_mark(int i)
{
    QueryPerformanceCounter(&pc_at[i]);
}

static void menu_all(uint8_t* self);
static uint32_t* sg_n;

static void menu_tick(uint8_t* self)
{
    static LARGE_INTEGER f, last;
    LARGE_INTEGER a, b;
    if (!f.QuadPart)
        QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    pc_at[0] = pc_at[1] = pc_at[2] = a;
    menu_all(self);
    QueryPerformanceCounter(&b);
    static double fs, ft;
    static DWORD t;
    double k = 1000.0 / f.QuadPart,
           v[3] = {(b.QuadPart - a.QuadPart) * k, (pc_at[1].QuadPart - pc_at[0].QuadPart) * k, (pc_at[2].QuadPart - pc_at[1].QuadPart) * k},
           fr = last.QuadPart ? (a.QuadPart - last.QuadPart) * k : 0;
    last = a;
    v[0] += g_mod_x * k;
    g_mod_x = 0;
    for (int i = 0; i < 3; i++)
    {
        pc_sum[i] += v[i];
        if (v[i] > pc_top[i])
            pc_top[i] = v[i];
    }
    fs += fr;
    if (fr > ft)
        ft = fr;
    pc_n++;
    DWORD now = GetTickCount();
    if (now - t < 10000)
        return;
    t = now;
    if (pc_n > 5)
        pl_pace(1000 * pc_n / (fs > 0 ? fs : 1), ft, pc_sum[0] / pc_n);
    memset(pc_sum, 0, sizeof pc_sum);
    memset(pc_top, 0, sizeof pc_top);
    pc_n = 0;
    fs = ft = 0;
}

static void menu_all(uint8_t* self)
{
    pl_at(-1);
    pl_tick(self);
    cd_tick(actor_world(self));
    de_link(self);
    de_menu_open(self);
    de_ghost_hands();
    de_menu_backup();
    wk_tick();
    nz_tick();
    gu_beeps();
    wk_show();
    pl_at(0);
    sc_tick();
    cr_crowd();
    wk_let();
    if (g_solo)
        hm_opening(gu_pc());
    sc_point();
    sc_loot();
    tg_new();
    tg_screen();
    tg_ptt();
    tg_page();
    nl_tick();
    cf_tick();
    sh_mine();
    bc_tick();
    pl_at(1);

    sk_tick();
    pl_at(2);
    tk_keys();
    fo_tick();
    fo_rigs();
    pl_at(3);
    ex_tick();
    pl_at(4);
    rv_link();
    sk_speed();
    sk_relevant();
    sk_icons();
    md_tick();
    pz_tick();
    pl_at(10);
    sm_tick();
    pl_at(11);
    rs_tick();
    qi_tick();
    lv_tick();
    pc_mark(0);
    pl_at(5);
    ob_run();
    pc_mark(1);
    pl_at(6);
    hn_tick();
    pc_mark(2);
    pl_at(7);
    nt_tick();
    tg_tabs();
    sl_tick();
    tk_tick();
    tj_tick();
    bd_tick();
    fg_tick(actor_world(self));
    gr_tick();
    pl_at(8);
    sh_tick();
    up_tick();
    xe_tick();
    kp_tick();
    im_tick();
    cu_tick();
    mk_tick();
    rcp_tick();
    st_stress(NULL);
    hm_tick();
    vx_tick();
    vf_tick();
    wa_tick();
    pl_at(9);
    if (g_gu_load && gu_pawn_ready())
        gu_load(0);
    sc_more();
    {
        static uint8_t* lw;
        uint8_t* cw = actor_world(self);
        if (!g_pend_t)
            lw = cw;
        else if ((lw && cw != lw) || de_member(cw, "NetDriver"))
        {
            g_pend_t = 0;
            lw = cw;
        }
    }
    if (g_client && !g_solo && g_pend_t && (int)(GetTickCount() - g_pend_t) > 40000)
    {
        g_pend_t = 0;
        g_route_lost = 2;
        plog("The new map did not answer, connecting again");
        run_cmd(actor_world(self), L"disconnect");
        return;
    }
    if (g_route_lost == 1)
    {
        if (g_client && !g_solo)
        {
            g_route_lost = 2;
            plog("The host is gone, going back to the main menu");
            run_cmd(actor_world(self), L"disconnect");
            return;
        }
        g_route_lost = 0;
    }
    if (g_route_lost == 2 && !g_client)
    {
        g_route_lost = 0;
        if (!g_kicked)
            g_auto_back = GetTickCount() | 1;
    }
    if (g_auto_back)
    {
        DWORD el = GetTickCount() - g_auto_back;
        if (g_kicked || el > 60000 || g_client)
            g_auto_back = 0;
        else if (g_join_state == 9 && el > 4000)
        {
            g_auto_back = 0;
            plog("Connection lost, trying to rejoin");
            join_start(L"");
        }
    }
    vo_positions(actor_world(self));
    if (g_pp_down && !g_pp_fired && g_pc && GetTickCount() - g_pp_t >= MENU_HOLD_MS)
    {
        g_pp_fired = 1;
        close_held_menu(g_pc);
        o_PausePressed(g_pc);
    }
}

static DWORD WINAPI url_thread(void* p)
{
    wchar_t* u = (wchar_t*)p;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INT_PTR r = (INT_PTR)ShellExecuteW(NULL, L"open", u, NULL, NULL, SW_SHOWNORMAL);
    if (r <= 32)
    {
        r = (INT_PTR)ShellExecuteW(NULL, NULL, L"explorer.exe", u, NULL, SW_SHOWNORMAL);
    }
    if (r > 32)
    {
        DWORD pid = 0;
        HWND h = GetForegroundWindow();
        GetWindowThreadProcessId(h, &pid);
        if (pid == GetCurrentProcessId())
            ShowWindow(h, SW_MINIMIZE);
    }
    CoUninitialize();
    free(u);
    return 0;
}

static void open_url(const wchar_t* u)
{
    wchar_t t[200];
    int k = 0;
    for (; u[k] && k < 199; k++)
    {
        wchar_t c = u[k];
        if (!(iswalnum(c) || c == L':' || c == L'/' || c == L'.' || c == L'-' || c == L'_'))
            break;
        t[k] = c;
    }
    t[k] = 0;
    HANDLE h = CreateThread(NULL, 0, url_thread, _wcsdup(t), 0, NULL);
    if (h)
        CloseHandle(h);
}

static void* (*g_fprintf)(void* out, const wchar_t* fmt, ...);

static void* h_Nickname(void* lp, void* out)
{
    (void)lp;
    me_load();
    wchar_t n[40];
    _snwprintf(n, 40, L"%hs", my_disp());
    g_fprintf(out, L"%s", n);
    return out;
}

static void hook_nickname(void)
{
    static const uint32_t site[3] = {0x41C8E2E, 0x4083999, 0x4083C76};
    static const uint8_t orig[6] = {0xFF, 0x90, 0xC0, 0x02, 0x00, 0x00};
    g_fprintf = (void* (*)(void*, const wchar_t*, ...))(g_base + 0x22AADA0);
    uint8_t* t = cave(16);
    emit_absjmp(t, (uint64_t)(uintptr_t)h_Nickname);
    for (int i = 0; i < 3; i++)
    {
        if (!verify("PlayerName", site[i], orig, 6))
            continue;
        uint8_t j[6];
        int32_t d = (int32_t)(t - (g_base + site[i] + 5));
        j[0] = 0xE8;
        memcpy(j + 1, &d, 4);
        j[5] = 0x90;
        write_code(g_base + site[i], j, 6);
    }
}

static char h_Exec(void* self, void* world, const wchar_t* cmd, void* ar)
{
    if (cmd && _wcsnicmp(cmd, L"TWDMP ", 6) == 0)
    {
        const wchar_t* a = cmd + 6;
        if (_wcsnicmp(a, L"ACK dbg_", 8) == 0)
            return 1;
        if (_wcsnicmp(a, L"MOD", 3) == 0 && md_cmd(a))
            return 1;
        if (_wcsicmp(a, L"ACK mp_button_pressed") == 0)
        {
            g_mp_open = 1;
            g_mp_open_t = GetTickCount();
            np_open();
            return 1;
        }
        if (_wcsicmp(a, L"ACK menu_spawned") == 0)
        {
            g_menu_open = 1;
            return 1;
        }
        if (_wcsicmp(a, L"ACK menu_closed") == 0)
        {
            g_menu_open = 0;
            sc_mouse(0);
            return 1;
        }
        if (_wcsnicmp(a, L"SLOT ", 5) == 0)
        {
            int n = _wtoi(a + 5);
            if (g_code[0] && g_lb_slot >= 1 && n != g_lb_slot)
                n = g_lb_slot;
            if (n >= 1 && n <= 6)
            {
                g_slot = n;
                ss_load(n);
            }
            return 1;
        }
        if (_wcsnicmp(a, L"FETCH", 5) == 0)
        {
            mp_fetch_join_save();
            return 1;
        }
        if (_wcsnicmp(a, L"TRAVEL", 6) == 0)
        {
            if (g_hosting && g_last_map[0])
                server_travel(g_last_map);
            return 1;
        }
        if (_wcsnicmp(a, L"DOWN ", 5) == 0)
        {
            cb_down(_wtoi(a + 5));
            return 1;
        }
        if (_wcsnicmp(a, L"HUB ", 4) == 0)
        {
            int h = _wtoi(a + 4) == 1;
            g_hub_map = h;
            return 1;
        }
        if (_wcsnicmp(a, L"URL ", 4) == 0)
        {
            open_url(g_join_state == 8 ? L"https://github.com/DroopyDude/TWDSASMULTI/releases" : L"https://discord.gg/A5dEg4REcP");
            return 1;
        }
        if (_wcsnicmp(a, L"STORYTICK ", 10) == 0)
        {
            st_tick((uint8_t*)world, a + 10);
            return 1;
        }
        if (_wcsicmp(a, L"OVERWRITE") == 0)
        {
            if (!g_hosting && !g_client && g_slot >= 1 && g_slot <= 6)
            {
                hist_add(g_slot);
                kp_begin(g_slot);
                g_im_now = 1;
                plog("Server %d will be started again from the beginning", g_slot);
            }
            return 1;
        }
        if (_wcsnicmp(a, L"KEEP ", 5) == 0)
        {
            g_keep_ask = _wtoi(a + 5) == 1;
            return 1;
        }
        if (_wcsicmp(a, L"TRYCONNECT") == 0)
        {
            eos_try();
            return 1;
        }
        if (_wcsicmp(a, L"EOSSTATUS") == 0)
        {
            eos_status_ask();
            return 1;
        }
        if (_wcsnicmp(a, L"STORYNP", 7) == 0)
        {
            st_nopawn((uint8_t*)world);
            return 1;
        }
        if (_wcsnicmp(a, L"TRIALMAP ", 9) == 0)
        {
            g_trial_map = _wtoi(a + 9) == 1;
            return 1;
        }
        if (_wcsnicmp(a, L"NEWTRIAL ", 9) == 0)
        {
            ns_trial(_wtoi(a + 9) == 1);
            return 1;
        }
        if (_wcsicmp(a, L"HOSTNEXT") == 0)
        {
            g_host_next = 1;
            return 1;
        }
        if (_wcsicmp(a, L"OPEN") == 0)
        {
            lobby_open();
            return 1;
        }
        if (_wcsnicmp(a, L"LOADFROM ", 9) == 0)
        {
            hist_load(g_slot, _wtoi(a + 9));
            return 1;
        }
        if (_wcsicmp(a, L"CLOSE") == 0)
        {
            lobby_close();
            return 1;
        }
        if (_wcsnicmp(a, L"KICK ", 5) == 0)
        {
            lobby_remove(_wtoi(a + 5), 0);
            return 1;
        }
        if (_wcsnicmp(a, L"BAN ", 4) == 0)
        {
            lobby_remove(_wtoi(a + 4), 1);
            return 1;
        }
        if (_wcsnicmp(a, L"JOIN ", 5) == 0)
        {
            if (!kb_want(2))
                join_start(a + 5);
            return 1;
        }
        if (_wcsicmp(a, L"LEAVE") == 0)
        {
            if (g_join_state == 5)
            {
                plog("Entering the server");
                join_to_member();
            }
            else
                join_leave();
            return 1;
        }
        if (_wcsnicmp(a, L"NAME ", 5) == 0)
        {
            if (!kb_want(1))
                me_set_name(a + 5);
            return 1;
        }
        if (_wcsnicmp(a, L"AV ", 3) == 0)
        {
            me_cycle(a + 3);
            return 1;
        }
        if (_wcsnicmp(a, L"SET W ", 6) == 0)
        {
            sc_set(a + 4);
            return 1;
        }
        if (_wcsicmp(a, L"ACK import_requested") == 0)
        {
            if (!im_kept())
                kb_want(3);
            return 1;
        }
        if (_wcsicmp(a, L"ACK menu_setup_done") == 0)
        {
            sc_show();
            return 1;
        }
        if (_wcsnicmp(a, L"SET ", 4) == 0)
        {
            me_cycle(a + 4);
            return 1;
        }
        if (_wcsnicmp(a, L"NEWSERVER ", 10) == 0)
        {
            ns_set(a + 10);
            return 1;
        }
        if (_wcsicmp(a, L"NSDONE") == 0)
        {
            ns_done();
            return 1;
        }
        if (_wcsnicmp(a, L"SAVEIDX ", 8) == 0)
        {
            int v = _wtoi(a + 8);
            if (v >= 90 && v < 100)
            {
                wchar_t t[8];
                _snwprintf(t, 8, L"%d", v);
                bp_set_on((uint8_t*)world, L"BP_TWDGameInstance_C", L"CurrentSaveProfileIndex", t);
            }
            return 1;
        }
        if (_wcsnicmp(a, L"SSET ", 5) == 0)
        {
            ss_set(a + 5);
            return 1;
        }
        if (_wcsicmp(a, L"POLLPAUSE") == 0)
        {
            pause_poll_ui((uint8_t*)world);
            return 1;
        }
        if (_wcsnicmp(a, L"SETV ", 5) == 0)
        {
            me_setv(a + 5);
            pause_poll_ui((uint8_t*)world);
            return 1;
        }
        if (_wcsicmp(a, L"ROSTERB") == 0)
        {
            ros_begin();
            return 1;
        }
        if (_wcsnicmp(a, L"ROSTERN ", 8) == 0)
        {
            ros_add(a + 8);
            return 1;
        }
        if (_wcsicmp(a, L"ROSTERE") == 0)
        {
            ros_end((uint8_t*)world);
            return 1;
        }
        if (_wcsicmp(a, L"VERSIONUI") == 0)
        {
            static DWORD lt;
            if (GetTickCount() - lt > 10000)
            {
                lt = GetTickCount();
            }
            version_ui((uint8_t*)world);
            return 1;
        }
        if (_wcsicmp(a, L"JOINFORCE") == 0)
        {
            join_force();
            return 1;
        }
        if (_wcsicmp(a, L"JOINCANCEL") == 0)
        {
            join_leave();
            return 1;
        }
        if (_wcsnicmp(a, L"MKICK ", 6) == 0)
        {
            hm_remove(_wtoi(a + 6), 0);
            return 1;
        }
        if (_wcsnicmp(a, L"MBAN ", 5) == 0)
        {
            hm_remove(_wtoi(a + 5), 1);
            return 1;
        }
        if (_wcsicmp(a, L"MLEAVE") == 0)
        {
            if (!hm_leave())
                return 1;
            a = L"PAUSELEAVE";
        }
        if (_wcsicmp(a, L"PAUSELEAVE") == 0)
        {
            if (g_solo)
            {
                if (g_solo_host)
                    lobby_close();
                else
                    join_leave();
                InterlockedExchange(&g_solo, 0);
                run_cmd((uint8_t*)world, L"disconnect");
            }
            else if (g_hosting)
            {
                lobby_close();
                plog("Server closed from the pause menu");
                run_cmd((uint8_t*)world, L"disconnect");
            }
            else if (g_client)
            {
                join_leave();
                plog("Left the server from the pause menu");
            }
            return 1;
        }
        if (_wcsnicmp(a, L"PROFKEEP ", 9) == 0)
        {
            prof_keep(a + 9);
            return 1;
        }
        if (_wcsicmp(a, L"PROFRESTORE") == 0)
        {
            prof_restore((uint8_t*)world);
            return 1;
        }
        if (_wcsicmp(a, L"POLLUI") == 0)
        {
            lobby_poll_ui((uint8_t*)world);
            return 1;
        }
        if (_wcsnicmp(a, L"STATUS", 6) == 0)
        {
            bp_set((uint8_t*)world, L"NetRole", g_hosting ? L"Host" : g_client ? L"Client" : L"Offline");
            return 1;
        }
        if (_wcsnicmp(a, L"TESTBASE ", 9) == 0)
        {
            g_look_base = _wtoi(a + 9);
            return 1;
        }
        if (_wcsnicmp(a, L"AVNPC ", 6) == 0)
        {
            av_select(a + 6);
            return 1;
        }
        if (_wcsnicmp(a, L"SKINSET ", 8) == 0)
        {
            const wchar_t* arg = a + 8;
            const wchar_t* comma = wcschr(arg, L',');
            if (comma)
            {
                wchar_t cls[200] = {0};
                int n = (int)(comma - arg);
                if (n > 199)
                    n = 199;
                wcsncpy(cls, arg, n);
                cls[n] = 0;
                wchar_t* dot = wcsrchr(cls, L'.');
                const wchar_t* shortc = dot ? dot + 1 : cls;
                wchar_t skin[300] = {0}, arch[300] = {0};
                const wchar_t* c2 = wcschr(comma + 1, L',');
                if (c2)
                {
                    int m = (int)(c2 - comma - 1);
                    if (m > 299)
                        m = 299;
                    wcsncpy(skin, comma + 1, m);
                    skin[m] = 0;
                    wcsncpy(arch, c2 + 1, 299);
                }
                else
                    wcsncpy(skin, comma + 1, 299);
                wchar_t* c3 = wcschr(arch, L',');
                if (c3)
                {
                    *c3 = 0;
                    uint32_t h = 2166136261u;
                    int hr = !_wcsnicmp(c3 + 1, L"hero", 4);
                    for (const wchar_t* q = c3 + 1; *q && !(hr && *q <= L'9'); q++)
                        h = (h ^ (uint32_t)*q) * 16777619u;
                    HMODULE crt = GetModuleHandleW(L"ucrtbase.dll");
                    void (*sr)(unsigned) = crt ? (void (*)(unsigned))(void*)GetProcAddress(crt, "srand") : NULL;
                    if (sr)
                        sr(h % 100000u + 1);
                }
                static const wchar_t* props[] = {L"OverrideSkin", L"NonVROverrideSkin", L"NonVRPlatformOverrideSkin"};
                static wchar_t last_set[200];
                wchar_t c[800];
                int r = 0;
                int is_none = _wcsicmp(skin, L"None") == 0, is_dash = wcscmp(skin, L"-") == 0;
                if (is_dash || (is_none && _wcsicmp(last_set, shortc)))
                {
                    return 1;
                }
                if (is_none)
                    last_set[0] = 0;
                else
                {
                    wcsncpy(last_set, shortc, 199);
                    last_set[199] = 0;
                }
                so_put(shortc, skin, is_none, 1);
                for (int i = 0; i < 3; i++)
                {
                    _snwprintf(c, 800, L"SETNOPEC %ls %ls %ls", shortc, props[i], skin);
                    c[799] = 0;
                    r = r * 10 + run_cmd((uint8_t*)world, c);
                }
                so_put(shortc, skin, is_none, 0);
                if (arch[0] && wcscmp(arch, L"-"))
                {
                    _snwprintf(c, 800, L"SETNOPEC %ls ArchetypeBlueprint %ls", shortc, arch);
                    c[799] = 0;
                    r = r * 10 + run_cmd((uint8_t*)world, c);
                }
            }
            return 1;
        }
        return 1;
    }
    return o_Exec(self, world, cmd, ar);
}

static void hook_menu(void)
{
    hook_nickname();
    static const uint8_t pp[14] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xD9, 0xE8, 0xF2, 0xF0, 0x45, 0xFF};
    static const uint8_t pr[23] = {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xB9, 0x50, 0x0E, 0x00,
                                   0x00, 0xC7, 0x81, 0x2C, 0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    static const uint8_t ex[20] = {0x4C, 0x89, 0x4C, 0x24, 0x20, 0x4C, 0x89, 0x44, 0x24, 0x18,
                                   0x48, 0x89, 0x54, 0x24, 0x10, 0x48, 0x89, 0x4C, 0x24, 0x08};
    if (verify("MenuTap", 0x20B2B00, pp, sizeof pp))
    {
        uint8_t* t = cave(64);
        size_t k = 0;
        memcpy(t, pp, 9);
        k = 9;
        uint64_t callee = (uint64_t)(g_base + 0x20B2B0E + *(int32_t*)(pp + 10));
        t[k++] = 0x48;
        t[k++] = 0xB8;
        memcpy(t + k, &callee, 8);
        k += 8;
        t[k++] = 0xFF;
        t[k++] = 0xD0;
        emit_absjmp(t + k, (uint64_t)(g_base + 0x20B2B0E));
        o_PausePressed = (fnPC)t;
        uint8_t j[14];
        emit_absjmp(j, (uint64_t)(uintptr_t)h_PausePressed);
        write_code(g_base + 0x20B2B00, j, 14);
    }
    hook_fn("MenuRelease", 0x20B2D70, pr, sizeof pr, (void*)h_PauseReleased, (void**)&o_PauseReleased);
    hook_fn("ModCommands", 0x43F6A50, ex, sizeof ex, (void*)h_Exec, (void**)&o_Exec);
}
