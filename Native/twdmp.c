// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define _CRT_RAND_S
#include <winsock2.h>
#include <math.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <d3d10.h>
#include <d3d11.h>
#include <psapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include <wchar.h>
#include <wctype.h>

static int g_log_index;
static HANDLE g_plf;
static HMODULE g_real;
static uint8_t* g_base;

static void full_speed(void)
{
    struct
    {
        ULONG v, c, s;
    } p = {1, 5, 0};

    BOOL(WINAPI * f)
    (HANDLE, int, void*, DWORD) =
        (BOOL(WINAPI*)(HANDLE, int, void*, DWORD))(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"), "SetProcessInformation");
    if (!f)
        return;
    if (!f(GetCurrentProcess(), 4, &p, sizeof p))
    {
        p.c = 1;
        f(GetCurrentProcess(), 4, &p, sizeof p);
    }
}

static LONGLONG g_mod_x;
static void cr_crowd(void);
static void slw_look(double fps, int players);
static void cd_tick(uint8_t* w);
static void plog(const char* fmt, ...);
static void pl_open(void);
static void pl_new(int kind);
static void pl_tick(uint8_t* self);
static void pl_pace(double fps, double top, double mod);

static uint8_t* alloc_near(uint8_t* target, size_t size)
{
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    uintptr_t gran = si.dwAllocationGranularity;
    uintptr_t start = ((uintptr_t)target & ~(gran - 1));
    for (uintptr_t d = gran; d < 0x70000000; d += gran)
    {
        uintptr_t a = start - d;
        if (a < 0x10000)
            break;
        void* p = VirtualAlloc((void*)a, size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (p)
            return (uint8_t*)p;
    }
    return NULL;
}

static size_t emit_absjmp(uint8_t* p, uint64_t to)
{
    p[0] = 0xFF;
    p[1] = 0x25;
    p[2] = p[3] = p[4] = p[5] = 0;
    memcpy(p + 6, &to, 8);
    return 14;
}

static int write_code(uint8_t* at, const uint8_t* bytes, size_t n)
{
    DWORD old;
    if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old))
        return 0;
    memcpy(at, bytes, n);
    VirtualProtect(at, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, n);
    return 1;
}

static int verify(const char* name, uint32_t rva, const uint8_t* expect, size_t n)
{
    if (memcmp(g_base + rva, expect, n) != 0)
    {
        return 0;
    }
    return 1;
}

static uint8_t* g_cave;
static size_t g_cave_used;

static uint8_t* cave(size_t n)
{
    uint8_t* p = g_cave + g_cave_used;
    g_cave_used += (n + 15) & ~15;
    return p;
}

static void patch_null_list_entry(void)
{
    const uint32_t site = 0x20FC430, back = 0x20FC43B, next = 0x20FC5E3;
    static const uint8_t orig[11] = {0x49, 0x8B, 0x34, 0x24, 0x48, 0x8B, 0x9E, 0xE8, 0x04, 0, 0};
    if (!verify("NullListEntry", site, orig, sizeof orig))
        return;
    uint8_t* t = cave(64);
    size_t i = 0;
    memcpy(t, orig, 4);
    i = 4;
    static const uint8_t tst[5] = {0x48, 0x85, 0xF6, 0x74, 0x15};
    memcpy(t + i, tst, 5);
    i += 5;
    memcpy(t + i, orig + 4, 7);
    i += 7;
    i += emit_absjmp(t + i, (uint64_t)(g_base + back));
    emit_absjmp(t + i, (uint64_t)(g_base + next));
    uint8_t j[11] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
    int32_t d = (int32_t)(t - (g_base + site + 5));
    memcpy(j + 1, &d, 4);
    write_code(g_base + site, j, sizeof j);
}

static void patch_enum_wait(void)
{
    static const uint8_t orig[13] = {0xF7, 0x40, 0x08, 0x00, 0x34, 0x00, 0x08, 0x0F, 0x84, 0x43, 0x03, 0x00, 0x00};
    if (!verify("StartupLoad", 0x2609ECC, orig, sizeof orig))
        return;
    uint8_t j[6] = {0x90, 0xE9};
    memcpy(j + 2, orig + 9, 4);
    write_code(g_base + 0x2609ED3, j, sizeof j);
}

static void patch_client_sight(void)
{
    static const uint8_t orig[14] = {0x44, 0x8B, 0x05, 0x7D, 0xDE, 0xCA, 0x04, 0x48, 0x8D, 0x15, 0x16, 0x3E, 0x11, 0x04};
    if (!verify("ClientSightNull", 0x1F36EB4, orig, sizeof orig))
        return;
    uint8_t* t = cave(96);
    size_t i = 0;
    uint64_t v = (uint64_t)(g_base + 0x1F36EBB + 0x4CADE7D), n = (uint64_t)(g_base + 0x1F36EC2 + 0x4113E16);
    t[i++] = 0x48;
    t[i++] = 0xBA;
    memcpy(t + i, &v, 8);
    i += 8;
    t[i++] = 0x44;
    t[i++] = 0x8B;
    t[i++] = 0x02;
    t[i++] = 0x48;
    t[i++] = 0xBA;
    memcpy(t + i, &n, 8);
    i += 8;
    t[i++] = 0x48;
    t[i++] = 0x85;
    t[i++] = 0xDB;
    t[i++] = 0x75;
    t[i++] = 19;
    t[i++] = 0xBB;
    t[i++] = 3;
    t[i++] = 0;
    t[i++] = 0;
    t[i++] = 0;
    i += emit_absjmp(t + i, (uint64_t)(g_base + 0x1F36EC9));
    i += emit_absjmp(t + i, (uint64_t)(g_base + 0x1F36EC2));
    uint8_t j[14];
    emit_absjmp(j, (uint64_t)t);
    write_code(g_base + 0x1F36EB4, j, 14);
}

static void patch_stuck_blade(void)
{
    static const uint8_t orig[20] = {0x41, 0x38, 0xAB, 0xB0, 0x11, 0x00, 0x00, 0x0F, 0x84, 0xCD,
                                     0x03, 0x00, 0x00, 0x80, 0xB9, 0x28, 0x19, 0x00, 0x00, 0x03};
    if (!verify("StuckBlade", 0x214082B, orig, sizeof orig))
        return;
    uint8_t* t = cave(64);
    size_t i = 0;
    uint64_t out = (uint64_t)(g_base + 0x2140C05);
    t[i++] = 0x4D;
    t[i++] = 0x85;
    t[i++] = 0xDB;
    t[i++] = 0x74;
    t[i++] = 30;
    memcpy(t + i, orig, 7);
    i += 7;
    t[i++] = 0x74;
    t[i++] = 21;
    memcpy(t + i, orig + 13, 7);
    i += 7;
    i += emit_absjmp(t + i, (uint64_t)(g_base + 0x214083F));
    i += emit_absjmp(t + i, out);
    uint8_t j[20];
    memset(j, 0x90, 20);
    emit_absjmp(j, (uint64_t)t);
    write_code(g_base + 0x214082B, j, 20);
}

