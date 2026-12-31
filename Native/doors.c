// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    uint8_t *a, *h[2];
    uint32_t id;
    int lock, broke, mine, chg, off[2], col[2];
    float ang, want, last;
    DWORD tail;
    char who[2][40];
    DWORD wt[2], at, sent;
    uint8_t* by[4];
} DrDoor;

static DrDoor dr[160];
static int dr_n, dr_drive = 1;
static uint8_t* dr_w;

static float dr_ang(uint8_t* o)
{
    uint8_t* f = de_method(o, "GetDoorLocalAngle");
    if (!f)
        return 0;
    uint8_t p[64] = {0};
    o_PE(o, f, p);
    return *(float*)(p + *(uint16_t*)(f + 0xB8));
}

static int dr_kept(uint8_t* o)
{
    for (int i = 0; i < 24; i++)
        if (i < gr_locks && gr_lock[i] == o)
            return 1;
    for (int i = 0; i < (int)(sizeof gt_o / sizeof gt_o[0]); i++)
        if (gt_o[i] && (gt_o[i] == o || (obj_alive(gt_o[i]) && gt_inner(gt_o[i]) == o)))
            return 1;
    return 0;
}

static void dr_list(uint8_t* w)
{
    int i = 0;
    uint8_t* o;
    char c[80], n[160];
    if (dr_w != w)
    {
        dr_n = 0;
        dr_w = w;
    }
    for (int k = 0; k < dr_n; k++)
        if (!obj_alive(dr[k].a))
            dr[k--] = dr[--dr_n];
    while ((o = gx_next(&i, CX("TWDGripPhysicsDoor", 1))) && dr_n < 160)
    {
        if (!obj_alive(o) || actor_world(o) != w)
            continue;
        int had = 0;
        for (int k = 0; k < dr_n && !had; k++)
            had = dr[k].a == o;
        float* z = had ? NULL : wa_loc(o);
        if (!z)
            continue;
        DrDoor* d = &dr[dr_n];
        memset(d, 0, sizeof *d);
        cb_name(*(uint8_t**)(o + 0x10), c);
        snprintf(n, 160, "%s %d %d %d", c, (int)floorf(z[0] / 6 + .5f), (int)floorf(z[1] / 6 + .5f), (int)floorf(z[2] / 6 + .5f));
        d->id = pr_hash(n);
        d->a = o;
        for (int k = 0; k < dr_n && !had; k++)
            had = dr[k].id == d->id;
        if (had)
            continue;
        static const char* const g[2][3] = {{"TWDGripRange_Port", "TWDGripRange", "GripRange"},
                                            {"TWDGripRange_Star", "TWDGripRange_Starboard", "TWDGripRange1"}};
        for (int s = 0; s < 2; s++)
            for (int k = 0; k < 3 && !d->h[s]; k++)
            {
                uint8_t* q = de_member(o, g[s][k]);
                if (q && obj_alive(q))
                    d->h[s] = q;
            }
        d->lock = fo_flag(o, "IsDoorLocked");
        d->broke = fo_flag(o, "IsDoorBroken");
        d->ang = dr_ang(o);
        dr_n++;
    }
}

static int dr_mine(uint8_t* me, DrDoor* d)
{
    int m = 0;
    for (int s = 0; s < 2; s++)
    {
        uint8_t* h = hi_hand(me, s);
        if (!h || !obj_alive(h) || hn_ptr(h, "GetGripActor", 0) != d->a)
            continue;
        uint8_t* c = hn_ptr(h, "GetGripComponent", 0);
        char cn[80] = "";
        if (c)
            cb_name(c, cn);
        m |= c && (c == d->h[1] || strstr(cn, "Star")) ? 2 : 1;
    }
    if (m || !g_is_flat)
        return m;
    static int hp;
    if (!hp)
        hp = cb_prop(d->a, "PlayerHand");
    uint8_t* h = hp > 0 ? *(uint8_t**)(d->a + hp) : NULL;
    if (!h || !obj_alive(h))
        return 0;
    int own = 0;
    for (int s = 0; s < 2; s++)
        own |= hi_hand(me, s) == h;
    if (!own)
        return 0;
    int k = cb_prop(d->a, "CurrentGrippedComponent");
    uint8_t* c = k ? *(uint8_t**)(d->a + k) : NULL;
    return c && c == d->h[1] ? 2 : 1;
}

static void dr_hand(DrDoor* d, int s, int on)
{
    uint8_t* c = d->h[s];
    if (!c || !obj_alive(c) || d->off[s] == !on)
        return;
    uint8_t p[16] = {0};
    if (!on)
    {
        uint8_t* f = de_method(c, "GetCollisionEnabled");
        if (f)
            o_PE(c, f, p);
        d->col[s] = p[0];
        memset(p, 0, 16);
    }
    else
        p[0] = (uint8_t)(d->broke == 1 ? 0 : d->col[s]);
    de_call(c, "SetCollisionEnabled", p);
    d->off[s] = !on;
}

