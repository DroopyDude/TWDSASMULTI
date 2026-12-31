// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int run_cmd(uint8_t* world, const wchar_t* cmd);
static volatile DWORD g_pend_t;
static volatile LONG g_st_gone, g_st_thread, g_st_moved;
static volatile int g_st_ready_me, g_host_next;
static DWORD g_kafe_t, g_wait_t, g_go_t;
static int g_go_done, g_first_fall;
static wchar_t g_st_text[400];
#define ST_X (-8406.09)
#define ST_Y (6491.82)
#define ST_NOTE L"This is not a bug,\nyou will be united with your friends soon!"
static int g_fall_alone;
static int g_st_force;

static int st_alone(void)
{
    return g_solo_host && g_lb_n == 0;
}

static int st_is_client(void)
{
    return g_join_state == 10 || (g_solo && !g_solo_host);
}

static void opening_set(int v)
{
    if (g_slot < 1 || g_slot > 6)
        return;
    wchar_t p[MAX_PATH];
    ss_path(g_slot, p);
    WritePrivateProfileStringW(L"Server", L"Opening", v ? L"1" : L"0", p);
}

static int opening_get(void)
{
    if (g_slot < 1 || g_slot > 6)
        return 0;
    wchar_t p[MAX_PATH];
    ss_path(g_slot, p);
    return GetPrivateProfileIntW(L"Server", L"Opening", 0, p);
}

static int st_build(char* out, size_t n)
{
    int total = g_lb_n + 1, rdy = g_st_ready_me ? 1 : 0;
    for (int i = 0; i < g_lb_n; i++)
        rdy += g_lb[i].ready ? 1 : 0;
    size_t l = (size_t)snprintf(out, n, "W %d %d%s", rdy, total, kp_pending() ? "K" : "");
    l += (size_t)snprintf(out + l, n - l, ";%s=%d", g_me.name, g_st_ready_me);
    for (int i = 0; i < g_lb_n && l + 40 < n; i++)
    {
        char dn[28];
        lb_disp(i, dn, sizeof dn);
        l += (size_t)snprintf(out + l, n - l, ";%s=%d", dn, g_lb[i].ready);
    }
    snprintf(out + l, n - l, "\n");
    return rdy == total;
}

static void st_show(const char* r)
{
    int a = 0, b = 0;
    if (sscanf(r, "W %d %d", &a, &b) != 2 || b < 1 || b > 9)
        return;
    {
        const char* z = strchr(r, ';');
        if (!g_solo_host && z && z > r && z[-1] == 'K')
        {
            g_kept_told = 1;
            g_kept_t = GetTickCount();
        }
    }
    if (a >= b)
    {
        if (!InterlockedExchange(&g_st_all, 1))
            plog("All %d players are ready", b);
        if (st_alone())
        {
            wcscpy(g_st_text, L"Loading...");
            return;
        }
        _snwprintf(g_st_text, 400, L"All Players Ready. Loading...");
        return;
    }
    wchar_t o[400];
    size_t l = (size_t)_snwprintf(o, 400, b > 2 ? L"Waiting for Players: %d/%d" : L"Waiting for Players: %d/%d\n", a, b);
    char t[300];
    snprintf(t, sizeof t, "%s", r);
    t[strcspn(t, "\r\n")] = 0;
    for (char* p = strchr(t, ';'); p && l < 340;)
    {
        char* nx = strchr(++p, ';');
        if (nx)
            *nx = 0;
        char* q = strrchr(p, '=');
        if (q)
        {
            *q = 0;
            l += (size_t)_snwprintf(o + l, 400 - l, L"\n%hs %ls", p, q[1] == '1' ? L"[ / ]" : L"[   ]");
        }
        p = nx;
    }
    if (wcscmp(o, g_st_text))
    {
        wcscpy(g_st_text, o);
        plog("Waiting for players, %d of %d", a, b);
    }
}

