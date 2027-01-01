// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static volatile DWORD g_page_t;
static void pg_solo(void);
static void tr_map0(int page);
static void note_push(const char* who, const char* what);
static void leaver_add(const char* nm);
static int run_cmd(uint8_t* world, const wchar_t* cmd);
static void bp_set_on(uint8_t* world, const wchar_t* cls, const wchar_t* var, const wchar_t* val);
static CRITICAL_SECTION g_lb_cs;
static char g_code[12];

static struct
{
    char id[44];
    char pu[40];
    char name[40];
    char av[16];
    int ready;
    DWORD seen;
    char npc[16];
    int flat;
} g_lb[8];

static int g_story_diff;
static volatile LONG g_st_all;
#include "avatars.h"

static struct
{
    char name[21];
    int skin, voice, arms, tags, bars, vvol, streamer, loaded, tagdist, mic, ptt, notify;
    char npc[16], indev[64], outdev[64], vrkey[48];
    int key;
} g_me;

static volatile DWORD g_bind;
static char g_key_label[40];
static void tg_bind(void);
static const char* tg_label(void);
static volatile int g_prof_kept, g_prof_u, g_prof_s;
static int g_lb_n;
static char g_join_code[12];
static volatile LONG g_join_state;
static volatile LONG g_join_gen;
#define TWDMP_VERSION "1.0.5"
#include "update.c"
static const char* k_join_text[] = {"Idle", "Trying",  "Invalid", "Banned", "Joined",      "Live",        "NoHost",
                                    "Full", "Version", "Member",  "Story",  "Unreachable", "ServersFull", "Kicked"};
static volatile int g_kicked;
static volatile LONG g_join_force, g_np_ask, g_np_msg;
static int g_lb_slot;
static DWORD g_quit_t;
static int g_rejoin;
static int g_ns_mode[7] = {-1, -1, -1, -1, -1, -1, -1};
static const char* k_diff_name[] = {"Story", "Standard", "Advanced", "Imported"};
static char g_host_ver[24];
static char g_my_disp[28];

static void disp_name(const char* base, int nth, char* out, size_t n)
{
    if (nth < 2)
        snprintf(out, n, "%.20s", base);
    else
    {
        char t[17];
        snprintf(t, sizeof t, "%.16s", base);
        size_t l = strlen(t);
        while (l && t[l - 1] == ' ')
            t[--l] = 0;
        snprintf(out, n, "%s (%d)", t, nth);
    }
}

static void lb_disp(int i, char* out, size_t n)
{
    int nth = 1;
    if (!_stricmp(g_lb[i].name, g_me.name))
        nth++;
    for (int k = 0; k < i; k++)
        if (!_stricmp(g_lb[k].name, g_lb[i].name))
            nth++;
    disp_name(g_lb[i].name, nth, out, n);
}

static const char* my_disp(void)
{
    return (!g_hosting && g_my_disp[0]) ? g_my_disp : g_me.name;
}

static void lb_init(void)
{
    static volatile LONG d;
    if (d == 2)
        return;
    if (!InterlockedCompareExchange(&d, 1, 0))
    {
        InitializeCriticalSection(&g_lb_cs);
        InterlockedExchange(&d, 2);
    }
    else
        while (d != 2)
            Sleep(0);
}

static void bans_path(wchar_t* p)
{
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Bans.txt", g_saves_dir);
}

static int is_banned(const char* id)
{
    wchar_t p[MAX_PATH];
    bans_path(p);
    FILE* f = _wfopen(p, L"rb");
    if (!f)
        return 0;
    char ln[96];
    int hit = 0;
    while (fgets(ln, sizeof ln, f))
    {
        ln[strcspn(ln, "\r\n ")] = 0;
        if (ln[0] && !strcmp(ln, id))
        {
            hit = 1;
            break;
        }
    }
    fclose(f);
    return hit;
}

static void add_ban(const char* id, const char* tag)
{
    if (!valid_id(id) || is_banned(id))
        return;
    wchar_t p[MAX_PATH];
    bans_path(p);
    FILE* f = _wfopen(p, L"ab");
    if (f)
    {
        fprintf(f, "%s %s\n", id, tag);
        fclose(f);
    }
}

static void me_path(wchar_t* p)
{
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Me.ini", g_saves_dir);
}

static void clean_display(const char* in, char* out, size_t n)
{
    size_t k = 0;
    for (; *in && k + 1 < n; in++)
    {
        unsigned char c = (unsigned char)*in;
        if (isalnum(c) || c == '_' || c == '-' || c == ' ')
            out[k++] = (char)toupper(c);
    }
    while (k && out[k - 1] == ' ')
        k--;
    out[k] = 0;
    size_t lead = 0;
    while (out[lead] == ' ')
        lead++;
    if (lead)
        memmove(out, out + lead, k - lead + 1);
}

static struct
{
    int maxp, ff, npc[4], resp, tagshb, mw, mi, mn, walls, mode, tmap, trule, net;
} g_ss[7] = {{5, 0, {0, 0, 0, 0}, 0, 1}, {5, 0, {0, 0, 0, 0}, 0, 1}, {5, 0, {0, 0, 0, 0}, 0, 1}, {5, 0, {0, 0, 0, 0}, 0, 1},
             {5, 0, {0, 0, 0, 0}, 0, 1}, {5, 0, {0, 0, 0, 0}, 0, 1}, {5, 0, {0, 0, 0, 0}, 0, 1}};

static int ss_pct(int v)
{
    return v <= 0 ? 0 : v < 50 ? 50 : v > 300 ? 300 : v;
}

static const wchar_t* k_npc_key[4] = {L"NPCTower", L"NPCReclaimed", L"NPCWalkers", L"NPCStory"};

static void ss_path(int n, wchar_t* p)
{
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Server%d.ini", g_saves_dir, n);
}

static void ss_load(int n)
{
    if (n < 1 || n > 6)
        return;
    wchar_t p[MAX_PATH];
    ss_path(n, p);
    int m = GetPrivateProfileIntW(L"Server", L"MaxPlayers", 5, p);
    g_ss[n].maxp = m < 1 ? 1 : m > 5 ? 5 : m;
    g_ss[n].ff = GetPrivateProfileIntW(L"Server", L"FriendlyFire", 0, p) ? 1 : 0;
    for (int k = 0; k < 4; k++)
        g_ss[n].npc[k] = GetPrivateProfileIntW(L"Server", k_npc_key[k], 0, p) ? 1 : 0;
    g_ss[n].tagshb = 1;
    g_ss[n].resp = 1;
    g_ss[n].mode = n > 3 && GetPrivateProfileIntW(L"Server", L"Trial", 0, p) ? 1 : 0;
    g_ss[n].tmap = GetPrivateProfileIntW(L"Server", L"TrialMap", 0, p) ? 1 : 0;
    g_ss[n].trule = GetPrivateProfileIntW(L"Server", L"TrialAdvanced", 0, p) ? 1 : 0;
    g_ss[n].mw = ss_pct(GetPrivateProfileIntW(L"Server", L"Walkers", 0, p));
    g_ss[n].mi = ss_pct(GetPrivateProfileIntW(L"Server", L"Items", 0, p));
    g_ss[n].mn = ss_pct(GetPrivateProfileIntW(L"Server", L"People", 0, p));
    g_ss[n].walls = GetPrivateProfileIntW(L"Server", L"NamesThroughWalls", 1, p) != 0;
    g_ss[n].net = GetPrivateProfileIntW(L"Server", L"P2P", 0, p) == 1;
}

static void ss_save(int n)
{
    if (n < 1 || n > 6)
        return;
    wchar_t p[MAX_PATH], v[8];
    ss_path(n, p);
    _snwprintf(v, 8, L"%d", g_ss[n].maxp);
    WritePrivateProfileStringW(L"Server", L"MaxPlayers", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].ff);
    WritePrivateProfileStringW(L"Server", L"FriendlyFire", v, p);
    for (int k = 0; k < 4; k++)
    {
        _snwprintf(v, 8, L"%d", g_ss[n].npc[k]);
        WritePrivateProfileStringW(L"Server", k_npc_key[k], v, p);
    }
    _snwprintf(v, 8, L"%d", g_ss[n].tagshb);
    WritePrivateProfileStringW(L"Server", L"ShowNamesHealth", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].mw);
    WritePrivateProfileStringW(L"Server", L"Walkers", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].mi);
    WritePrivateProfileStringW(L"Server", L"Items", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].mn);
    WritePrivateProfileStringW(L"Server", L"People", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].walls);
    WritePrivateProfileStringW(L"Server", L"NamesThroughWalls", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].net);
    WritePrivateProfileStringW(L"Server", L"P2P", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].mode);
    WritePrivateProfileStringW(L"Server", L"Trial", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].tmap);
    WritePrivateProfileStringW(L"Server", L"TrialMap", v, p);
    _snwprintf(v, 8, L"%d", g_ss[n].trule);
    WritePrivateProfileStringW(L"Server", L"TrialAdvanced", v, p);
}

