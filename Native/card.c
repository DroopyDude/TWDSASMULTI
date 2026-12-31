// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef struct
{
    uint64_t budget, use, room, held;
} CdInfo;

#define cd_off 0

static int cd_read(void)
{
    static void* ad[4];
    static int n, tried;
    if (!tried)
    {
        tried = 1;
        HMODULE m = LoadLibraryA("dxgi.dll");
        HRESULT(WINAPI * mk)
        (const GUID*, void**) = m ? (HRESULT(WINAPI*)(const GUID*, void**))(void*)GetProcAddress(m, "CreateDXGIFactory1") : NULL;
        static const GUID gf = {0x770aae78, 0xf26f, 0x4dba, {0xa8, 0x29, 0x25, 0x3c, 0x83, 0xd1, 0xb3, 0x87}},
                          ga = {0x645967A4, 0x1392, 0x4310, {0xA7, 0x98, 0x80, 0x53, 0xCE, 0x3E, 0x93, 0xFD}};
        void*** f = NULL;
        if (mk && mk(&gf, (void**)&f) >= 0 && f)
            for (UINT i = 0; i < 4; i++)
            {
                void*** a = NULL;
                if (((HRESULT(WINAPI*)(void*, UINT, void**))(*f)[12])(f, i, (void**)&a) < 0 || !a)
                    break;
                void* b = NULL;
                if (((HRESULT(WINAPI*)(void*, const GUID*, void**))(*a)[0])(a, &ga, &b) >= 0 && b)
                    ad[n++] = b;
            }
    }
    cd_use = cd_max = 0;
    for (int i = 0; i < n; i++)
    {
        CdInfo q;
        memset(&q, 0, sizeof q);
        void*** a = (void***)ad[i];
        if (((HRESULT(WINAPI*)(void*, UINT, int, CdInfo*))(*a)[14])(a, 0, 0, &q) < 0)
            continue;
        if (q.use / 1073741824. > cd_use)
        {
            cd_use = q.use / 1073741824.;
            cd_max = q.budget / 1073741824.;
        }
    }
    return cd_max > 0;
}

static int cd_pool(void)
{
    uint8_t* k = de_object("Default__KismetSystemLibrary");
    uint8_t* f = k ? de_method(k, "GetConsoleVariableIntValue") : NULL;
    if (!f)
        return 0;
    uint8_t p[128] = {0};
    FStr s = {L"r.Streaming.PoolSize", 21, 21};
    memcpy(p + ob_at(f, "VariableName"), &s, sizeof s);
    o_PE(k, f, p);
    return *(int32_t*)(p + *(uint16_t*)(f + 0xB8));
}

static void cd_tick(uint8_t* w)
{
    static DWORD t;
    static int full, was, now;
    static uint8_t* lw;
    DWORD n = GetTickCount();
    if (n - t < 5000)
        return;
    t = n;
    if (was && w && !g_hosting && !g_client && !g_solo)
    {
        wchar_t b[60];
        _snwprintf(b, 60, L"r.Streaming.PoolSize %d", was);
        run_cmd(w, b);
        was = now = full = 0;
    }
    if (cd_off || !w || (!g_hosting && !g_client) || !cd_read())
        return;
    wchar_t c[60];
    if (w != lw)
    {
        lw = w;
        full = 0;
        if (was && cd_use < cd_max * .7)
        {
            _snwprintf(c, 60, L"r.Streaming.PoolSize %d", was);
            run_cmd(w, c);
            was = now = 0;
        }
        return;
    }
    if (cd_use < cd_max * .97)
    {
        full = 0;
        return;
    }
    if (++full < 3)
        return;
    full = 0;
    if (!was)
    {
        was = now = cd_pool();
        if (was < 1)
        {
            was = 0;
            return;
        }
    }
    if (now <= 600)
        return;
    int less = (int)((cd_use - cd_max * .9) * 1024);
    if (less < 300)
        less = 300;
    now = now - less < 600 ? 600 : now - less;
    _snwprintf(c, 60, L"r.Streaming.PoolSize %d", now);
    run_cmd(w, c);
    plog("The memory of the graphics card is full, %.1f of %.1f GB, textures use less of it now", cd_use, cd_max);
}