static void patch_client_aimanager(void)
{
    const uint32_t site = 0x208E8B5, back = 0x208E8C3;
    static const uint8_t orig[14] = {0x4C, 0x8B, 0x88, 0x98, 0, 0, 0, 0x48, 0x63, 0x80, 0xA0, 0, 0, 0};
    if (!verify("ClientAIManagerNull", site, orig, sizeof orig))
        return;
    uint8_t* t = cave(64);
    size_t i = 0;
    t[i++] = 0x48;
    t[i++] = 0x85;
    t[i++] = 0xC0;
    t[i++] = 0x74;
    t[i++] = 14 + 14;
    memcpy(t + i, orig, 14);
    i += 14;
    i += emit_absjmp(t + i, (uint64_t)(g_base + back));
    t[i++] = 0x45;
    t[i++] = 0x31;
    t[i++] = 0xC9;
    t[i++] = 0x31;
    t[i++] = 0xC0;
    i += emit_absjmp(t + i, (uint64_t)(g_base + back));
    uint8_t j[14];
    emit_absjmp(j, (uint64_t)t);
    write_code(g_base + site, j, 14);
}

static void patch_host_hands(void)
{
    const uint32_t site = 0x13F332C;
    static const uint8_t orig[9] = {0x80, 0xBF, 0x79, 0x01, 0x00, 0x00, 0x06, 0x75, 0x3C};
    if (!verify("RemoteHandsNull", site, orig, sizeof orig))
        return;
    uint8_t* t = cave(80);
    size_t i = 0;
    t[i++] = 0x4D;
    t[i++] = 0x85;
    t[i++] = 0xF6;
    t[i++] = 0x74;
    t[i++] = 0x2A;
    t[i++] = 0x4D;
    t[i++] = 0x85;
    t[i++] = 0xED;
    t[i++] = 0x74;
    t[i++] = 0x25;
    memcpy(t + i, orig, 7);
    i += 7;
    t[i++] = 0x75;
    t[i++] = 0x0E;
    i += emit_absjmp(t + i, (uint64_t)(g_base + 0x13F3335));
    i += emit_absjmp(t + i, (uint64_t)(g_base + 0x13F3371));
    i += emit_absjmp(t + i, (uint64_t)(g_base + 0x13F3C32));
    intptr_t rel = (intptr_t)t - (intptr_t)(g_base + site + 5);
    if (rel > INT32_MAX || rel < INT32_MIN)
    {
        return;
    }
    uint8_t j[9] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90};
    int32_t r32 = (int32_t)rel;
    memcpy(j + 1, &r32, 4);
    write_code(g_base + site, j, 9);
}

static void patch_held_attach(void)
{
    const uint32_t site = 0xE592C0, back = 0xE592D0;
    static const uint8_t orig[16] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0xD8, 0x00, 0x00, 0x00};
    if (!verify("HeldAttachNull", site, orig, sizeof orig))
        return;
    uint8_t* t = cave(64);
    size_t i = 0;
    t[i++] = 0x4D;
    t[i++] = 0x85;
    t[i++] = 0xC9;
    t[i++] = 0x75;
    t[i++] = 0x10;
    t[i++] = 0xB8;
    t[i++] = 0xFF;
    t[i++] = 0xFF;
    t[i++] = 0xFF;
    t[i++] = 0xFF;
    t[i++] = 0x48;
    t[i++] = 0x89;
    t[i++] = 0x41;
    t[i++] = 0x10;
    t[i++] = 0x48;
    t[i++] = 0x89;
    t[i++] = 0x41;
    t[i++] = 0x18;
    t[i++] = 0x31;
    t[i++] = 0xC0;
    t[i++] = 0xC3;
    memcpy(t + i, orig, 16);
    i += 16;
    i += emit_absjmp(t + i, (uint64_t)(g_base + back));
    uint8_t j[16];
    emit_absjmp(j, (uint64_t)t);
    j[14] = 0x90;
    j[15] = 0x90;
    write_code(g_base + site, j, 16);
}

static void patch_stash_slot(void)
{
    const uint32_t site = 0x20FCAE0;
    static const uint8_t orig[12] = {0x48, 0x8B, 0x18, 0x40, 0x38, 0xBB, 0x59, 0x06, 0x00, 0x00, 0x74, 0x0B};
    if (!verify("StashSlotNull", site, orig, sizeof orig))
        return;
    uint8_t* t = cave(64);
    size_t i = 0;
    t[i++] = 0x48;
    t[i++] = 0x8B;
    t[i++] = 0x18;
    t[i++] = 0x48;
    t[i++] = 0x85;
    t[i++] = 0xDB;
    t[i++] = 0x74;
    t[i++] = 0x17;
    memcpy(t + i, orig + 3, 7);
    i += 7;
    t[i++] = 0x75;
    t[i++] = 0x0E;
    i += emit_absjmp(t + i, (uint64_t)(g_base + 0x20FCAF7));
    i += emit_absjmp(t + i, (uint64_t)(g_base + 0x20FCAEC));
    intptr_t rel = (intptr_t)t - (intptr_t)(g_base + site + 5);
    if (rel > INT32_MAX || rel < INT32_MIN)
    {
        return;
    }
    uint8_t j[12] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
    int32_t r32 = (int32_t)rel;
    memcpy(j + 1, &r32, 4);
    write_code(g_base + site, j, 12);
}

typedef HMODULE(WINAPI* fnLLW)(LPCWSTR);
typedef HMODULE(WINAPI* fnLLEW)(LPCWSTR, HANDLE, DWORD);
typedef HMODULE(WINAPI* fnLLA)(LPCSTR);
typedef HMODULE(WINAPI* fnLLEA)(LPCSTR, HANDLE, DWORD);
static fnLLW o_LLW;
static fnLLEW o_LLEW;
static fnLLA o_LLA;
static fnLLEA o_LLEA;

static int blocked_w(LPCWSTR n)
{
    if (!n)
        return 0;
    WCHAR b[MAX_PATH * 2];
    int i = 0;
    for (; n[i] && i < MAX_PATH * 2 - 1; i++)
        b[i] = (WCHAR)towlower(n[i]);
    b[i] = 0;
    if (wcsstr(b, L"ovrplugin") || wcsstr(b, L"libovrrt"))
    {
        return 1;
    }
    return 0;
}

static int blocked_a(LPCSTR n)
{
    if (!n)
        return 0;
    WCHAR w[MAX_PATH * 2];
    if (!MultiByteToWideChar(CP_ACP, 0, n, -1, w, MAX_PATH * 2))
        return 0;
    return blocked_w(w);
}

static HMODULE WINAPI h_LLW(LPCWSTR n)
{
    if (blocked_w(n))
    {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return NULL;
    }
    return o_LLW(n);
}

static HMODULE WINAPI h_LLEW(LPCWSTR n, HANDLE f, DWORD fl)
{
    if (blocked_w(n))
    {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return NULL;
    }
    return o_LLEW(n, f, fl);
}