static int ss_locked(void)
{
    return g_hosting || g_lb_n > 0;
}

static void eos_host_open(const char* code);

static void ss_net(int on)
{
    if (g_slot < 1 || g_slot > 6 || ss_locked())
        return;
    ss_load(g_slot);
    if (g_ss[g_slot].net == on)
        return;
    g_ss[g_slot].net = on;
    ss_save(g_slot);
    plog("Server %d uses %s", g_slot, on ? "P2P" : "the relay");
    if (g_code[0] && g_lb_slot == g_slot)
        eos_host_open(g_code);
}

static void ss_set(const wchar_t* a)
{
    if (g_slot < 1 || g_slot > 6)
        return;
    wchar_t key[16] = {0}, val[32] = {0};
    if (swscanf(a, L"%15ls %31ls", key, val) != 2)
        return;
    int on = !_wcsicmp(val, L"true") || !_wcsicmp(val, L"1");
    ss_load(g_slot);
    if (!_wcsicmp(key, L"MAXP"))
    {
        double f = _wtof(val);
        if (f < 0)
            f = 0;
        if (f > 1)
            f = 1;
        g_ss[g_slot].maxp = 1 + (int)(f * 4.0 + 0.5);
    }
    else if (!_wcsicmp(key, L"FF"))
        g_ss[g_slot].ff = on;
    else if (!_wcsicmp(key, L"P2P"))
    {
        ss_net(on);
        return;
    }
    else if (!_wcsnicmp(key, L"NPC", 3) && key[3] >= L'0' && key[3] <= L'3' && !key[4])
        g_ss[g_slot].npc[key[3] - L'0'] = on;
    else if (!_wcsicmp(key, L"TAGSHB"))
        g_ss[g_slot].tagshb = 1;
    else
        return;
    ss_save(g_slot);
}

static int ss_trial(int* map, int* rule)
{
    if (g_slot < 1 || g_slot > 6)
        return 0;
    ss_load(g_slot);
    *map = g_ss[g_slot].tmap;
    *rule = g_ss[g_slot].trule;
    return g_ss[g_slot].mode;
}

static void me_save(void)
{
    wchar_t p[MAX_PATH];
    me_path(p);
    FILE* f = _wfopen(p, L"wb");
    if (!f)
        return;
    fprintf(f,
            "name=%s\nskin=%d\nvoice=%d\narms=%d\ntags=%d\nvvol=%d\nstreamer=%d\ntagdist=%d\nmic=%d\nptt=%d\nnotify=%d\nnpc=%s\nindev=%"
            "s\noutdev=%s\nvrkey=%s\nkey=%d\nbars=%d\n",
            g_me.name, g_me.skin, g_me.voice, g_me.arms, g_me.tags, g_me.vvol, g_me.streamer, g_me.tagdist, g_me.mic, g_me.ptt, g_me.notify,
            g_me.npc, g_me.indev, g_me.outdev, g_me.vrkey, g_me.key, g_me.bars);
    fclose(f);
}

static void me_load(void)
{
    if (g_me.loaded)
        return;
    g_me.loaded = 1;
    {
        char d[21];
        snprintf(d, sizeof d, "Player %.4s", g_player_id[0] ? g_player_id : "0000");
        clean_display(d, g_me.name, sizeof g_me.name);
    }
    g_me.tags = 1;
    g_me.bars = 1;
    g_me.vvol = 100;
    g_me.tagdist = 25;
    g_me.mic = 100;
    g_me.ptt = 0;
    g_me.notify = 1;
    g_me.key = 'T';
    wchar_t p[MAX_PATH];
    me_path(p);
    FILE* f = _wfopen(p, L"rb");
    if (!f)
        return;
    char ln[96];
    while (fgets(ln, sizeof ln, f))
    {
        ln[strcspn(ln, "\r\n")] = 0;
        if (!strncmp(ln, "name=", 5))
        {
            char t[21];
            clean_display(ln + 5, t, sizeof t);
            if (t[0])
                snprintf(g_me.name, sizeof g_me.name, "%s", t);
        }
        else if (!strncmp(ln, "skin=", 5))
            g_me.skin = atoi(ln + 5) % 5;
        else if (!strncmp(ln, "voice=", 6))
            g_me.voice = atoi(ln + 6) & 1;
        else if (!strncmp(ln, "arms=", 5))
            g_me.arms = atoi(ln + 5) & 1;
        else if (!strncmp(ln, "tags=", 5))
            g_me.tags = atoi(ln + 5) & 1;
        else if (!strncmp(ln, "bars=", 5))
            g_me.bars = atoi(ln + 5) & 1;
        else if (!strncmp(ln, "vvol=", 5))
        {
            int v = atoi(ln + 5);
            g_me.vvol = v < 0 ? 0 : v > 200 ? 200 : v;
        }
        else if (!strncmp(ln, "tagdist=", 8))
        {
            int v = atoi(ln + 8);
            g_me.tagdist = v < 5 ? 5 : v > 50 ? 50 : v;
        }
        else if (!strncmp(ln, "mic=", 4))
        {
            int v = atoi(ln + 4);
            g_me.mic = v < 0 ? 0 : v > 200 ? 200 : v;
        }
        else if (!strncmp(ln, "ptt=", 4))
            g_me.ptt = atoi(ln + 4) & 1;
        else if (!strncmp(ln, "notify=", 7))
            g_me.notify = atoi(ln + 7) & 1;
        else if (!strncmp(ln, "streamer=", 9))
            g_me.streamer = atoi(ln + 9) & 1;
        else if (!strncmp(ln, "vrkey=", 6))
            snprintf(g_me.vrkey, sizeof g_me.vrkey, "%s", ln + 6);
        else if (!strncmp(ln, "key=", 4))
        {
            int v = atoi(ln + 4);
            g_me.key = v > 6 && v < 255 ? v : 'T';
        }
        else if (!strncmp(ln, "indev=", 6))
            snprintf(g_me.indev, sizeof g_me.indev, "%s", ln + 6);
        else if (!strncmp(ln, "outdev=", 7))
            snprintf(g_me.outdev, sizeof g_me.outdev, "%s", ln + 7);
        else if (!strncmp(ln, "npc=", 4))
        {
            for (int k = 0; k < AV_N; k++)
                if (!strcmp(k_av[k].id, ln + 4))
                    snprintf(g_me.npc, sizeof g_me.npc, "%s", k_av[k].id);
        }
    }
    fclose(f);
    if (g_me.skin < 0)
        g_me.skin = 0;
}

static void me_set_name(const wchar_t* w)
{
    me_load();
    char a[64];
    int k = 0;
    for (; *w && k < 63; w++)
        a[k++] = (*w < 128) ? (char)*w : '_';
    a[k] = 0;
    char t[21];
    clean_display(a, t, sizeof t);
    if (!t[0])
        return;
    snprintf(g_me.name, sizeof g_me.name, "%s", t);
    me_save();
}

static int av_find(const char* id);

static void me_cycle(const wchar_t* what)
{
    me_load();
    if (av_find(g_me.npc) >= 0 && (!_wcsicmp(what, L"SKIN") || !_wcsicmp(what, L"ARMS")))
    {
        g_me.npc[0] = 0;
    }
    if (!_wcsicmp(what, L"SKIN"))
        g_me.skin = (g_me.skin + 1) % 5;
    else if (!_wcsicmp(what, L"VOICE"))
        g_me.voice ^= 1;
    else if (!_wcsicmp(what, L"ARMS"))
        g_me.arms ^= 1;
    else if (!_wcsicmp(what, L"TAGS"))
        g_me.tags ^= 1;
    else if (!_wcsicmp(what, L"VVOL"))
        g_me.vvol = g_me.vvol >= 100 ? 0 : g_me.vvol + 25;
    else if (!_wcsicmp(what, L"STREAMER"))
        g_me.streamer ^= 1;
    else
        return;
    me_save();
}

#include "eos.c"

static int join_busy(void)
{
    LONG s = g_join_state;
    return s == 1 || s == 4 || s == 5 || s == 9 || s == 10;
}

