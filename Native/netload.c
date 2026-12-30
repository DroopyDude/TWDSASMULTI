// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int nl_bit(uint8_t* o, const char* n, int v)
{
    char a[80];
    for (uint8_t* c = *(uint8_t**)(o + 0x10); !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!strcmp(cb_name(p + 0x10, a), n))
            {
                uint8_t* b = o + *(int32_t*)(p + 0x4C) + p[0x79];
                int was = (*b & p[0x7A]) != 0;
                if (v)
                    *b |= p[0x7A];
                else
                    *b &= (uint8_t)~p[0x7A];
                return was;
            }
    return -1;
}

static void nl_keep(uint8_t* o)
{
    int i = *(int32_t*)(o + 0xC);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    uint8_t* q = i >= 0 ? ch[i >> 16] : NULL;
    uint8_t* it = q ? q + (size_t)(i & 0xFFFF) * 0x18 : NULL;
    if (it && *(uint8_t**)it == o)
        InterlockedOr((volatile LONG*)(it + 8), 1 << 30);
}

static void nl_tick(void)
{
    static const char* const p[] = {
        "/Game/Blueprints/LevelFeatures/TWDHub/GearStation/BP_CH2ProgressStation_01.BP_CH2ProgressStation_01_C"};

    enum
    {
        N = sizeof p / sizeof *p
    };

    static int done[N], tries[N];
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1500 || !cb_names || !gu_pc())
        return;
    t = now;
    for (int i = 0; i < N; i++)
    {
        if (done[i] || tries[i] > 30)
            continue;
        tries[i]++;
        uint8_t* c = de_load_asset(p[i]);
        if (!c)
            continue;
        char d[120];
        snprintf(d, 120, "Default__%s", strrchr(p[i], '.') + 1);
        uint8_t* o = de_object(d);
        if (!o)
            continue;
        nl_keep(c);
        int w = nl_bit(o, "bNetLoadOnClient", 1);
        done[i] = 1;
    }
}