static HMODULE WINAPI h_LLA(LPCSTR n)
{
    if (blocked_a(n))
    {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return NULL;
    }
    return o_LLA(n);
}

static HMODULE WINAPI h_LLEA(LPCSTR n, HANDLE f, DWORD fl)
{
    if (blocked_a(n))
    {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return NULL;
    }
    return o_LLEA(n, f, fl);
}

static void WINAPI h_pqm(int c);
static void WINAPI h_exitp(UINT c);
static BOOL WINAPI h_termp(HANDLE h, UINT c);
static void(WINAPI* o_pqm)(int);
static void(WINAPI* o_exitp)(UINT);
static BOOL(WINAPI* o_termp)(HANDLE, UINT);

static void hook_iat_ord(const char* dll, const char* name, WORD ordn, void* hook, void** orig)
{
    IMAGE_DOS_HEADER* d = (IMAGE_DOS_HEADER*)g_base;
    IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)(g_base + d->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress)
        return;
    for (IMAGE_IMPORT_DESCRIPTOR* imp = (IMAGE_IMPORT_DESCRIPTOR*)(g_base + dir.VirtualAddress); imp->Name; imp++)
    {
        if (_stricmp((char*)(g_base + imp->Name), dll))
            continue;
        IMAGE_THUNK_DATA64* ot = (IMAGE_THUNK_DATA64*)(g_base + imp->OriginalFirstThunk);
        IMAGE_THUNK_DATA64* ft = (IMAGE_THUNK_DATA64*)(g_base + imp->FirstThunk);
        for (; ot->u1.AddressOfData; ot++, ft++)
        {
            if (IMAGE_SNAP_BY_ORDINAL64(ot->u1.Ordinal))
            {
                if (!ordn || IMAGE_ORDINAL64(ot->u1.Ordinal) != ordn)
                    continue;
            }
            else
            {
                IMAGE_IMPORT_BY_NAME* ibn = (IMAGE_IMPORT_BY_NAME*)(g_base + ot->u1.AddressOfData);
                if (strcmp((char*)ibn->Name, name))
                    continue;
            }
            DWORD old;
            if (!VirtualProtect(&ft->u1.Function, 8, PAGE_READWRITE, &old))
                return;
            *orig = (void*)(uintptr_t)ft->u1.Function;
            ft->u1.Function = (ULONGLONG)(uintptr_t)hook;
            VirtualProtect(&ft->u1.Function, 8, old, &old);
            return;
        }
    }
}

static void hook_iat_dll(const char* dll, const char* name, void* hook, void** orig)
{
    hook_iat_ord(dll, name, 0, hook, orig);
}

static void hook_iat(const char* name, void* hook, void** orig)
{
    hook_iat_ord("KERNEL32.dll", name, 0, hook, orig);
}

typedef int(WSAAPI* fnBind)(SOCKET, const struct sockaddr*, int);
typedef int(WSAAPI* fnSendTo)(SOCKET, const char*, int, int, const struct sockaddr*, int);
typedef int(WSAAPI* fnRecvFrom)(SOCKET, char*, int, int, struct sockaddr*, int*);
typedef SOCKET(WSAAPI* fnSocket)(int, int, int);
static fnBind o_bind;
static fnSendTo o_sendto;
static fnRecvFrom o_recvfrom;
static fnSocket o_socket;
static volatile LONG g_sends, g_recvs;

static void addr_str(const struct sockaddr* a, char* out, int n)
{
    if (!a || a->sa_family != AF_INET)
    {
        snprintf(out, n, "?");
        return;
    }
    const struct sockaddr_in* i = (const struct sockaddr_in*)a;
    snprintf(out, n, "%s port %u", i->sin_addr.s_addr == htonl(INADDR_LOOPBACK) ? "this PC" : "outside", ntohs(i->sin_port));
}

static void callers(char* cs, size_t n)
{
    void* fr[16];
    USHORT nf = RtlCaptureStackBackTrace(2, 16, fr, NULL);
    size_t cu = 0;
    cs[0] = 0;
    for (USHORT i = 0; i < nf; i++)
    {
        uintptr_t a = (uintptr_t)fr[i];
        if (a < (uintptr_t)g_base || a > (uintptr_t)g_base + 0x8000000)
            continue;
        int w = snprintf(cs + cu, n - cu, " %llX", (unsigned long long)(a - (uintptr_t)g_base));
        if (w < 0 || (size_t)w >= n - cu)
            break;
        cu += w;
    }
}

static SOCKET WSAAPI h_socket(int af, int type, int proto)
{
    SOCKET s = o_socket(af, type, proto);
    int e = s == INVALID_SOCKET ? WSAGetLastError() : 0;
    char cs[256];
    callers(cs, sizeof cs);
    if (e)
        WSASetLastError(e);
    return s;
}

static volatile LONG g_game_udp = 7777, g_mp_port = 7778;

static int WSAAPI h_bind(SOCKET s, const struct sockaddr* a, int l)
{
    struct sockaddr_in lo;
    int gp = 0;
    if (a && a->sa_family == AF_INET && l >= (int)sizeof lo)
    {
        memcpy(&lo, a, sizeof lo);
        int pt = ntohs(lo.sin_port);
        if (pt >= 7777 && pt < 8800 && lo.sin_addr.s_addr == INADDR_ANY)
        {
            lo.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            a = (struct sockaddr*)&lo;
            l = sizeof lo;
            gp = pt;
        }
    }
    int r = o_bind(s, a, l);
    int e = r ? WSAGetLastError() : 0;
    if (!r && gp)
    {
        int ty = 0, tl = sizeof ty;
        if (!getsockopt(s, SOL_SOCKET, SO_TYPE, (char*)&ty, &tl) && ty == SOCK_DGRAM)
        {
            LONG was = InterlockedExchange(&g_game_udp, gp);
            if (was != gp || gp != 7777)
                plog("Another program uses the usual port, using port %d", gp);
        }
    }
    char buf[64];
    addr_str(a, buf, sizeof buf);
    char cs[256];
    callers(cs, sizeof cs);
    if (r)
        WSASetLastError(e);
    return r;
}

static void net_plain(void)
{
    static const uint8_t was[9] = {0x4C, 0x8B, 0xE0, 0x48, 0x85, 0xC0, 0x0F, 0x84, 0x19}, go[2] = {0x90, 0xE9};
    if (verify("PlainNetwork", 0x1686B1C, was, sizeof was) && write_code(g_base + 0x1686B22, go, 2))
        ;
}

static int WSAAPI h_sendto(SOCKET s, const char* b, int l, int f, const struct sockaddr* a, int al)
{
    int r = o_sendto(s, b, l, f, a, al);
    if (InterlockedIncrement(&g_sends) <= 300)
    {
        int e = r < 0 ? WSAGetLastError() : 0;
        char buf[64];
        addr_str(a, buf, sizeof buf);
        if (r < 0)
            WSASetLastError(e);
    }
    return r;
}