static void lobby_open(void)
{
    lb_init();
    if (join_busy())
    {
        return;
    }
    if (g_code[0] && g_lb_slot == g_slot)
    {
        return;
    }
    g_lb_slot = g_slot;
    static const char al[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    unsigned int r;
    EnterCriticalSection(&g_lb_cs);
    for (int i = 0; i < 6; i++)
    {
        rand_s(&r);
        g_code[i] = al[r % (sizeof al - 1)];
    }
    g_code[6] = 0;
    g_lb_n = 0;
    LeaveCriticalSection(&g_lb_cs);
    pl_new(1);
    plog("Opening server %d for up to %d players", g_slot, g_slot >= 1 && g_slot <= 6 ? g_ss[g_slot].maxp : 5);
    eos_host_open(g_code);
}

static void lobby_close(void)
{
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    g_code[0] = 0;
    g_lb_n = 0;
    LeaveCriticalSection(&g_lb_cs);
    plog("Server closed");
    eos_host_close();
}

static void lobby_remove(int i, int ban)
{
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    if (i >= 0 && i < g_lb_n)
    {
        if (ban)
        {
            char tag[48];
            snprintf(tag, 48, "%lld %s", (long long)time(NULL), g_lb[i].name);
            add_ban(g_lb[i].id, tag);
            if (g_lb[i].pu[0])
                add_ban(g_lb[i].pu, tag);
        }
        eos_drop(g_lb[i].pu);
        for (int k = i; k + 1 < g_lb_n; k++)
            g_lb[k] = g_lb[k + 1];
        g_lb_n--;
    }
    LeaveCriticalSection(&g_lb_cs);
}

static int st_host_diff(void);

static void lobby_handle(SOCKET c, const char* req)
{
    lb_init();
    char code[16] = {0}, id[64] = {0}, nm[64] = {0}, av[16] = {0}, ver[24] = {0}, fl[4] = {0};
    char who[40], pid[64];
    int au;
    eos_conn_who(c, who, pid, &au);
    sscanf(req, "%15s %63s %63s %15s %23s %3s", code, id, nm, av, ver, fl);
    int force = ver[0] == '!';
    const char* jv = force ? ver + 1 : ver;
    for (char* q = nm; *q; q++)
        if (*q == '_')
            *q = ' ';
    const char* rep = "BAD\n";
    char rbuf[48];
    EnterCriticalSection(&g_lb_cs);
    if (g_code[0] && !_stricmp(code, g_code) && valid_id(id))
    {
        if (is_banned(id) || (who[0] && is_banned(who)))
            rep = "BAN\n";
        else if (!force && strcmp(jv, TWDMP_VERSION))
        {
            rep = "VER " TWDMP_VERSION "\n";
            plog("A player tried to join with version %.12s", jv[0] ? jv : "unknown");
        }
        else
        {
            int found = -1;
            for (int i = 0; i < g_lb_n; i++)
                if (!strcmp(g_lb[i].id, id))
                    found = i;
            int taken =
                found >= 0 && who[0] && g_lb[found].pu[0] && strcmp(g_lb[found].pu, who) && GetTickCount() - g_lb[found].seen < 25000;
            if (taken)
                plog("A player tried to join twice");
            else if (found < 0 && g_lb_n >= ((g_slot >= 1 && g_slot <= 6) ? g_ss[g_slot].maxp - 1 : 4))
                rep = "FULL\n";
            else
            {
                if (found < 0)
                {
                    found = g_lb_n++;
                    g_lb[found].ready = 0;
                    snprintf(g_lb[found].id, sizeof g_lb[found].id, "%s", id);
                    g_lb[found].npc[0] = 0;
                    clean_display(nm, g_lb[found].name, sizeof g_lb[found].name);
                    if (!g_lb[found].name[0])
                        snprintf(g_lb[found].name, sizeof g_lb[found].name, "PLAYER");
                    plog("%s joined", g_lb[found].name);
                    note_push(g_lb[found].name, "Joined the Server.");
                }
                for (char* q = av; *q; q++)
                    if (!isdigit((unsigned char)*q) && *q != '.')
                        *q = 0;
                snprintf(g_lb[found].pu, sizeof g_lb[found].pu, "%s", who);
                eos_conn_auth(who, id);
                snprintf(g_lb[found].av, sizeof g_lb[found].av, "%s", av);
                g_lb[found].flat = fl[0] == 'F';
                {
                    char dn[28];
                    lb_disp(found, dn, sizeof dn);
                    g_lb[found].seen = GetTickCount();
                    if (g_solo && g_solo_host && g_solo < 3 && !g_st_all)
                    {
                        g_lb[found].ready = 0;
                        snprintf(rbuf, sizeof rbuf, "STORY %d %s\n", st_host_diff(), dn);
                    }
                    else
                        snprintf(rbuf, sizeof rbuf, "%s %s\n", g_hosting ? "LIVE" : "WAIT", dn);
                    rep = rbuf;
                }
            }
        }
    }
    LeaveCriticalSection(&g_lb_cs);
    send(c, rep, (int)strlen(rep), 0);
}

static void set_my_disp(const char* in)
{
    char t[28];
    int k = 0;
    for (; *in && *in != '\n' && *in != '\r' && k < 27; in++)
    {
        unsigned char c = (unsigned char)*in;
        if (isalnum(c) || c == '_' || c == '-' || c == ' ' || c == '(' || c == ')')
            t[k++] = (char)c;
    }
    t[k] = 0;
    if (t[0] && strcmp(t, g_my_disp))
    {
        snprintf(g_my_disp, sizeof g_my_disp, "%s", t);
    }
}

static int lobby_query(const char* code)
{
    SOCKET s = mp_connect();
    if (s == INVALID_SOCKET)
        return 6;
    me_load();
    char line[200];
    char nm[40];
    snprintf(nm, sizeof nm, "%s", g_me.name);
    for (char* q = nm; *q; q++)
        if (*q == ' ')
            *q = '_';
    int l = snprintf(line, sizeof line, "CODE %s %s %s %d.%d.%d %s%s %c\n", code, g_player_id, nm, g_me.skin, g_me.voice, g_me.arms,
                     g_join_force ? "!" : "", TWDMP_VERSION, g_is_flat ? 'F' : 'V');
    char rep[48] = {0};
    int st = 6;
    if (sock_all(s, line, l, 1))
    {
        int k = recv(s, rep, sizeof rep - 1, 0);
        if (k > 0)
        {
            if ((!strncmp(rep, "LIVE ", 5) || !strncmp(rep, "WAIT ", 5)) && rep[5])
                set_my_disp(rep + 5);
            if (!strncmp(rep, "STORY ", 6))
            {
                g_story_diff = atoi(rep + 6);
                if (g_story_diff < 0 || g_story_diff > 2)
                    g_story_diff = 1;
                char* q = strchr(rep + 6, ' ');
                if (q)
                    set_my_disp(q + 1);
                st = 10;
            }
            else if (!strncmp(rep, "LIVE", 4))
                st = 5;
            else if (!strncmp(rep, "WAIT", 4))
                st = 4;
            else if (!strncmp(rep, "BAN", 3))
                st = 3;
            else if (!strncmp(rep, "FULL", 4))
                st = 7;
            else if (!strncmp(rep, "VER ", 4))
            {
                st = 8;
                char hv[24] = {0};
                sscanf(rep + 4, "%23s", hv);
                snprintf(g_host_ver, sizeof g_host_ver, "%s", hv);
            }
            else
                st = 2;
        }
    }
    closesocket(s);
    return st;
}

static DWORD WINAPI join_thread(void* u)
{
    LONG gen = (LONG)(intptr_t)u;
    char code[12];
    snprintf(code, sizeof code, "%s", g_join_code);
    for (;;)
    {
        if (gen != g_join_gen)
            return 0;
        int st = eos_join_prepare(code, gen);
        if (!st)
        {
            st = lobby_query(code);
            for (int k = 0; k < 3 && st == 6 && gen == g_join_gen; k++)
            {
                Sleep(1500);
                st = lobby_query(code);
            }
        }
        if (gen != g_join_gen)
            return 0;
        if (st == 5)
        {
            if (g_solo && !g_solo_host)
            {
                wchar_t sp[MAX_PATH];
                _snwprintf(sp, MAX_PATH, L"%ls\\TWDMP_Solo.sav", g_saves_dir);
                mp_upload_personal(sp);
            }
            mp_fetch_join_save();
            if (gen == g_join_gen)
                InterlockedExchange(&g_join_state, 5);
            return 0;
        }
        InterlockedExchange(&g_join_state, st);
        if (st == 10)
        {
            plog("The host is in the opening, playing it too");
            return 0;
        }
        if (st != 4)
        {
            plog("Could not join: %s", k_join_text[st]);
            if (g_rejoin && (st == 6 || st == 2))
                InterlockedExchange(&g_np_msg, 1);
            return 0;
        }
        Sleep(2000);
    }
}

static int member_ping(const char* code);

static DWORD WINAPI member_thread(void* u)
{
    LONG gen = (LONG)(intptr_t)u;
    char code[12];
    snprintf(code, sizeof code, "%s", g_join_code);
    int bad = 0;
    for (;;)
    {
        for (int i = 0; i < (bad ? 8 : 20); i++)
        {
            Sleep(500);
            if (gen != g_join_gen || g_join_state != 9)
                return 0;
        }
        int st = member_ping(code);
        if (gen != g_join_gen || g_join_state != 9)
            return 0;
        bad = st == 6 ? bad + 1 : 0;
        if (st == 2 || st == 3 || bad >= 4)
        {
            InterlockedIncrement(&g_join_gen);
            InterlockedExchange(&g_join_state, st == 3 ? 3 : 0);
            plog("The server is gone: %s", k_join_text[st]);
            InterlockedExchange(&g_np_msg, st == 3 ? 2 : 1);
            return 0;
        }
    }
}

static void join_to_member(void)
{
    if (!g_join_code[0])
        return;
    InterlockedIncrement(&g_join_gen);
    if (g_kicked)
    {
        InterlockedIncrement(&g_join_gen);
        InterlockedExchange(&g_join_state, g_kicked == 3 ? 3 : 13);
        InterlockedExchange(&g_np_msg, g_kicked == 3 ? 2 : 3);
        plog("You were %s from the server", g_kicked == 3 ? "banned" : "kicked");
        g_kicked = 0;
        return;
    }
    InterlockedExchange(&g_join_state, 9);
    CreateThread(NULL, 0, member_thread, (void*)(intptr_t)g_join_gen, 0, NULL);
}

static void left_map(void)
{
    if (g_quit_t && GetTickCount() - g_quit_t < 20000)
        ;
    else if (g_client || g_join_state == 5)
        join_to_member();
}

static void join_start(const wchar_t* w)
{
    if (g_join_state == 9 && g_join_code[0])
    {
        InterlockedIncrement(&g_join_gen);
        InterlockedExchange(&g_join_state, 1);
        g_rejoin = 1;
        plog("Rejoining the server");
        CreateThread(NULL, 0, join_thread, (void*)(intptr_t)g_join_gen, 0, NULL);
        return;
    }
    g_quit_t = 0;
    g_rejoin = 0;
    InterlockedExchange(&g_np_msg, 0);
    InterlockedExchange(&g_join_force, 0);
    InterlockedExchange(&ev_cl_yes, 0);
    InterlockedExchange(&ev_cl_set, 0);
    InterlockedExchange(&g_np_ask, 0);
    char code[12] = {0};
    int k = 0;
    for (; *w && k < 10; w++)
        if (iswalnum(*w))
            code[k++] = (char)towupper(*w);
    if (g_code[0])
    {
        return;
    }
    InterlockedIncrement(&g_join_gen);
    if (k != 6)
    {
        InterlockedExchange(&g_join_state, 2);
        return;
    }
    snprintf(g_join_code, sizeof g_join_code, "%s", code);
    InterlockedExchange(&g_join_state, 1);
    pl_new(1);
    plog("Joining a server");
    CreateThread(NULL, 0, join_thread, (void*)(intptr_t)g_join_gen, 0, NULL);
}

static void join_force(void)
{
    if (g_join_state != 8 || !g_join_code[0] || g_code[0])
        return;
    InterlockedIncrement(&g_join_gen);
    InterlockedExchange(&g_join_force, 1);
    InterlockedExchange(&g_join_state, 1);
    CreateThread(NULL, 0, join_thread, (void*)(intptr_t)g_join_gen, 0, NULL);
}

static void join_leave(void)
{
    if (g_join_state == 9 || g_join_state == 4 || g_join_state == 5 || g_join_state == 10)
        lobby_send_leave();
    InterlockedIncrement(&g_join_gen);
    InterlockedExchange(&g_join_state, 0);
    g_my_disp[0] = 0;
    g_quit_t = GetTickCount() | 1;
    InterlockedExchange(&g_np_msg, 0);
    plog("Left the server");
}

static int ss_mode(int n)
{
    static struct
    {
        DWORD t;
        int m;
    } c[7];

    if (n < 4 || n > 6)
        return 0;
    DWORD now = GetTickCount();
    if (!c[n].t || now - c[n].t > 700)
    {
        c[n].t = now | 1;
        wchar_t p[MAX_PATH];
        ss_path(n, p);
        c[n].m = GetPrivateProfileIntW(L"Server", L"Trial", 0, p) ? 1 + (GetPrivateProfileIntW(L"Server", L"TrialMap", 0, p) == 1) +
                                                                        2 * (GetPrivateProfileIntW(L"Server", L"TrialAdvanced", 0, p) == 1)
                                                                  : 0;
    }
    return c[n].m;
}

static int g_trial_map;

static void ns_trial(int rule)
{
    if (g_slot != 4)
        return;
    g_ns_mode[g_slot] = -1;
    ss_load(g_slot);
    g_ss[g_slot].mode = 1;
    g_ss[g_slot].tmap = g_trial_map;
    g_ss[g_slot].trule = rule;
    ss_save(g_slot);
}

static void trial_label(char* out, size_t sz)
{
    int m = ss_mode(4);
    if (!m)
        snprintf(out, sz, "-");
    else
        snprintf(out, sz, "%s - %s", (m - 1) & 1 ? "Via Carolla" : "Memorial Lane", (m - 1) & 2 ? "Advanced" : "Standard");
}

static int slot_has_save(int n)
{
    if (n > 3)
        return ss_mode(n) != 0;
    wchar_t p[MAX_PATH];
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Slot%d.sav", g_saves_dir, n);
    return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
}

static void ns_set(const wchar_t* a)
{
    int m = _wtoi(a);
    if (g_slot < 1 || g_slot > 6)
        return;
    if (m < -1 || m > 3)
        m = -1;
    g_ns_mode[g_slot] = m;
    plog("New game for server %d, difficulty %s", g_slot, m >= 0 ? k_diff_name[m] : "not picked");
}

static int g_open_diff = 1;

static int st_host_diff(void)
{
    return g_open_diff;
}

static void ns_done(void)
{
    if (g_join_state == 10)
        return;
    if (g_slot >= 1 && g_slot <= 6)
    {
        wchar_t pd[MAX_PATH];
        players_dir(g_slot, pd);
        clear_bins(pd);
    }
    if (g_slot >= 1 && g_slot <= 6)
        g_open_diff = g_ns_mode[g_slot] >= 0 && g_ns_mode[g_slot] <= 2 ? g_ns_mode[g_slot] : 1;
    if (g_slot >= 1 && g_slot <= 6)
    {
        g_ns_mode[g_slot] = -1;
    }
}

static void slot_label(int n, char* out, size_t sz)
{
    wchar_t p[MAX_PATH];
    _snwprintf(p, MAX_PATH, L"%ls\\TWDMP_Slot%d.sav", g_saves_dir, n);
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (g_ns_mode[n] >= 0 || !GetFileAttributesExW(p, GetFileExInfoStandard, &fa))
    {
        if (g_ns_mode[n] >= 0)
            snprintf(out, sz, "Server %d - New (%s)", n, k_diff_name[g_ns_mode[n]]);
        else
            snprintf(out, sz, "Server %d - Empty", n);
        return;
    }
    SYSTEMTIME st;
    FILETIME lt;
    FileTimeToLocalFileTime(&fa.ftLastWriteTime, &lt);
    FileTimeToSystemTime(&lt, &st);
    snprintf(out, sz, "Server %d - %02d/%02d/%04d", n, st.wDay, st.wMonth, st.wYear);
}

static int av_find(const char* id)
{
    if (!id || !id[0])
        return -1;
    for (int k = 0; k < AV_N; k++)
        if (!strcmp(k_av[k].id, id))
            return k;
    return -1;
}

static const char* av_seed(const char* id)
{
    return !strcmp(id, "re3") ? "re3f" : id;
}

static const char* av_base_name(void)
{
    return (g_me.skin || g_me.voice || g_me.arms) ? "Custom" : "Default";
}

static void av_select(const wchar_t* a)
{
    me_load();
    char id[16] = {0};
    int k = 0;
    for (; a[k] && k < 15; k++)
        id[k] = (char)a[k];
    int i = av_find(id);
    snprintf(g_me.npc, sizeof g_me.npc, "%s", i >= 0 ? k_av[i].id : "");
    me_save();
}

static volatile LONG g_shot_i = -1;
static void po_tick(void);

static void eos_status_text(wchar_t* out, size_t n)
{
    static DWORD since;
    int wait = ev_cnt_busy || ev_state == EV_START;
    if (!wait)
        since = 0;
    else if (!since)
        since = GetTickCount();
    int left = eos_try_left();
    wchar_t b[40];
    if (left)
        _snwprintf(b, 40, L"Try Connect (%d)", left);
    else
        wcscpy(b, L"Try Connect");
    if (wait && GetTickCount() - since < 30000)
        _snwprintf(out, n, L";3;0;%ls;Connecting to the Servers...;%ls;1", b, L" ");
    else if (ev_state == EV_ONLINE && ev_cnt > 0)
        _snwprintf(out, n, L";0;0;%ls;You are connected to the Servers!;%ls;0", b, L" ");
    else
        _snwprintf(out, n, L";2;%d;%ls;Servers Unreachable. Check your connection.;%ls;0", left ? 2 : 1, b, L" ");
    out[n - 1] = 0;
}

static int g_mp_open;
static DWORD g_mp_open_t;

static void lobby_poll_ui(uint8_t* world)
{
    lb_init();
    me_load();
    wchar_t v[2000];
    char list[360] = {0};
    EnterCriticalSection(&g_lb_cs);
    wchar_t code[16];
    int hs = eos_host_state();
    _snwprintf(code, 16, L"%hs",
               !g_code[0]      ? "-"
               : hs == 3       ? "Unreachable"
               : hs == 4       ? "Full"
               : !hs           ? "Opening..."
               : g_me.streamer ? "HIDDEN"
                               : g_code);
    for (int i = 0; i < g_lb_n; i++)
    {
        char dn[28];
        lb_disp(i, dn, sizeof dn);
        if (i)
            strcat(list, ",");
        strncat(list, dn, 27);
    }
    int n = g_lb_n;
    LeaveCriticalSection(&g_lb_cs);
    bp_set_on(world, L"WBP_MPFront_C", L"ServerCode", code);
    _snwprintf(v, 700, L"%hs", list[0] ? list : "-");
    bp_set_on(world, L"WBP_MPFront_C", L"PlayerList", v);
    _snwprintf(v, 700, L"%d", n);
    bp_set_on(world, L"WBP_MPFront_C", L"PlayerCount", v);
    _snwprintf(v, 700, L"%hs", k_join_text[g_join_state]);
    bp_set_on(world, L"WBP_MPFront_C", L"JoinStatus", v);
    static const char* tones[] = {"1", "2", "3", "4", "5"};
    char s1[40], s2[40], s3[40];
    slot_label(1, s1, sizeof s1);
    slot_label(2, s2, sizeof s2);
    slot_label(3, s3, sizeof s3);
    int sl = (g_slot >= 1 && g_slot <= 6) ? g_slot : 0;
    static DWORD ss_t;
    if (sl && GetTickCount() - ss_t > 2000)
    {
        ss_t = GetTickCount();
        ss_load(sl);
    }
    int ai = av_find(g_me.npc);
    _snwprintf(v, 1000,
               L"%hs;%hs;%hs;%hs;Skin Tone: %hs;Voice: %hs;Arms: %hs;Other players will see you as %hs.;Players: %d / "
               L"%d;%d;%d;%d;%d;%d;%d;%d Player%hs;%d;%d;%d;%d;%hs;Avatar: %hs",
               s1, s2, s3, g_me.name, tones[g_me.skin % 5], g_me.voice ? "Female" : "Male", g_me.arms ? "Female" : "Male", g_me.name, n + 1,
               g_ss[sl].maxp, sl ? slot_has_save(g_slot) : 0,
               g_join_state == 10 ? g_story_diff
               : sl               ? g_ns_mode[g_slot]
                                  : -1,
               g_ss[sl].maxp, g_ss[sl].ff, g_ss[sl].npc[0], g_ss[sl].resp, g_ss[sl].maxp, g_ss[sl].maxp == 1 ? "" : "s", g_ss[sl].npc[1],
               g_ss[sl].npc[2], g_ss[sl].npc[3], g_ss[sl].tagshb, ai >= 0 ? k_av[ai].id : "-", ai >= 0 ? k_av[ai].name : av_base_name());
    {
        size_t l = wcslen(v);
        hist_text(sl, v + l, 2000 - l);
    }
    {
        size_t l = wcslen(v);
        eos_status_text(v + l, 2000 - l);
    }
    {
        size_t l = wcslen(v);
        char q[64];
        trial_label(q, 64);
        _snwprintf(v + l, 2000 - l, L";%d;%d;%hs;%d;%d", sl == 4, ss_mode(4) != 0, q, g_ss[sl].net, ss_locked());
    }
    {
        wchar_t mp[600];
        _snwprintf(mp, 600, L"%hs%hs%hs",
                   ai >= 0     ? k_av[ai].mesh
                   : g_me.arms ? AV_HEROINE
                               : AV_HERO,
                   ai >= 0 && !strncmp(k_av[ai].mesh, "skin:", 5) ? "," : "",
                   ai >= 0 && !strncmp(k_av[ai].mesh, "skin:", 5) ? av_seed(k_av[ai].id) : "");
        static uint8_t* mw;
        static DWORD mt;
        if (world != mw)
        {
            mw = world;
            mt = GetTickCount();
            if (mt - g_mp_open_t > 3000)
                g_mp_open = 0;
        }
        if (g_mp_open && GetTickCount() - mt > 6000)
            bp_set_on(world, L"BP_MPPreview_C", L"MeshPath", mp);
    }
    po_tick();
    bp_set_on(world, L"WBP_MPFront_C", L"Info", v);
}

static void version_ui(uint8_t* world)
{
    if (g_up_new[0])
    {
        wchar_t n[80];
        _snwprintf(n, 80, L"%hs (v%hs is out)", TWDMP_VERSION, g_up_new);
        bp_set_on(world, L"WBP_MPFrontHook_C", L"ModVersion", n);
        return;
    }
    bp_set_on(world, L"WBP_MPFrontHook_C", L"ModVersion", L"" TWDMP_VERSION);
    bp_set_on(world, L"BP_MPPauseHook_C", L"ModVersion", L"" TWDMP_VERSION);
}

static AdDev g_dev[2][8];
static int g_devn[2];

static void pause_devices(void)
{
    static DWORD t;
    if (t && GetTickCount() - t < 4000)
        return;
    t = GetTickCount();
    g_devn[0] = ad_list(eCapture, g_dev[0], 7);
    g_devn[1] = ad_list(eRender, g_dev[1], 7);
}

static void pause_pick(int k, int i)
{
    char* to = k ? g_me.outdev : g_me.indev;
    if (i < 0 || i > g_devn[k])
        return;
    snprintf(to, 64, "%s", i ? g_dev[k][i - 1].name : "");
    if (k)
    {
        vo_out[0] = 0;
        InterlockedExchange(&vo_moved, 1);
    }
    vo_follow();
    InterlockedExchange(&vo_hs_want, 1);
}

static void pause_poll_ui(uint8_t* world)
{
    me_load();
    char st[96];
    if (g_hosting)
        snprintf(st, sizeof st, "Hosting %s   |   Server Code: %s   |   Players: %d / %d",
                 g_slot == 4   ? "The Trial"
                 : g_slot == 1 ? "Server 1"
                 : g_slot == 2 ? "Server 2"
                               : "Server 3",
                 g_code[0] ? (g_me.streamer ? "HIDDEN" : g_code) : "-", g_lb_n + 1, g_ss[(g_slot >= 1 && g_slot <= 6) ? g_slot : 0].maxp);
    else if (g_client)
        snprintf(st, sizeof st, "Connected to a multiplayer server");
    else
        snprintf(st, sizeof st, "Not in a multiplayer game");
    static wchar_t v[2300];
    pause_devices();
    int l = _snwprintf(v, 400, L"%hs;%d;%d;%d;%d;%d;%d;%d;TWDSASMULTI v%hs;%d m;%d%%;%d%%", st, g_me.tags, g_me.tagdist, g_me.vvol,
                       g_me.mic, g_me.ptt, g_me.notify, g_me.streamer, TWDMP_VERSION, g_me.tagdist, g_me.vvol, g_me.mic);
    l += _snwprintf(v + l, 300, L";%hs;%hs", g_me.indev[0] ? g_me.indev : "Automatic", g_me.outdev[0] ? g_me.outdev : "Automatic");
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 8; i++)
            l += _snwprintf(v + l, 80, L";%hs",
                            i > g_devn[k] ? "~"
                            : !strcmp(i ? g_dev[k][i - 1].name : "", k ? g_me.outdev : g_me.indev) ? "~"
                            : !i ? "Automatic"
                                 : g_dev[k][i - 1].name);
    g_page_t = GetTickCount();
    l += _snwprintf(v + l, 60, L";%hs;%d", tg_label(), g_me.bars);
    bp_set_on(world, L"WBP_MPPause_C", L"Info", v);
    if (g_trial)
        tr_map0(1);
    if (!g_hosting && !g_client)
        pg_solo();
}

