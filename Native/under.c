// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void uw_tick(void)
{
    static DWORD t;
    static uint8_t* world;

    static struct
    {
        uint8_t* p;
        float at[3], was[3];
        int ok;
        DWORD put;
    } u[8];

    DWORD now = GetTickCount();
    if (now - t < 300)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_client)
        return;
    uint8_t* w = actor_world(me);
    if (w != world)
    {
        world = w;
        memset(u, 0, sizeof u);
    }
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    for (int i = 0; i < k; i++)
    {
        float* z = wa_loc(l[i]);
        if (!z)
            continue;
        int s = -1, e = -1;
        for (int j = 0; j < 8; j++)
        {
            if (u[j].p == l[i])
                s = j;
            else if (!u[j].p || !obj_alive(u[j].p))
                e = j;
        }
        if (s < 0)
        {
            if (e < 0)
                continue;
            int from = u[0].ok ? 0 : -1;
            float keep[3] = {0};
            for (int j = 0; j < 8 && from < 0; j++)
                if (u[j].ok)
                    from = j;
            if (from >= 0)
                memcpy(keep, u[from].at, 12);
            memset(&u[e], 0, sizeof u[0]);
            s = e;
            u[s].p = l[i];
            if (from >= 0)
            {
                memcpy(u[s].at, keep, 12);
                u[s].ok = 1;
            }
            memcpy(u[s].was, z, 12);
        }
        float d = z[2] - u[s].was[2];
        if (z[2] > -4000 && fabsf(d) < 25 && !(fabsf(z[0]) < 1 && fabsf(z[1]) < 1))
        {
            memcpy(u[s].at, z, 12);
            u[s].ok = 1;
        }
        memcpy(u[s].was, z, 12);
        if (z[2] > -6000 || now - u[s].put < 1500)
            continue;
        u[s].put = now;
        float at[3];
        int have = u[s].ok;
        memcpy(at, u[s].at, 12);
        if (!have)
        {
            uint8_t* ps = de_alive_of("PlayerStart");
            float* q = ps && actor_world(ps) == w ? wa_loc(ps) : NULL;
            if (q)
            {
                memcpy(at, q, 12);
                have = 1;
            }
        }
        if (!have)
            continue;
        int r = 0;
        for (int a = 0; a < 9 && !r; a++)
            r = wa_put(l[i], at[0] + (a ? cosf(a * .785f) * 90 : 0), at[1] + (a ? sinf(a * .785f) * 90 : 0), at[2]);
        uint8_t* mv = de_member(l[i], "CharacterMovement");
        int ve = mv ? cb_prop(mv, "Velocity") : 0;
        if (ve)
            memset(mv + ve, 0, 12);
    }
}