static int WSAAPI h_recvfrom(SOCKET s, char* b, int l, int f, struct sockaddr* a, int* al)
{
    int r = o_recvfrom(s, b, l, f, a, al);
    if (r > 0 && InterlockedIncrement(&g_recvs) <= 300)
    {
        char buf[64];
        addr_str(a, buf, sizeof buf);
    }
    return r;
}

static void net_log(void)
{
    hook_iat_ord("WS2_32.dll", "socket", 23, (void*)h_socket, (void**)&o_socket);
    hook_iat_ord("WS2_32.dll", "bind", 2, (void*)h_bind, (void**)&o_bind);
    hook_iat_ord("WS2_32.dll", "sendto", 20, (void*)h_sendto, (void**)&o_sendto);
    hook_iat_ord("WS2_32.dll", "recvfrom", 17, (void*)h_recvfrom, (void**)&o_recvfrom);
    hook_iat_dll("USER32.dll", "PostQuitMessage", (void*)h_pqm, (void**)&o_pqm);
    hook_iat("ExitProcess", (void*)h_exitp, (void**)&o_exitp);
    hook_iat("TerminateProcess", (void*)h_termp, (void**)&o_termp);
}

static int has_arg(const char* a)
{
    const char* c = GetCommandLineA();
    size_t n = strlen(a);
    for (; *c; c++)
        if (!_strnicmp(c, a, n) && (c[n] == 0 || c[n] == ' ' || c[n] == '"'))
            return 1;
    return 0;
}

static void flat_mode(void)
{
    if (!has_arg("-nohmd"))
        return;
    hook_iat("LoadLibraryW", (void*)h_LLW, (void**)&o_LLW);
    hook_iat("LoadLibraryExW", (void*)h_LLEW, (void**)&o_LLEW);
    hook_iat("LoadLibraryA", (void*)h_LLA, (void**)&o_LLA);
    hook_iat("LoadLibraryExA", (void*)h_LLEA, (void**)&o_LLEA);
}

typedef struct
{
    wchar_t* d;
    int32_t n;
    int32_t m;
} FStr;

typedef uint64_t (*fnBrowse)(void*, void*, void*, void*);

static uint8_t* volatile g_world;
static int g_hub_map;
static int g_local_pause;
static int g_is_flat;
static volatile int g_dead_me;
static int g_go_now;
static volatile DWORD g_auto_back;
static volatile LONG g_route_lost;
static void de_patience_live(void);
static void de_travel_pause(float s);
static volatile int g_restart_req;
static void cu_apply(void);
static char g_revive[8][28];
static void mp_fetch_join_save(void);
static wchar_t g_last_map[512];
static void lobby_send_leave(void);
static void join_leave(void);
static void ros_reset_session(void);
static void lobby_close(void);
static void left_map(void);
static volatile int g_hosting, g_client, g_st_pending, g_solo_host;
static volatile LONG g_solo;
static int st_browse(const wchar_t* map, int listen, int menu);
static int st_is_client(void);
static int ev_local(void);
static int eos_udp_port(void);

static int has_opt(const FStr* ops, int n, const wchar_t* key)
{
    for (int i = 0; ops && i < n; i++)
        if (ops[i].d && _wcsnicmp(ops[i].d, key, wcslen(key)) == 0)
            return 1;
    return 0;
}

static int is_menu_map(const FStr* map)
{
    if (!map->d)
        return 0;
    wchar_t b[512];
    wcsncpy(b, map->d, 511);
    b[511] = 0;
    _wcslwr(b);
    return wcsstr(b, L"menu") != NULL || wcsstr(b, L"frontend") != NULL || wcsstr(b, L"entry") != NULL || wcsstr(b, L"startup") != NULL;
}

static void* __fastcall od_nop(void)
{
    return 0;
}

static void* od_vt[32];

static struct
{
    void** vt;
    uint8_t pad[64];
} g_nullar;

static void gu_load(int on);
static void th_set(int on);

static int server_travel(const wchar_t* map)
{
    gu_load(1);
    uint8_t* eng = *(uint8_t**)(g_base + 0x6CE3BA0);
    if (!eng || !g_world)
        return 0;
    for (int i = 0; i < 32; i++)
        od_vt[i] = (void*)od_nop;
    g_nullar.vt = od_vt;
    static wchar_t cmd[1300];
    _snwprintf(cmd, 1300, L"SERVERTRAVEL %ls", map);
    cmd[1299] = 0;
    wchar_t shown[1300];
    wcsncpy(shown, cmd, 1299);
    shown[1299] = 0;
    typedef char (*fnExec)(void*, void*, const wchar_t*, void*);
    fnExec ex = (fnExec)(g_base + 0x43F6A50);
    uintptr_t slot = (uintptr_t)(*(void***)eng)[0x440 / 8];
    g_st_pending = 1;
    char r = ex(eng + 0x28, g_world, cmd, &g_nullar);
    if (!r)
        g_st_pending = 0;
    else
        de_travel_pause(1.5f);
    return r;
}

static fnBrowse o_Browse;

static const wchar_t* fs(const FStr* f)
{
    if (!f || !f->d || f->n <= 0 || f->n > 4096)
        return L"";
    return f->d;
}

static volatile int g_trial;

static FStr* url_ops_grow(const FStr* ops, int n)
{
    void* (*pf)(void*, const wchar_t*, ...) = (void* (*)(void*, const wchar_t*, ...))(g_base + 0x22AADA0);
    static wchar_t fill[400];
    for (int i = 0; i < 380; i++)
        fill[i] = L'x';
    fill[380] = 0;
    FStr mem = {0}, o1 = {0}, o2 = {0};
    pf(&mem, L"%s", fill);
    pf(&o1, L"%s", L"listen");
    pf(&o2, L"%s",
       g_trial ? L"game=/Game/Blueprints/Player/BP_WaveMode_GameMode.BP_WaveMode_GameMode_C"
               : L"game=/Game/TWDMP/TWDMP/BP_MPGameMode.BP_MPGameMode_C");
    FStr* a = (FStr*)mem.d;
    if (n > 30)
        n = 30;
    for (int i = 0; i < n; i++)
        a[i] = ops[i];
    a[n] = o1;
    a[n + 1] = o2;
    return a;
}

static void sc_reset(void);
static void gu_load(int on);
static void ps_note(void);
static volatile DWORD g_trip;

static int tr_is(const wchar_t* m)
{
    wchar_t b[300];
    wcsncpy(b, m, 299);
    b[299] = 0;
    _wcslwr(b);
    if (!wcsstr(b, L"wavemode_master"))
        return 0;
    return wcsstr(b, L"mafia") ? 1 : wcsstr(b, L"mvp") ? 2 : 3;
}

static void tr_day(void);
static void dl_send(int only_time);
static int ss_trial(int* map, int* rule);
static volatile int g_host_next;
static void tr_rules(int rule);
static void opening_set(int on);

