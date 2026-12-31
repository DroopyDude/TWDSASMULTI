// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define CX_SLOTS 2200000
#define CX_KINDS 40000
#define CX_LISTS 1024
#define CX_HASH 131072

typedef struct
{
    char name[120];
    int mode, gen;
    uint8_t m[CX_KINDS];
    int *ix, nx, cap, made;
    uint32_t seq;
} CxF;

static uint16_t cx_id[CX_SLOTS];
static uint8_t* cx_cls[CX_KINDS];
static uint64_t cx_nm[CX_KINDS];
static uint16_t cx_hash[CX_HASH];
static int cx_n = 1, cx_gen = 1;
static CxF* cx_l[CX_LISTS];
static int cx_ln;
#define CX_LOG 65536
static int cx_log[CX_LOG], cx_top;
static uint32_t cx_seq;

static int cx_kind(uint8_t* c)
{
    unsigned h = (unsigned)(((uintptr_t)c >> 4) * 2654435761u >> 15) & (CX_HASH - 1);
    uint64_t nm = *(uint64_t*)(c + 0x18);
    for (int k = 0; k < 64; k++, h = (h + 1) & (CX_HASH - 1))
    {
        int id = cx_hash[h];
        if (!id)
        {
            if (cx_n >= CX_KINDS)
            {
                memset(cx_id, 0, sizeof cx_id);
                memset(cx_hash, 0, sizeof cx_hash);
                cx_n = 1;
                cx_gen++;
                cx_top = 0;
                return 0;
            }
            id = cx_n++;
            cx_hash[h] = (uint16_t)id;
            cx_cls[id] = c;
            cx_nm[id] = nm;
            return id;
        }
        if (cx_cls[id] == c && cx_nm[id] == nm)
            return id;
    }
    return 0;
}

static CxF* cx_f(const char* name, int mode)
{
    for (int i = 0; i < cx_ln; i++)
        if (cx_l[i]->mode == mode && !strcmp(cx_l[i]->name, name))
            return cx_l[i];
    if (cx_ln >= CX_LISTS || strlen(name) >= 120)
        return NULL;
    CxF* f = (CxF*)calloc(1, sizeof *f);
    if (!f)
        return NULL;
    strcpy(f->name, name);
    f->mode = mode;
    f->gen = cx_gen;
    cx_l[cx_ln++] = f;
    return f;
}

static int cx_fits(CxF* f, uint8_t* o)
{
    char one[120], a[80];
    const char* s = f->name;
    uint8_t* c = *(uint8_t**)(o + 0x10);
    while (*s)
    {
        size_t n = strcspn(s, "|");
        memcpy(one, s, n);
        one[n] = 0;
        s += n;
        if (*s)
            s++;
        if (f->mode == 0 ? !_stricmp(cb_name(c, a), one) : f->mode == 1 ? cb_is(o, one) : strstr(cb_name(c, a), one) != NULL)
            return 1;
    }
    return 0;
}

static void cx_set(int i, int id)
{
    if (cx_id[i] == id)
        return;
    cx_id[i] = (uint16_t)id;
    if (id)
        cx_log[cx_seq++ & (CX_LOG - 1)] = i;
}

static uint8_t* cx_obj(uint8_t** ch, int i)
{
    uint8_t* k = ch[i >> 16];
    return k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
}

static int cx_low(CxF* f, int i)
{
    int a = 0, b = f->nx;
    while (a < b)
    {
        int m = (a + b) >> 1;
        if (f->ix[m] < i)
            a = m + 1;
        else
            b = m;
    }
    return a;
}

static int cx_want(CxF* f, uint8_t** ch, int i)
{
    int id = cx_id[i];
    if (!id || f->m[id] == 2)
        return 0;
    if (f->m[id] == 1)
        return 1;
    uint8_t* o = cx_obj(ch, i);
    uint8_t* c = o ? *(uint8_t**)(o + 0x10) : NULL;
    if (!c || cx_cls[id] != c)
        return 1;
    f->m[id] = cx_fits(f, o) ? 1 : 2;
    return f->m[id] == 1;
}