static void me_setv(const wchar_t* a)
{
    me_load();
    wchar_t key[16] = {0}, val[32] = {0};
    if (swscanf(a, L"%15ls %31ls", key, val) != 2)
        return;
    int on = !_wcsicmp(val, L"true") || !_wcsicmp(val, L"1");
    double f = _wtof(val);
    if (f < 0)
        f = 0;
    if (f > 1)
        f = 1;
    if (!_wcsicmp(key, L"PTTKEY"))
    {
        tg_bind();
        return;
    }
    if (!_wcsicmp(key, L"INDEV"))
        pause_pick(0, _wtoi(val));
    else if (!_wcsicmp(key, L"OUTDEV"))
        pause_pick(1, _wtoi(val));
    else if (!_wcsicmp(key, L"TAGS"))
        g_me.tags = on;
    else if (!_wcsicmp(key, L"BARS"))
        g_me.bars = on;
    else if (!_wcsicmp(key, L"PTT"))
        g_me.ptt = on;
    else if (!_wcsicmp(key, L"NOTIFY"))
        g_me.notify = on;
    else if (!_wcsicmp(key, L"STREAMER"))
        g_me.streamer = on;
    else if (!_wcsicmp(key, L"TAGDIST"))
        g_me.tagdist = 5 + (int)(f * 45.0 + 0.5);
    else if (!_wcsicmp(key, L"VVOL"))
        g_me.vvol = (int)(f * 40.0 + 0.5) * 5;
    else if (!_wcsicmp(key, L"MIC"))
        g_me.mic = (int)(f * 40.0 + 0.5) * 5;
    else
        return;
    me_save();
}