static void tr_browse(uint8_t* u)
{
    void* (*pf)(void*, const wchar_t*, ...) = (void* (*)(void*, const wchar_t*, ...))(g_base + 0x22AADA0);
    FStr* map = (FStr*)(u + 0x28);
    int k = tr_is(fs(map));
    const FStr* ops = *(FStr* const*)(u + 0x48);
    int n = *(int32_t*)(u + 0x50), has = 0;
    for (int i = 0; ops && i < n && i < 16; i++)
        if (wcsstr(fs(&ops[i]), L"BP_WaveMode_GameMode"))
            has = 1;
    int mp = 0, tm = 0, tr = 0;
    if (!k && !has && g_host_next && !is_menu_map(map) && ss_trial(&tm, &tr))
    {
        k = tm ? 1 : 2;
        mp = 1;
        opening_set(0);
        tr_rules(tr ? 3 : 1);
    }
    if (!k && !has && g_trial && !g_client && wcsstr(fs(map), L"GD_Tutorial"))
    {
        k = g_trial;
    }
    if (!k)
    {
        if (!has)
            g_trial = 0;
        return;
    }
    static const wchar_t* const to[3] = {L"/Game/DLC2/Maps/CH2_GD_BougieMafia/CH2_Map_Master_GD_BougieMafia",
                                         L"/Game/DLC2/Maps/CH2_GD_MVP/CH2_Map_Master_GD_MVP",
                                         L"/Game/DLC2/Maps/CH2_GD_MVP/CH2_Map_Master_GD_MVP"};
    g_trial = k > 2 ? 2 : k;
    FStr m = {0};
    pf(&m, L"%s", to[k - 1]);
    *map = m;
    tr_day();
    if (has || g_hosting || mp || n > 30)
        return;
    static wchar_t fill[400];
    for (int i = 0; i < 380; i++)
        fill[i] = L'x';
    fill[380] = 0;
    FStr mem = {0}, o = {0};
    pf(&mem, L"%s", fill);
    pf(&o, L"%s", L"game=/Game/Blueprints/Player/BP_WaveMode_GameMode.BP_WaveMode_GameMode_C");
    FStr* a = (FStr*)mem.d;
    for (int i = 0; i < n; i++)
        a[i] = ops[i];
    a[n] = o;
    *(FStr**)(u + 0x48) = a;
    *(int32_t*)(u + 0x50) = n + 1;
    *(int32_t*)(u + 0x54) = 40;
}

static void tr_lost(uint8_t* wc, uint8_t* u)
{
    if (*(int32_t*)(u + 0x24) || !wc || IsBadReadPtr(wc, 0x200))
        return;
    void* (*pf)(void*, const wchar_t*, ...) = (void* (*)(void*, const wchar_t*, ...))(g_base + 0x22AADA0);
    for (int i = 0; i < 0x200; i += 8)
    {
        FStr* f = (FStr*)(wc + i);
        if (f->n < 16 || f->n > 1000 || f->m < f->n || f->m > 4000 || !f->d || IsBadReadPtr(f->d, f->n * 2) || f->d[f->n - 1])
            continue;
        if (!tr_is(f->d))
            continue;
        wchar_t b[600];
        wcsncpy(b, f->d, 599);
        b[599] = 0;
        wchar_t* q = wcschr(b, L'?');
        if (q)
            *q++ = 0;
        FStr m = {0};
        pf(&m, L"%s", b);
        *(FStr*)(u + 0x28) = m;
        *(int32_t*)(u + 0x24) = 1;
        static wchar_t fill[400];
        for (int j = 0; j < 380; j++)
            fill[j] = L'x';
        fill[380] = 0;
        FStr mem = {0};
        pf(&mem, L"%s", fill);
        FStr* a = (FStr*)mem.d;
        int n = 0;
        while (q && *q && n < 20)
        {
            wchar_t* e = wcschr(q, L'?');
            if (e)
                *e = 0;
            FStr o = {0};
            pf(&o, L"%s", q);
            a[n++] = o;
            q = e ? e + 1 : NULL;
        }
        *(FStr**)(u + 0x48) = a;
        *(int32_t*)(u + 0x50) = n;
        *(int32_t*)(u + 0x54) = 40;
        return;
    }
}

static int c1_map(const wchar_t* map)
{
    wchar_t b[300];
    if (!map)
        return 0;
    wcsncpy(b, map, 299);
    b[299] = 0;
    _wcslwr(b);
    const wchar_t* e = wcsrchr(b, L'/');
    e = e ? e + 1 : b;
    if (wcsstr(b, L"/dlc2/") || wcsstr(b, L"/twdmp/") || wcsstr(b, L"frontend") || wcsstr(b, L"startup") || !wcsncmp(e, L"ch2_", 4))
        return 0;
    if (wcsstr(b, L"/game/maps/"))
        return 1;
    static const wchar_t* const n[7] = {L"map_master_gd", L"map_master_by", L"map_master_hub", L"hub_master",
                                        L"qst_",          L"map_gd_",       L"map_by_"};
    for (int i = 0; i < 7; i++)
        if (!wcsncmp(e, n[i], wcslen(n[i])))
            return 1;
    return wcsstr(e, L"wavemode") != NULL;
}

static int c1_stop(uint8_t* wc, uint8_t* u)
{
    if (!g_hosting && !g_client && !g_trial)
        return 0;
    const wchar_t* map = fs((const FStr*)(u + 0x28));
    if (!c1_map(map))
        return 0;
    const wchar_t* e = wcsrchr(map, L'/');
    e = e ? e + 1 : map;
    int hit = 0;
    for (int i = 0; wc && !IsBadReadPtr(wc, 0x200) && i < 0x200; i += 8)
    {
        FStr* f = (FStr*)(wc + i);
        if (f->n < 8 || f->n > 1000 || f->m < f->n || f->m > 4000 || !f->d || IsBadReadPtr(f->d, f->n * 2) || f->d[f->n - 1] ||
            !wcsstr(f->d, e))
            continue;
        f->d[0] = 0;
        f->n = 0;
        hit = 1;
    };
    return 1;
}

static int br_own(uint8_t* wc, const wchar_t* map)
{
    if (!map || !wcsstr(map, L"/Maps/") || wcsstr(map, L"FrontEnd") || wcsstr(map, L"Startup") || wcsstr(map, L"Tutorial") || !wc ||
        IsBadReadPtr(wc, 0x200))
        return 0;
    const wchar_t* e = wcsrchr(map, L'/');
    int hit = 0;
    if (!e)
        return 0;
    for (int i = 0; i < 0x200; i += 8)
    {
        FStr* f = (FStr*)(wc + i);
        if (f->n < 8 || f->n > 1000 || f->m < f->n || f->m > 4000 || !f->d || IsBadReadPtr(f->d, f->n * 2) || f->d[f->n - 1] ||
            !wcsstr(f->d, e + 1))
            continue;
        f->d[0] = 0;
        f->n = 0;
        hit = 1;
        break;
    };
    return hit;
}

static volatile DWORD g_pend_t;

