// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#include "wall_data.h"
static int wd_done;
static uint8_t* wd_act;
static uint8_t* wd_w;

static int wd_ptr(uint8_t* p)
{
    return (uintptr_t)p > 0x10000 && (uintptr_t)p < 0x7FFFFFFFFFFF && !((uintptr_t)p & 7);
}

static int wd_at(uint8_t* p, int n)
{
    return wd_ptr(p) && !IsBadReadPtr(p, n);
}

static int wd_exe(uint8_t* v)
{
    static uint8_t* e;
    if (!e)
    {
        MODULEINFO m = {0};
        if (GetModuleInformation(GetCurrentProcess(), (HMODULE)g_base, &m, sizeof m))
            e = g_base + m.SizeOfImage;
    }
    return v >= g_base && v < e;
}

static ID3D11Buffer* wd_buf2(uint8_t* i, UINT want, UINT bind)
{
    static uint8_t *lo, *hi;
    if (!lo)
    {
        HMODULE h = GetModuleHandleW(L"d3d11.dll");
        MODULEINFO m = {0};
        if (!h || !GetModuleInformation(GetCurrentProcess(), h, &m, sizeof m))
            return NULL;
        lo = (uint8_t*)h;
        hi = lo + m.SizeOfImage;
    }
    if (!wd_at(i, 0x58) || !wd_exe(*(uint8_t**)i))
        return NULL;
    for (int j = 8; j < 0x58; j += 8)
    {
        uint8_t* p = *(uint8_t**)(i + j);
        if (!wd_at(p, 8))
            continue;
        uint8_t* vt = *(uint8_t**)p;
        if (vt < lo || vt >= hi)
            continue;
        ID3D11Buffer* bf = NULL;
        IUnknown* u = (IUnknown*)p;
        static const GUID ib = {0x48570b85, 0xd1ee, 0x4fcd, {0xa2, 0x50, 0xeb, 0x35, 0x07, 0x22, 0xb0, 0x37}};
        if (u->lpVtbl->QueryInterface(u, &ib, (void**)&bf) || !bf)
            continue;
        D3D11_BUFFER_DESC c;
        bf->lpVtbl->GetDesc(bf, &c);
        if (c.ByteWidth == want && (c.BindFlags & bind) && c.Usage == D3D11_USAGE_DEFAULT)
            return bf;
        bf->lpVtbl->Release(bf);
    }
    return NULL;
}

static ID3D11Buffer* wd_buf(uint8_t* i, UINT want)
{
    return wd_buf2(i, want, D3D11_BIND_VERTEX_BUFFER);
}

static int wd_find(uint8_t* mesh, ID3D11Buffer** b)
{
    for (int o = 0x40; o < 0x240; o += 8)
    {
        uint8_t* r = *(uint8_t**)(mesh + o);
        if (!wd_at(r, 0x40))
            continue;
        uint8_t** d = *(uint8_t***)r;
        int n = *(int32_t*)(r + 8), mx = *(int32_t*)(r + 12);
        if (n < 1 || n > 8 || mx < n || mx > 16 || !wd_at((uint8_t*)d, 8 * n))
            continue;
        uint8_t* l = d[0];
        if (!wd_at(l, 0x200))
            continue;
        for (int k = 0x30; k + 8 <= 0x200; k += 8)
        {
            if (*(uint32_t*)(l + k) != 12 || *(uint32_t*)(l + k + 4) != WD_BYTES / 12)
                continue;
            uint8_t* v = l + k - 0x30;
            if (!wd_exe(*(uint8_t**)v))
                continue;
            b[0] = wd_buf(*(uint8_t**)(v + 0x10), WD_BYTES);
            if (!b[0])
                continue;
            int c = 0, at[2] = {0};
            for (int j = 0x10; j < k - 0x30 && c < 2; j += 8)
            {
                ID3D11Buffer* x = wd_buf(*(uint8_t**)(l + j), WD_UV);
                if (x)
                {
                    at[c] = j;
                    b[1 + c++] = x;
                }
            }
            int q = 0, len = 0x400;
            while (len > 0x200 && IsBadReadPtr(l, len))
                len -= 0x80;
            for (int j = 0x10; j < len && q < 4; j += 8)
            {
                ID3D11Buffer* x = wd_buf2(*(uint8_t**)(l + j), WD_IB, D3D11_BIND_INDEX_BUFFER);
                if (x)
                    b[3 + q++] = x;
            }
            return 1 + c;
        }
    };
    return 0;
}

