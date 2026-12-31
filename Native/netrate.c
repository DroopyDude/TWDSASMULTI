// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int nr_off;
static uint8_t nr_k[CX_KINDS];
static int nr_kg;
static float nr_p[8][3];
static int nr_pn, nr_on;
static uint8_t* nr_w;
static int nr_near, nr_now;
static int nr_f, nr_m, nr_rb, nr_hb, nr_fast, nr_slow;

static void nr_begin(void)
{
    nr_w = NULL;
    if (nr_off || !g_hosting || g_solo || !cb_names)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    nr_w = actor_world(me);
    if (nr_kg != cx_gen)
    {
        nr_kg = cx_gen;
        memset(nr_k, 0, sizeof nr_k);
    }
    if (!nr_f)
    {
        nr_f = cb_prop(me, "NetUpdateFrequency");
        nr_m = cb_prop(me, "MinNetUpdateFrequency");
        nr_rb = ob_byte(me, "bReplicates");
        nr_hb = ob_byte(me, "bHidden");
        if (!nr_f || !nr_m)
        {
            nr_f = 0;
            nr_w = NULL;
            return;
        }
    }
    uint8_t* l[8];
    int n = cb_players(me, l);
    nr_pn = 0;
    for (int i = 0; i < n; i++)
        if (l[i] != me)
        {
            float* z = wa_loc(l[i]);
            if (z)
                memcpy(nr_p[nr_pn++], z, 12);
        }
    static uint8_t* was;
    if (was != nr_w)
    {
        was = nr_w;
        wchar_t c[60];
        wcscpy(c, L"net.UseAdaptiveNetUpdateFrequency 1");
        nr_on = run_cmd(nr_w, c);
    }
    nr_near = nr_now;
    nr_now = 0;
    nr_fast = nr_slow = 0;
}

static int nr_kind(uint8_t* o)
{
    char a[80];
    if (!cb_is(o, "Actor"))
        return 1;
    cb_name(*(uint8_t**)(o + 0x10), a);
    if (cb_is(o, "TWDPlayerCharacter") || !strncmp(a, "BP_MP", 5) || cb_is(o, "Controller") || cb_is(o, "Info") ||
        cb_is(o, "PlayerState") || cb_is(o, "CameraActor"))
        return 1;
    if (cb_is(o, "Character"))
        return 2;
    if (cb_is(o, "SDIHeldActor") || cb_is(o, "SDIInventoryActor"))
        return 3;
    return 4;
}

static void nr_see(uint8_t* o, int id)
{
    if (!nr_w || !id)
        return;
    if (!nr_k[id])
        nr_k[id] = (uint8_t)nr_kind(o);
    int k = nr_k[id];
    if (k == 1 || !ob_bool(o, nr_rb) || actor_world(o) != nr_w)
        return;
    float *f = (float*)(o + nr_f), *m = (float*)(o + nr_m);
    if (*f < 30.f)
        return;
    float want = 12.f;
    if (k == 2)
    {
        float* z = wa_loc(o);
        if (!z)
            return;
        int near2 = 0;
        for (int i = 0; i < nr_pn; i++)
        {
            float x = z[0] - nr_p[i][0], y = z[1] - nr_p[i][1], d = x * x + y * y;
            if (d < 2000.f * 2000.f)
                near2 = 2;
            else if (d < 4500.f * 4500.f && !near2)
                near2 = 1;
        }
        nr_now += near2 == 2;
        float top = near2 == 2 ? (nr_near > 24 ? 30.f : nr_near > 10 ? 45.f : 75.f) : 30.f;
        want = ob_bool(o, nr_hb) ? 5.f : near2 == 2 ? top : near2 ? 24.f : 12.f;
        if (*f != top)
            *f = top;
        if (want > *f)
            want = *f;
    }
    else if (k == 3 && cb_held_by(o))
        want = *f;
    else if (ob_bool(o, nr_hb))
        want = 6.f;
    if (*m != want)
        *m = want;
    if (want > 20)
        nr_fast++;
    else
        nr_slow++;
}