static void lobby_ready_msg(SOCKET c, const char* req)
{
    char code[16] = {0}, id[64] = {0}, rep[300] = "X\n";
    int r = 0;
    sscanf(req, "%15s %63s %d", code, id, &r);
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    if (g_code[0] && !_stricmp(code, g_code))
    {
        int f = -1;
        for (int i = 0; i < g_lb_n; i++)
            if (!strcmp(g_lb[i].id, id))
                f = i;
        if (f >= 0)
        {
            g_lb[f].ready = r ? 1 : 0;
            g_lb[f].seen = GetTickCount();
            if (!g_solo && g_hosting)
                strcpy(rep, "L\n");
            else
                st_build(rep, sizeof rep);
        }
    }
    LeaveCriticalSection(&g_lb_cs);
    send(c, rep, (int)strlen(rep), 0);
}

static void st_moved(void)
{
    if (InterlockedExchange(&g_st_moved, 1))
        return;
    plog("The host started without this player, following them after the opening");
}

static DWORD WINAPI st_thread(void* u)
{
    (void)u;
    int bad = 0;
    while (g_solo)
    {
        char rep[300] = {0};
        if (g_solo_host)
        {
            EnterCriticalSection(&g_lb_cs);
            for (int i = 0; i < g_lb_n; i++)
                if (GetTickCount() - g_lb[i].seen > 60000)
                {
                    plog("%s stopped answering during the opening", g_lb[i].name);
                    for (int k = i; k + 1 < g_lb_n; k++)
                        g_lb[k] = g_lb[k + 1];
                    g_lb_n--;
                    i--;
                }
            st_build(rep, sizeof rep);
            LeaveCriticalSection(&g_lb_cs);
            if (g_solo == 2)
                st_show(rep);
        }
        else if (g_solo < 3)
        {
            SOCKET s = mp_connect();
            int ok = 0;
            if (s != INVALID_SOCKET)
            {
                char line[110];
                int l = snprintf(line, sizeof line, "READY %s %s %d\n", g_join_code, g_player_id, g_st_ready_me);
                if (sock_all(s, line, l, 1) && recv(s, rep, sizeof rep - 1, 0) > 0)
                {
                    if (rep[0] == 'W')
                    {
                        ok = 1;
                        if (g_solo == 2)
                            st_show(rep);
                    }
                    else if (rep[0] == 'L')
                    {
                        ok = 1;
                        st_moved();
                    }
                }
                closesocket(s);
            }
            if (!ok && g_solo < 3 && (rep[0] == 'X' || bad == 3 || bad == 7))
            {
                if (rep[0] != 'X')
                {
                    plog("No answer from the host, connecting again");
                    eos_join_prepare(g_join_code, g_join_gen);
                }
                int q = lobby_query(g_join_code);
                if (q == 10)
                {
                    ok = 1;
                    plog("Back in the server");
                }
                else if (q == 4 || q == 5)
                {
                    ok = 1;
                    st_moved();
                }
                else if (q == 3)
                    bad = 11;
            }
            {
                int f[5];
                looks_query();
                if (!g_cf_valid && flags_query(f))
                {
                    for (int k = 0; k < 5; k++)
                        g_cf[k] = f[k];
                    g_cf_valid = 1;
                }
            }
            bad = ok ? 0 : bad + 1;
            if (bad == 12)
            {
                plog("The host is gone");
                InterlockedExchange(&g_st_gone, 1);
            }
        }
        Sleep(1000);
    }
    InterlockedExchange(&g_st_thread, 0);
    return 0;
}

static void st_begin(int host)
{
    lb_init();
    me_load();
    kp_drop();
    g_solo_host = host;
    g_st_force = 0;
    g_st_ready_me = 0;
    g_kafe_t = g_wait_t = g_go_t = g_ckpt_t = 0;
    g_go_done = 0;
    g_st_text[0] = 0;
    InterlockedExchange(&g_st_all, 0);
    InterlockedExchange(&g_st_gone, 0);
    InterlockedExchange(&g_st_moved, 0);
    if (host)
    {
        opening_set(1);
        EnterCriticalSection(&g_lb_cs);
        for (int i = 0; i < g_lb_n; i++)
        {
            g_lb[i].ready = 0;
            g_lb[i].seen = GetTickCount();
        }
        LeaveCriticalSection(&g_lb_cs);
    }
    InterlockedExchange(&g_solo, 1);
    if (!InterlockedExchange(&g_st_thread, 1))
        CreateThread(NULL, 0, st_thread, NULL, 0, NULL);
}