static int wd_peek(ID3D11Device* dv, ID3D11DeviceContext* cx, ID3D11Buffer* b, UINT at, uint32_t* out)
{
    D3D11_BUFFER_DESC d = {8, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0};
    ID3D11Buffer* s = NULL;
    if (dv->lpVtbl->CreateBuffer(dv, &d, NULL, &s) || !s)
        return 0;
    D3D11_BOX x = {at, 0, 0, at + 8, 1, 1};
    cx->lpVtbl->CopySubresourceRegion(cx, (ID3D11Resource*)s, 0, 0, 0, 0, (ID3D11Resource*)b, 0, &x);
    D3D11_MAPPED_SUBRESOURCE m;
    int ok = 0;
    if (!cx->lpVtbl->Map(cx, (ID3D11Resource*)s, 0, D3D11_MAP_READ, 0, &m))
    {
        memcpy(out, m.pData, 8);
        cx->lpVtbl->Unmap(cx, (ID3D11Resource*)s, 0);
        ok = 1;
    }
    s->lpVtbl->Release(s);
    return ok;
}

static int wd_patch(uint8_t* mesh, int go)
{
    ID3D11Buffer* b[8] = {0};
    int n = wd_find(mesh, b), ok = 0;
    ID3D11Device* dv = NULL;
    ID3D11DeviceContext* cx = NULL;
    if (n == 3)
        b[0]->lpVtbl->GetDevice(b[0], &dv);
    if (dv)
        dv->lpVtbl->GetImmediateContext(dv, &cx);
    if (cx)
    {
        static const GUID mt = {0x9B7E4E00, 0x342C, 0x4106, {0xA1, 0x9F, 0x4F, 0x27, 0x04, 0xF6, 0x89, 0xF0}};
        ID3D10Multithread* m = NULL;
        cx->lpVtbl->QueryInterface(cx, &mt, (void**)&m);
        if (m && !go)
        {
            m->lpVtbl->SetMultithreadProtected(m, TRUE);
            ok = 1;
        }
        if (m && go)
        {
            static const uint32_t tn[2] = {0x7f00007f, 0x7f007f00};
            m->lpVtbl->Enter(m);
            uint32_t p1[2] = {0}, p2[2] = {0};
            int r = wd_peek(dv, cx, b[1], 214 * 8, p1) && wd_peek(dv, cx, b[2], 214 * 8, p2), ti = r && p1[0] == tn[0] && p1[1] == tn[1] ? 1
                                                                                                   : r && p2[0] == tn[0] && p2[1] == tn[1]
                                                                                                       ? 2
                                                                                                       : 0;
            ID3D11Buffer *bt = ti ? b[ti] : NULL, *bu = ti ? b[3 - ti] : NULL;
            if (ti)
                for (int i = 0; i < WD_N; i++)
                {
                    D3D11_BOX x = {(UINT)wd_v[i].i * 12, 0, 0, (UINT)wd_v[i].i * 12 + 12, 1, 1},
                              y = {(UINT)wd_v[i].i * 8, 0, 0, (UINT)wd_v[i].i * 8 + 8, 1, 1};
                    cx->lpVtbl->UpdateSubresource(cx, (ID3D11Resource*)b[0], 0, &x, wd_v[i].p, 0, 0);
                    cx->lpVtbl->UpdateSubresource(cx, (ID3D11Resource*)bu, 0, &y, wd_v[i].u, 0, 0);
                }
            if (ti)
                for (int i = 0; i < 8; i++)
                {
                    D3D11_BOX y = {(UINT)wd_t[i] * 8, 0, 0, (UINT)wd_t[i] * 8 + 8, 1, 1};
                    cx->lpVtbl->UpdateSubresource(cx, (ID3D11Resource*)bt, 0, &y, tn, 0, 0);
                }
            int nd = 0;
            for (int q = 3; ti && q < 8 && b[q]; q++)
            {
                uint32_t p[2] = {0};
                const uint16_t* h = (const uint16_t*)p;
                if (!wd_peek(dv, cx, b[q], 540, p) || h[0] != 233 || h[1] != 216 || h[2] != 213)
                    continue;
                nd++;
                for (int i = 0; i < WD_NI; i++)
                {
                    D3D11_BOX y = {(UINT)wd_i[i][0] * 6, 0, 0, (UINT)wd_i[i][0] * 6 + 6, 1, 1};
                    cx->lpVtbl->UpdateSubresource(cx, (ID3D11Resource*)b[q], 0, &y, &wd_i[i][1], 0, 0);
                }
            }
            m->lpVtbl->Leave(m);
            ok = 1;
        }
        if (m)
            m->lpVtbl->Release(m);
        cx->lpVtbl->Release(cx);
    }
    if (dv)
        dv->lpVtbl->Release(dv);
    for (int i = 0; i < 8; i++)
        if (b[i])
            b[i]->lpVtbl->Release(b[i]);
    return ok;
}