static int cx_room(CxF* f, int n)
{
    if (n <= f->cap)
        return 1;
    int c = f->cap ? f->cap : 64;
    while (c < n)
        c *= 2;
    int* q = (int*)realloc(f->ix, (size_t)c * sizeof *q);
    if (!q)
        return 0;
    f->ix = q;
    f->cap = c;
    return 1;
}

static int cx_cmp(const void* a, const void* b)
{
    return *(const int*)a - *(const int*)b;
}

static void cx_sync(CxF* f, uint8_t** ch, int n)
{
    static int add[CX_LOG];
    if (cx_top > n)
        cx_top = n;
    for (; cx_top < n && cx_top < CX_SLOTS; cx_top++)
    {
        uint8_t* o = cx_obj(ch, cx_top);
        uint8_t* c = o ? *(uint8_t**)(o + 0x10) : NULL;
        if (c)
            cx_set(cx_top, cx_kind(c));
    }
    if (f->gen != cx_gen)
    {
        memset(f->m, 0, sizeof f->m);
        f->gen = cx_gen;
        f->made = 0;
    }
    if (f->made && f->seq == cx_seq)
        return;
    if (!f->made || cx_seq - f->seq > CX_LOG / 2)
    {
        f->nx = 0;
        f->made = 1;
        f->seq = cx_seq;
        for (int i = 0; i < cx_top; i++)
            if (cx_want(f, ch, i))
            {
                if (!cx_room(f, f->nx + 1))
                {
                    f->made = 0;
                    return;
                }
                f->ix[f->nx++] = i;
            }
        return;
    }
    int m = 0;
    for (; f->seq != cx_seq; f->seq++)
    {
        int i = cx_log[f->seq & (CX_LOG - 1)];
        if (!cx_want(f, ch, i))
            continue;
        int at = cx_low(f, i);
        if (at == f->nx || f->ix[at] != i)
            add[m++] = i;
    }
    if (!m)
        return;
    if (m > 1)
    {
        qsort(add, (size_t)m, sizeof *add, cx_cmp);
        int k = 1;
        for (int i = 1; i < m; i++)
            if (add[i] != add[k - 1])
                add[k++] = add[i];
        m = k;
    }
    if (!cx_room(f, f->nx + m))
    {
        f->made = 0;
        return;
    }
    int a = f->nx - 1, b = m - 1, w = f->nx + m - 1;
    while (b >= 0)
        f->ix[w--] = a >= 0 && f->ix[a] > add[b] ? f->ix[a--] : add[b--];
    f->nx += m;
}

static int cx_at(CxF* f, int i)
{
    int n = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    if (!f || !ch || !cb_names)
        return i;
    if (g_main_tid && GetCurrentThreadId() != g_main_tid)
    {
        for (; i < n; i++)
        {
            uint8_t* o = cx_obj(ch, i);
            if (o && *(uint8_t**)(o + 0x10) && cx_fits(f, o))
                return i;
        }
        return n;
    }
    cx_sync(f, ch, n);
    for (int k = cx_low(f, i); k < f->nx; k++)
    {
        int j = f->ix[k];
        if (j >= n)
            break;
        uint8_t* o = cx_obj(ch, j);
        uint8_t* c = o ? *(uint8_t**)(o + 0x10) : NULL;
        if (!c)
            continue;
        int id = cx_id[j];
        if (cx_cls[id] != c)
        {
            id = cx_kind(c);
            cx_set(j, id);
            if (!id)
                continue;
        }
        if (cx_want(f, ch, j))
            return j;
        memmove(f->ix + k, f->ix + k + 1, (size_t)(f->nx - k - 1) * sizeof *f->ix);
        f->nx--;
        k--;
    }
    return n;
}

#define CX(name, mode)                                                                                                                     \
    ({                                                                                                                                     \
        static CxF* f_;                                                                                                                    \
        if (!f_)                                                                                                                           \
            f_ = cx_f(name, mode);                                                                                                         \
        f_;                                                                                                                                \
    })