static void st_leave(void)
{
    if (!g_solo)
        return;
    int host = g_solo_host;
    InterlockedExchange(&g_solo, 0);
    if (!host && g_join_state == 10)
        join_to_member();
}

static int st_browse(const wchar_t* map, int listen, int menu)
{
    if (menu)
    {
        if (g_first_fall && !g_solo_host && !g_kicked && g_join_code[0])
        {
            plog("Lost the connection on the way to Father Carter, joining again");
            g_auto_back = GetTickCount() | 1;
        }
        g_first_fall = 0;
        if (g_solo)
            st_leave();
        g_host_next = 0;
        return 0;
    }
    if (listen && wcsstr(map, L"PrologueCh2") && (g_code[0] || g_join_state == 10))
    {
        st_begin(g_code[0] != 0);
        return 1;
    }
    if (g_host_next && !listen)
    {
        g_host_next = 0;
        if (!g_solo && opening_get())
        {
            if (wcsstr(map, L"Prologue") || wcsstr(map, L"FQ_Hotel") || wcsstr(map, L"Tutorial"))
            {
                st_begin(1);
                return 0;
            }
            opening_set(0);
        }
        if (g_solo)
        {
            InterlockedExchange(&g_solo, 0);
            opening_set(0);
            g_first_fall = 1;
            g_fall_alone = g_lb_n == 0;
            plog("Everyone is ready, starting co-op");
        }
        return 2;
    }
    return 0;
}

static void st_spot(uint8_t* world, int low);

static void st_put(uint8_t* world, const wchar_t* mode, const wchar_t* text)
{
    static wchar_t lm[16];
    static uint8_t* lw;
    if (world != lw || wcscmp(lm, mode))
    {
        lw = world;
        wcsncpy(lm, mode, 15);
    }
    if (wcscmp(mode, L"Off"))
        st_spot(world, text && !wcscmp(text, ST_NOTE));
    bp_set_on(world, L"BP_MPStory_C", L"MeshPath", !text || !text[0] ? L"-" : !wcscmp(text, L"Loading...") ? L"\u00A0" : text);
    bp_set_on(world, L"BP_MPStory_C", L"Shot", mode);
}

static int near2(double x, double y, double tx, double ty, double r)
{
    return (x - tx) * (x - tx) + (y - ty) * (y - ty) < r * r;
}

static uint8_t* g_af_w;
static int g_af_st;
static int ex_level(const char* n);

static int st_hush(int kafe)
{
    if (g_solo >= 2 || (g_first_fall && !g_solo))
        return 1;
    if (!g_hosting && !g_client)
        return 0;
    return g_af_st >= 1 && (g_af_st < 4 || kafe);
}

static int st_saved(DWORD now)
{
    return g_solo > 2 || (g_ckpt_t && now - g_ckpt_t > 1500) || (g_wait_t && now - g_wait_t > 14000);
}

static int st_closed(void)
{
    return g_solo || g_first_fall || (g_af_st >= 1 && g_af_st < 4);
}

static void au_all(void);
static void au_people(uint8_t* world, float far_from);
static int cb_prop(uint8_t* o, const char* n);
static uint8_t* de_alive_of(const char* cls);
static int st_break;

static void st_again(const char* n)
{
    uint8_t* o = de_alive_of("BP_MPStory_C");
    int at = o ? cb_prop(o, n) : 0;
    if (at)
        *(int32_t*)(o + at + 8) = 0;
}

static int ex_level(const char* n);