static void wd_tick(uint8_t* me, uint8_t* w)
{
    static DWORD t, ig;
    static int on[8];
    static uint8_t* who[8];
    DWORD now = GetTickCount();
    if (w != wd_w)
    {
        wd_w = w;
        wd_act = NULL;
        wd_done = 0;
        memset(on, 0, sizeof on);
        memset(who, 0, sizeof who);
    }
    if (rd_st < 1)
        return;
    if (!wd_done && now - t > 1500)
    {
        t = now;
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        int nn = *(int32_t*)(g_base + 0x69D50A4);
        char a[100];
        for (int i = 0; i < nn; i++)
        {
            uint8_t* q = ch[i >> 16];
            uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
            if (!o || !obj_live(o) || !cb_is(o, "StaticMeshActor") || actor_world(o) != w)
                continue;
            uint8_t* c = de_member(o, "StaticMeshComponent");
            uint8_t* m = c ? de_member(c, "StaticMesh") : NULL;
            if (!m || !strstr(cb_name(m, a), "Penthouse_Walls_Entry_Merged_02"))
                continue;
            wd_act = o;
            wd_done = wd_patch(m, 0) ? 1 : 3;
            break;
        }
    }
    if (wd_done == 1 && now - t > 1500 && wd_act && obj_alive(wd_act))
    {
        uint8_t* c = de_member(wd_act, "StaticMeshComponent");
        uint8_t* m = c ? de_member(c, "StaticMesh") : NULL;
        if (m && wd_patch(m, 1))
        {
            uint8_t p[16] = {0};
            *(int32_t*)p = 1;
            de_call(c, "SetForcedLodModel", p);
        }
        wd_done = 2;
    }
    if (!wd_act || !obj_alive(wd_act) || now - ig < 100)
        return;
    ig = now;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 1)
    {
        l[0] = me;
        k = 1;
    }
    for (int i = 0; i < k && i < 8; i++)
    {
        float* z = wa_loc(l[i]);
        if (!z)
            continue;
        int s = z[2] > 15900 && z[0] > 60 && z[0] < 510 && z[1] < -2170 && z[1] > -2900;
        if (who[i] != l[i])
        {
            who[i] = l[i];
            on[i] = 0;
        }
        if (s == on[i])
            continue;
        on[i] = s;
        uint8_t* c = de_member(l[i], "CapsuleComponent");
        uint8_t* f = c ? de_method(c, "IgnoreActorWhenMoving") : NULL;
        if (!f)
            continue;
        uint8_t p[32] = {0};
        *(uint8_t**)p = wd_act;
        p[8] = (uint8_t)s;
        o_PE(c, f, p);
    }
}