#define NOTE_MAX 16
static char g_note_q[NOTE_MAX][80];
static int g_note_h, g_note_t, g_note_seq;
static DWORD g_note_last;

static void note_push(const char* who, const char* what)
{
    me_load();
    if (!who || !who[0])
        return;
    if (!g_me.notify && strncmp(who, "Avatar Updated:", 15))
        return;
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    if ((g_note_t + 1) % NOTE_MAX != g_note_h)
    {
        snprintf(g_note_q[g_note_t], 80, "%s %s", who, what);
        g_note_t = (g_note_t + 1) % NOTE_MAX;
    }
    LeaveCriticalSection(&g_lb_cs);
}

static void note_pump(uint8_t* world)
{
    if (g_note_h == g_note_t)
        return;
    if (g_note_last && GetTickCount() - g_note_last < 6800)
        return;
    char t[80];
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    snprintf(t, sizeof t, "%s", g_note_q[g_note_h]);
    g_note_h = (g_note_h + 1) % NOTE_MAX;
    LeaveCriticalSection(&g_lb_cs);
    g_note_seq++;
    g_note_last = GetTickCount();
    wchar_t v[120];
    _snwprintf(v, 120, L"%d|%hs", g_note_seq, t);
    bp_set_on(world, L"BP_MPPauseHook_C", L"Notify", v);
}