static int st_stuck(uint8_t* world, DWORD now)
{
    static DWORD t;
    static int n;
    if (!g_go_done)
    {
        t = now;
        n = 0;
        return 0;
    }
    DWORD el = now - t;
    if (el < 25000)
        return 0;
    if (n == 0)
    {
        static DWORD s, ck;
        if (el < 29000 || (g_ckpt_t == ck && el < 40000) || (g_ckpt_t != ck && now - g_ckpt_t < 2000))
        {
            if (now - s > 20000)
            {
                s = now;
                ck = g_ckpt_t;
                plog("Father Carter did not load, saving and trying again");
                st_again("LastMesh");
            }
            st_put(world, L"Save", g_st_text);
            return 1;
        }
        n = 1;
        t = now;
        kp_again(g_slot);
        st_again("LastShot");
        g_host_next = 1;
        return 0;
    }
    if (n > 4)
        return 0;
    if (n == 4 || (kp_mem && n == 2))
    {
        n = 5;
        plog("Father Carter could not be loaded, going back to the main menu. Continue this server to try again");
        g_host_next = 0;
        InterlockedExchange(&g_np_msg, 4);
        run_cmd(world, L"disconnect");
        return 1;
    }
    if (kp_mem)
    {
        n = 2;
        t = now;
        plog("Father Carter still did not load, trying once more");
        kp_again(g_slot);
        st_again("LastShot");
        g_host_next = 1;
        return 0;
    }
    if (n < 4)
    {
        n++;
        t = now;
        plog("Father Carter still did not load, opening the place without a save");
        g_host_next = 1;
        g_st_force = 1;
        run_cmd(world, L"open /Game/DLC2/Maps/SP_FrenchQuarter/Map_Master_FQ_Hotel");
        return 1;
    }
    return 0;
}

static void st_nopawn(uint8_t* world)
{
    {
        static uint8_t* w;
        static DWORD t, l;
        DWORD now = GetTickCount();
        if (w != world || now - l > 5000)
        {
            w = world;
            t = now;
        }
        l = now;
        if (g_client && !g_solo && g_first_fall && now - t > 60000)
        {
            t = now;
            plog("This player did not appear with Father Carter, joining again");
            run_cmd(world, L"disconnect");
            return;
        }
    }
    if (g_first_fall && !g_solo)
    {
        au_people(world, 0);
    }
    if (g_solo || g_client)
        st_put(world, L"Hold", g_first_fall && !g_fall_alone ? L"All Players Ready. Loading..." : L"Loading...");
}

static void cb_tick(uint8_t* world, int settled);
static void st_wake(uint8_t* world, DWORD now);
static void st_paper(int back);
static int g_af_ff;
static void cr_start(void);
static void cr_hold(void);
static void rd_fade(float a, float b, float d);
static DWORD g_af_in;
static int g_af_go;

