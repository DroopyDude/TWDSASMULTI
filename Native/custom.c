// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void cu_apply(void)
{
    if (!cb_names || !g_me.loaded)
        return;
    uint8_t* pr = de_alive_of("TWDGameProgression_BP_C");
    uint8_t* sv = pr ? *(uint8_t**)(pr + 0x28) : NULL;
    if (!sv || !obj_alive(sv))
        return;
    int o = cb_prop(sv, "PlayerCustomizationInfo");
    if (!o)
        return;
    uint8_t v = g_me.voice ? 1 : 0, a = g_me.arms ? 1 : 0;
    int32_t s = g_me.skin;
    if (sv[o] == v && sv[o + 1] == a && *(int32_t*)(sv + o + 4) == s)
        return;
    sv[o] = v;
    sv[o + 1] = a;
    *(int32_t*)(sv + o + 4) = s;
}

static int cu_girl(const char* nm)
{
    char q[400];
    int r = 0;
    EnterCriticalSection(&g_lb_cs);
    snprintf(q, sizeof q, "%s", g_looks);
    LeaveCriticalSection(&g_lb_cs);
    for (char* p = strtok(q, "|"); p; p = strtok(NULL, "|"))
    {
        char* e = strrchr(p, '=');
        if (!e)
            continue;
        *e = 0;
        if (!strcmp(p, nm))
            r = e[1] == '+';
    }
    return r;
}

static void cu_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1500 || !cb_names)
        return;
    t = now;
    if (!g_hosting && !g_client && !g_solo)
        return;
    cu_apply();
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* l[8];
    int k = cb_players(me, l);
    static uint8_t* seen[8];
    static int was[8];
    for (int i = 0; i < k && i < 8; i++)
    {
        char nm[40];
        int g;
        if (l[i] == me)
            g = g_me.voice;
        else
        {
            if (!de_pawn_name(l[i], nm))
                continue;
            g = cu_girl(nm);
        }
        int at = -1;
        for (int j = 0; j < 8; j++)
            if (seen[j] == l[i])
                at = j;
        if (at >= 0 && was[at] == g)
            continue;
        if (at < 0)
        {
            for (int j = 0; j < 8 && at < 0; j++)
                if (!seen[j] || !obj_alive(seen[j]))
                    at = j;
            if (at < 0)
                at = 0;
        }
        uint8_t p[16] = {0};
        p[0] = (uint8_t)g;
        int r = de_call(l[i], "SetGender", p);
        seen[at] = l[i];
        was[at] = g;
    }
}
