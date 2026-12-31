// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#include "eos/eos_types.h"
#include "eos/eos_init.h"
#include "eos/eos_connect.h"
#include "eos/eos_lobby.h"
#include "eos/eos_p2p.h"
#include "eos/eos_logging.h"
EOS_DECLARE_FUNC(void) EOS_Platform_Tick(EOS_HPlatform Handle);
EOS_DECLARE_FUNC(EOS_HConnect) EOS_Platform_GetConnectInterface(EOS_HPlatform Handle);
EOS_DECLARE_FUNC(EOS_HLobby) EOS_Platform_GetLobbyInterface(EOS_HPlatform Handle);
EOS_DECLARE_FUNC(EOS_HP2P) EOS_Platform_GetP2PInterface(EOS_HPlatform Handle);

#define EOS_PRODUCT "a51113025a99408e8649f85a8f808d61"
#define EOS_SANDBOX "bf384c980ff642919652167992fdbb5e"
#define EOS_DEPLOY "97e0ea0de1964bb1b15477bf32e81345"
#define EOS_CLIENT "xyza7891Rxt5w4Z8L6WZZmyG0zMWU87k"
#define EOS_BUCKET "TWDSASMULTI"

#define EOS_FUNCS(X)                                                                                                                       \
    X(EOS_Initialize)                                                                                                                      \
    X(EOS_Platform_Create)                                                                                                                 \
    X(EOS_Platform_Tick) X(EOS_Platform_GetConnectInterface) X(EOS_Platform_GetLobbyInterface) X(EOS_Platform_GetP2PInterface)             \
        X(EOS_Logging_SetCallback) X(EOS_Logging_SetLogLevel) X(EOS_EResult_ToString) X(EOS_ProductUserId_ToString)                        \
            X(EOS_ProductUserId_FromString) X(EOS_Connect_CreateDeviceId) X(EOS_Connect_DeleteDeviceId) X(EOS_Connect_Login)               \
                X(EOS_Connect_CreateUser) X(EOS_Connect_AddNotifyAuthExpiration) X(EOS_Lobby_CreateLobby) X(EOS_Lobby_DestroyLobby)        \
                    X(EOS_Lobby_UpdateLobbyModification) X(EOS_Lobby_UpdateLobby) X(EOS_LobbyModification_AddAttribute)                    \
                        X(EOS_LobbyModification_Release) X(EOS_Lobby_CreateLobbySearch) X(EOS_LobbySearch_SetParameter)                    \
                            X(EOS_LobbySearch_Find) X(EOS_LobbySearch_GetSearchResultCount) X(EOS_LobbySearch_CopySearchResultByIndex)     \
                                X(EOS_LobbySearch_Release) X(EOS_LobbyDetails_GetLobbyOwner) X(EOS_LobbyDetails_CopyAttributeByKey)        \
                                    X(EOS_LobbyDetails_Release) X(EOS_Lobby_Attribute_Release) X(EOS_P2P_SetRelayControl)                  \
                                        X(EOS_P2P_GetRelayControl) X(EOS_P2P_SetPortRange) X(EOS_P2P_SendPacket) X(EOS_P2P_ReceivePacket)  \
                                            X(EOS_P2P_AddNotifyPeerConnectionRequest) X(EOS_P2P_AddNotifyPeerConnectionClosed)             \
                                                X(EOS_P2P_AcceptConnection) X(EOS_P2P_CloseConnection) X(EOS_P2P_GetPacketQueueInfo)
#define X(n) static __typeof__(&n) p_##n;
EOS_FUNCS(X)
#undef X

enum
{
    EV_OFF,
    EV_START,
    EV_ONLINE,
    EV_DOWN
};

static volatile LONG ev_state, ev_thread_on, ev_need, ev_full;
static DWORD ev_down_t, ev_start_t;
static EOS_HPlatform ev_plat;
static EOS_HConnect ev_con;
static EOS_HLobby ev_lob;
static EOS_HP2P ev_p2p;
static EOS_ProductUserId ev_me;
static CRITICAL_SECTION ev_cs;
static EOS_P2P_SocketId ev_sock;
static char ev_secret[128];

static volatile LONG ev_host_want, ev_host_gen;
static LONG ev_host_cur;
static int ev_host_busy, ev_host_open, ev_host_n;
static DWORD ev_host_retry, ev_host_upd;
static char ev_host_code[12], ev_host_key[65], ev_lobby_id[72];
static volatile LONG ev_host_p2p, ev_cl_p2p, ev_cl_yes, ev_cl_set;

static volatile LONG ev_find_gen, ev_find_res;
static LONG ev_find_cur;
static char ev_find_code[12], ev_find_key[65];
static EOS_HLobbySearch ev_find_h, ev_cnt_h;
static volatile LONG ev_cl_on, ev_cl_stop;
static USHORT ev_cl_tcp, ev_cl_udp;
static SOCKET ev_cl_ls = INVALID_SOCKET;
static struct sockaddr_in ev_cl_game;
static DWORD ev_cl_idle;

static EOS_HLobbyDetails ev_det;
static volatile LONG ev_cnt_want, ev_cnt_busy, ev_cnt = -1;
static DWORD ev_cnt_t;

typedef struct
{
    int used, auth, live, role;
    EOS_ProductUserId id;
    char ids[40], pid[64];
    SOCKET udp;
    DWORD t;
    int up;
} EvPeer;

typedef struct
{
    int used, peer, eof, dead;
    uint32_t cid;
    SOCKET s;
    USHORT port;
    uint8_t* o;
    size_t on, ocap;
    uint8_t pend[1160];
    int pn;
} EvConn;

#define EV_PEERS 12
#define EV_CONNS 40
#define EV_CHUNK 1100
static EvPeer ev_p[EV_PEERS];
static EvConn ev_c[EV_CONNS];
static uint32_t ev_cid;
static volatile LONG ev_pkts_in, ev_pkts_out;

static uint32_t sh_r(uint32_t x, int n)
{
    return (x >> n) | (x << (32 - n));
}