static void st_after(uint8_t* world, const wchar_t* lv, double x, double y, DWORD now)
{
    static DWORD t0, t1, ts;
    if (g_client && g_first_fall && g_pend_t)
    {
        au_people(world, 0);
        st_put(world, L"Hold", L"All Players Ready. Loading...");
        return;
    }
    if (world != g_af_w)
    {
        g_af_w = world;
        t0 = ts = now;
        g_af_st = 0;
        g_restart_req = 0;
        g_local_pause = 0;
        g_dead_me = 0;
        g_af_ff = 0;
        g_af_go = 0;
    }
    if (g_restart_req)
    {
        st_put(world, L"Host", L"Loading...");
        return;
    }
    if (wcsstr(lv, L"Map_Master_FQ_Hotel"))
    {
        if (g_st_force && g_af_st == 0 && g_hosting && now - t0 > 1500 && ex_level("Scenario_Prelude"))
        {
            g_st_force = 0;
            t0 = now;
            g_af_st = 1;
            plog("Going straight to Father Carter");
        }
        if (g_af_st == 0 && ((now - t0 < 90000 && near2(x, y, -4190.8, -669.9, now - t0 < 5000 ? 400 : 250) &&
                              (now - t0 < 5000 || ex_level("Scenario_Prelude"))) ||
                             (now - t0 < 5000 && g_client && near2(x, y, ST_X, ST_Y, 600))))
        {
            if (now - t0 > 5000)
            {
                t0 = now;
                plog("This player woke up in the first level late, moving to Father Carter");
            }
            g_af_st = 1;
        }
        if (g_af_st == 1 && now - t0 > (g_client || g_fall_alone ? 2500 : 10000))
        {
            g_af_ff = g_first_fall && !kp_on();
            g_first_fall = 0;
            run_cmd(world, L"ce TWDLogoFadesDone");
            g_af_st = 2;
            t1 = now;
        }
        if (g_af_st >= 2)
            st_wake(world, now);
        if (g_af_st == 1 || g_af_st == 2)
        {
            au_people(world, 0);
        }
        else if (g_af_st >= 3 && g_af_st < 9 && now - t1 < 30000)
            au_people(world, 3500);
        if (g_af_st == 2 && now - t1 > 200 && (now - t1 > 12000 || near2(x, y, ST_X, ST_Y, 600)))
        {
            g_af_st = 3;
            t1 = now;
        }
        if (g_af_st == 3 && now - t1 > 2500)
        {
            g_af_st = 4;
            g_af_go = g_fall_alone ? 1 : 2;
            st_paper(1);
            if (g_af_ff)
                cr_start();
            g_af_ff = 0;
        }
    }
    if (g_af_st >= 3 || (g_af_st == 0 && now - t0 > 5000))
    {
        g_first_fall = 0;
    }
    cb_tick(world, (g_af_st == 0 || g_af_st >= 3) && now - t0 > 6000);
    st_put(world,
           g_af_st == 3                   ? L"Clear"
           : g_af_st == 1 || g_af_st == 2 ? L"Hold"
                                          : L"Off",
           g_fall_alone ? L"Loading..." : L"All Players Ready. Loading...");
    if (g_af_go > 0)
    {
        rd_fade(1, 1, .1f);
        g_af_in = now + (g_af_go == 1 ? 350 : 1500);
        g_af_go = -1;
    }
    else if (g_af_go < 0 && (int)(now - g_af_in) >= 0)
    {
        g_af_go = 0;
        rd_fade(1, 0, 2.2f);
    }
    if (g_af_st >= 4)
    {
        g_fall_alone = 0;
        if (kp_mem)
            kp_drop();
    }
    if (g_hosting && (g_af_st == 0 || g_af_st >= 3) && now - t0 > 6000 && now - ts > 3000)
    {
        ts = now;
        bp_set_on(world, L"BP_MPStory_C", L"LastMesh", L"spawn");
    }
}