static uint64_t h_Browse(void* self, void* wc, void* url, void* err)
{
    tr_lost((uint8_t*)wc, (uint8_t*)url);
    if (g_hosting && !g_solo)
        dl_send(1);
    if (g_client && ((const FStr*)((uint8_t*)url + 0x10))->n <= 1 && br_own((uint8_t*)wc, fs((const FStr*)((uint8_t*)url + 0x28))))
        return 0;
    sc_reset();
    if (((const FStr*)((uint8_t*)url + 0x10))->n <= 1)
        tr_browse((uint8_t*)url);
    if (((const FStr*)((uint8_t*)url + 0x10))->n <= 1 && c1_stop((uint8_t*)wc, (uint8_t*)url))
        return 0;
    const uint8_t* u = (const uint8_t*)url;
    const FStr* host = (const FStr*)(u + 0x10);
    if (((const FStr*)(u + 0x10))->n > 1 && !ev_local())
        *(int32_t*)((uint8_t*)url + 0x20) = eos_udp_port();
    else if (*(int32_t*)(u + 0x20) == 14001 && ((const FStr*)(u + 0x10))->n > 1)
        *(int32_t*)((uint8_t*)url + 0x20) = 7777;
    int32_t port = *(const int32_t*)(u + 0x20);
    const FStr* map = (const FStr*)(u + 0x28);
    const FStr* ops = *(FStr* const*)(u + 0x48);
    int32_t nops = *(const int32_t*)(u + 0x50);
    wchar_t ob[1024];
    ob[0] = 0;
    size_t used = 0;
    for (int i = 0; ops && i < nops && i < 16; i++)
    {
        int w = _snwprintf(ob + used, 1024 - used, L"?%ls", fs(&ops[i]));
        if (w < 0)
            break;
        used += w;
    }
    void* fr[12];
    USHORT nf = RtlCaptureStackBackTrace(1, 12, fr, NULL);
    char cs[256];
    cs[0] = 0;
    size_t cu = 0;
    for (USHORT i = 0; i < nf; i++)
    {
        uintptr_t a = (uintptr_t)fr[i];
        if (a < (uintptr_t)g_base || a > (uintptr_t)g_base + 0x8000000)
            continue;
        int w = snprintf(cs + cu, sizeof cs - cu, " %llX", (unsigned long long)(a - (uintptr_t)g_base));
        if (w < 0 || (size_t)w >= sizeof cs - cu)
            break;
        cu += w;
    }
    if (g_hosting || g_client)
        ps_note();
    g_trip = 0;
    int remote = host->n > 1;
    int listen = has_opt(ops, nops, L"listen");
    if (remote || listen || g_hosting || g_solo)
        cu_apply();
    if (!remote)
    {
        int sb = st_browse(fs(map), listen, is_menu_map(map));
        if (!sb && g_hosting && g_st_pending && !listen && !is_menu_map(map))
            sb = 2;
        if (sb == 1)
        {
            *(int32_t*)((uint8_t*)url + 0x50) = 0;
            nops = 0;
            listen = 0;
        }
        if (sb == 2)
        {
            FStr* na = url_ops_grow(ops, nops);
            *(FStr**)((uint8_t*)url + 0x48) = na;
            *(int32_t*)((uint8_t*)url + 0x50) = nops + 2;
            *(int32_t*)((uint8_t*)url + 0x54) = 40;
            listen = 1;
            plog("Hosting this map");
        }
    }
    if (!remote && g_hosting && !listen && !is_menu_map(map) && !g_st_pending)
    {
        wchar_t cmd[1200];
        _snwprintf(cmd, 1200, L"%ls%ls%ls", fs(map), ob,
                   g_trial && !wcsstr(ob, L"BP_WaveMode_GameMode")
                       ? L"?game=/Game/Blueprints/Player/BP_WaveMode_GameMode.BP_WaveMode_GameMode_C"
                       : L"");
        cmd[1199] = 0;
        if (server_travel(cmd))
        {
            *(int32_t*)((uint8_t*)wc + 0xC0) = 0;
            return 0;
        }
    }
    th_set(remote || listen || g_solo || g_hosting);
    if (!remote && !listen)
    {
        left_map();
        g_hosting = 0;
        g_client = 0;
        ros_reset_session();
    }
    if (!remote && listen)
    {
        wcsncpy(g_last_map, fs(map), 511);
        g_last_map[511] = 0;
    }
    if (remote || (listen && !is_menu_map(map)))
        gu_load(1);
    uint64_t r = o_Browse(self, wc, url, err);
    int rv = (int)(r & 0xFF);
    if (remote || listen)
        de_patience_live();
    if (remote && rv != 1)
        InterlockedExchange(&g_solo, 0);
    if (remote && rv != 1)
    {
        g_client = 1;
        g_hosting = 0;
    }
    if (!remote && listen)
    {
        g_st_pending = 0;
        g_client = 0;
    }
    g_pend_t = (int)rv == 2 ? GetTickCount() | 1 : 0;
    return r;
}

static void hook_browse(void)
{
    const uint32_t site = 0x43FC7C0, back = 0x43FC7D5;
    static const uint8_t orig[21] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56,
                                     0x41, 0x57, 0x48, 0x8D, 0xAC, 0x24, 0x28, 0xFE, 0xFF, 0xFF};
    if (!verify("TravelLog", site, orig, sizeof orig))
        return;
    uint8_t* t = cave(64);
    size_t i = 0;
    memcpy(t, orig, 21);
    i = 21;
    i += emit_absjmp(t + i, (uint64_t)(g_base + back));
    o_Browse = (fnBrowse)t;
    uint8_t j[21];
    memset(j, 0x90, 21);
    emit_absjmp(j, (uint64_t)(uintptr_t)h_Browse);
    write_code(g_base + site, j, 21);
}

typedef uint64_t (*fnHands)(void*, void*);
static fnHands o_Hands;
static volatile LONG g_hand_logs;

typedef void (*fnTick)(void*, float);
static fnTick o_Tick;
static volatile LONG g_tick_n;

static void menu_tick(uint8_t* self);

static void h_Tick(void* self, float dt)
{
    o_Tick(self, dt);
    {
        static uint8_t *seen[8], *lead, *last;
        static int n;
        static DWORD ran;
        DWORD now = GetTickCount();
        for (int i = 0; i < n; i++)
            if (seen[i] == self)
            {
                lead = last;
                n = 0;
            }
        if (n == 8)
            n = 0;
        seen[n++] = last = (uint8_t*)self;
        if (lead && lead != self && now - ran < 1500)
            return;
        menu_tick((uint8_t*)self);
        ran = GetTickCount();
    }
}

static void hook_tick(void)
{
    const uint32_t site = 0x208FB80, back = 0x208FB91;
    static const uint8_t orig[17] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x60, 0x80, 0xB9, 0x05, 0x59, 0x00, 0x00, 0x00};
    if (!verify("RigLog", site, orig, sizeof orig))
        return;
    uint8_t* t = cave(64);
    memcpy(t, orig, 17);
    emit_absjmp(t + 17, (uint64_t)(g_base + back));
    o_Tick = (fnTick)t;
    uint8_t j[17];
    memset(j, 0x90, 17);
    emit_absjmp(j, (uint64_t)(uintptr_t)h_Tick);
    write_code(g_base + site, j, 17);
}