static void sha256(const uint8_t* d, size_t n, uint8_t* out)
{
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
        0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
        0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
        0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
        0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
        0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint8_t b[128] = {0};
    if (n > 100)
        n = 100;
    memcpy(b, d, n);
    b[n] = 0x80;
    int blocks = n + 9 > 64 ? 2 : 1;
    uint64_t bits = (uint64_t)n * 8;
    for (int i = 0; i < 8; i++)
        b[blocks * 64 - 1 - i] = (uint8_t)(bits >> (8 * i));
    for (int q = 0; q < blocks; q++)
    {
        uint32_t w[64], v[8];
        const uint8_t* p = b + q * 64;
        for (int i = 0; i < 16; i++)
            w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
        for (int i = 16; i < 64; i++)
            w[i] = w[i - 16] + (sh_r(w[i - 15], 7) ^ sh_r(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] +
                   (sh_r(w[i - 2], 17) ^ sh_r(w[i - 2], 19) ^ (w[i - 2] >> 10));
        memcpy(v, h, 32);
        for (int i = 0; i < 64; i++)
        {
            uint32_t t1 = v[7] + (sh_r(v[4], 6) ^ sh_r(v[4], 11) ^ sh_r(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i];
            uint32_t t2 = (sh_r(v[0], 2) ^ sh_r(v[0], 13) ^ sh_r(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            v[7] = v[6];
            v[6] = v[5];
            v[5] = v[4];
            v[4] = v[3] + t1;
            v[3] = v[2];
            v[2] = v[1];
            v[1] = v[0];
            v[0] = t1 + t2;
        }
        for (int i = 0; i < 8; i++)
            h[i] += v[i];
    }
    for (int i = 0; i < 32; i++)
        out[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
}

static void ev_key(const char* code, char* out)
{
    char t[64];
    int l = snprintf(t, sizeof t, "TWDSASMULTI|%s", code);
    for (char* q = t; *q; q++)
        *q = (char)toupper((unsigned char)*q);
    uint8_t h[32];
    sha256((uint8_t*)t, (size_t)l, h);
    for (int i = 0; i < 100000; i++)
    {
        uint8_t m[40];
        memcpy(m, h, 32);
        memcpy(m + 32, "TWDMPKEY", 8);
        sha256(m, 40, h);
    }
    for (int i = 0; i < 32; i++)
        snprintf(out + i * 2, 3, "%02x", h[i]);
}

static const char* ev_rs(EOS_EResult r)
{
    const char* s = p_EOS_EResult_ToString ? p_EOS_EResult_ToString(r) : NULL;
    return s ? s : "?";
}

static int ev_busy_code(EOS_EResult r)
{
    return r == EOS_TooManyRequests || r == EOS_LimitExceeded;
}

static void ev_mark(EOS_EResult r)
{
    InterlockedExchange(&ev_full, ev_busy_code(r));
}

static int ev_secret_file(const wchar_t* p)
{
    FILE* f = _wfopen(p, L"rb");
    if (!f)
        return 0;
    char b[200];
    size_t n = fread(b, 1, sizeof b - 1, f);
    b[n] = 0;
    fclose(f);
    char* s = b;
    if (n >= 3 && (uint8_t)b[0] == 0xEF && (uint8_t)b[1] == 0xBB)
        s += 3;
    while (*s && isspace((unsigned char)*s))
        s++;
    s[strcspn(s, " \t\r\n")] = 0;
    snprintf(ev_secret, sizeof ev_secret, "%s", s);
    SecureZeroMemory(b, sizeof b);
    return strlen(ev_secret) >= 16 && strncmp(ev_secret, "PASTE_", 6) != 0;
}

static int ev_read_secret(void)
{
    wchar_t p[MAX_PATH], doc[MAX_PATH] = {0};
    DWORD n = GetModuleFileNameW(NULL, p, MAX_PATH);
    while (n && p[n - 1] != L'\\')
        n--;
    p[n] = 0;
    if (n + 20 < MAX_PATH)
        wcscat(p, L"TWDMP_EOS.dat");
    if (ev_secret_file(p))
        return 1;
    (void)doc;
    return 0;
}

static int ev_local(void)
{
    static int v = -1;
    if (v < 0)
        v = has_arg("-twdmp_local");
    return v;
}

static void EOS_CALL ev_log(const EOS_LogMessage* m)
{
}

static void ev_down(const char* why, EOS_EResult r)
{
    plog("Epic Online Services, %s failed: %s", why, ev_rs(r));
    ev_mark(r);
    ev_down_t = GetTickCount();
    InterlockedExchange(&ev_state, EV_DOWN);
}

static void ev_online(EOS_ProductUserId id)
{
    char s[40] = {0};
    int32_t n = sizeof s;
    p_EOS_ProductUserId_ToString(id, s, &n);
    ev_me = id;
    InterlockedExchange(&ev_full, 0);
    InterlockedExchange(&ev_state, EV_ONLINE);
    plog("Connected to Epic Online Services");
    InterlockedExchange(&ev_cnt_busy, 1);
    InterlockedExchange(&ev_cnt_want, 1);
}

static void EOS_CALL ev_on_user(const EOS_Connect_CreateUserCallbackInfo* d)
{
    if (d->ResultCode == EOS_Success)
        ev_online(d->LocalUserId);
    else
        ev_down("create user", d->ResultCode);
}

static void EOS_CALL ev_on_login(const EOS_Connect_LoginCallbackInfo* d)
{
    if (d->ResultCode == EOS_Success)
    {
        ev_online(d->LocalUserId);
        return;
    }
    if (d->ResultCode == EOS_InvalidUser && d->ContinuanceToken)
    {
        EOS_Connect_CreateUserOptions o = {0};
        o.ApiVersion = EOS_CONNECT_CREATEUSER_API_LATEST;
        o.ContinuanceToken = d->ContinuanceToken;
        p_EOS_Connect_CreateUser(ev_con, &o, NULL, ev_on_user);
        return;
    }
    ev_down("login", d->ResultCode);
}

static void ev_login(void)
{
    EOS_Connect_Credentials c = {0};
    c.ApiVersion = EOS_CONNECT_CREDENTIALS_API_LATEST;
    c.Type = EOS_ECT_DEVICEID_ACCESS_TOKEN;
    EOS_Connect_UserLoginInfo u = {0};
    u.ApiVersion = EOS_CONNECT_USERLOGININFO_API_LATEST;
    u.DisplayName = "Player";
    EOS_Connect_LoginOptions o = {0};
    o.ApiVersion = EOS_CONNECT_LOGIN_API_LATEST;
    o.Credentials = &c;
    o.UserLoginInfo = &u;
    p_EOS_Connect_Login(ev_con, &o, NULL, ev_on_login);
}

static void EOS_CALL ev_on_device(const EOS_Connect_CreateDeviceIdCallbackInfo* d)
{
    if (d->ResultCode == EOS_Success || d->ResultCode == EOS_DuplicateNotAllowed)
        ev_login();
    else
        ev_down("device id", d->ResultCode);
}

static void ev_device(void)
{
    EOS_Connect_CreateDeviceIdOptions o = {0};
    o.ApiVersion = EOS_CONNECT_CREATEDEVICEID_API_LATEST;
    o.DeviceModel = "PC Windows";
    p_EOS_Connect_CreateDeviceId(ev_con, &o, NULL, ev_on_device);
}

static void EOS_CALL ev_on_expire(const EOS_Connect_AuthExpirationCallbackInfo* d)
{
    (void)d;
    ev_login();
}

static void ev_begin(void)
{
    ev_start_t = GetTickCount();
    InterlockedExchange(&ev_state, EV_START);
    ev_device();
}

static void ev_conn_free(EvConn* c)
{
    if (!c->used)
        return;
    EnterCriticalSection(&ev_cs);
    if (c->s != INVALID_SOCKET)
        closesocket(c->s);
    free(c->o);
    memset(c, 0, sizeof *c);
    c->s = INVALID_SOCKET;
    LeaveCriticalSection(&ev_cs);
}

static void ev_peer_cut(int i)
{
    for (int k = 0; k < EV_CONNS; k++)
        if (ev_c[k].used && ev_c[k].peer == i)
            ev_conn_free(&ev_c[k]);
    if (ev_p[i].udp != INVALID_SOCKET)
    {
        closesocket(ev_p[i].udp);
        ev_p[i].udp = INVALID_SOCKET;
    }
    ev_p[i].live = 0;
}

static void ev_peer_free(int i)
{
    if (!ev_p[i].used)
        return;
    EOS_P2P_CloseConnectionOptions o = {0};
    o.ApiVersion = EOS_P2P_CLOSECONNECTION_API_LATEST;
    o.LocalUserId = ev_me;
    o.RemoteUserId = ev_p[i].id;
    o.SocketId = &ev_sock;
    p_EOS_P2P_CloseConnection(ev_p2p, &o);
    ev_peer_cut(i);
    EnterCriticalSection(&ev_cs);
    memset(&ev_p[i], 0, sizeof ev_p[i]);
    ev_p[i].udp = INVALID_SOCKET;
    LeaveCriticalSection(&ev_cs);
}

static void ev_ids(EOS_ProductUserId id, char* s)
{
    int32_t n = 40;
    memset(s, 0, 40);
    p_EOS_ProductUserId_ToString(id, s, &n);
    s[39] = 0;
}

static int ev_peer_find(EOS_ProductUserId id)
{
    char s[40];
    ev_ids(id, s);
    for (int i = 0; i < EV_PEERS; i++)
        if (ev_p[i].used && !strcmp(ev_p[i].ids, s))
            return i;
    return -1;
}

static SOCKET ev_udp(USHORT to)
{
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET)
        return s;
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(s, (struct sockaddr*)&a, sizeof a))
    {
        closesocket(s);
        return INVALID_SOCKET;
    }
    BOOL off = FALSE;
    DWORD got = 0;
    WSAIoctl(s, 0x9800000C, &off, sizeof off, NULL, 0, &got, NULL, NULL);
    int sz = 1 << 20;
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, (char*)&sz, sizeof sz);
    if (to)
    {
        a.sin_port = htons(to);
        connect(s, (struct sockaddr*)&a, sizeof a);
    }
    u_long nb = 1;
    ioctlsocket(s, FIONBIO, &nb);
    return s;
}

static USHORT ev_port(SOCKET s)
{
    struct sockaddr_in a;
    int l = sizeof a;
    return getsockname(s, (struct sockaddr*)&a, &l) ? 0 : ntohs(a.sin_port);
}

static int ev_peer_add(EOS_ProductUserId id, int role)
{
    int i = ev_peer_find(id);
    if (i < 0)
    {
        for (int k = 0; k < EV_PEERS && i < 0; k++)
            if (!ev_p[k].used)
                i = k;
        if (i < 0)
            for (int k = 0; k < EV_PEERS; k++)
                if (!ev_p[k].auth && ev_p[k].role == 1 && GetTickCount() - ev_p[k].t > 15000)
                {
                    ev_peer_free(k);
                    i = k;
                    break;
                }
        if (i < 0)
            return -1;
        EnterCriticalSection(&ev_cs);
        memset(&ev_p[i], 0, sizeof ev_p[i]);
        ev_p[i].udp = INVALID_SOCKET;
        ev_p[i].id = id;
        ev_p[i].role = role;
        ev_ids(id, ev_p[i].ids);
        ev_p[i].used = 1;
        LeaveCriticalSection(&ev_cs);
    }
    ev_p[i].t = GetTickCount();
    ev_p[i].live = 1;
    if (ev_p[i].udp == INVALID_SOCKET)
    {
        ev_p[i].up = role == 1 ? g_game_udp : 0;
        ev_p[i].udp = ev_udp((USHORT)ev_p[i].up);
    }
    return i;
}

static EOS_EResult ev_send(int peer, uint8_t ch, const void* d, int n)
{
    EOS_P2P_SendPacketOptions o = {0};
    o.ApiVersion = EOS_P2P_SENDPACKET_API_LATEST;
    o.LocalUserId = ev_me;
    o.RemoteUserId = ev_p[peer].id;
    o.SocketId = &ev_sock;
    o.Channel = ch;
    o.DataLengthBytes = (uint32_t)n;
    o.Data = d;
    o.bAllowDelayedDelivery = EOS_TRUE;
    o.Reliability = ch == 1 || ch == 3 ? EOS_PR_ReliableOrdered : EOS_PR_UnreliableUnordered;
    InterlockedIncrement(&ev_pkts_out);
    return p_EOS_P2P_SendPacket(ev_p2p, &o);
}

static int ev_frame(EvConn* c, int type, const uint8_t* d, int n)
{
    if (c->pn)
        return 0;
    memcpy(c->pend, &c->cid, 4);
    c->pend[4] = (uint8_t)type;
    if (n)
        memcpy(c->pend + 5, d, n);
    c->pn = n + 5;
    EOS_EResult r = ev_send(c->peer, 1, c->pend, c->pn);
    if (r == EOS_LimitExceeded)
        return 1;
    c->pn = 0;
    if (r != EOS_Success)
    {
        c->dead = 1;
    }
    return 1;
}

static EvConn* ev_conn_new(int peer, uint32_t cid, SOCKET s)
{
    for (int k = 0; k < EV_CONNS; k++)
        if (!ev_c[k].used)
        {
            EnterCriticalSection(&ev_cs);
            memset(&ev_c[k], 0, sizeof ev_c[k]);
            ev_c[k].peer = peer;
            ev_c[k].cid = cid;
            ev_c[k].s = s;
            ev_c[k].port = ev_port(s);
            ev_c[k].used = 1;
            LeaveCriticalSection(&ev_cs);
            u_long nb = 1;
            ioctlsocket(s, FIONBIO, &nb);
            return &ev_c[k];
        }
    return NULL;
}

static void ev_flush(EvConn* c)
{
    while (c->on)
    {
        int r = send(c->s, (char*)c->o, c->on > 65536 ? 65536 : (int)c->on, 0);
        if (r <= 0)
        {
            if (WSAGetLastError() != WSAEWOULDBLOCK)
            {
                c->dead = 1;
                c->on = 0;
            }
            return;
        }
        memmove(c->o, c->o + r, c->on - r);
        c->on -= r;
    }
    if (c->eof == 1)
    {
        shutdown(c->s, SD_SEND);
        c->eof = 2;
    }
}

static void ev_on_frame(int peer, const uint8_t* d, uint32_t n)
{
    if (n < 5)
        return;
    uint32_t cid;
    memcpy(&cid, d, 4);
    int type = d[4];
    d += 5;
    n -= 5;
    EvConn* c = NULL;
    int cnt = 0;
    for (int k = 0; k < EV_CONNS; k++)
        if (ev_c[k].used && ev_c[k].peer == peer)
        {
            cnt++;
            if (ev_c[k].cid == cid)
                c = &ev_c[k];
        }
    if (type == 1)
    {
        if (ev_p[peer].role != 1 || c || cnt >= 6)
            return;
        SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        struct sockaddr_in a = {0};
        a.sin_family = AF_INET;
        a.sin_port = htons((USHORT)g_mp_port);
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        struct sockaddr_in me = {0};
        me.sin_family = AF_INET;
        me.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (s == INVALID_SOCKET)
            return;
        if (bind(s, (struct sockaddr*)&me, sizeof me) || !(c = ev_conn_new(peer, cid, s)))
        {
            closesocket(s);
            return;
        }
        u_long nb = 0;
        ioctlsocket(s, FIONBIO, &nb);
        if (connect(s, (struct sockaddr*)&a, sizeof a))
        {
            ev_frame(c, 3, NULL, 0);
            c->dead = 1;
            return;
        }
        nb = 1;
        ioctlsocket(s, FIONBIO, &nb);
        return;
    }
    if (!c)
        return;
    if (type == 2 && !c->eof)
    {
        if (c->on + n > c->ocap)
        {
            size_t nc = c->ocap ? c->ocap * 2 : 16384;
            while (nc < c->on + n)
                nc *= 2;
            uint8_t* q = nc <= 64u * 1024 * 1024 ? (uint8_t*)realloc(c->o, nc) : NULL;
            if (!q)
            {
                c->dead = 1;
                return;
            }
            c->o = q;
            c->ocap = nc;
        }
        memcpy(c->o + c->on, d, n);
        c->on += n;
        ev_flush(c);
    }
    else if (type == 3 && !c->eof)
    {
        c->eof = 1;
        ev_flush(c);
    }
}

static void EOS_CALL ev_on_req(const EOS_P2P_OnIncomingConnectionRequestInfo* d)
{
    if (!ev_host_open || !d->SocketId || strcmp(d->SocketId->SocketName, ev_sock.SocketName))
        return;
    char s[40];
    ev_ids(d->RemoteUserId, s);
    if (ev_peer_add(d->RemoteUserId, 1) < 0)
    {
        return;
    }
    EOS_P2P_AcceptConnectionOptions o = {0};
    o.ApiVersion = EOS_P2P_ACCEPTCONNECTION_API_LATEST;
    o.LocalUserId = ev_me;
    o.RemoteUserId = d->RemoteUserId;
    o.SocketId = &ev_sock;
    ev_rs(p_EOS_P2P_AcceptConnection(ev_p2p, &o));
}

static void EOS_CALL ev_on_closed(const EOS_P2P_OnRemoteConnectionClosedInfo* d)
{
    int i = ev_peer_find(d->RemoteUserId);
    if (i < 0)
        return;
    if (ev_p[i].live && d->Reason == EOS_CCR_ClosedByPeer)
        ev_p[i].t = GetTickCount() - (ev_p[i].role == 1 ? 11000 : 16000);
    if (ev_p[i].role == 1)
        ev_peer_cut(i);
    else
        for (int k = 0; k < EV_CONNS; k++)
            if (ev_c[k].used && ev_c[k].peer == i)
                ev_conn_free(&ev_c[k]);
}

static void ev_socket_name(const char* key)
{
    memset(&ev_sock, 0, sizeof ev_sock);
    ev_sock.ApiVersion = EOS_P2P_SOCKETID_API_LATEST;
    snprintf(ev_sock.SocketName, sizeof ev_sock.SocketName, "TWDMP%.24s", key + 16);
}

#include "voice.c"

static int ev_relay(int direct)
{
    EOS_P2P_SetRelayControlOptions rc = {EOS_P2P_SETRELAYCONTROL_API_LATEST, direct ? EOS_RC_AllowRelays : EOS_RC_ForceRelays};
    EOS_EResult r = p_EOS_P2P_SetRelayControl(ev_p2p, &rc);
    EOS_P2P_GetRelayControlOptions gc = {EOS_P2P_GETRELAYCONTROL_API_LATEST};
    EOS_ERelayControl now = EOS_RC_AllowRelays;
    int ok = r == EOS_Success && p_EOS_P2P_GetRelayControl(ev_p2p, &gc, &now) == EOS_Success && now == rc.RelayControl;
    return ok;
}

static void ev_attr(EOS_HLobbyModification m, const char* k, const char* s, int64_t v)
{
    EOS_Lobby_AttributeData a = {0};
    a.ApiVersion = EOS_LOBBY_ATTRIBUTEDATA_API_LATEST;
    a.Key = k;
    if (s)
    {
        a.Value.AsUtf8 = s;
        a.ValueType = EOS_AT_STRING;
    }
    else
    {
        a.Value.AsInt64 = v;
        a.ValueType = EOS_AT_INT64;
    }
    EOS_LobbyModification_AddAttributeOptions o = {0};
    o.ApiVersion = EOS_LOBBYMODIFICATION_ADDATTRIBUTE_API_LATEST;
    o.Attribute = &a;
    o.Visibility = EOS_LAT_PUBLIC;
    EOS_EResult r = p_EOS_LobbyModification_AddAttribute(m, &o);
}

static volatile LONG ev_quit;
static int ev_gone;

static void ev_destroy(const char* id)
{
    EOS_Lobby_DestroyLobbyOptions o = {0};
    o.ApiVersion = EOS_LOBBY_DESTROYLOBBY_API_LATEST;
    o.LocalUserId = ev_me;
    o.LobbyId = id;
    extern void EOS_CALL ev_on_destroy(const EOS_Lobby_DestroyLobbyCallbackInfo* d);
    p_EOS_Lobby_DestroyLobby(ev_lob, &o, NULL, ev_on_destroy);
}

void EOS_CALL ev_on_destroy(const EOS_Lobby_DestroyLobbyCallbackInfo* d)
{
    ev_gone = 1;
}

static void EOS_CALL ev_on_update(const EOS_Lobby_UpdateLobbyCallbackInfo* d)
{
    int first = (int)(intptr_t)d->ClientData;
    if (first)
    {
        ev_host_busy = 0;
        if (d->ResultCode != EOS_Success && d->ResultCode != EOS_NoChange)
        {
            ev_mark(d->ResultCode);
            ev_destroy(ev_lobby_id);
            ev_lobby_id[0] = 0;
            ev_host_retry = GetTickCount();
            return;
        }
        ev_host_open = 1;
        InterlockedExchange(&ev_full, 0);
        plog("Server is open, players can join with the code");
    }
}

static void ev_publish(int first)
{
    EOS_Lobby_UpdateLobbyModificationOptions mo = {0};
    mo.ApiVersion = EOS_LOBBY_UPDATELOBBYMODIFICATION_API_LATEST;
    mo.LocalUserId = ev_me;
    mo.LobbyId = ev_lobby_id;
    EOS_HLobbyModification m = NULL;
    EOS_EResult r = p_EOS_Lobby_UpdateLobbyModification(ev_lob, &mo, &m);
    if (r != EOS_Success || !m)
    {
        if (first)
        {
            ev_host_busy = 0;
            ev_destroy(ev_lobby_id);
            ev_lobby_id[0] = 0;
            ev_host_retry = GetTickCount();
        }
        return;
    }
    char me[40];
    ev_ids(ev_me, me);
    ev_host_n = g_lb_n + 1;
    if (first)
    {
        ev_attr(m, "KEY", ev_host_key, 0);
        ev_attr(m, "HOST", me, 0);
        ev_attr(m, "NET", ev_host_p2p ? "P2P" : "RELAY", 0);
    }
    ev_attr(m, "N", NULL, ev_host_n);
    EOS_Lobby_UpdateLobbyOptions o = {0};
    o.ApiVersion = EOS_LOBBY_UPDATELOBBY_API_LATEST;
    o.LobbyModificationHandle = m;
    p_EOS_Lobby_UpdateLobby(ev_lob, &o, (void*)(intptr_t)first, ev_on_update);
    p_EOS_LobbyModification_Release(m);
}

static void EOS_CALL ev_on_create(const EOS_Lobby_CreateLobbyCallbackInfo* d)
{
    if (d->ResultCode != EOS_Success && vo_rtc && !ev_busy_code(d->ResultCode))
    {
        vo_rtc = 0;
        ev_host_busy = 0;
        ev_host_retry = 0;
        plog("Voice chat is not available (%s), opening the server without it", ev_rs(d->ResultCode));
        return;
    }
    if (d->ResultCode != EOS_Success)
    {
        ev_host_busy = 0;
        ev_host_retry = GetTickCount();
        ev_mark(d->ResultCode);
        plog("Could not open the server: %s", ev_rs(d->ResultCode));
        return;
    }
    snprintf(ev_lobby_id, sizeof ev_lobby_id, "%s", d->LobbyId);
    ev_publish(1);
}

static void ev_host_stop(void)
{
    for (int i = 0; i < EV_PEERS; i++)
        if (ev_p[i].used && ev_p[i].role == 1)
            ev_peer_free(i);
    if (ev_lobby_id[0])
        ev_destroy(ev_lobby_id);
    ev_lobby_id[0] = 0;
    ev_host_open = 0;
    if (vo_rtc)
        vo_leave();
    ev_relay(0);
}

static void ev_host_step(DWORD now)
{
    if (ev_host_busy)
        return;
    if (ev_host_cur != ev_host_gen || !ev_host_want)
    {
        if (ev_lobby_id[0] || ev_host_open)
            ev_host_stop();
        ev_host_cur = ev_host_gen;
        ev_host_retry = 0;
        if (!ev_host_want)
            return;
        char code[12];
        EnterCriticalSection(&ev_cs);
        snprintf(code, sizeof code, "%s", ev_host_code);
        LeaveCriticalSection(&ev_cs);
        ev_key(code, ev_host_key);
    }
    if (ev_host_open)
    {
        if (g_lb_n + 1 != ev_host_n && now - ev_host_upd > 3000)
        {
            ev_host_upd = now;
            ev_publish(0);
        }
        return;
    }
    if (ev_host_retry && now - ev_host_retry < 10000)
        return;
    ev_socket_name(ev_host_key);
    if (!ev_relay(ev_host_p2p) && !ev_host_p2p)
    {
        ev_host_retry = now;
        return;
    }
    EOS_Lobby_CreateLobbyOptions o = {0};
    o.ApiVersion = EOS_LOBBY_CREATELOBBY_API_LATEST;
    o.LocalUserId = ev_me;
    o.MaxLobbyMembers = 5;
    o.PermissionLevel = EOS_LPL_PUBLICADVERTISED;
    o.bPresenceEnabled = EOS_FALSE;
    o.bAllowInvites = EOS_FALSE;
    o.BucketId = EOS_BUCKET;
    o.bDisableHostMigration = EOS_TRUE;
    o.bEnableRTCRoom = vo_rtc ? EOS_TRUE : EOS_FALSE;
    o.LocalRTCOptions = vo_rtc ? vo_local() : NULL;
    ev_host_busy = 1;
    p_EOS_Lobby_CreateLobby(ev_lob, &o, NULL, ev_on_create);
}

static EOS_EResult ev_search(EOS_HLobbySearch* out, const char* k, const char* v, uint32_t max, void* cd, EOS_LobbySearch_OnFindCallback cb)
{
    EOS_Lobby_CreateLobbySearchOptions c = {0};
    c.ApiVersion = EOS_LOBBY_CREATELOBBYSEARCH_API_LATEST;
    c.MaxResults = max;
    EOS_EResult r = p_EOS_Lobby_CreateLobbySearch(ev_lob, &c, out);
    if (r != EOS_Success)
        return r;
    EOS_Lobby_AttributeData a = {0};
    a.ApiVersion = EOS_LOBBY_ATTRIBUTEDATA_API_LATEST;
    a.Key = k;
    a.Value.AsUtf8 = v;
    a.ValueType = EOS_AT_STRING;
    EOS_LobbySearch_SetParameterOptions p = {0};
    p.ApiVersion = EOS_LOBBYSEARCH_SETPARAMETER_API_LATEST;
    p.Parameter = &a;
    p.ComparisonOp = EOS_CO_EQUAL;
    r = p_EOS_LobbySearch_SetParameter(*out, &p);
    if (r != EOS_Success)
    {
        p_EOS_LobbySearch_Release(*out);
        *out = NULL;
        return r;
    }
    EOS_LobbySearch_FindOptions f = {0};
    f.ApiVersion = EOS_LOBBYSEARCH_FIND_API_LATEST;
    f.LocalUserId = ev_me;
    p_EOS_LobbySearch_Find(*out, &f, cd, cb);
    return EOS_Success;
}

static uint32_t ev_results(EOS_HLobbySearch h)
{
    EOS_LobbySearch_GetSearchResultCountOptions o = {EOS_LOBBYSEARCH_GETSEARCHRESULTCOUNT_API_LATEST};
    return p_EOS_LobbySearch_GetSearchResultCount(h, &o);
}

static EOS_HLobbyDetails ev_result(EOS_HLobbySearch h, uint32_t i)
{
    EOS_LobbySearch_CopySearchResultByIndexOptions o = {EOS_LOBBYSEARCH_COPYSEARCHRESULTBYINDEX_API_LATEST, i};
    EOS_HLobbyDetails d = NULL;
    return p_EOS_LobbySearch_CopySearchResultByIndex(h, &o, &d) == EOS_Success ? d : NULL;
}

static EOS_Lobby_Attribute* ev_get(EOS_HLobbyDetails d, const char* k)
{
    EOS_LobbyDetails_CopyAttributeByKeyOptions o = {EOS_LOBBYDETAILS_COPYATTRIBUTEBYKEY_API_LATEST, k};
    EOS_Lobby_Attribute* a = NULL;
    return p_EOS_LobbyDetails_CopyAttributeByKey(d, &o, &a) == EOS_Success ? a : NULL;
}

static int ev_client_open(EOS_ProductUserId host)
{
    ev_cl_ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(ev_cl_ls, (struct sockaddr*)&a, sizeof a) || listen(ev_cl_ls, 8))
    {
        closesocket(ev_cl_ls);
        ev_cl_ls = INVALID_SOCKET;
        return 0;
    }
    u_long nb = 1;
    ioctlsocket(ev_cl_ls, FIONBIO, &nb);
    int i = ev_peer_add(host, 2);
    if (i < 0 || ev_p[i].udp == INVALID_SOCKET)
    {
        closesocket(ev_cl_ls);
        ev_cl_ls = INVALID_SOCKET;
        return 0;
    }
    memset(&ev_cl_game, 0, sizeof ev_cl_game);
    ev_cl_tcp = ev_port(ev_cl_ls);
    ev_cl_udp = ev_port(ev_p[i].udp);
    ev_cl_idle = 0;
    InterlockedExchange(&ev_cl_on, 1);
    plog("Connected to the host");
    return 1;
}

static void ev_client_close(void)
{
    if (!ev_cl_on)
        return;
    if (vo_rtc)
        vo_leave();
    if (ev_det)
    {
        p_EOS_LobbyDetails_Release(ev_det);
        ev_det = NULL;
    }
    InterlockedExchange(&ev_cl_on, 0);
    if (ev_cl_ls != INVALID_SOCKET)
    {
        closesocket(ev_cl_ls);
        ev_cl_ls = INVALID_SOCKET;
    }
    for (int i = 0; i < EV_PEERS; i++)
        if (ev_p[i].used && ev_p[i].role == 2)
            ev_peer_free(i);
}

static void EOS_CALL ev_on_find(const EOS_LobbySearch_FindCallbackInfo* d)
{
    LONG gen = (LONG)(intptr_t)d->ClientData;
    LONG res = 3;
    if (gen != ev_find_gen)
    {
        if (ev_find_h)
        {
            p_EOS_LobbySearch_Release(ev_find_h);
            ev_find_h = NULL;
        }
        return;
    }
    ev_mark(d->ResultCode);
    if (d->ResultCode == EOS_Success || d->ResultCode == EOS_NotFound)
    {
        res = 2;
        uint32_t n = d->ResultCode == EOS_Success ? ev_results(ev_find_h) : 0;
        if (n)
        {
            EOS_HLobbyDetails det = ev_result(ev_find_h, 0);
            if (det)
            {
                EOS_LobbyDetails_GetLobbyOwnerOptions oo = {EOS_LOBBYDETAILS_GETLOBBYOWNER_API_LATEST};
                EOS_ProductUserId own = p_EOS_LobbyDetails_GetLobbyOwner(det, &oo);
                if (!own)
                {
                    EOS_Lobby_Attribute* a = ev_get(det, "HOST");
                    if (a)
                    {
                        if (a->Data && a->Data->ValueType == EOS_AT_STRING)
                            own = p_EOS_ProductUserId_FromString(a->Data->Value.AsUtf8);
                        p_EOS_Lobby_Attribute_Release(a);
                    }
                }
                {
                    EOS_Lobby_Attribute* a = ev_get(det, "NET");
                    int p2p = a && a->Data && a->Data->ValueType == EOS_AT_STRING && !strcmp(a->Data->Value.AsUtf8, "P2P");
                    if (a)
                        p_EOS_Lobby_Attribute_Release(a);
                    InterlockedExchange(&ev_cl_p2p, p2p);
                    if (p2p && !ev_cl_set)
                    {
                        res = 5;
                        own = NULL;
                    }
                    else if (!ev_relay(p2p && ev_cl_yes) && !(p2p && ev_cl_yes))
                        own = NULL;
                }
                if (own && own != ev_me)
                {
                    ev_socket_name(ev_find_key);
                    res = ev_client_open(own) ? 1 : 3;
                }
                if (res == 1)
                    ev_det = det;
                else
                    p_EOS_LobbyDetails_Release(det);
            }
        }
    }
    else if (ev_busy_code(d->ResultCode))
        res = 4;
    if (ev_find_h)
    {
        p_EOS_LobbySearch_Release(ev_find_h);
        ev_find_h = NULL;
    }
    InterlockedExchange(&ev_find_res, res);
}

static void ev_find_step(void)
{
    if (ev_find_cur == ev_find_gen || ev_find_h)
        return;
    LONG g = ev_find_gen;
    ev_find_cur = g;
    char code[12];
    EnterCriticalSection(&ev_cs);
    snprintf(code, sizeof code, "%s", ev_find_code);
    LeaveCriticalSection(&ev_cs);
    char key[65];
    ev_key(code, key);
    if (ev_cl_on && !strcmp(key, ev_find_key))
    {
        ev_cl_idle = 0;
        InterlockedExchange(&ev_find_res, 1);
        return;
    }
    ev_client_close();
    snprintf(ev_find_key, sizeof ev_find_key, "%s", key);
    EOS_EResult r = ev_search(&ev_find_h, "KEY", ev_find_key, 1, (void*)(intptr_t)g, ev_on_find);
    if (r != EOS_Success)
    {
        InterlockedExchange(&ev_find_res, 3);
    }
}

static void EOS_CALL ev_on_count(const EOS_LobbySearch_FindCallbackInfo* d)
{
    ev_mark(d->ResultCode);
    InterlockedExchange(&ev_cnt, d->ResultCode == EOS_Success || d->ResultCode == EOS_NotFound ? 1 : -1);
    p_EOS_LobbySearch_Release(ev_cnt_h);
    ev_cnt_h = NULL;
    ev_cnt_t = GetTickCount();
    InterlockedExchange(&ev_cnt_busy, 0);
}

static void ev_count_step(void)
{
    if (!ev_cnt_want || ev_cnt_h)
        return;
    InterlockedExchange(&ev_cnt_want, 0);
    if (ev_cnt_t && ev_cnt >= 0 && GetTickCount() - ev_cnt_t < 5000)
    {
        InterlockedExchange(&ev_cnt_busy, 0);
        return;
    }
    EOS_EResult r = ev_search(&ev_cnt_h, EOS_LOBBY_SEARCH_BUCKET_ID, EOS_BUCKET, 1, NULL, ev_on_count);
    if (r != EOS_Success)
    {
        InterlockedExchange(&ev_cnt, -1);
        InterlockedExchange(&ev_cnt_busy, 0);
    }
}

#include "talk.c"
static int join_busy(void);

typedef struct
{
    char n[40];
    uint8_t v[4];
} EvVit;

static EvVit ev_vm, ev_vs[8];
static volatile DWORD ev_vt[8], ev_vmt;

static void ev_vit_put(const EvVit* q, const char* skip)
{
    EvVit e = *q;
    e.n[39] = 0;
    if (!e.n[0] || (skip && skip[0] && !strcmp(e.n, skip)))
        return;
    int f = -1;
    DWORD now = GetTickCount();
    for (int i = 0; i < 8; i++)
        if (!strcmp(ev_vs[i].n, e.n))
            f = i;
    for (int i = 0; i < 8 && f < 0; i++)
        if (!ev_vs[i].n[0] || now - ev_vt[i] > 5000)
            f = i;
    if (f < 0)
        return;
    ev_vs[f] = e;
    ev_vt[f] = now;
}

static void ev_vit_send(DWORD now)
{
    static DWORD t;
    if (now - t < 200)
        return;
    t = now;
    int host = 0, any = 0;
    for (int i = 0; i < EV_PEERS; i++)
        if (ev_p[i].used && ev_p[i].live)
        {
            any = 1;
            if (ev_p[i].role == 1)
                host = 1;
        }
    if (!any)
        return;
    EvVit l[9];
    int n = 0;
    if (ev_vm.n[0] && now - ev_vmt < 3000)
        l[n++] = ev_vm;
    if (host)
        for (int i = 0; i < 8; i++)
            if (ev_vs[i].n[0] && now - ev_vt[i] < 2000)
                l[n++] = ev_vs[i];
    if (!n)
        return;
    uint8_t b[1 + sizeof l];
    b[0] = 9;
    memcpy(b + 1, l, n * sizeof(EvVit));
    for (int i = 0; i < EV_PEERS; i++)
        if (ev_p[i].used && ev_p[i].live && (ev_p[i].role == 2 || ev_p[i].auth))
            ev_send(i, 2, b, 1 + n * (int)sizeof(EvVit));
}

static void ev_give(int i, uint8_t* b, uint32_t n)
{
    if (ev_p[i].role == 1)
    {
        if (!ev_p[i].auth)
            return;
        int gp = g_game_udp;
        if (ev_p[i].up != gp)
        {
            struct sockaddr_in a = {0};
            a.sin_family = AF_INET;
            a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            a.sin_port = htons((USHORT)gp);
            if (!connect(ev_p[i].udp, (struct sockaddr*)&a, sizeof a))
                ev_p[i].up = gp;
        }
        send(ev_p[i].udp, (char*)b, (int)n, 0);
    }
    else if (ev_cl_game.sin_port)
        sendto(ev_p[i].udp, (char*)b, (int)n, 0, (struct sockaddr*)&ev_cl_game, sizeof ev_cl_game);
}

typedef struct
{
    uint8_t kind, seq;
    uint16_t room;
    uint32_t key;
    float x, h[3];
    int16_t q[3][4], d[2][3];
} EvPs;

#define PS_Q 256
static EvPs ps_out[8];
static volatile LONG ps_oh, ps_ot;

static struct
{
    EvPs p;
    LARGE_INTEGER t;
} ps_in[PS_Q];

static volatile LONG ps_ih, ps_it, ps_cin, ps_cout;

static uint32_t ps_key(const char* s)
{
    uint32_t h = 2166136261u;
    for (; *s; s++)
        h = (h ^ (uint8_t)*s) * 16777619u;
    return h;
}

static void ps_run(void)
{
    for (int k = 0; ps_ot < ps_oh && k < 8; k++)
    {
        EvPs e = ps_out[ps_ot & 7];
        InterlockedIncrement(&ps_ot);
        for (int i = 0; i < EV_PEERS; i++)
            if (ev_p[i].used && ev_p[i].live && (ev_p[i].role == 2 || ev_p[i].auth))
            {
                ev_send(i, 2, &e, (int)sizeof e);
                InterlockedIncrement(&ps_cout);
            }
    }
}

static void ps_take(int from, const uint8_t* b)
{
    EvPs e;
    memcpy(&e, b, sizeof e);
    if (!(e.x >= 1 && e.x < 1.0625f))
        return;
    for (int i = 0; i < 3; i++)
        if (!(fabsf(e.h[i]) < 2000000.f))
            return;
    if (ev_p[from].role == 1)
    {
        if (!ev_p[from].auth)
            return;
        for (int i = 0; i < EV_PEERS; i++)
            if (i != from && ev_p[i].used && ev_p[i].live && ev_p[i].role == 1 && ev_p[i].auth)
                ev_send(i, 2, &e, (int)sizeof e);
    }
    LONG h = ps_ih;
    if (h - ps_it >= PS_Q)
        return;
    ps_in[h & (PS_Q - 1)].p = e;
    QueryPerformanceCounter(&ps_in[h & (PS_Q - 1)].t);
    InterlockedIncrement(&ps_ih);
    InterlockedIncrement(&ps_cin);
}

static void ev_receive(void)
{
    static uint8_t b[EOS_P2P_MAX_PACKET_SIZE + 32];
    for (int k = 0; k < 400; k++)
    {
        EOS_P2P_ReceivePacketOptions o = {0};
        o.ApiVersion = EOS_P2P_RECEIVEPACKET_API_LATEST;
        o.LocalUserId = ev_me;
        o.MaxDataSizeBytes = EOS_P2P_MAX_PACKET_SIZE;
        EOS_ProductUserId from = NULL;
        EOS_P2P_SocketId sk;
        uint8_t ch = 0;
        uint32_t n = 0;
        if (p_EOS_P2P_ReceivePacket(ev_p2p, &o, &from, &sk, &ch, b, &n) != EOS_Success)
            return;
        InterlockedIncrement(&ev_pkts_in);
        int i = ev_peer_find(from);
        if (i < 0 || !ev_p[i].live || strcmp(sk.SocketName, ev_sock.SocketName))
            continue;
        ev_p[i].t = GetTickCount();
        if (ch == 1)
        {
            ev_on_frame(i, b, n);
            continue;
        }
        if (ch == 3)
        {
            if (ev_p[i].role == 2 || ev_p[i].auth)
                tk_got(i, b, n);
            continue;
        }
        if (ch == 2 && n == sizeof(EvPs) && b[0] == 10)
        {
            if (ev_p[i].role == 2 || ev_p[i].auth)
                ps_take(i, b);
            continue;
        }
        if (ch == 2 && n > 1 && b[0] == 9 && (n - 1) % sizeof(EvVit) == 0)
        {
            if (ev_p[i].role == 1)
            {
                if (ev_p[i].auth && n == 1 + sizeof(EvVit))
                    ev_vit_put((EvVit*)(b + 1), ev_vm.n);
            }
            else
                for (uint32_t k2 = 0; k2 < (n - 1) / sizeof(EvVit) && k2 < 9; k2++)
                    ev_vit_put((EvVit*)(b + 1 + k2 * sizeof(EvVit)), ev_vm.n);
            continue;
        }
        if (ch != 0 || !n)
            continue;
        ev_give(i, b, n);
    }
}

static void ev_local_io(void)
{
    static uint8_t b[4096];
    fd_set fd;
    FD_ZERO(&fd);
    int any = 0;
    if (ev_cl_ls != INVALID_SOCKET)
    {
        FD_SET(ev_cl_ls, &fd);
        any = 1;
    }
    for (int i = 0; i < EV_PEERS; i++)
        if (ev_p[i].used && ev_p[i].udp != INVALID_SOCKET)
        {
            FD_SET(ev_p[i].udp, &fd);
            any = 1;
        }
    EOS_P2P_GetPacketQueueInfoOptions qo = {EOS_P2P_GETPACKETQUEUEINFO_API_LATEST};
    EOS_P2P_PacketQueueInfo qi = {0};
    int room = p_EOS_P2P_GetPacketQueueInfo(ev_p2p, &qo, &qi) != EOS_Success || qi.OutgoingPacketQueueCurrentSizeBytes < 262144;
    for (int k = 0; k < EV_CONNS; k++)
        if (ev_c[k].used && !ev_c[k].pn && !ev_c[k].dead && room)
        {
            FD_SET(ev_c[k].s, &fd);
            any = 1;
        }
    if (!any)
    {
        Sleep(2);
        return;
    }
    struct timeval tv = {0, 2000};
    if (select(0, &fd, NULL, NULL, &tv) <= 0)
        FD_ZERO(&fd);
    if (ev_cl_ls != INVALID_SOCKET && FD_ISSET(ev_cl_ls, &fd))
    {
        SOCKET s = accept(ev_cl_ls, NULL, NULL);
        int h = -1;
        for (int i = 0; i < EV_PEERS; i++)
            if (ev_p[i].used && ev_p[i].role == 2)
                h = i;
        if (s != INVALID_SOCKET)
        {
            EvConn* c = h >= 0 ? ev_conn_new(h, ++ev_cid, s) : NULL;
            if (c)
                ev_frame(c, 1, NULL, 0);
            else
                closesocket(s);
        }
    }
    for (int i = 0; i < EV_PEERS; i++)
    {
        if (!ev_p[i].used || ev_p[i].udp == INVALID_SOCKET || !FD_ISSET(ev_p[i].udp, &fd))
            continue;
        for (int q = 0; q < 200; q++)
        {
            struct sockaddr_in a;
            int al = sizeof a;
            int r = recvfrom(ev_p[i].udp, (char*)b, sizeof b, 0, (struct sockaddr*)&a, &al);
            if (r <= 0)
            {
                if (r < 0 && WSAGetLastError() == WSAECONNRESET)
                    continue;
                break;
            }
            if (ev_p[i].role == 2)
                ev_cl_game = a;
            if (r > EOS_P2P_MAX_PACKET_SIZE)
            {
                static int once;
                continue;
            }
            ev_send(i, 0, b, r);
        }
    }
    for (int k = 0; k < EV_CONNS; k++)
    {
        EvConn* c = &ev_c[k];
        if (!c->used)
            continue;
        if (c->pn)
        {
            EOS_EResult r = ev_send(c->peer, 1, c->pend, c->pn);
            if (r == EOS_LimitExceeded)
                continue;
            c->pn = 0;
            if (r != EOS_Success)
                c->dead = 1;
        }
        if (c->dead)
        {
            ev_conn_free(c);
            continue;
        }
        if (c->on || c->eof == 1)
            ev_flush(c);
        if (!FD_ISSET(c->s, &fd))
            continue;
        for (int q = 0; q < 48 && !c->pn && !c->dead; q++)
        {
            int r = recv(c->s, (char*)b, EV_CHUNK, 0);
            if (r > 0)
            {
                ev_frame(c, 2, b, r);
                continue;
            }
            if (r < 0 && WSAGetLastError() == WSAEWOULDBLOCK)
                break;
            ev_frame(c, 3, NULL, 0);
            c->dead = 1;
        }
        if (c->dead && !c->pn)
            ev_conn_free(c);
    }
}

static int ev_load(void)
{
    char p[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, p, MAX_PATH);
    while (n && p[n - 1] != '\\')
        n--;
    p[n] = 0;
    strncat(p, "EOSSDK-Win64-Shipping.dll", MAX_PATH - strlen(p) - 1);
    HMODULE h = LoadLibraryExA(p, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!h)
    {
        plog("EOSSDK-Win64-Shipping.dll could not be loaded (error %lu)", GetLastError());
        return 0;
    }
#define X(n)                                                                                                                               \
    if (!(p_##n = (__typeof__(p_##n))(void*)GetProcAddress(h, #n)))                                                                        \
    {                                                                                                                                      \
        return 0;                                                                                                                          \
    }
    EOS_FUNCS(X)
#undef X
    EOS_InitializeOptions i = {0};
    i.ApiVersion = EOS_INITIALIZE_API_LATEST;
    i.ProductName = "TWDSASMULTI";
    i.ProductVersion = TWDMP_VERSION;
    EOS_EResult r = p_EOS_Initialize(&i);
    if (r != EOS_Success && r != EOS_AlreadyConfigured)
    {
        return 0;
    }
    p_EOS_Logging_SetCallback(ev_log);
    p_EOS_Logging_SetLogLevel(EOS_LC_ALL_CATEGORIES, EOS_LOG_Error);
    EOS_Platform_Options o = {0};
    o.ApiVersion = EOS_PLATFORM_OPTIONS_API_LATEST;
    o.ProductId = EOS_PRODUCT;
    o.SandboxId = EOS_SANDBOX;
    o.DeploymentId = EOS_DEPLOY;
    o.ClientCredentials.ClientId = EOS_CLIENT;
    o.ClientCredentials.ClientSecret = ev_secret;
    o.Flags = EOS_PF_DISABLE_OVERLAY;
    vo_rtc = vo_load(h);
    if (vo_rtc)
    {
        o.RTCOptions = vo_options();
        if (!o.RTCOptions)
            vo_rtc = 0;
    }
    ev_plat = p_EOS_Platform_Create(&o);
    if (!ev_plat && vo_rtc)
    {
        vo_rtc = 0;
        o.RTCOptions = NULL;
        ev_plat = p_EOS_Platform_Create(&o);
    }
    SecureZeroMemory(ev_secret, sizeof ev_secret);
    if (!ev_plat)
    {
        return 0;
    }
    ev_con = p_EOS_Platform_GetConnectInterface(ev_plat);
    ev_lob = p_EOS_Platform_GetLobbyInterface(ev_plat);
    ev_p2p = p_EOS_Platform_GetP2PInterface(ev_plat);
    if (vo_rtc)
    {
        EOS_HRTC rh = p_EOS_Platform_GetRTCInterface(ev_plat);
        vo_h = rh;
        vo_a = rh ? p_EOS_RTC_GetAudioInterface(rh) : NULL;
        if (!vo_a)
            vo_rtc = 0;
    }
    EOS_P2P_SetRelayControlOptions rc = {EOS_P2P_SETRELAYCONTROL_API_LATEST, EOS_RC_ForceRelays};
    r = p_EOS_P2P_SetRelayControl(ev_p2p, &rc);
    EOS_P2P_GetRelayControlOptions gc = {EOS_P2P_GETRELAYCONTROL_API_LATEST};
    EOS_ERelayControl now = EOS_RC_AllowRelays;
    if (r != EOS_Success || p_EOS_P2P_GetRelayControl(ev_p2p, &gc, &now) != EOS_Success || now != EOS_RC_ForceRelays)
    {
        return 0;
    }
    EOS_P2P_SetPortRangeOptions pr = {0};
    pr.ApiVersion = EOS_P2P_SETPORTRANGE_API_LATEST;
    r = p_EOS_P2P_SetPortRange(ev_p2p, &pr);
    EOS_Connect_AddNotifyAuthExpirationOptions ao = {EOS_CONNECT_ADDNOTIFYAUTHEXPIRATION_API_LATEST};
    p_EOS_Connect_AddNotifyAuthExpiration(ev_con, &ao, NULL, ev_on_expire);
    return 1;
}

static void ev_notify(void)
{
    static EOS_ProductUserId for_id;
    if (for_id == ev_me)
        return;
    for_id = ev_me;
    EOS_P2P_AddNotifyPeerConnectionRequestOptions a = {0};
    a.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONREQUEST_API_LATEST;
    a.LocalUserId = ev_me;
    p_EOS_P2P_AddNotifyPeerConnectionRequest(ev_p2p, &a, NULL, ev_on_req);
    EOS_P2P_AddNotifyPeerConnectionClosedOptions c = {0};
    c.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONCLOSED_API_LATEST;
    c.LocalUserId = ev_me;
    p_EOS_P2P_AddNotifyPeerConnectionClosed(ev_p2p, &c, NULL, ev_on_closed);
}

static volatile LONG ev_kick_n;
static char ev_kick[8][40];

static void ev_kick_step(void)
{
    if (!ev_kick_n)
        return;
    char k[8][40];
    int n;
    EnterCriticalSection(&ev_cs);
    n = ev_kick_n;
    memcpy(k, ev_kick, sizeof k);
    ev_kick_n = 0;
    LeaveCriticalSection(&ev_cs);
    for (int q = 0; q < n; q++)
        vo_kick(k[q]);
    for (int q = 0; q < n; q++)
        for (int i = 0; i < EV_PEERS; i++)
            if (ev_p[i].used && ev_p[i].role == 1 && !strcmp(ev_p[i].ids, k[q]))
            {
                ev_peer_free(i);
            }
}

static void lobby_lost(const char* pu);
static void ev_alive(DWORD now)
{
    static DWORD t;
    if (now - t < 1000)
        return;
    DWORD gap = t ? now - t : 0;
    t = now;
    for (int i = 0; i < EV_PEERS; i++)
    {
        if (!ev_p[i].used || !ev_p[i].live)
            continue;
        uint8_t b = 7;
        ev_send(i, 2, &b, 1);
        if (gap > 3000 || !ev_p[i].t)
        {
            ev_p[i].t = now;
            continue;
        }
        if (ev_p[i].role == 1 && ev_p[i].auth && now - ev_p[i].t > 15000)
        {
            char s[40];
            snprintf(s, 40, "%s", ev_p[i].ids);
            plog("No answer from a player for 15 seconds, removing them");
            ev_peer_free(i);
            lobby_lost(s);
        }
        else if (ev_p[i].role == 2 && g_client && now - ev_p[i].t > 20000)
        {
            plog("The connection to the host is gone");
            ev_client_close();
            InterlockedExchange(&g_route_lost, 1);
            return;
        }
    }
}

static DWORD WINAPI ev_thread(void* u)
{
    (void)u;
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    for (int i = 0; i < EV_PEERS; i++)
        ev_p[i].udp = INVALID_SOCKET;
    for (int i = 0; i < EV_CONNS; i++)
        ev_c[i].s = INVALID_SOCKET;
    if (!ev_read_secret())
    {
        plog("TWDMP_EOS.dat is missing, multiplayer is not available");
        ev_down_t = GetTickCount();
        InterlockedExchange(&ev_state, EV_DOWN);
        InterlockedExchange(&ev_find_res, 3);
        InterlockedExchange(&ev_cnt_busy, 0);
        InterlockedExchange(&ev_thread_on, 0);
        return 0;
    }
    if (!ev_load())
    {
        ev_down_t = GetTickCount();
        InterlockedExchange(&ev_state, EV_DOWN);
        InterlockedExchange(&ev_find_res, 3);
        InterlockedExchange(&ev_cnt_busy, 0);
        return 0;
    }
    timeBeginPeriod(1);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    ev_begin();
    for (;;)
    {
        DWORD now = GetTickCount();
        p_EOS_Platform_Tick(ev_plat);
        if (ev_quit)
        {
            if (ev_quit == 1)
            {
                ev_gone = 0;
                int host = ev_lobby_id[0] != 0;
                InterlockedExchange(&ev_host_want, 0);
                if (host)
                    ev_host_stop();
                ev_client_close();
                for (int k = 0; k < 60 && (k < 15 || (host && !ev_gone)); k++)
                {
                    Sleep(15);
                    p_EOS_Platform_Tick(ev_plat);
                }
                plog(host ? "The game is closing, the server is closed" : "The game is closing");
                InterlockedExchange(&ev_quit, 2);
            }
            Sleep(20);
            continue;
        }
        if (ev_state == EV_START && now - ev_start_t > 25000)
            ev_down("login", EOS_TimedOut);
        if (ev_state == EV_DOWN)
        {
            if (ev_find_cur != ev_find_gen)
            {
                ev_find_cur = ev_find_gen;
                if (now - ev_down_t < 5000)
                    InterlockedExchange(&ev_find_res, ev_full ? 4 : 3);
                else
                {
                    ev_find_cur--;
                    ev_begin();
                }
            }
            else if (ev_cnt_want)
            {
                InterlockedExchange(&ev_cnt, -1);
                InterlockedExchange(&ev_cnt_want, 0);
                InterlockedExchange(&ev_cnt_busy, 0);
                if (now - ev_down_t >= 1000)
                    ev_begin();
            }
            else if (ev_host_want && now - ev_down_t > 15000)
                ev_begin();
            Sleep(20);
            continue;
        }
        if (ev_state != EV_ONLINE)
        {
            Sleep(10);
            continue;
        }
        ev_notify();
        ev_kick_step();
        ev_host_step(now);
        ev_find_step();
        ev_count_step();
        vo_step(now);
        ps_run();
        ev_receive();
        ev_alive(now);
        ev_vit_send(now);
        tk_net();
        if (ev_cl_on)
        {
            if (join_busy() || g_join_state == 8 || g_client)
                ev_cl_idle = 0;
            else if (!ev_cl_idle)
                ev_cl_idle = now;
            else if (now - ev_cl_idle > 5000)
                ev_client_close();
        }
        if (ev_cl_on || ev_host_open)
            ev_local_io();
        else
            Sleep(15);
        static DWORD st;
        if (now - st > 30000)
        {
            st = now;
        }
    }
}

static void eos_init_cs(void)
{
    static int d;
    if (!d)
    {
        d = 1;
        InitializeCriticalSection(&ev_cs);
    }
}

static void eos_wake(void)
{
    if (ev_local())
        return;
    if (!InterlockedExchange(&ev_thread_on, 1))
    {
        if (ev_state == EV_DOWN)
            InterlockedExchange(&ev_state, EV_OFF);
        CreateThread(NULL, 0, ev_thread, NULL, 0, NULL);
    }
}

static void eos_host_open(const char* code)
{
    if (ev_local())
        return;
    EnterCriticalSection(&ev_cs);
    snprintf(ev_host_code, sizeof ev_host_code, "%s", code);
    LeaveCriticalSection(&ev_cs);
    InterlockedExchange(&ev_host_p2p, g_slot >= 1 && g_slot <= 6 && g_ss[g_slot].net);
    InterlockedIncrement(&ev_host_gen);
    InterlockedExchange(&ev_host_want, 1);
    eos_wake();
}

static void ev_bye(void)
{
    if (ev_state != EV_ONLINE || !(ev_host_open || ev_cl_on) || InterlockedCompareExchange(&ev_quit, 1, 0))
        return;
    for (int i = 0; i < 150 && ev_quit != 2; i++)
        Sleep(10);
}

static void WINAPI h_pqm(int c)
{
    ev_bye();
    o_pqm(c);
}

static void WINAPI h_exitp(UINT c)
{
    ev_bye();
    o_exitp(c);
}

static BOOL WINAPI h_termp(HANDLE h, UINT c)
{
    if (GetProcessId(h) == GetCurrentProcessId())
        ev_bye();
    return o_termp(h, c);
}

static void eos_host_close(void)
{
    InterlockedExchange(&ev_host_want, 0);
}

static int eos_host_state(void)
{
    return ev_local() || ev_host_open ? 1 : ev_full ? 4 : ev_state == EV_DOWN ? 3 : 0;
}

static int eos_join_prepare(const char* code, LONG gen)
{
    if (ev_local())
        return 0;
    EnterCriticalSection(&ev_cs);
    snprintf(ev_find_code, sizeof ev_find_code, "%s", code);
    LeaveCriticalSection(&ev_cs);
    InterlockedExchange(&ev_find_res, 0);
    InterlockedIncrement(&ev_find_gen);
    eos_wake();
    for (int i = 0; i < 400; i++)
    {
        LONG r = ev_find_res;
        if (r == 1)
            return 0;
        if (r == 5)
        {
            InterlockedExchange(&g_np_ask, 1);
            for (int k = 0; gen == g_join_gen && g_np_ask != 3 && !(g_np_ask == 1 && k > 80) && k < 6000; k++)
                Sleep(100);
            if (gen != g_join_gen)
                return 2;
            InterlockedExchange(&g_np_ask, 0);
            InterlockedExchange(&ev_cl_set, 1);
            plog("Joining a P2P server %s", ev_cl_yes ? "directly" : "through the relay");
            return eos_join_prepare(code, gen);
        }
        if (r == 2)
            return 6;
        if (r == 3)
            return 11;
        if (r == 4)
            return 12;
        if (gen != g_join_gen)
            return 2;
        Sleep(100);
    }
    return 11;
}

static int eos_tcp_port(void)
{
    return ev_local() ? 7778 : ev_cl_on ? ev_cl_tcp : 0;
}

static int eos_udp_port(void)
{
    return ev_local() || !ev_cl_on ? 7777 : ev_cl_udp;
}

static int eos_conn_who(SOCKET c, char* ids, char* pid, int* auth)
{
    ids[0] = pid[0] = 0;
    *auth = 0;
    struct sockaddr_in a;
    int l = sizeof a;
    if (getpeername(c, (struct sockaddr*)&a, &l))
        return 0;
    USHORT p = ntohs(a.sin_port);
    int hit = 0;
    EnterCriticalSection(&ev_cs);
    for (int k = 0; k < EV_CONNS; k++)
        if (ev_c[k].used && ev_c[k].port == p)
        {
            EvPeer* q = &ev_p[ev_c[k].peer];
            snprintf(ids, 40, "%s", q->ids);
            snprintf(pid, 64, "%s", q->pid);
            *auth = q->auth;
            hit = 1;
        }
    LeaveCriticalSection(&ev_cs);
    return hit;
}

static void eos_conn_auth(const char* ids, const char* pid)
{
    if (!ids[0])
        return;
    EnterCriticalSection(&ev_cs);
    for (int i = 0; i < EV_PEERS; i++)
        if (ev_p[i].used && !strcmp(ev_p[i].ids, ids))
        {
            snprintf(ev_p[i].pid, sizeof ev_p[i].pid, "%s", pid);
            ev_p[i].auth = 1;
        }
    LeaveCriticalSection(&ev_cs);
}

static void eos_drop(const char* ids)
{
    if (!ids[0])
        return;
    EnterCriticalSection(&ev_cs);
    if (ev_kick_n < 8)
    {
        snprintf(ev_kick[ev_kick_n], 40, "%s", ids);
        ev_kick_n++;
    }
    LeaveCriticalSection(&ev_cs);
}

static DWORD ev_try_t;

static void eos_status_ask(void)
{
    InterlockedExchange(&ev_cnt_busy, 1);
    InterlockedExchange(&ev_cnt_want, 1);
    eos_wake();
}

static int eos_try_left(void)
{
    DWORD e = GetTickCount() - ev_try_t;
    return ev_try_t && e < 10000 ? (int)((10999 - e) / 1000) : 0;
}

static void eos_try(void)
{
    if (eos_try_left())
        return;
    ev_try_t = GetTickCount();
    eos_status_ask();
}
