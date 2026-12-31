// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define EZ_N 160

typedef struct
{
    uint8_t *o, *sh[20];
    int ns;
    float d;
} EzOne;

static EzOne ez[EZ_N];
static int ez_off, ez_cast;

static int ez_kids(uint8_t* c, uint8_t** l, int n, int d)
{
    static int at;
    if (!at)
        at = cb_prop(c, "AttachChildren");
    if (!at || d > 3)
        return n;
    uint8_t** k = *(uint8_t***)(c + at);
    int m = *(int32_t*)(c + at + 8);
    if (!k || m <= 0 || m > 200)
        return n;
    for (int i = 0; i < m && n < 20; i++)
    {
        uint8_t* q = k[i];
        if (!q || !obj_alive(q))
            continue;
        if (cb_is(q, "MeshComponent") && wa_bit(q, "CastShadow") == 1)
            l[n++] = q;
        n = ez_kids(q, l, n, d + 1);
    }
    return n;
}

static void ez_shade(EzOne* e, int on)
{
    uint8_t p[16] = {0};
    if (!on)
    {
        if (e->ns)
            return;
        uint8_t* m = de_member(e->o, "Mesh");
        if (!m || !obj_alive(m))
            return;
        int n = 0;
        if (wa_bit(m, "CastShadow") == 1)
            e->sh[n++] = m;
        n = ez_kids(m, e->sh, n, 0);
        for (int i = 0; i < n; i++)
            de_call(e->sh[i], "SetCastShadow", p);
        e->ns = n;
        ez_cast += n > 0;
        return;
    }
    if (!e->ns)
        return;
    for (int i = 0; i < e->ns; i++)
        if (obj_alive(e->sh[i]))
        {
            memset(p, 0, 16);
            p[0] = 1;
            de_call(e->sh[i], "SetCastShadow", p);
        }
    e->ns = 0;
    ez_cast--;
}

static void ez_tick(void)
{
    static DWORD t;
    static uint8_t* lw;
    static int crowd;
    DWORD now = GetTickCount();
    if (!cb_names || now - t < 400)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    if (w != lw)
    {
        lw = w;
        memset(ez, 0, sizeof ez);
        ez_cast = crowd = 0;
    }
    float* c = wa_loc(me);
    if (!c)
        return;
    static uint8_t* l[EZ_N];
    static float d[EZ_N];
    int n = 0;
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < g_skn[s ? SK_NPC : SK_WALKER] && n < EZ_N; i++)
        {
            uint8_t* o = g_sk[s ? SK_NPC : SK_WALKER][i];
            if (!obj_alive(o) || actor_world(o) != w || !cb_is(o, "TWDCharacter") || cb_is(o, "TWDPlayerCharacter") ||
                wa_bit(o, "bHidden") == 1)
                continue;
            float* z = wa_loc(o);
            float g = z ? hn_gap(z, c) : 1e9f;
            if (g > 4500)
                continue;
            l[n] = o;
            d[n++] = g;
        }
    crowd = !ez_off && n > (crowd ? 9 : 12);
    float cut = 1e9f;
    if (crowd)
    {
        float b[6];
        int m = 0;
        for (int i = 0; i < n; i++)
        {
            int j = m < 6 ? m++ : d[i] < b[5] ? 5 : -1;
            if (j < 0)
                continue;
            for (; j > 0 && b[j - 1] > d[i]; j--)
                b[j] = b[j - 1];
            b[j] = d[i];
        }
        cut = b[m - 1];
    }
    for (int i = 0; i < EZ_N; i++)
    {
        EzOne* e = &ez[i];
        if (!e->o)
            continue;
        if (!obj_alive(e->o))
        {
            ez_cast -= e->ns > 0;
            e->o = NULL;
            e->ns = 0;
            continue;
        }
        int k = -1;
        for (int j = 0; j < n && k < 0; j++)
            if (l[j] == e->o)
                k = j;
        if (!crowd || (k >= 0 && d[k] <= cut))
        {
            ez_shade(e, 1);
            e->o = NULL;
        }
    }
    if (crowd)
        for (int i = 0; i < n; i++)
        {
            if (d[i] <= cut * 1.15f + 60)
                continue;
            int e = -1, f = -1;
            for (int j = 0; j < EZ_N; j++)
            {
                if (ez[j].o == l[i])
                {
                    e = j;
                    break;
                }
                if (f < 0 && !ez[j].o)
                    f = j;
            }
            if (e >= 0 || f < 0)
                continue;
            memset(&ez[f], 0, sizeof ez[f]);
            ez[f].o = l[i];
            ez_shade(&ez[f], 0);
        }
}
