// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint32_t ls_in[128];
static int ls_n, ls_off[128];
static uint8_t* ls_w;
static DWORD ls_at;

static uint32_t ls_hash(uint8_t* o, char* nm)
{
    uint8_t* f = NULL;
    static uint8_t *fc, *ff;
    uint8_t* c = *(uint8_t**)(o + 0x10);
    if (c != fc)
    {
        fc = c;
        ff = de_method(o, "GetWorldAssetPackageFName");
    }
    f = ff;
    if (!f)
        return 0;
    uint8_t p[64] = {0};
    o_PE(o, f, p);
    char a[128] = "";
    uint8_t t[0x20] = {0};
    memcpy(t + 0x18, p, 8);
    gr_name(t, a, 128);
    const char* s = strrchr(a, '/');
    s = s ? s + 1 : a;
    if (!s[0])
        return 0;
    snprintf(nm, 100, "%.99s", s);
    uint32_t h = 2166136261u;
    for (; *s; s++)
        h = (h ^ (uint8_t)*s) * 16777619u;
    return h;
}

static int ls_story(const char* n)
{
    static const char* k[] = {"Scenario", "Mission",  "issident",     "_Event", "PreTM3",
                              "Gerik",    "Blockout", "WalkerSpawns", "Ambush", "Interior_DES"};
    for (int i = 0; i < 10; i++)
        if (strstr(n, k[i]))
            return !strstr(n, "NightMode");
    return 0;
}

static int ls_list(uint8_t* w, uint8_t*** v)
{
    static int so;
    if (!so)
        so = cb_prop(w, "StreamingLevels");
    if (!so)
        return 0;
    *v = *(uint8_t***)(w + so);
    int n = *(int32_t*)(w + so + 8);
    return *v && n > 0 && n < 600 ? n : 0;
}

static void ls_hear(const char* s)
{
    ls_n = 0;
    while (*s && ls_n < 128)
    {
        char* e;
        uint32_t h = (uint32_t)strtoul(s, &e, 16);
        if (e == s)
            break;
        ls_in[ls_n++] = h;
        s = *e == ',' ? e + 1 : e;
    }
    ls_at = GetTickCount();
}

static void ls_tick(void)
{
    static DWORD t, st;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo || (!g_hosting && !g_client))
        return;
    uint8_t* w = actor_world(me);
    if (w != ls_w)
    {
        ls_w = w;
        ls_n = 0;
        ls_at = 0;
        memset(ls_off, 0, sizeof ls_off);
        st = now;
        return;
    }
    uint8_t** v;
    int n = ls_list(w, &v);
    char nm[100];
    if (g_hosting)
    {
        if (now - st < 3000)
            return;
        st = now;
        char m[1100];
        int c = snprintf(m, 1100, "V|O|"), k = 0;
        for (int i = 0; i < n && c < 1080; i++)
        {
            uint8_t* o = v[i];
            if (!o || !obj_alive(o))
                continue;
            uint32_t h = ls_hash(o, nm);
            if (!h || !ls_story(nm) || wa_bit(o, "bShouldBeLoaded") != 1 || wa_bit(o, "bShouldBeVisible") != 1)
                continue;
            c += snprintf(m + c, 1100 - c, "%s%x", k++ ? "," : "", h);
        }
        if (!k)
            snprintf(m, 1100, "V|O|0");
        tk_post(m);
        return;
    }
    if (!ls_at || now - ls_at > 8000)
        return;
    for (int i = 0; i < n; i++)
    {
        uint8_t* o = v[i];
        if (!o || !obj_alive(o))
            continue;
        uint32_t h = ls_hash(o, nm);
        if (!h || !ls_story(nm))
            continue;
        int want = 0;
        for (int j = 0; j < ls_n; j++)
            if (ls_in[j] == h)
                want = 1;
        int on = wa_bit(o, "bShouldBeLoaded") == 1 && wa_bit(o, "bShouldBeVisible") == 1;
        int q = i & 127;
        if (on == want)
        {
            ls_off[q] = 0;
            continue;
        }
        if (++ls_off[q] < (want ? 2 : 5))
            continue;
        ls_off[q] = 0;
        uint8_t p[16] = {0};
        p[0] = (uint8_t)want;
        int r = de_call(o, "SetShouldBeLoaded", p);
        memset(p, 0, 16);
        p[0] = (uint8_t)want;
        r += de_call(o, "SetShouldBeVisible", p);
    }
}