#define ROS_MAX 12
static char g_ros_cur[ROS_MAX][40], g_ros_new[ROS_MAX][40], g_ros_seen[32][40];
static DWORD g_ros_gone_at[ROS_MAX];
static char g_ros_gone[ROS_MAX][40];
static int g_ros_ncur, g_ros_nnew, g_ros_nseen, g_ros_valid;
static void* g_ros_world;

static int ros_has(char a[][40], int n, const char* x)
{
    for (int i = 0; i < n; i++)
        if (!strcmp(a[i], x))
            return 1;
    return 0;
}

static void ros_reset_session(void)
{
    g_ros_ncur = g_ros_nnew = g_ros_nseen = g_ros_valid = 0;
    g_ros_world = NULL;
    memset(g_ros_gone, 0, sizeof g_ros_gone);
}

static void ros_begin(void)
{
    g_ros_nnew = 0;
}

static void ros_add(const wchar_t* w)
{
    char a[40];
    int k = 0;
    while (*w == L' ')
        w++;
    for (; *w && k < 39; w++)
        a[k++] = (*w < 128) ? (char)*w : '_';
    a[k] = 0;
    char t[40];
    int q = 0;
    for (int j = 0; a[j]; j++)
    {
        unsigned char c = (unsigned char)a[j];
        if (isalnum(c) || c == '_' || c == '-' || c == ' ' || c == '(' || c == ')')
            t[q++] = (char)c;
    }
    while (q && t[q - 1] == ' ')
        q--;
    t[q] = 0;
    if (t[0] && g_ros_nnew < ROS_MAX && !ros_has(g_ros_new, g_ros_nnew, t))
        snprintf(g_ros_new[g_ros_nnew++], 40, "%s", t);
}

static volatile int g_cf_valid, g_cf[5];
static volatile LONG g_cf_thread;

static int flags_query(int* out)
{
    if (!g_join_code[0])
        return 0;
    SOCKET s = mp_connect();
    if (s == INVALID_SOCKET)
        return 0;
    char line[96];
    int l = snprintf(line, sizeof line, "FLAGS %s %s\n", g_join_code, g_player_id);
    char rep[96] = {0};
    int ok = 0;
    if (sock_all(s, line, l, 1) && recv(s, rep, sizeof rep - 1, 0) > 0 && rep[0] == 'F')
    {
        int used = 0;
        ok = sscanf(rep + 1, "%d %d %d %d %d%n", &out[0], &out[1], &out[2], &out[3], &out[4], &used) == 5;
        if (ok && rep[1 + used] == ' ')
            set_my_disp(rep + 2 + used);
    }
    closesocket(s);
    return ok;
}

static void voice_query(void)
{
    if (!g_join_code[0])
        return;
    SOCKET s = mp_connect();
    if (s == INVALID_SOCKET)
        return;
    char line[96];
    int l = snprintf(line, sizeof line, "VOICE %s %s\n", g_join_code, g_player_id);
    static char rep[640];
    int k = 0;
    if (sock_all(s, line, l, 1))
    {
        int r;
        while (k < 639 && (r = recv(s, rep + k, 639 - k, 0)) > 0)
            k += r;
    }
    rep[k] = 0;
    closesocket(s);
    if (rep[0] == 'V' && rep[1] == ' ')
        vo_map_set(rep + 2);
}

static void lobby_voice_msg(SOCKET c, const char* req)
{
    lb_init();
    char code[16] = {0};
    sscanf(req, "%15s", code);
    char rep[640] = "X";
    EnterCriticalSection(&g_lb_cs);
    if (g_code[0] && !_stricmp(code, g_code))
    {
        rep[0] = 'V';
        rep[1] = ' ';
        vo_map_text(rep + 2, sizeof rep - 4);
    }
    LeaveCriticalSection(&g_lb_cs);
    strcat(rep, "\n");
    send(c, rep, (int)strlen(rep), 0);
}

static char g_looks[400];
static char g_look_test[16];
static int g_look_base, g_look_tour;

static const char* look_mine(void)
{
    static char r[8][24];
    static LONG at;
    char* fm = r[InterlockedIncrement(&at) & 7];
    if (g_look_test[0])
        return g_look_test;
    const char* v = g_me.voice ? "+" : "";
    int tone = g_me.skin >= 1 && g_me.skin <= 4 ? g_me.skin : 0;
    if (av_find(g_me.npc) >= 0)
        snprintf(fm, 24, "%s%.8s.%c%d", v, g_me.npc, g_me.arms ? 'h' : 't', tone);
    else if (tone)
        snprintf(fm, 24, "%s%s%d", v, g_me.arms ? "heroine" : "-", tone);
    else
        snprintf(fm, 24, "%s%s", v, g_me.arms ? "heroine" : "-");
    return fm;
}

static int look_own(const char* s)
{
    if (s[0] == '+')
        s++;
    size_t k = !strncmp(s, "heroine", 7) ? 7 : s[0] == '-' ? 1 : 0;
    return k && (!s[k] || (s[k] >= '1' && s[k] <= '4' && !s[k + 1]));
}

static int look_npc(const char* s)
{
    char b[16];
    snprintf(b, sizeof b, "%s", s[0] == '+' ? s + 1 : s);
    b[strcspn(b, ".")] = 0;
    return av_find(b);
}

static void looks_set(const char* s)
{
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    snprintf(g_looks, sizeof g_looks, "%s", s);
    LeaveCriticalSection(&g_lb_cs);
}

static const char* look_allowed(const char* id, int sl)
{
    static char r[8][24];
    static LONG at;
    char* b = r[InterlockedIncrement(&at) & 7];
    int i = look_npc(id);
    if (i < 0)
        return look_own(id) ? id : "-";
    const char* v = id[0] == '+' ? "+" : "";
    const char* d = strchr(id, '.');
    int all = 0;
    if (all || g_ss[sl].npc[k_av[i].cat])
        snprintf(b, 24, "%s%s", v, k_av[i].id);
    else
    {
        int g = d && d[1] == 'h', tone = d && d[1] && d[2] >= '1' && d[2] <= '4' ? d[2] - '0' : 0;
        if (tone)
            snprintf(b, 24, "%s%s%d", v, g ? "heroine" : "-", tone);
        else
            snprintf(b, 24, "%s%s", v, g ? "heroine" : "-");
    }
    return b;
}

static void looks_text(char* out, size_t n)
{
    int sl = (g_slot >= 1 && g_slot <= 6) ? g_slot : 0;
    size_t k = (size_t)snprintf(out, n, "%s=%s|", my_disp(), look_allowed(look_mine(), sl));
    for (int i = 0; i < g_lb_n && k + 64 < n; i++)
    {
        if (!g_lb[i].npc[0])
            continue;
        char dn[28];
        lb_disp(i, dn, sizeof dn);
        k += (size_t)snprintf(out + k, n - k, "%s=%s|", dn, look_allowed(g_lb[i].npc, sl));
    }
}