static void dr_say(const char* my, DrDoor* d)
{
    char m[200];
    d->ang = dr_ang(d->a);
    snprintf(m, 200, "V|d|%s|%u|%d|%d|%d|%.1f", my, d->id, d->mine, d->lock == 0, d->broke == 1, d->ang);
    tk_post(m);
    d->sent = GetTickCount();
}

static void dr_open(DrDoor* d)
{
    uint8_t p[16] = {0};
    if (!de_call(d->a, "UnlockBypass", p))
    {
        memset(p, 0, 16);
        de_call(d->a, "SetDoorLocked", p);
    }
    d->lock = fo_flag(d->a, "IsDoorLocked");
    if (d->lock == 1)
    {
        memset(p, 0, 16);
        de_call(d->a, "SetDoorLocked", p);
        d->lock = 0;
    }
    d->chg = 1;
}

static void dr_hear(char** f, int n)
{
    uint8_t* me = gu_pawn();
    char my[40] = "";
    if (me)
        de_pawn_name(me, my);
    if (n < 8 || !my[0] || !strcmp(my, f[2]) || strlen(f[2]) > 39)
        return;
    if (g_hosting)
    {
        char m[240];
        snprintf(m, 240, "V|d|%s|%.12s|%.3s|%.3s|%.3s|%.10s", f[2], f[3], f[4], f[5], f[6], f[7]);
        tk_post(m);
    }
    uint32_t id = (uint32_t)strtoul(f[3], NULL, 10);
    DrDoor* d = NULL;
    for (int i = 0; i < dr_n && !d; i++)
        if (dr[i].id == id && obj_alive(dr[i].a))
            d = &dr[i];
    if (!d)
        return;
    DWORD now = GetTickCount();
    int m = atoi(f[4]) & 3;
    float a = (float)atof(f[7]);
    if (atoi(f[5]) && d->lock == 1 && !dr_kept(d->a))
    {
        dr_open(d);
    }
    if (atoi(f[6]) && d->broke != 1)
    {
        float* z = wa_loc(sg_pawn(f[2]) ? sg_pawn(f[2]) : d->a);
        uint8_t p[32] = {0};
        if (z)
            memcpy(p, z, 12);
        d->broke = 1;
        d->chg = 1;
        de_call(d->a, "BreakDoor", p);
        if (fo_flag(d->a, "IsDoorBroken") != 1)
        {
            lm_flag(d->a, "bIsBroken", 1);
            memset(p, 0, 32);
            if (z)
                memcpy(p, z, 12);
            de_call(d->a, "OnDoorBreak", p);
        };
    }
    for (int s = 0; s < 2; s++)
    {
        if (m >> s & 1)
        {
            snprintf(d->who[s], 40, "%s", f[2]);
            d->wt[s] = now;
            if (d->mine >> s & 1)
            {
                if (strcmp(f[2], my) < 0)
                {
                    uint8_t p[16] = {0};
                    de_call(d->a, "QuickReleasePlayersHand", p);
                    d->mine = 0;
                }
            }
        }
        else if (!strcmp(d->who[s], f[2]))
            d->wt[s] = 0;
    }
    if (m)
    {
        d->tail = 0;
        d->chg = 1;
    }
    if (!d->mine && fabsf(a) < 200)
    {
        d->want = a;
        d->at = now;
    }
}

static void dr_father(uint8_t* me, uint8_t* w, DWORD now)
{
    static uint8_t* at;
    static DWORD t, in;
    static int done;
    if (now - t < 2000)
        return;
    t = now;
    if (at != w)
    {
        at = w;
        in = 0;
        done = 0;
    }
    if (done || g_fc_w == w || !rm_ishere(RM_CARTER))
        return;
    if (!g_fc_npc || !obj_alive(g_fc_npc) || actor_world(g_fc_npc) != w || st_closed())
        return;
    float* c = wa_loc(g_fc_npc);
    uint8_t* l[8];
    int k = cb_players(me, l), by = 0;
    for (int i = 0; c && i < k; i++)
    {
        float* z = wa_loc(l[i]);
        if (z && hn_gap(z, c) < 300)
            by = 1;
    }
    if (rt.t && now - rt.t < 4000)
        by = 0;
    if (by)
        in += 2;
    if (in < 40)
        return;
    char n[90];
    for (int i = 0; i < dr_n; i++)
        if (obj_alive(dr[i].a) && strstr(cb_name(dr[i].a, n), "FatherCarter_Door"))
        {
            done = 1;
            if (fo_flag(dr[i].a, "IsDoorLocked") == 1)
            {
                dr_open(&dr[i]);
                plog("Father Carter never said a word, his door is open now");
            }
        }
}

