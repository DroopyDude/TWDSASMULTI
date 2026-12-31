// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int dl_is(const char* n)
{
    return strstr(n, "_LS") || strstr(n, "ighting") || strstr(n, "Night") || strstr(n, "Spooky");
}

static uint8_t* dl_mm(uint8_t** gpo)
{
    uint8_t* gi = de_alive_of("TWDGameInstance");
    uint64_t r[4] = {0};
    if (!gi || !de_call(gi, "GetGameProgression", r) || !r[0])
        return NULL;
    uint8_t* gp = (uint8_t*)r[0];
    if (gpo)
        *gpo = gp;
    r[0] = 0;
    if (!de_call(gp, "GetMapManager", r) || !r[0])
        return NULL;
    return (uint8_t*)r[0];
}

static void dl_short(uint8_t* o, char* out, int n)
{
    char b[400];
    out[0] = 0;
    int k = cb_prop(o, "WorldAsset");
    if (!k || !*(int32_t*)(o + k + 0x10))
        return;
    tr_long(o + k + 0x10, b, 400);
    char* s = strrchr(b, '/');
    s = s ? s + 1 : b;
    char* d = strchr(s, '.');
    if (d)
        *d = 0;
    snprintf(out, n, "%s", s);
}

static int dl_list(uint8_t* w, uint8_t** v, int cap)
{
    int n = 0, i = 0;
    uint8_t* o;
    char a[80];
    while (n < cap && (o = gx_next(&i, CX("LevelStreaming", 2))))
        if (*(uint8_t**)(o + 0x20) == w && !strncmp(cb_name(*(uint8_t**)(o + 0x10), a), "LevelStreaming", 14))
            v[n++] = o;
    return n;
}

static void dl_send(int only_time)
{
    static uint8_t* v[400];
    static char last[1000];
    static DWORD lt;
    DWORD now = GetTickCount();
    uint8_t* gp = NULL;
    if (!cb_names)
        return;
    uint8_t* mm = dl_mm(&gp);
    if (!mm)
        return;
    uint8_t r[16] = {0}, d[16] = {0};
    de_call(mm, "GetTimeOfDay", r);
    de_call(gp, "GetCurrentDay", d);
    char m[1000], wn[80], s[120];
    int day = *(int32_t*)(d + 4);
    if (only_time)
    {
        snprintf(m, 100, "V|D|%d|%d|-|", r[0], day);
        tk_post(m);
        last[0] = 0;
        return;
    }
    uint8_t* w = actor_world(gu_pawn());
    if (!w)
        return;
    int l = snprintf(m, sizeof m, "V|D|%d|%d|%s|", r[0], day, cb_name(w, wn));
    int n = dl_list(w, v, 400);
    for (int i = 0; i < n && l < 860; i++)
    {
        dl_short(v[i], s, 120);
        if (!s[0] || !dl_is(s) || wa_bit(v[i], "bShouldBeVisible") != 1)
            continue;
        l += snprintf(m + l, sizeof m - l, "%s,", s);
    }
    static char prev[1000];
    if (strcmp(m, prev))
    {
        snprintf(prev, sizeof prev, "%s", m);
        return;
    }
    if (!strcmp(m, last) && now - lt < 9000)
        return;
    snprintf(last, sizeof last, "%s", m);
    lt = now;
    tk_post(m);
}

static void dl_hear(char** f, int n)
{
    if (!g_client || n < 6)
        return;
    int tod = atoi(f[2]), day = atoi(f[3]);
    uint8_t* gp = NULL;
    uint8_t* mm = dl_mm(&gp);
    uint8_t r[16] = {0};
    if (mm && de_call(mm, "GetTimeOfDay", r) && r[0] != tod && tod >= 0 && tod < 4)
    {
        uint8_t p[16] = {(uint8_t)tod};
        int x = de_call(mm, "SetTimeOfDay", p);
    }
    if (f[4][0] == '-')
        return;
    uint8_t* me = gu_pawn();
    uint8_t* w = me ? actor_world(me) : NULL;
    char wn[80], s[122];
    if (!w || strcmp(cb_name(w, wn), f[4]))
        return;
    static uint8_t* v[400];
    char all[1000];
    snprintf(all, sizeof all, ",%s", f[5]);
    int k = dl_list(w, v, 400), hits = 0;
    for (int i = 0; i < k; i++)
    {
        char b[120];
        dl_short(v[i], b, 120);
        if (b[0] && dl_is(b))
            hits++;
    }
    if (!hits)
        return;
    for (int i = 0; i < k; i++)
    {
        char b[120];
        dl_short(v[i], b, 120);
        if (!b[0] || !dl_is(b))
            continue;
        snprintf(s, sizeof s, ",%s,", b);
        int want = strstr(all, s) != NULL, have = wa_bit(v[i], "bShouldBeVisible") == 1;
        if (want == have)
            continue;
        uint8_t p[16] = {(uint8_t)want};
        int a = de_call(v[i], "SetShouldBeLoaded", p), c = de_call(v[i], "SetShouldBeVisible", p);
    }
}

static void dl_tick(void)
{
    static DWORD t, from;
    static uint8_t* world;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || !g_hosting || g_solo)
        return;
    uint8_t* w = actor_world(me);
    if (w != world)
    {
        world = w;
        from = now;
        return;
    }
    if (now - from < 3000)
        return;
    dl_send(0);
}