static void lobby_looks_msg(SOCKET c, const char* req)
{
    lb_init();
    char code[16] = {0}, id[64] = {0}, npc[16] = {0};
    sscanf(req, "%15s %63s %15s", code, id, npc);
    char rep[420] = "X";
    EnterCriticalSection(&g_lb_cs);
    if (g_code[0] && !_stricmp(code, g_code))
    {
        for (int i = 0; i < g_lb_n; i++)
            if (!strcmp(g_lb[i].id, id))
                snprintf(g_lb[i].npc, sizeof g_lb[i].npc, "%s", look_npc(npc) >= 0 || look_own(npc) ? npc : "-");
        rep[0] = 'L';
        rep[1] = ' ';
        looks_text(rep + 2, sizeof rep - 4);
    }
    LeaveCriticalSection(&g_lb_cs);
    strcat(rep, "\n");
    send(c, rep, (int)strlen(rep), 0);
}

static void looks_query(void)
{
    if (!g_join_code[0])
        return;
    SOCKET s = mp_connect();
    if (s == INVALID_SOCKET)
        return;
    char line[120];
    int l = snprintf(line, sizeof line, "LOOKS %s %s %s\n", g_join_code, g_player_id, look_mine());
    char rep[420];
    int k = 0, r;
    if (sock_all(s, line, l, 1))
        while (k < 419 && (r = recv(s, rep + k, 419 - k, 0)) > 0)
            k += r;
    rep[k] = 0;
    closesocket(s);
    rep[strcspn(rep, "\r\n")] = 0;
    if (rep[0] == 'L' && rep[1] == ' ')
        looks_set(rep + 2);
}

static void looks_push(uint8_t* world)
{
    static DWORD t, tp;
    static char last[400];
    DWORD now = GetTickCount();
    if (now - t < 1000)
        return;
    t = now;
    if ((!g_hosting && !g_client) || g_solo)
    {
        last[0] = 0;
        return;
    }
    if (g_hosting)
    {
        char h[400];
        lb_init();
        EnterCriticalSection(&g_lb_cs);
        looks_text(h, sizeof h);
        LeaveCriticalSection(&g_lb_cs);
        looks_set(h);
    }
    char q[400];
    EnterCriticalSection(&g_lb_cs);
    snprintf(q, sizeof q, "%s", g_looks);
    LeaveCriticalSection(&g_lb_cs);

    static struct
    {
        char n[28], v[24];
    } cur[9];

    static uint8_t* cw;
    static DWORD ct;
    if (cw != world)
    {
        cw = world;
        memset(cur, 0, sizeof cur);
        ct = 0;
    }
    {
        char src[400], out[400];
        snprintf(src, sizeof src, "%s", q);
        size_t k = 0;
        out[0] = 0;
        char* sv = NULL;
        for (char* p = strtok_s(src, "|", &sv); p; p = strtok_s(NULL, "|", &sv))
        {
            char* e = strrchr(p, '=');
            if (!e)
                continue;
            *e = 0;
            int f = -1, z = -1;
            for (int i = 0; i < 9; i++)
            {
                if (cur[i].n[0] && !strcmp(cur[i].n, p))
                    f = i;
                else if (!cur[i].n[0] && z < 0)
                    z = i;
            }
            if (f < 0)
            {
                if (z < 0)
                    z = 0;
                f = z;
                snprintf(cur[f].n, sizeof cur[f].n, "%s", p);
                cur[f].v[0] = 0;
            }
            if (strcmp(cur[f].v, e + 1) && (!cur[f].v[0] && (e[1] == '-' || e[1] == '+' && e[2] == '-')))
                snprintf(cur[f].v, sizeof cur[f].v, "%s", e + 1);
            if (strcmp(cur[f].v, e + 1) && (!ct || now - ct > 3200))
            {
                snprintf(cur[f].v, sizeof cur[f].v, "%s", e + 1);
                ct = now;
            }
            if (cur[f].v[0])
                k += (size_t)snprintf(out + k, sizeof out - k, "%s=%s|", p, cur[f].v);
            if (k > sizeof out - 60)
                break;
        }
        snprintf(q, sizeof q, "%s", out);
    }
    if (!q[0] || (!strcmp(q, last) && now - tp < 5000))
        return;
    snprintf(last, sizeof last, "%s", q);
    tp = now;
    static wchar_t v[2200];
    int k = 0;
    v[k++] = L'|';
    for (char* p = strtok(q, "|"); p; p = strtok(NULL, "|"))
    {
        char* e = strrchr(p, '=');
        if (!e)
            continue;
        *e = 0;
        if (e[1] == '+')
            e++;
        int i = av_find(e + 1);
        const char* path = i >= 0 ? k_av[i].mesh : !strncmp(e + 1, "heroine", 7) ? AV_HEROINE : AV_HERO;
        char pb[400], hb[12];
        snprintf(hb, sizeof hb, "hero%.4s", e + 2 - (e[1] ? 0 : 1));
        const char* dc = "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,";
        size_t dl = strlen(dc);
        if (g_look_base && !strncmp(path, dc, dl))
            snprintf(pb, sizeof pb, "skin:/Game/Blueprints/Prologue/NPC/BP_CharacterBase_Prologue.BP_CharacterBase_Prologue_C,%s,%s",
                     path + dl, av_seed(e + 1));
        else
            snprintf(pb, sizeof pb, "%s%s%s", path, !strncmp(path, "skin:", 5) ? "," : "",
                     !strncmp(path, "skin:", 5) ? (e[1] == '-' ? hb : av_seed(e + 1)) : "");
        int r = _snwprintf(v + k, 2200 - k, L"%hs=%hs|", p, pb);
        if (r < 0)
            break;
        k += r;
    }
    v[2199] = 0;
    bp_set_on(world, L"BP_MPAvatars_C", L"MeshPath", v);
}

static DWORD WINAPI flags_thread(void* u)
{
    (void)u;
    int gone = 0;
    g_kicked = 0;
    while (g_client)
    {
        int f[5];
        voice_query();
        looks_query();
        if (flags_query(f))
        {
            for (int k = 0; k < 5; k++)
                g_cf[k] = f[k];
            g_cf_valid = 1;
        }
        for (int i = 0; i < 4 && g_client && !g_kicked; i++)
        {
            int st = member_ping(g_join_code);
            gone = st == 2 || st == 3 ? gone + 1 : 0;
            if (gone >= 2)
            {
                g_kicked = st;
                break;
            }
            Sleep(gone ? 200 : 900);
        }
        while (g_kicked && g_client)
            Sleep(200);
    }
    g_cf_valid = 0;
    InterlockedExchange(&g_cf_thread, 0);
    return 0;
}

static volatile int g_sl_diff;

static void lobby_flags_msg(SOCKET c, const char* req)
{
    lb_init();
    char code[16] = {0}, id[64] = {0};
    sscanf(req, "%15s %63s", code, id);
    char rep[96] = "X\n", dn[28] = "";
    int sl = (g_slot >= 1 && g_slot <= 6) ? g_slot : 0;
    EnterCriticalSection(&g_lb_cs);
    if (g_code[0] && !_stricmp(code, g_code))
    {
        for (int i = 0; i < g_lb_n; i++)
            if (!strcmp(g_lb[i].id, id))
            {
                lb_disp(i, dn, sizeof dn);
                g_lb[i].seen = GetTickCount();
            }
        snprintf(rep, sizeof rep, "F %d %d %d %d %d%s%s\n", g_ss[sl].npc[0], g_ss[sl].npc[1], g_ss[sl].npc[2], g_ss[sl].npc[3],
                 g_ss[sl].tagshb | g_ss[sl].walls << 1 | g_sl_diff << 2, dn[0] ? " " : "", dn);
    }
    LeaveCriticalSection(&g_lb_cs);
    send(c, rep, (int)strlen(rep), 0);
}

static char g_av_eff[24];
static int g_av_known, g_av_noted;

static void avatar_tick(void)
{
    me_load();
    int fl[5] = {0}, have = 0;
    if (g_hosting && g_slot >= 1 && g_slot <= 6)
    {
        static DWORD t;
        if (GetTickCount() - t > 2000)
        {
            t = GetTickCount();
            ss_load(g_slot);
        }
        for (int k = 0; k < 4; k++)
            fl[k] = g_ss[g_slot].npc[k];
        fl[4] = g_ss[g_slot].tagshb;
        have = 1;
    }
    else if (g_client)
    {
        if (!g_cf_thread)
        {
            InterlockedExchange(&g_cf_thread, 1);
            CreateThread(NULL, 0, flags_thread, NULL, 0, NULL);
        }
        if (g_cf_valid)
        {
            for (int k = 0; k < 5; k++)
                fl[k] = g_cf[k];
            have = 1;
        }
    }
    if (!g_hosting && !g_client)
        g_av_noted = 0;
    if (!have)
    {
        g_av_known = 0;
        g_av_eff[0] = 0;
        return;
    }
    int i = av_find(g_me.npc);
    const char* eff = (i >= 0 && fl[k_av[i].cat]) ? k_av[i].name : av_base_name();
    if (!g_av_known)
    {
        g_av_known = 1;
        snprintf(g_av_eff, sizeof g_av_eff, "%s", eff);
        if (!g_av_noted)
        {
            g_av_noted = 1;
            note_push("Avatar Updated:", eff);
        }
        plog("Playing as %s", eff);
        return;
    }
    if (strcmp(eff, g_av_eff))
    {
        snprintf(g_av_eff, sizeof g_av_eff, "%s", eff);
        note_push("Avatar Updated:", eff);
    }
}