static void dr_pass(uint8_t* me, DWORD now)
{
    static DWORD t;
    if (now - t < 700)
        return;
    t = now;
    uint8_t* l[8];
    int k = cb_players(me, l);
    for (int i = 0; i < k; i++)
    {
        if (l[i] == me)
            continue;
        float* z = wa_loc(l[i]);
        uint8_t* cap = *(uint8_t**)(l[i] + 0x138);
        if (!z || !cap || !obj_alive(cap))
            continue;
        for (int j = 0; j < dr_n; j++)
        {
            uint8_t* a = dr[j].a;
            float* c = obj_alive(a) ? wa_loc(a) : NULL;
            if (!c || fabsf(c[0] - z[0]) > 600 || fabsf(c[1] - z[1]) > 600 || fabsf(c[2] - z[2]) > 500)
                continue;
            int e = -1, had = 0;
            for (int q = 0; q < 4; q++)
            {
                if (dr[j].by[q] == l[i])
                    had = 1;
                else if (e < 0 && (!dr[j].by[q] || !obj_alive(dr[j].by[q])))
                    e = q;
            }
            if (had || e < 0)
                continue;
            dr[j].by[e] = l[i];
            uint8_t* m = de_member(a, "SM_Door");
            uint8_t p[32] = {0};
            *(uint8_t**)p = a;
            p[8] = 1;
            int r = de_call(cap, "IgnoreActorWhenMoving", p);
            memset(p, 0, 32);
            *(uint8_t**)p = l[i];
            p[8] = 1;
            if (m && obj_alive(m))
                r += de_call(m, "IgnoreActorWhenMoving", p) * 2;
        }
    }
}

static void dr_tick(void)
{
    static DWORD lt, t, rt;
    static int rr;
    DWORD now = GetTickCount();
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || (!g_hosting && !g_client))
        return;
    uint8_t* w = actor_world(me);
    if (w != dr_w || now - lt > 4000)
    {
        lt = now;
        dr_list(w);
    }
    if (g_hosting)
        dr_father(me, w, now);
    dr_pass(me, now);
    if (dr_drive)
        for (int i = 0; i < dr_n; i++)
        {
            DrDoor* d = &dr[i];
            if (d->mine || now < d->tail || now - d->at > (g_hosting ? 700u : 6500u) || !obj_alive(d->a) || d->broke == 1)
                continue;
            float c = dr_ang(d->a), e = d->want - c;
            if (fabsf(e) < .4f)
                continue;
            float q = e * .22f;
            if (fabsf(e) > 60)
                q = e;
            uint8_t p[16] = {0};
            float v = c + q;
            memcpy(p, &v, 4);
            de_call(d->a, "SetDoorLocalAngle", p);
        }
    if (now - t < 66)
        return;
    t = now;
    char my[40] = "";
    float* z = wa_loc(me);
    if (!z || !de_pawn_name(me, my) || !my[0])
        return;
    for (int i = 0; i < dr_n; i++)
    {
        DrDoor* d = &dr[i];
        if (!obj_alive(d->a))
            continue;
        for (int s = 0; s < 2; s++)
        {
            int held = d->wt[s] && now - d->wt[s] < 1500 && !(d->mine >> s & 1);
            if (held != d->off[s])
                dr_hand(d, s, !held);
        }
        float* c = wa_loc(d->a);
        if (!c || hn_gap(c, z) > 1200)
            continue;
        int m = dr_mine(me, d), lk = dr_kept(d->a) ? -1 : fo_flag(d->a, "IsDoorLocked"), bk = fo_flag(d->a, "IsDoorBroken"), say = 0;
        if (lk == 0 && d->lock == 1)
            say = d->chg = 1;
        if (bk == 1 && d->broke == 0)
            say = d->chg = 1;
        d->lock = lk;
        d->broke = bk;
        if (d->mine && !m)
            d->tail = now + 4000;
        if (now < d->tail && !m)
        {
            float v = dr_ang(d->a);
            if (fabsf(v - d->last) > .2f || now + 600 > d->tail)
                say = 1;
            d->last = v;
            d->chg = 1;
        }
        if (m != d->mine)
        {
            say = 1;
        }
        d->mine = m;
        if (m)
            say = 1;
        if (say)
            dr_say(my, d);
    }
    if (g_hosting && now - rt > 400 && dr_n)
    {
        rt = now;
        for (int k = 0; k < dr_n; k++)
        {
            rr = (rr + 1) % dr_n;
            if (dr[rr].chg && obj_alive(dr[rr].a) && now - dr[rr].sent > 5000)
            {
                dr_say(my, &dr[rr]);
                break;
            }
        }
    }
}
