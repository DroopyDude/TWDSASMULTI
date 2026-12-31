// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static struct
{
    uint8_t* o;
    uint64_t id;
    uint32_t net;
    DWORD t, sent;
    int tries;
    char cls[80];
} sv_u[48];

static struct
{
    uint8_t *st, *o;
    uint64_t id;
    DWORD t;
} sv_w[16];

static int sv_at;
static void (*o_Salvage)(uint8_t*, uint8_t*);

static uint64_t sv_id(uint8_t* o)
{
    return (uint64_t) * (uint32_t*)(o + 0xC) << 32 ^ *(uint64_t*)(o + 0x18);
}

static int sv_find(uint8_t* o)
{
    uint64_t d = sv_id(o);
    for (int i = 0; i < 48; i++)
        if (sv_u[i].o == o && sv_u[i].id == d)
            return i;
    return -1;
}

static int sv_note(uint8_t* o)
{
    int i = sv_at++ % 48;
    memset(&sv_u[i], 0, sizeof sv_u[i]);
    sv_u[i].o = o;
    sv_u[i].id = sv_id(o);
    sv_u[i].t = GetTickCount();
    cb_name(*(uint8_t**)(o + 0x10), sv_u[i].cls);
    return i;
}

static void sv_away(uint8_t* o)
{
    uint8_t q[16] = {0};
    if (cb_held_by(o))
        de_call(o, "Drop", q);
    memset(q, 0, 16);
    q[0] = 1;
    de_call(o, "SetActorHiddenInGame", q);
    memset(q, 0, 16);
    de_call(o, "SetActorEnableCollision", q);
}

static void sv_ask(int i)
{
    char m[200], nm[40] = "";
    if (!de_pawn_name(gu_pawn(), nm))
        return;
    snprintf(m, sizeof m, "V|s|%u|%s|%s", sv_u[i].net, sv_u[i].cls, nm);
    tk_post(m);
    sv_u[i].sent = GetTickCount();
    sv_u[i].tries++;
}

static void h_Salvage(uint8_t* st, uint8_t* o)
{
    if (!o || !st || !cb_names || !tk_in_mp() || GetCurrentThreadId() != g_main_tid || !obj_alive(o))
    {
        o_Salvage(st, o);
        return;
    }
    uint8_t* me = gu_pawn();
    if (sv_find(o) >= 0)
    {
        if (g_client)
            sv_away(o);
        return;
    }
    if (g_client)
    {
        uint32_t net = ni_of(o);
        if (!net)
        {
            o_Salvage(st, o);
            return;
        }
        int i = sv_note(o);
        sv_u[i].net = net;
        o_Salvage(st, o);
        sv_ask(i);
        if (obj_alive(o))
            sv_away(o);
        return;
    }
    uint8_t *l[8], *by = qi_obj(o, "GetLastHeldByPawn");
    int k = me ? cb_players(me, l) : 0;
    if (by && by != me && cb_in(l, k, by))
    {
        for (int i = 0; i < 16; i++)
            if (sv_w[i].o == o && sv_w[i].id == sv_id(o))
                return;
        for (int i = 0; i < 16; i++)
            if (!sv_w[i].o)
            {
                sv_w[i].st = st;
                sv_w[i].o = o;
                sv_w[i].id = sv_id(o);
                sv_w[i].t = GetTickCount();
                return;
            }
    }
    sv_note(o);
    o_Salvage(st, o);
}

static void sv_hear(char** f, int n)
{
    if (!g_hosting || n < 5)
        return;
    uint8_t* me = gu_pawn();
    uint8_t* o = me ? ni_get(actor_world(me), (uint32_t)strtoul(f[2], NULL, 10)) : NULL;
    char a[80], nm[40];
    if (!o || !obj_alive(o) || strcmp(cb_name(*(uint8_t**)(o + 0x10), a), f[3]) || !cb_is(o, "SDIHeldActor"))
        return;
    uint8_t *l[8], *who = NULL;
    int k = cb_players(me, l);
    for (int i = 0; i < k; i++)
        if (l[i] != me && de_pawn_name(l[i], nm) && !strcmp(nm, f[4]))
            who = l[i];
    if (!who)
        return;
    float p[3], *z = wa_loc(who);
    if (!z)
        return;
    memcpy(p, z, 12);
    z = wa_loc(o);
    uint8_t* h = cb_held_by(o);
    if (!z || hn_gap(p, z) > 900 || (h && obj_alive(h) && h != who))
    {
        return;
    }
    for (int i = 0; i < 16; i++)
        if (sv_w[i].o == o)
            sv_w[i].o = NULL;
    if (sv_find(o) < 0)
        sv_note(o);
    uint8_t q[16] = {0};
    de_call(o, "DropFromInventory", q);
    memset(q, 0, 16);
    de_call(o, "K2_DestroyActor", q);
}

static void sv_tick(DWORD now)
{
    static DWORD t;
    if (now - t < 250 || !o_Salvage)
        return;
    t = now;
    if (g_client)
        for (int i = 0; i < 48; i++)
        {
            if (!sv_u[i].o || !sv_u[i].net)
                continue;
            if (!obj_alive(sv_u[i].o) || sv_id(sv_u[i].o) != sv_u[i].id)
            {
                sv_u[i].o = NULL;
                continue;
            }
            if (now - sv_u[i].sent > 1200 && sv_u[i].tries < 25)
            {
                sv_away(sv_u[i].o);
                sv_ask(i);
            }
        }
    if (g_hosting)
        for (int i = 0; i < 16; i++)
        {
            uint8_t* o = sv_w[i].o;
            if (!o)
                continue;
            if (!obj_alive(o) || sv_id(o) != sv_w[i].id || cb_held_by(o))
            {
                sv_w[i].o = NULL;
                continue;
            }
            if (now - sv_w[i].t < 3500)
                continue;
            sv_w[i].o = NULL;
            if (!sv_w[i].st || !obj_alive(sv_w[i].st))
                continue;
            sv_note(o);
            o_Salvage(sv_w[i].st, o);
        }
}

static void sv_hook(void)
{
    static const uint8_t p[20] = {0x55, 0x41, 0x55, 0x41, 0x56, 0x48, 0x8D, 0xAC, 0x24, 0x40,
                                  0xFD, 0xFF, 0xFF, 0x48, 0x81, 0xEC, 0xC0, 0x03, 0x00, 0x00};
    hook_fn("RecyclingBin", 0x20FAFB9, p, 20, (void*)h_Salvage, (void**)&o_Salvage);
}