static void cx_fresh(void)
{
    int n = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    if (!ch || !cb_names)
        return;
    for (int i = 0; i < n && i < CX_SLOTS; i++)
    {
        uint8_t* k = ch[i >> 16];
        uint8_t* o = k ? *(uint8_t**)(k + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        uint8_t* c = o ? *(uint8_t**)(o + 0x10) : NULL;
        cx_set(i, c ? cx_kind(c) : 0);
    }
}

static uint8_t* gx_next(int* i, CxF* f);
static uint8_t* cr_prop(uint8_t* o, const char* n);

static void cx_new(void)
{
    static uint32_t was[CX_SLOTS];
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 100)
        return;
    t = now;
    int n = *(int32_t*)(g_base + 0x69D50A4);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    if (!ch)
        return;
    if (n > CX_SLOTS)
        n = CX_SLOTS;
    for (int b = 0; b < n; b += 65536)
    {
        uint8_t* k = ch[b >> 16];
        if (!k)
            continue;
        int e = n - b < 65536 ? n - b : 65536;
        for (int j = 0; j < e; j++)
        {
            uint8_t* o = *(uint8_t**)(k + (size_t)j * 0x18);
            uint32_t p = (uint32_t)((uintptr_t)o >> 4);
            if (p == was[b + j])
                continue;
            was[b + j] = p;
            uint8_t* c = o ? *(uint8_t**)(o + 0x10) : NULL;
            cx_set(b + j, c ? cx_kind(c) : 0);
        }
    }
}

static int sk_ones(const char* cls, uint8_t** out, int cap);

static int bp_quick(uint8_t* world, const wchar_t* cls, const wchar_t* var, const wchar_t* val)
{
    static struct
    {
        char c[60], v[60];
        uint8_t* w;
    } key[48];

    static int nk, ok = -1;
    static const uint8_t want[14] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24};
    if (ok < 0)
    {
        ok = !memcmp(g_base + 0x109E8E0, want, 14);
    }
    if (ok != 1 || !cb_names || !world || GetCurrentThreadId() != g_main_tid)
        return 0;
    char c[60], v[60];
    snprintf(c, 60, "%ls", cls);
    snprintf(v, 60, "%ls", var);
    int k = 0;
    while (k < nk && (strcmp(key[k].c, c) || strcmp(key[k].v, v)))
        k++;
    if (k == nk)
    {
        if (nk == 48)
            return 0;
        nk++;
        strcpy(key[k].c, c);
        strcpy(key[k].v, v);
    }
    if (key[k].w != world)
    {
        key[k].w = world;
        return 0;
    }
    while (*val == L' ')
        val++;
    void* out = *(void**)(g_base + 0x6C62AE0);
    {
        uint8_t* l[8];
        int m = strncmp(c, "BP_MPPreview", 12) ? sk_ones(c, l, 8) : 0, d = 0;
        for (int i = 0; i < m; i++)
        {
            uint8_t* p = cr_prop(l[i], v);
            if (!p)
                break;
            ((const wchar_t* (*)(uint8_t*, const wchar_t*, uint8_t*, int, uint8_t*, void*))(g_base + 0x109E8E0))(
                p, val, l[i] + *(int32_t*)(p + 0x4C), 0, l[i], out);
            d++;
        }
        if (d)
            return 1;
    }
    CxF* f = cx_f(c, 1);
    if (!f)
        return 0;
    cx_new();
    uint8_t *o, *p = NULL;
    int i = 0, n = 0;
    while ((o = gx_next(&i, f)))
    {
        if (!p)
            p = cr_prop(o, v);
        if (!p)
            return 0;
        ((const wchar_t* (*)(uint8_t*, const wchar_t*, uint8_t*, int, uint8_t*, void*))(g_base + 0x109E8E0))(
            p, val, o + *(int32_t*)(p + 0x4C), 0, o, out);
        n++;
    }
    return 1;
}