static int same_base(const char* a, const char* b)
{
    char x[40], y[40];
    snprintf(x, 40, "%s", a);
    snprintf(y, 40, "%s", b);
    char* p = strstr(x, " (");
    if (p)
        *p = 0;
    p = strstr(y, " (");
    if (p)
        *p = 0;
    return !_strnicmp(x, y, 16);
}

static void ros_end(uint8_t* world)
{
    me_load();
    avatar_tick();
    looks_push(world);
    if (g_kicked && g_client)
    {
        static DWORD kt;
        if (GetTickCount() - kt > 10000)
        {
            kt = GetTickCount();
            run_cmd(world, L"disconnect");
            return;
        }
    }
    if (!g_hosting && !g_client)
    {
        ros_reset_session();
        note_pump(world);
        return;
    }
    static DWORD name_t;
    if (world != g_ros_world || GetTickCount() - name_t > 3000)
    {
        name_t = GetTickCount();
        wchar_t nm[40];
        _snwprintf(nm, 40, L"%hs", my_disp());
        bp_set_on(world, L"BP_MPPauseHook_C", L"MyName", nm);
    }
    if (world != g_ros_world)
    {
        g_ros_world = world;
        g_ros_valid = 0;
        g_ros_ncur = 0;
    }
    if (!g_ros_valid)
    {
        for (int i = 0; i < g_ros_nnew; i++)
        {
            if (!strcmp(g_ros_new[i], my_disp()))
                continue;
            if (!ros_has(g_ros_seen, g_ros_nseen, g_ros_new[i]) && g_ros_nseen < 32)
            {
                snprintf(g_ros_seen[g_ros_nseen++], 40, "%s", g_ros_new[i]);
                if (!g_hosting)
                    note_push(g_ros_new[i], "Joined the Server.");
            }
        }
        memcpy(g_ros_cur, g_ros_new, sizeof g_ros_cur);
        g_ros_ncur = g_ros_nnew;
        g_ros_valid = 1;
        return;
    }
    for (int i = 0; i < g_ros_nnew; i++)
    {
        if (ros_has(g_ros_cur, g_ros_ncur, g_ros_new[i]))
            continue;
        for (int k = 0; k < g_ros_ncur; k++)
            if (!ros_has(g_ros_new, g_ros_nnew, g_ros_cur[k]) && same_base(g_ros_cur[k], g_ros_new[i]))
            {
                snprintf(g_ros_cur[k], 40, "%s", g_ros_new[i]);
                if (!ros_has(g_ros_seen, g_ros_nseen, g_ros_new[i]) && g_ros_nseen < 32)
                    snprintf(g_ros_seen[g_ros_nseen++], 40, "%s", g_ros_new[i]);
                break;
            }
    }
    for (int i = 0; i < g_ros_nnew; i++)
    {
        const char* n = g_ros_new[i];
        if (!strcmp(n, my_disp()) || ros_has(g_ros_cur, g_ros_ncur, n))
            continue;
        if (!ros_has(g_ros_seen, g_ros_nseen, n) && g_ros_nseen < 32)
        {
            snprintf(g_ros_seen[g_ros_nseen++], 40, "%s", n);
            if (!g_hosting)
                note_push(n, "Joined the Server.");
        }
        note_push(n, "Loaded into the Map.");
        for (int k = 0; k < ROS_MAX; k++)
            if (!strcmp(g_ros_gone[k], n))
                g_ros_gone[k][0] = 0;
    }
    for (int i = 0; i < g_ros_ncur; i++)
    {
        const char* n = g_ros_cur[i];
        if (!strcmp(n, my_disp()) || ros_has(g_ros_new, g_ros_nnew, n))
            continue;
        note_push(n, "Left the Map.");
        for (int k = 0; k < ROS_MAX; k++)
            if (!g_ros_gone[k][0])
            {
                snprintf(g_ros_gone[k], 40, "%s", n);
                g_ros_gone_at[k] = GetTickCount();
                break;
            }
    }
    memcpy(g_ros_cur, g_ros_new, sizeof g_ros_cur);
    g_ros_ncur = g_ros_nnew;
    note_pump(world);
}

static void lobby_send_leave(void)
{
    if (!g_join_code[0])
        return;
    SOCKET s = mp_connect();
    if (s == INVALID_SOCKET)
        return;
    char line[96];
    int l = snprintf(line, sizeof line, "LEAVE %s %s\n", g_join_code, g_player_id);
    sock_all(s, line, l, 1);
    closesocket(s);
}

static int member_ping(const char* code)
{
    SOCKET s = mp_connect();
    if (s == INVALID_SOCKET)
        return 6;
    char line[96];
    int l = snprintf(line, sizeof line, "PING %s %s\n", code, g_player_id);
    char rep[16] = {0};
    int st = 6;
    if (sock_all(s, line, l, 1) && recv(s, rep, sizeof rep - 1, 0) > 0)
        st = !strncmp(rep, "OK", 2) ? 9 : !strncmp(rep, "BAN", 3) ? 3 : 2;
    closesocket(s);
    return st;
}

static void lobby_ping_msg(SOCKET c, const char* req)
{
    lb_init();
    char code[16] = {0}, id[64] = {0};
    sscanf(req, "%15s %63s", code, id);
    const char* rep = "GONE\n";
    EnterCriticalSection(&g_lb_cs);
    if (g_code[0] && !_stricmp(code, g_code))
    {
        if (is_banned(id))
            rep = "BAN\n";
        else
            for (int i = 0; i < g_lb_n; i++)
                if (!strcmp(g_lb[i].id, id))
                {
                    rep = "OK\n";
                    g_lb[i].seen = GetTickCount();
                }
    }
    LeaveCriticalSection(&g_lb_cs);
    send(c, rep, (int)strlen(rep), 0);
}

static void lobby_leave_msg(const char* req)
{
    lb_init();
    char code[16] = {0}, id[64] = {0};
    sscanf(req, "%15s %63s", code, id);
    char nm[40] = {0};
    EnterCriticalSection(&g_lb_cs);
    if (g_code[0] && !_stricmp(code, g_code))
    {
        for (int i = 0; i < g_lb_n; i++)
            if (!strcmp(g_lb[i].id, id))
            {
                lb_disp(i, nm, sizeof nm);
                for (int k = i; k + 1 < g_lb_n; k++)
                    g_lb[k] = g_lb[k + 1];
                g_lb_n--;
                break;
            }
    }
    LeaveCriticalSection(&g_lb_cs);
    if (nm[0])
    {
        plog("%s left", nm);
        leaver_add(nm);
        note_push(nm, "Left the Server.");
        for (int k = 0; k < ROS_MAX; k++)
            if (!strcmp(g_ros_gone[k], nm))
                g_ros_gone[k][0] = 0;
    }
}

static char g_leaver[8][40];
static DWORD g_leaver_t[8];

static void leaver_add(const char* nm)
{
    for (int i = 0; i < 8; i++)
        if (!g_leaver[i][0])
        {
            snprintf(g_leaver[i], 40, "%s", nm);
            g_leaver_t[i] = GetTickCount();
            return;
        }
}

static void lobby_lost(const char* pu)
{
    char nm[40] = {0};
    if (!pu[0])
        return;
    lb_init();
    EnterCriticalSection(&g_lb_cs);
    for (int i = 0; i < g_lb_n; i++)
        if (!strcmp(g_lb[i].pu, pu))
        {
            lb_disp(i, nm, sizeof nm);
            for (int k = i; k + 1 < g_lb_n; k++)
                g_lb[k] = g_lb[k + 1];
            g_lb_n--;
            break;
        }
    LeaveCriticalSection(&g_lb_cs);
    if (nm[0])
    {
        leaver_add(nm);
        plog("%s lost connection", nm);
        note_push(nm, "Left the Server.");
        for (int k = 0; k < ROS_MAX; k++)
            if (!strcmp(g_ros_gone[k], nm))
                g_ros_gone[k][0] = 0;
    }
}

static void prof_keep(const wchar_t* a)
{
    int u = -1, s = -1;
    if (swscanf(a, L"%d %d", &u, &s) == 2 && u >= 0 && u < 3 && s >= 0 && s < 1000)
    {
        g_prof_u = u;
        g_prof_s = s;
        g_prof_kept = 1;
    }
}

static void prof_restore(uint8_t* world)
{
    if (!g_prof_kept)
        return;
    wchar_t v[16];
    _snwprintf(v, 16, L"%d", g_prof_u);
    bp_set_on(world, L"BP_TWDGameInstance_C", L"CurrentUserProfileIndex", v);
    _snwprintf(v, 16, L"%d", g_prof_s);
    bp_set_on(world, L"BP_TWDGameInstance_C", L"CurrentSaveProfileIndex", v);
    g_prof_kept = 0;
}

#include "story.c"