typedef void (*fnNetFail)(void*, void*, void*, uint32_t, const FStr*);
typedef char (*fnListen)(uint8_t*, void*);
static fnNetFail o_NetFail;
static fnListen o_Listen;

static const char* fail_name(uint32_t t)
{
    static const char* n[] = {"NetDriverAlreadyExists",   "NetDriverCreateFailure", "NetDriverListenFailure", "ConnectionLost",
                              "ConnectionTimeout",        "FailureReceived",        "OutdatedClient",         "OutdatedServer",
                              "PendingConnectionFailure", "NetGuidMismatch",        "NetChecksumMismatch"};
    return t < 11 ? n[t] : "Unknown";
}

static void h_NetFail(void* eng, void* world, void* nd, uint32_t type, const FStr* err)
{
    char cs[256];
    callers(cs, sizeof cs);
    plog("Network error: %s%s%.200ls", fail_name(type), err && err->d && *fs(err) ? ", " : "", err ? fs(err) : L"");
    if (g_client && (type == 3 || type == 4 || type == 5))
        g_auto_back = GetTickCount() | 1;
    o_NetFail(eng, world, nd, type, err);
}

static char h_Listen(uint8_t* world, void* url)
{
    void* before = *(void**)(world + 0x38);
    char r = o_Listen(world, url);
    if (r)
    {
        g_world = world;
        g_hosting = 1;
        g_client = 0;
    }
    return r;
}

static void hook_fn(const char* name, uint32_t rva, const uint8_t* orig, size_t n, void* hook, void** tramp)
{
    if (!verify(name, rva, orig, n))
        return;
    uint8_t* t = cave(64);
    memcpy(t, orig, n);
    emit_absjmp(t + n, (uint64_t)(g_base + rva + n));
    *tramp = t;
    uint8_t j[32];
    memset(j, 0x90, sizeof j);
    emit_absjmp(j, (uint64_t)(uintptr_t)hook);
    write_code(g_base + rva, j, n);
}

static void hook_net_diag(void)
{
    static const uint8_t nf[19] = {0x4C, 0x8B, 0xDC, 0x56, 0x48, 0x83, 0xEC, 0x50, 0x49, 0x89,
                                   0x6B, 0x10, 0x48, 0x8D, 0xB1, 0xF0, 0x09, 0x00, 0x00};
    static const uint8_t li[16] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x58, 0x4C, 0x8B, 0x41, 0x38, 0x48, 0x8B, 0xEA};
    hook_fn("NetFailLog", 0x43F98E0, nf, sizeof nf, (void*)h_NetFail, (void**)&o_NetFail);
    hook_fn("ListenLog", 0x4462860, li, sizeof li, (void*)h_Listen, (void**)&o_Listen);
}

typedef char (*fnCanTravel)(void*, int32_t);
static fnCanTravel o_CanTravel;

static int all_together(float* outmax, int* outn)
{
    *outmax = 0;
    *outn = 0;
    uint8_t* w = g_world;
    if (!w)
        return 1;
    uint8_t* gs = *(uint8_t**)(w + 0x120);
    if (!gs)
        return 1;
    uint8_t** arr = *(uint8_t***)(gs + 0x278);
    int n = *(int32_t*)(gs + 0x280);
    float p[8][3];
    int k = 0;
    for (int i = 0; arr && i < n && k < 8; i++)
    {
        uint8_t* ps = arr[i];
        if (!ps)
            continue;
        uint8_t* pawn = *(uint8_t**)(ps + 0x2C0);
        if (!pawn)
            continue;
        uint8_t* root = *(uint8_t**)(pawn + 0x138);
        if (!root)
            continue;
        memcpy(p[k++], root + 0x124, 12);
    }
    *outn = k;
    float mx = 0;
    for (int a = 0; a < k; a++)
        for (int b = a + 1; b < k; b++)
        {
            float dx = p[a][0] - p[b][0], dy = p[a][1] - p[b][1], dz = p[a][2] - p[b][2];
            float d = sqrtf(dx * dx + dy * dy + dz * dz);
            if (d > mx)
                mx = d;
        }
    *outmax = mx;
    return mx <= 600.0f;
}

static int tg_all(void);
static int bd_all(int boat);
static void tg_say(const char* s);
static void tr_trip(void);
static int ab_refuse(void);
static void ab_left(void);

static int sk_open(void* mm, int32_t node)
{
    if (o_CanTravel(mm, node))
        return 1;
    if (node != -1 || !*(void**)((uint8_t*)mm + 0xE8) || ((char (*)(void*))(g_base + 0x206C250))(mm))
        return 0;
    int at = *(int32_t*)((uint8_t*)mm + 0x78), n = *(int32_t*)((uint8_t*)mm + 0x90);
    if (at < 0)
        return 0;
    for (int i = 0; i < n && i < 32; i++)
        if (i != at && o_CanTravel(mm, i))
            return 0;
    return 1;
}

static char h_CanTravel(void* mm, int32_t node)
{
    static int last = -1;
    uintptr_t ra = (uintptr_t)__builtin_return_address(0) - (uintptr_t)g_base;
    if (ra == 0x206C6A2)
        return (char)sk_open(mm, node);
    int why = g_client ? 1 : g_hosting && !g_solo && !bd_all(1) ? 2 : 0;
    if (why != last)
    {
        last = why;
    }
    if (why == 2 && ra == 0x2237D5B && sk_open(mm, node))
    {
        static DWORD t;
        DWORD now = GetTickCount();
        if (now - t > 1500)
        {
            t = now;
            tg_say("All players must be on the skiff to travel.");
            plog("The skiff is waiting, not all players are on it");
        }
    }
    if (!g_client && !g_trial && ab_refuse())
        return 0;
    return why ? 0 : (char)sk_open(mm, node);
}

typedef char (*fnGoNode)(void*, int32_t, char);
static fnGoNode o_GoNode;
static void hi_take(void);
static void hi_undo(void);

static char h_GoNode(void* mm, int32_t node, char quiet)
{
    uintptr_t ra = (uintptr_t)__builtin_return_address(0) - (uintptr_t)g_base;
    int story = ra > 0x2237000 && ra < 0x2239000;
    int was = g_go_now;
    if (story && g_hosting)
    {
        g_go_now = 1;
    }
    if (g_trial && node >= 0 && !g_go_now)
    {
        tg_say("You can't use the skiff in The Trial.");
        return 0;
    }
    if (g_client || (g_hosting && !g_solo && node >= 0 && !g_go_now && !bd_all(1)))
    {
        tg_say(g_client ? "Only the host can choose where to travel." : "All players must be on the skiff to travel.");
        return 0;
    }
    if (node >= 0 && !g_go_now && !g_trial && ab_refuse())
    {
        tg_say("Escape another way. You've been sabotaged.");
        return 0;
    };
    g_trip = GetTickCount();
    hi_take();
    char r = o_GoNode(mm, node, quiet);
    if (!r)
        hi_undo();
    else if (node >= 0)
        ab_left();
    g_go_now = was;
    if (!r)
        g_trip = 0;
    return r;
}

