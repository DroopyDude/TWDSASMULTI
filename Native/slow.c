// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define SLW_N 4096

static struct
{
    uint64_t f;
    int n, seen;
} slw_t[SLW_N];

static volatile LONG slw_on;
static int slw_s, slw_busy;

static void slw_add(uint64_t f, int id)
{
    uint32_t h = (uint32_t)((f * 0x9E3779B97F4A7C15ull) >> 52);
    for (int i = 0; i < 64; i++, h = (h + 1) & (SLW_N - 1))
    {
        if (!slw_t[h].f)
            slw_t[h].f = f;
        if (slw_t[h].f != f)
            continue;
        if (slw_t[h].seen != id)
        {
            slw_t[h].seen = id;
            slw_t[h].n++;
        }
        return;
    }
}

static void slw_say(void)
{
    char b[800];
    int k = 0;
    b[0] = 0;
    for (int r = 0; r < 18; r++)
    {
        int m = -1;
        for (int i = 0; i < SLW_N; i++)
            if (slw_t[i].f && slw_t[i].n * 100 < slw_s * 93 && (m < 0 || slw_t[i].n > slw_t[m].n))
                m = i;
        if (m < 0 || slw_t[m].n * 100 < slw_s * 5)
            break;
        char w[130];
        pl_where(slw_t[m].f, w);
        char* e = strrchr(w, '+');
        int own = pl_mine(slw_t[m].f), exe = slw_t[m].f - (uint64_t)(uintptr_t)g_base < 0x8000000;
        k += snprintf(b + k, sizeof b - k, "%s%s%s %d%%", k ? ", " : "", own ? "mod" : "", own || exe ? e ? e : w : w,
                      slw_t[m].n * 100 / slw_s);
        slw_t[m].f = 0;
        if (k > 660)
            break;
    }
    plog("The game runs slowly here. It was working %d%% of the time and waiting the rest", slw_busy);
    plog("Where the time went: %s", b);
}

static DWORD WINAPI slw_loop(void* x)
{
    (void)x;
    HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, g_main_tid);
    static uint64_t s[1536];
    static __attribute__((aligned(16))) CONTEXT c;
    uint64_t lo = (uint64_t)(uintptr_t)g_base + 0x1000, hi = lo + 0x51E8000;
    if (!h)
    {
        plog("The game runs slowly here, but it could not be measured");
        InterlockedExchange(&slw_on, 0);
        return 0;
    }
    memset(slw_t, 0, sizeof slw_t);
    slw_s = 0;
    FILETIME a, z, k0, u0, k1, u1;
    GetThreadTimes(h, &a, &z, &k0, &u0);
    DWORD t0 = GetTickCount();
    uint64_t top = 0;
    for (int i = 1; i <= 400; i++)
    {
        Sleep(10);
        SIZE_T n = 0;
        if (SuspendThread(h) == (DWORD)-1)
            break;
        memset(&c, 0, sizeof c);
        c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
        int ok = GetThreadContext(h, &c) != 0;
        if (ok)
        {
            if (!top)
            {
                MEMORY_BASIC_INFORMATION mb;
                if (VirtualQuery((void*)(uintptr_t)c.Rsp, &mb, sizeof mb))
                    top = (uint64_t)(uintptr_t)mb.BaseAddress + mb.RegionSize;
            }
            SIZE_T want = top > c.Rsp && top - c.Rsp < sizeof s ? (SIZE_T)(top - c.Rsp) & ~7ull : sizeof s;
            ok = ReadProcessMemory(GetCurrentProcess(), (void*)(uintptr_t)c.Rsp, s, want, &n) != 0;
        }
        ResumeThread(h);
        if (!ok)
            continue;
        slw_s++;
        DWORD64 ib;
        RUNTIME_FUNCTION* f = RtlLookupFunctionEntry(c.Rip, &ib, NULL);
        if (f)
            slw_add(ib + f->BeginAddress, i);
        for (int j = 0; j < (int)(n / 8); j++)
        {
            uint64_t v = s[j];
            int own = pl_mine(v);
            if (!own && (v < lo + 8 || v >= hi))
                continue;
            uint8_t* p = (uint8_t*)(uintptr_t)v;
            if (own && v < pl_m0 + 0x1008)
                continue;
            if (own && IsBadReadPtr(p - 8, 8))
                continue;
            if (p[-5] != 0xE8 && !(p[-2] == 0xFF && (p[-1] & 0x38) == 0x10) && !(p[-3] == 0xFF && (p[-2] & 0x38) == 0x10) &&
                !(p[-6] == 0xFF && (p[-5] & 0x38) == 0x10))
                continue;
            f = RtlLookupFunctionEntry(v, &ib, NULL);
            if (f)
                slw_add(ib + f->BeginAddress, i);
        }
    }
    GetThreadTimes(h, &a, &z, &k1, &u1);
    CloseHandle(h);
    double ms = GetTickCount() - t0;
    uint64_t w = (((uint64_t)k1.dwHighDateTime << 32 | k1.dwLowDateTime) - ((uint64_t)k0.dwHighDateTime << 32 | k0.dwLowDateTime)) +
                 (((uint64_t)u1.dwHighDateTime << 32 | u1.dwLowDateTime) - ((uint64_t)u0.dwHighDateTime << 32 | u0.dwLowDateTime));
    slw_busy = ms > 0 ? (int)(w / 10000. / ms * 100 + .5) : 0;
    if (slw_busy > 100)
        slw_busy = 100;
    if (slw_s > 50)
        slw_say();
    else
        plog("The game runs slowly here, but it could not be measured (%d)", slw_s);
    InterlockedExchange(&slw_on, 0);
    return 0;
}

static void slw_look(double fps, int players)
{
    static DWORD t;
    static int n, low;
    DWORD now = GetTickCount();
    if (fps >= 20)
    {
        low = 0;
        return;
    }
    if (++low < 2 || players < 1 || n >= 4 || (n && now - t < 180000) || InterlockedExchange(&slw_on, 1))
        return;
    t = now;
    n++;
    HANDLE h = CreateThread(NULL, 0, slw_loop, NULL, 0, NULL);
    if (h)
        CloseHandle(h);
    else
        InterlockedExchange(&slw_on, 0);
}
