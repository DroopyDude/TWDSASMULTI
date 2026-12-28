// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void kp_tick(void)
{
    static DWORD t, tell;
    static uint8_t* f;
    static uint8_t old[3];
    static int cut;
    DWORD now = GetTickCount();
    if (now - t < 2000 || !cb_names || (!g_hosting && !g_client))
        return;
    t = now;
    int on = kp_on();
    if (g_hosting && on && now - tell > 10000)
    {
        tell = now;
        tk_post("V|K|1");
    }
    if (f && !obj_alive(f))
    {
        f = NULL;
        cut = 0;
    }
    if (!f && on)
    {
        static DWORD ft;
        if (now - ft < 6000)
            return;
        ft = now;
        f = de_find("RemovePlayerInventory", "Map_FQ_Scenario_Prelude_C");
        if (!f)
            return;
    }
    if (!f || on == cut)
        return;
    uint8_t* sc = *(uint8_t**)(f + 0x60);
    int n = *(int32_t*)(f + 0x68);
    if (!sc || n < 6 || n > 4096)
        return;
    if (on)
    {
        memcpy(old, sc, 3);
        sc[0] = 0x04;
        sc[1] = 0x0B;
        sc[2] = 0x53;
        cut = 1;
    }
    else
    {
        memcpy(sc, old, 3);
        cut = 0;
    }
}