static void hook_travel_gate(void)
{
    static const uint8_t gn[16] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x41, 0x0F, 0xB6, 0xD8, 0x4C, 0x8B, 0xD1, 0x83, 0xFA, 0xFF};
    hook_fn("SkiffGo", 0x206A380, gn, sizeof gn, (void*)h_GoNode, (void**)&o_GoNode);
    static const uint8_t ct[15] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x20};
    hook_fn("SkiffTravelGate", 0x2068E50, ct, sizeof ct, (void*)h_CanTravel, (void**)&o_CanTravel);
}

#include "mpsave.c"
#include "lobby.c"
#include "menu.c"
#include "combat.c"
#include "logs.c"
#include "classes.c"
#include "death.c"
#include "gameuse.c"
#include "scale.c"
#include "together.c"
#include "values.c"
#include "handmenu.c"
static int wa_bit(uint8_t* o, const char* n);
static int ob_byte(uint8_t* o, const char* n);
static int ob_bool(uint8_t* o, int bm);
static float* wa_loc(uint8_t* a);
#include "netrate.c"
#include "scan.c"
#include "vitalfix.c"
#include "mods.c"
#include "ownbody.c"
#include "walkers.c"
#include "tags.c"
#include "setlock.c"
#include "talk2.c"
#include "tasks.c"
#include "board.c"
#include "group.c"
#include "shared.c"
#include "flatlight.c"
#include "nullguard.c"
#include "keep2.c"
#include "knife.c"
#include "netload.c"
#include "craft.c"
#include "follow.c"
#include "micicon.c"
#include "gamefix.c"
#include "held.c"
#include "smooth.c"
#include "clones.c"
#include "rest.c"
#include "extras.c"
#include "ghost.c"
#include "custom.c"
#include "tidyup.c"
#include "ch1guard.c"
#include "poses.c"
#include "vrfix.c"
#include "netask.c"
#include "gunfx.c"
#include "ambush.c"
#include "nsync.c"
#include "mood.c"
#include "smoke.c"
#include "props.c"
#include "doors.c"
#include "quest.c"
#include "salvage.c"
#include "daycard.c"
#include "card.c"
#include "crowd.c"
#include "ease.c"
#include "slow.c"
#include "tune.c"
#include "lever.c"
#include "hands.c"

static void apply_patches(void)
{
    g_base = (uint8_t*)GetModuleHandleA(NULL);
    char exe[MAX_PATH];
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    if (!strstr(exe, "TWD-Win64-Shipping.exe"))
    {
        return;
    }
    if (tu_check())
        return;
    g_cave = alloc_near(g_base, 0x4000);
    if (!g_cave)
    {
        plog("The mod could not start, no free memory next to the game");
        return;
    }
    patch_null_list_entry();
    patch_client_aimanager();
    patch_client_sight();
    patch_stuck_blade();
    wa_hook();
    patch_enum_wait();
    tk_hooks();
    sm_hook();
    npm_hook();
    bo_hook();
    hunt_hook();
    tun_hook();
    ns_hook();
    rb_hook();
    tj_hooks();
    fl_hooks();
    ng_hooks();
    ck_hooks();
    sf_hooks();
    gd_hooks();
    vf_hooks();
    patch_host_hands();
    patch_held_attach();
    patch_stash_slot();
    hook_browse();
    flat_mode();
    net_log();
    net_plain();
    hook_net_diag();
    hook_travel_gate();
    mp_init();
    hook_menu();
    full_speed();
    hook_combat();
    tr_trip();
    gs_hook();
    hook_death();
    hook_tick();
    up_start();
}

static FARPROC real(const char* name, WORD ord)
{
    if (!g_real)
    {
        char sys[MAX_PATH], p[MAX_PATH];
        GetSystemDirectoryA(sys, MAX_PATH);
        const char* names[] = {"xinput1_3.dll", "xinput1_4.dll", "xinput9_1_0.dll"};
        for (int k = 0; k < 3 && !g_real; k++)
        {
            snprintf(p, MAX_PATH, "%s\\%s", sys, names[k]);
            g_real = LoadLibraryA(p);
        }
    }
    if (!g_real)
        return NULL;
    FARPROC f = name ? GetProcAddress(g_real, name) : NULL;
    if (!f && ord)
        f = GetProcAddress(g_real, (LPCSTR)(uintptr_t)ord);
    return f;
}

typedef DWORD(WINAPI* fn2)(DWORD, void*);
typedef DWORD(WINAPI* fn3)(DWORD, DWORD, void*);
typedef void(WINAPI* fnE)(BOOL);
typedef DWORD(WINAPI* fnG)(DWORD, GUID*, GUID*);
typedef DWORD(WINAPI* fnB)(DWORD, BYTE, void*);
typedef DWORD(WINAPI* fnK)(DWORD, DWORD, void*);

__declspec(dllexport) DWORD WINAPI XInputGetState(DWORD u, void* s)
{
    fn2 f = (fn2)real("XInputGetState", 2);
    return f ? f(u, s) : ERROR_DEVICE_NOT_CONNECTED;
}

__declspec(dllexport) DWORD WINAPI XInputSetState(DWORD u, void* v)
{
    fn2 f = (fn2)real("XInputSetState", 3);
    return f ? f(u, v) : ERROR_DEVICE_NOT_CONNECTED;
}

__declspec(dllexport) DWORD WINAPI XInputGetCapabilities(DWORD u, DWORD fl, void* c)
{
    fn3 f = (fn3)real("XInputGetCapabilities", 4);
    return f ? f(u, fl, c) : ERROR_DEVICE_NOT_CONNECTED;
}

__declspec(dllexport) void WINAPI XInputEnable(BOOL e)
{
    fnE f = (fnE)real("XInputEnable", 5);
    if (f)
        f(e);
}

__declspec(dllexport) DWORD WINAPI XInputGetDSoundAudioDeviceGuids(DWORD u, GUID* r, GUID* c)
{
    fnG f = (fnG)real("XInputGetDSoundAudioDeviceGuids", 6);
    return f ? f(u, r, c) : ERROR_DEVICE_NOT_CONNECTED;
}

__declspec(dllexport) DWORD WINAPI XInputGetBatteryInformation(DWORD u, BYTE t, void* b)
{
    fnB f = (fnB)real("XInputGetBatteryInformation", 7);
    return f ? f(u, t, b) : ERROR_DEVICE_NOT_CONNECTED;
}

__declspec(dllexport) DWORD WINAPI XInputGetKeystroke(DWORD u, DWORD r, void* k)
{
    fnK f = (fnK)real("XInputGetKeystroke", 8);
    return f ? f(u, r, k) : ERROR_DEVICE_NOT_CONNECTED;
}

__declspec(dllexport) DWORD WINAPI XInputGetStateEx(DWORD u, void* s)
{
    fn2 f = (fn2)real(NULL, 100);
    return f ? f(u, s) : XInputGetState(u, s);
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(h);
        if (c1_guard(h) || sx_guard())
            return TRUE;
        pl_open();
        apply_patches();
    }
    return TRUE;
}