static void st_tick(uint8_t* world, const wchar_t* a)
{
    DWORD now = GetTickCount();
    wchar_t lv[96] = {0};
    double x = 0, y = 0, z = 0;
    if (!g_solo && !g_hosting && !g_client)
    {
        st_put(world, L"Off", L"-");
        return;
    }
    if (swscanf(a, L"%95ls X=%lf Y=%lf Z=%lf", lv, &x, &y, &z) != 4)
        return;
    if (!g_solo)
    {
        st_after(world, lv, x, y, now);
        return;
    }
    if (g_st_gone)
    {

        st_put(world, L"Wait", L"The host has left the server.");
        if (!g_go_t)
            g_go_t = now;
        if (now - g_go_t > 5000 && !g_go_done)
        {
            g_go_done = 1;
            InterlockedExchange(&g_join_state, 0);
            g_my_disp[0] = 0;
            InterlockedIncrement(&g_join_gen);
            run_cmd(world, L"disconnect");
        }
        return;
    }
    int hotel = wcsstr(lv, L"Map_Master_FQ_Hotel") != NULL;
    if (g_solo == 1)
    {
        if (!hotel)
        {
            st_put(world, L"Off", ST_NOTE);
            return;
        }
        if (!g_kafe_t)
        {
            g_kafe_t = now;
        }
        double dx = x - ST_X, dy = y - ST_Y;
        if (dx * dx + dy * dy < 250.0 * 250.0)
        {
            cr_hold();
            st_paper(0);
            g_st_ready_me = 1;
            g_wait_t = now;
            g_ckpt_t = 0;
            InterlockedExchange(&g_solo, 2);
            plog("Fell through the floor, waiting for the others");
            if (st_alone())
                wcscpy(g_st_text, L"Loading...");
            else if (g_solo_host)
                _snwprintf(g_st_text, 400, L"Waiting for Players: 1/%d", g_lb_n + 1);
            else
                _snwprintf(g_st_text, 400, L"Waiting for Players");
        }
        else
        {
            DWORD el = now - g_kafe_t;
            st_put(world, el > 9000 && el < 13430 ? L"Text" : L"Off", ST_NOTE);
            return;
        }
    }
    if (g_solo >= 2)
    {
        au_all();
    }
    if (g_solo == 2)
    {
        DWORD el = now - g_wait_t;
        int saved = g_ckpt_t && now - g_ckpt_t > 2000;
        DWORD lim = st_alone() ? (g_is_flat ? 6000 : 15000) : 20000;
        st_put(world, saved || el > lim ? L"Wait" : el < 1500 ? L"Hold" : L"Save", g_st_text);
        if (!g_solo_host && g_st_moved && !g_st_all)
        {
            wcscpy(g_st_text, L"All Players Ready. Loading...");
            InterlockedExchange(&g_st_all, 1);
        }
        if (g_st_all && (saved || el > lim))
        {
            g_go_t = now;
            g_go_done = 0;
            InterlockedExchange(&g_solo, 3);
        }
        return;
    }
    if (g_solo == 3)
    {
        if (g_solo_host)
        {
            int saved = g_ckpt_t != 0;
            int al = st_alone();
            if (now - g_go_t > (al ? 200u : 3000u) && (saved || now - g_wait_t > (al ? (g_is_flat ? 6000u : 15000u) : 20000u)))
            {
                if (!g_go_done)
                {
                    st_stuck(world, now);
                    g_go_done = 1;
                    kp_apply(g_slot);
                    g_host_next = 1;
                    plog("Loading Father Carter for everyone%s", saved ? "" : ", no new save was found");
                }
                if (st_stuck(world, now))
                    return;
                st_put(world, L"Host", g_st_text);
                return;
            }
        }
        else
        {
            static DWORD rt;
            static LONG was;
            if (g_join_state == 5 && was != 5)
                rt = now;
            was = g_join_state;
            if (!g_go_done && now - g_go_t > 1500)
            {
                g_go_done = 1;
                rt = now;
                InterlockedExchange(&g_join_state, 9);
                join_start(L"");
            }
            else if (g_go_done && now - rt > 4000)
            {
                LONG js = g_join_state;
                int end = js == 3 || js == 13 || now - g_go_t > 180000;
                if (js != 1 && js != 4 && js != 5)
                {
                    if (end)
                    {
                        plog("The host did not let this player in");
                        g_go_t = 0;
                        g_go_done = 0;
                        InterlockedExchange(&g_st_gone, 1);
                        return;
                    }
                    rt = now;
                    plog("The host is not ready yet, trying again");
                    InterlockedExchange(&g_join_state, 9);
                    join_start(L"");
                }
            }
            if (g_go_done && g_join_state == 5 && now - rt > 50000)
            {
                rt = now;
                plog("The way to the host did not open, trying again");
                st_again("LastShot");
                g_first_fall = 0;
                InterlockedExchange(&g_join_state, 9);
                join_start(L"");
                st_put(world, L"Wait", g_st_text);
                return;
            }
            if (g_go_done && g_join_state == 5)
            {
                g_first_fall = 1;
                st_put(world, L"Join", g_st_text);
                return;
            }
        }
        st_put(world, L"Wait", g_st_text);
    }
}
