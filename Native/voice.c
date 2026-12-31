// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static volatile int en_on;
static volatile int g_ptt_vr;
#include <mmsystem.h>
#include "eos/eos_rtc.h"
#include "eos/eos_rtc_audio.h"
#include "eos/eos_rtc_data.h"
#include "eos/Windows/eos_Windows.h"
EOS_DECLARE_FUNC(EOS_HRTC) EOS_Platform_GetRTCInterface(EOS_HPlatform Handle);
#define VO_FUNCS(X)                                                                                                                        \
    X(EOS_Platform_GetRTCInterface)                                                                                                        \
    X(EOS_RTC_GetAudioInterface)                                                                                                           \
    X(EOS_RTCAudio_SendAudio) X(EOS_RTCAudio_UpdateSending) X(EOS_RTCAudio_AddNotifyAudioBeforeSend)                                       \
        X(EOS_RTCAudio_RemoveNotifyAudioBeforeSend) X(EOS_RTCAudio_AddNotifyAudioBeforeRender)                                             \
            X(EOS_RTCAudio_RemoveNotifyAudioBeforeRender) X(EOS_Lobby_JoinLobby) X(EOS_Lobby_LeaveLobby) X(EOS_Lobby_KickMember)           \
                X(EOS_Lobby_GetRTCRoomName) X(EOS_Lobby_IsRTCRoomConnected) X(EOS_RTCAudio_AddNotifyParticipantUpdated)                    \
                    X(EOS_RTCAudio_RemoveNotifyParticipantUpdated) X(EOS_RTC_AddNotifyParticipantStatusChanged)                            \
                        X(EOS_RTC_RemoveNotifyParticipantStatusChanged) X(EOS_RTCAudio_UpdateReceiving)                                    \
                            X(EOS_RTCAudio_UpdateParticipantVolume) X(EOS_RTCAudio_QueryInputDevicesInformation)                           \
                                X(EOS_RTCAudio_GetInputDevicesCount) X(EOS_RTCAudio_CopyInputDeviceInformationByIndex)                     \
                                    X(EOS_RTCAudio_InputDeviceInformation_Release) X(EOS_RTCAudio_SetInputDeviceSettings)                  \
                                        X(EOS_RTC_GetDataInterface) X(EOS_RTCData_AddNotifyDataReceived)                                   \
                                            X(EOS_RTCData_RemoveNotifyDataReceived) X(EOS_RTCData_SendData) X(EOS_RTCData_UpdateSending)   \
                                                X(EOS_RTCData_UpdateReceiving)
#define X(n) static __typeof__(&n) p_##n;
VO_FUNCS(X)
#undef X
#define VO_RING 24000
#define VO_NEAR 200.0f
#define VO_FAR 2500.0f
#define VO_AIR 0.85f

typedef struct
{
    int used, play;
    EOS_ProductUserId id;
    char ids[40];
    int16_t r[VO_RING];
    volatile LONG w, rd;
    float g, rg, hp, lp, px, pl, pr, open, shape, b1, b2;
    float lvl;
    DWORD t;
    volatile DWORD walk;
    int radio;
} VoP;

typedef struct
{
    char ids[40], name[40];
    float d, pan, back;
} VoM;

static VoP vo_p[8];
static VoM vo_m[8];
static int vo_mn;
static CRITICAL_SECTION vo_cs;
static int vo_rtc;
static EOS_HRTCAudio vo_a;
static char vo_lobby[72], vo_room[256];
static int vo_up, vo_mine, vo_join_busy, vo_tries;
static DWORD vo_t, vo_join_t;
static EOS_NotificationId vo_ns, vo_nr, vo_np, vo_nj, vo_nm;
static EOS_HRTC vo_h;
static volatile LONG vo_sending = -1, vo_thread_on, vo_sent, vo_got, vo_tones, vo_empty, vo_solo, vo_moved, vo_watching;

static volatile int g_walkie, g_walk_on;
static EOS_HRTCData vo_data;
static EOS_NotificationId vo_nd;
static volatile LONG g_beep_want;

static void vo_beep(int up)
{
    (void)up;
    InterlockedExchange(&g_beep_want, 1);
}

static int vo_load(HMODULE h)
{
    InitializeCriticalSection(&vo_cs);
#define X(n)                                                                                                                               \
    if (!(p_##n = (__typeof__(p_##n))(void*)GetProcAddress(h, #n)))                                                                        \
    {                                                                                                                                      \
        plog("Voice chat is not available, %s is missing", #n);                                                                            \
        return 0;                                                                                                                          \
    }
    VO_FUNCS(X)
#undef X
    return 1;
}

static const EOS_Platform_RTCOptions* vo_options(void)
{
    static char u[MAX_PATH * 3];
    static EOS_Windows_RTCOptions w;
    static EOS_Platform_RTCOptions o;
    wchar_t p[MAX_PATH], f[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, p, MAX_PATH);
    while (n && p[n - 1] != L'\\')
        n--;
    p[n] = 0;
    if (n + 80 > MAX_PATH)
        return NULL;
    wcscat(p, L"..\\..\\..\\Engine\\Binaries\\ThirdParty\\Windows\\XAudio2_9\\x64\\xaudio2_9redist.dll");
    if (!GetFullPathNameW(p, MAX_PATH, f, NULL) || GetFileAttributesW(f) == INVALID_FILE_ATTRIBUTES)
    {
        return NULL;
    }
    WideCharToMultiByte(CP_UTF8, 0, f, -1, u, sizeof u, NULL, NULL);
    w.ApiVersion = EOS_WINDOWS_RTCOPTIONS_API_LATEST;
    w.XAudio29DllPath = u;
    o.ApiVersion = EOS_PLATFORM_RTCOPTIONS_API_LATEST;
    o.PlatformSpecificOptions = &w;
    o.BackgroundMode = EOS_RTCBM_KeepRoomsAlive;
    return &o;
}

static const EOS_Lobby_LocalRTCOptions* vo_local(void)
{
    static EOS_Lobby_LocalRTCOptions l;
    l.ApiVersion = EOS_LOBBY_LOCALRTCOPTIONS_API_LATEST;
    l.Flags = EOS_RTC_JOINROOMFLAGS_ENABLE_DATACHANNEL;
    l.bUseManualAudioInput = EOS_FALSE;
    l.bUseManualAudioOutput = EOS_TRUE;
    l.bLocalAudioDeviceInputStartsMuted = EOS_TRUE;
    return &l;
}

static int vo_in_game(void)
{
    return g_client || g_hosting || g_solo;
}

static VoP* vo_slot(EOS_ProductUserId id)
{
    for (int i = 0; i < 8; i++)
        if (vo_p[i].used && vo_p[i].id == id)
            return &vo_p[i];
    char s[40];
    int32_t n = sizeof s;
    memset(s, 0, sizeof s);
    p_EOS_ProductUserId_ToString(id, s, &n);
    VoP* q = NULL;
    for (int i = 0; i < 8; i++)
        if (vo_p[i].used && !strcmp(vo_p[i].ids, s))
        {
            vo_p[i].id = id;
            return &vo_p[i];
        }
    for (int i = 0; i < 8 && !q; i++)
        if (!vo_p[i].used)
            q = &vo_p[i];
    for (int i = 0; i < 8 && !q; i++)
        if (GetTickCount() - vo_p[i].t > 60000)
            q = &vo_p[i];
    if (!q)
        return NULL;
    memset(q, 0, sizeof *q);
    q->id = id;
    snprintf(q->ids, sizeof q->ids, "%s", s);
    q->t = GetTickCount();
    q->used = 1;
    return q;
}

static void vo_push(VoP* q, const int16_t* f, uint32_t n, uint32_t ch, uint32_t rate)
{
    if (!ch || ch > 8 || rate < 8000 || rate > 96000 || n > rate)
        return;
    uint32_t out = (uint32_t)((uint64_t)n * 48000 / rate);
    LONG fill = q->w - q->rd;
    if (fill < 0 || fill > VO_RING - (LONG)out - 1)
    {
        q->rd = q->w;
        fill = 0;
    }
    for (uint32_t i = 0; i < out; i++)
    {
        uint32_t k = (uint32_t)((uint64_t)i * rate / 48000);
        if (k >= n)
            k = n - 1;
        int s = 0;
        for (uint32_t c = 0; c < ch; c++)
            s += f[k * ch + c];
        q->r[(uint32_t)(q->w + (LONG)i) % VO_RING] = (int16_t)(s / (int)ch);
    }
    InterlockedExchangeAdd(&q->w, (LONG)out);
    q->t = GetTickCount();
}

static void EOS_CALL vo_render(const EOS_RTCAudio_AudioBeforeRenderCallbackInfo* d)
{
    if (!d->Buffer || !d->Buffer->Frames || !d->ParticipantId)
    {
        InterlockedIncrement(&vo_empty);
        return;
    }
    InterlockedIncrement(&vo_got);
    InterlockedExchange(&vo_solo, 1);
    EnterCriticalSection(&vo_cs);
    VoP* q = vo_slot(d->ParticipantId);
    if (q)
        vo_push(q, d->Buffer->Frames, d->Buffer->FramesCount, d->Buffer->Channels, d->Buffer->SampleRate);
    LeaveCriticalSection(&vo_cs);
}

static volatile LONG vo_mixed;

static void EOS_CALL vo_render_all(const EOS_RTCAudio_AudioBeforeRenderCallbackInfo* d)
{
    InterlockedIncrement(&vo_mixed);
    if (!d->Buffer || !d->Buffer->Frames || vo_solo)
        return;
    EnterCriticalSection(&vo_cs);
    VoP* q = &vo_p[0];
    if (strcmp(q->ids, "mix"))
    {
        memset(q, 0, sizeof *q);
        strcpy(q->ids, "mix");
        q->used = 1;
    }
    vo_push(q, d->Buffer->Frames, d->Buffer->FramesCount, d->Buffer->Channels, d->Buffer->SampleRate);
    LeaveCriticalSection(&vo_cs);
}

static float g_mic_lvl;
static volatile DWORD g_mic_at;

static void EOS_CALL vo_before_send(const EOS_RTCAudio_AudioBeforeSendCallbackInfo* d)
{
    if (!d->Buffer || !d->Buffer->Frames)
        return;
    int on = vo_sending == 1 && vo_in_game() && !g_dead_me, m = g_me.mic;
    uint32_t n = d->Buffer->FramesCount * d->Buffer->Channels;
    if (!on)
    {
        memset(d->Buffer->Frames, 0, n * 2);
        g_mic_lvl = 0;
        return;
    }
    InterlockedIncrement(&vo_sent);
    g_mic_at = GetTickCount();
    {
        double e = 0;
        for (uint32_t i = 0; i < n; i++)
            e += (double)d->Buffer->Frames[i] * d->Buffer->Frames[i];
        float r = n ? (float)sqrt(e / n) : 0;
        g_mic_lvl += (r - g_mic_lvl) * 0.3f;
    }
    if (m != 100)
        for (uint32_t i = 0; i < n; i++)
        {
            int s = d->Buffer->Frames[i] * m / 100;
            d->Buffer->Frames[i] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
        }
}

typedef struct
{
    char ids[40];
    int on;
    DWORD t;
} VoS;

static VoS vo_s[8];
static char vo_last[40];

static void vo_speak(const char* ids, int on)
{
    EnterCriticalSection(&vo_cs);
    int f = -1;
    for (int i = 0; i < 8; i++)
        if (!strcmp(vo_s[i].ids, ids))
            f = i;
    for (int i = 0; i < 8 && f < 0; i++)
        if (!vo_s[i].ids[0] || (!vo_s[i].on && GetTickCount() - vo_s[i].t > 60000))
            f = i;
    if (f >= 0)
    {
        snprintf(vo_s[f].ids, 40, "%s", ids);
        vo_s[f].on = on;
        vo_s[f].t = GetTickCount();
        if (on)
            snprintf(vo_last, 40, "%s", ids);
    }
    LeaveCriticalSection(&vo_cs);
}

static float vo_dist(const char* ids)
{
    if (g_solo)
        return -1;
    for (int k = 0; k < vo_mn; k++)
        if (!strcmp(vo_m[k].ids, ids))
            return vo_m[k].d;
    return -1;
}

static void vo_side(const char* ids, float* l, float* r)
{
    *l = *r = 1;
    if (g_solo)
        return;
    for (int k = 0; k < vo_mn; k++)
        if (!strcmp(vo_m[k].ids, ids))
        {
            float p = vo_m[k].pan, b = 1 - 0.15f * vo_m[k].back;
            *l = (p > 0 ? 1 - 0.75f * p : 1) * b;
            *r = (p < 0 ? 1 + 0.75f * p : 1) * b;
        }
}

static void vo_gain(float d, float* g, float* r)
{
    if (d < 0)
    {
        *g = 0.7f;
        *r = 0;
        return;
    }
    if (d <= VO_NEAR)
    {
        *g = 1;
        *r = 0;
        return;
    }
    float t = d >= VO_FAR ? 0 : 1 - (d - VO_NEAR) / (VO_FAR - VO_NEAR);
    *g = t * sqrtf(t);
    *r = 0;
}

static void vo_mix(int16_t* out, int n)
{
    static float m[1920];
    if (n > 960)
        n = 960;
    memset(m, 0, sizeof m);
    EnterCriticalSection(&vo_cs);
    int live = vo_in_game();
    float vol = g_me.vvol / 100.0f;
    for (int i = 0; i < 8; i++)
    {
        VoP* q = &vo_p[i];
        if (!q->used)
            continue;
        int whole = !strcmp(q->ids, "mix");
        if (whole && vo_solo)
        {
            q->used = 0;
            q->ids[0] = 0;
            continue;
        }
        LONG fill = q->w - q->rd;
        if (!q->play)
        {
            if (fill >= 1920)
                q->play = 1;
            else
                continue;
        }
        if (fill < n)
        {
            q->play = 0;
            q->lvl *= 0.9f;
            q->open *= 0.6f;
            continue;
        }
        if (fill > 9600)
            q->rd = q->w - 1920;
        float d = whole ? -1 : vo_dist(q->ids);
        float tg, tr;
        vo_gain(d, &tg, &tr);
        if (whole)
            tg = 1;
        if (en_on)
            tg = tr = 0;
        int air = q->walk && (int)(GetTickCount() - q->walk) < 700 && !whole;
        if (air != q->radio)
        {
            q->radio = air;
            if (live && !g_walkie && !g_dead_me)
                vo_beep(air);
        }
        if (air && !g_walkie && !g_dead_me)
            tr = VO_AIR;
        if (!live)
            tg = tr = 0;
        float sl, sr;
        vo_side(q->ids, &sl, &sr);
        if (q->pl == 0 && q->pr == 0)
        {
            q->pl = sl;
            q->pr = sr;
        }
        double e = 0, el = 0, eh = 0;
        for (int k = 0; k < n; k++)
        {
            float s = q->r[(uint32_t)(q->rd + k) % VO_RING];
            q->g += (tg * vol - q->g) * 0.002f;
            q->rg += (tr * vol - q->rg) * 0.002f;
            q->hp = 0.93f * (q->hp + s - q->px);
            q->px = s;
            q->lp += (q->hp - q->lp) * 0.32f;
            q->b1 += (s - q->b1) * 0.088f;
            q->b2 += (s - q->b2) * 0.23f;
            float hb = s - q->b2;
            el += q->b1 * q->b1;
            eh += hb * hb;
            q->pl += (sl - q->pl) * 0.001f;
            q->pr += (sr - q->pr) * 0.001f;
            float nv = s * q->g, fv = q->lp * 1.3f * q->rg, o = nv + fv;
            m[k * 2] += nv * q->pl + fv;
            m[k * 2 + 1] += nv * q->pr + fv;
            e += o * o;
        }
        q->rd += n;
        q->lvl = (float)sqrt(e / n);
        double rms = sqrt((el + eh) / n);
        float want = rms < 60 ? 0 : (float)((20 * log10(rms / 32768) + 48) / 30);
        want = want < 0 ? 0 : want > 1 ? 1 : want;
        q->open += (want - q->open) * (want > q->open ? 0.5f : 0.22f);
        float sh = el + eh > 1 ? (float)(eh * 2.5 / (el + eh * 2.5)) : 0.5f;
        q->shape += (sh - q->shape) * 0.3f;
    }
    LeaveCriticalSection(&vo_cs);
    for (int k = 0; k < n * 2; k++)
    {
        float s = m[k];
        if (s > 26000)
            s = 26000 + (s - 26000) * 0.2f;
        if (s < -26000)
            s = -26000 + (s + 26000) * 0.2f;
        int v = (int)s;
        out[k] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
}

#include "audiodev.c"
static char vo_hs[160];
static volatile LONG vo_hs_want;
static wchar_t vo_out[256];

static HWAVEOUT vo_open(WAVEHDR* h, int16_t b[6][960], HANDLE ev)
{
    WAVEFORMATEX f = {WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0};
    HWAVEOUT wo = NULL;
    UINT dev = vo_out[0] ? ad_wave(vo_out) : WAVE_MAPPER;
    MMRESULT r = waveOutOpen(&wo, dev, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT);
    if (r && dev != WAVE_MAPPER)
        r = waveOutOpen(&wo, dev = WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT);
    if (r)
        return NULL;
    for (int i = 0; i < 6; i++)
    {
        memset(&h[i], 0, sizeof h[i]);
        h[i].lpData = (LPSTR)b[i];
        h[i].dwBufferLength = 1920;
        waveOutPrepareHeader(wo, &h[i], sizeof h[i]);
        h[i].dwFlags |= WHDR_DONE;
    }
    return wo;
}

static void vo_shut(HWAVEOUT wo, WAVEHDR* h)
{
    if (!wo)
        return;
    waveOutReset(wo);
    for (int i = 0; i < 6; i++)
        waveOutUnprepareHeader(wo, &h[i], sizeof h[i]);
    waveOutClose(wo);
}

static int vo_follow(void)
{
    wchar_t id[256];
    char nm[160];
    int def;
    if (g_me.outdev[0])
    {
        static AdDev d[8];
        int n = ad_list(eRender, d, 8);
        for (int i = 0; i < n; i++)
            if (!strcmp(d[i].name, g_me.outdev))
            {
                if (!wcscmp(d[i].id, vo_out))
                    return 0;
                wcscpy(vo_out, d[i].id);
                EnterCriticalSection(&vo_cs);
                snprintf(vo_hs, sizeof vo_hs, "%s", d[i].name);
                LeaveCriticalSection(&vo_cs);
                InterlockedExchange(&vo_hs_want, 1);
                return 1;
            }
    }
    if (!ad_find(vo_out, id, nm, sizeof nm, &def) || !wcscmp(id, vo_out))
        return 0;
    wcscpy(vo_out, id);
    EnterCriticalSection(&vo_cs);
    snprintf(vo_hs, sizeof vo_hs, "%s", def ? "" : nm);
    LeaveCriticalSection(&vo_cs);
    InterlockedExchange(&vo_hs_want, 1);
    return 1;
}

static DWORD WINAPI vo_watch(void* u)
{
    (void)u;
    while (vo_up)
    {
        for (int i = 0; i < 10 && vo_up; i++)
            Sleep(500);
        if (vo_up && vo_follow())
            InterlockedExchange(&vo_moved, 1);
    }
    InterlockedExchange(&vo_watching, 0);
    return 0;
}

static volatile LONG mm_on;
static volatile LONG mm_again;
static volatile LONG mm_n;

static int mm_hear(IMMDevice* d)
{
    IAudioClient* c = NULL;
    IAudioCaptureClient* k = NULL;
    WAVEFORMATEX* f = NULL;
    int ran = 0;
    static const IID ci = {0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}},
                     ki = {0xC8ADBD64, 0xE71E, 0x48A0, {0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17}};
    if (FAILED(IMMDevice_Activate(d, &ci, CLSCTX_ALL, NULL, (void**)&c)) || !c)
        return 0;
    if (SUCCEEDED(IAudioClient_GetMixFormat(c, &f)) && f &&
        SUCCEEDED(IAudioClient_Initialize(c, AUDCLNT_SHAREMODE_SHARED, 0, 2000000, 0, f, NULL)) &&
        SUCCEEDED(IAudioClient_GetService(c, &ki, (void**)&k)) && k && SUCCEEDED(IAudioClient_Start(c)))
    {
        ran = 1;
        int fl = f->wBitsPerSample == 32 && (f->wFormatTag == 3 || f->wFormatTag == 0xFFFE);
        DWORD said = GetTickCount();
        float top = 0;
        while (vo_up && !InterlockedExchange(&mm_again, 0))
        {
            Sleep(20);
            UINT32 n = 0;
            double e = 0;
            int c2 = 0, bad = 0;
            for (;;)
            {
                if (FAILED(IAudioCaptureClient_GetNextPacketSize(k, &n)))
                {
                    bad = 1;
                    break;
                }
                if (!n)
                    break;
                BYTE* b = NULL;
                DWORD g = 0;
                if (FAILED(IAudioCaptureClient_GetBuffer(k, &b, &n, &g, NULL, NULL)))
                {
                    bad = 1;
                    break;
                }
                if (b && !(g & AUDCLNT_BUFFERFLAGS_SILENT))
                    for (UINT32 i = 0; i < n; i++)
                    {
                        float s = fl                        ? ((float*)b)[i * f->nChannels] * 32768
                                  : f->wBitsPerSample == 16 ? ((int16_t*)b)[i * f->nChannels]
                                                            : 0;
                        e += (double)s * s;
                    }
                c2 += n;
                IAudioCaptureClient_ReleaseBuffer(k, n);
            }
            if (bad)
                break;
            if (!c2)
                continue;
            float r = (float)sqrt(e / c2);
            if (r > top)
                top = r;
            InterlockedIncrement(&mm_n);
            int on = vo_sending == 1 && vo_in_game() && !g_dead_me;
            if (GetTickCount() - g_mic_at > 400)
            {
                if (on)
                    g_mic_lvl += (r - g_mic_lvl) * .3f;
                else
                    g_mic_lvl = 0;
            }
            if (GetTickCount() - said > 15000)
            {
                said = GetTickCount();
                top = 0;
            }
        }
        IAudioClient_Stop(c);
    }
    if (k)
        IAudioCaptureClient_Release(k);
    if (f)
        CoTaskMemFree(f);
    IAudioClient_Release(c);
    return ran;
}

static DWORD WINAPI mm_thread(void* u)
{
    (void)u;
    HRESULT co = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    int bad = 0;
    while (vo_up)
    {
        static AdDev l[8];
        char want[160], nm[80] = "Windows default";
        EnterCriticalSection(&vo_cs);
        strcpy(want, vo_hs);
        LeaveCriticalSection(&vo_cs);
        if (g_me.indev[0])
            snprintf(want, sizeof want, "%s", g_me.indev);
        int n = ad_list(eCapture, l, 8), at = -1;
        for (int i = 0; i < n && want[0] && at < 0; i++)
            if (strstr(l[i].name, want) || strstr(want, l[i].name))
                at = i;
        IMMDeviceEnumerator* e = NULL;
        IMMDevice* d = NULL;
        InterlockedExchange(&mm_again, 0);
        if (SUCCEEDED(CoCreateInstance(&ad_enum_c, NULL, CLSCTX_ALL, &ad_enum_i, (void**)&e)) && e)
        {
            if (at >= 0)
            {
                IMMDeviceEnumerator_GetDevice(e, l[at].id, &d);
                snprintf(nm, sizeof nm, "%s", l[at].name);
            }
            if (!d)
                IMMDeviceEnumerator_GetDefaultAudioEndpoint(e, eCapture, eConsole, &d);
        }
        int ok = d ? mm_hear(d) : 0;
        if (d)
            IMMDevice_Release(d);
        if (e)
            IMMDeviceEnumerator_Release(e);
        if (!ok && bad++ < 3)
            plog("The microphone could not be opened");
        if (!ok)
            g_mic_lvl = 0;
        for (int i = 0; i < (ok ? 1 : 10) && vo_up; i++)
            Sleep(500);
    }
    if (SUCCEEDED(co))
        CoUninitialize();
    InterlockedExchange(&mm_on, 0);
    return 0;
}

static void mm_start(void)
{
    if (InterlockedExchange(&mm_on, 1))
        return;
    HANDLE h = CreateThread(NULL, 0, mm_thread, NULL, 0, NULL);
    if (h)
        CloseHandle(h);
    else
        InterlockedExchange(&mm_on, 0);
}

static DWORD WINAPI vo_thread(void* u)
{
    (void)u;
    static int16_t b[6][960];
    static WAVEHDR h[6];
    HWAVEOUT wo = NULL;
    HANDLE ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    vo_follow();
    InterlockedExchange(&vo_moved, 0);
    mm_start();
    if (!InterlockedExchange(&vo_watching, 1))
        CloseHandle(CreateThread(NULL, 0, vo_watch, NULL, 0, NULL));
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    wo = vo_open(h, b, ev);
    DWORD next = GetTickCount();
    while (vo_up)
    {
        if (InterlockedExchange(&vo_moved, 0))
        {
            vo_shut(wo, h);
            wo = vo_open(h, b, ev);
        }
        if (wo)
        {
            int did = 0;
            for (int i = 0; i < 6; i++)
                if (h[i].dwFlags & WHDR_DONE)
                {
                    vo_mix(b[i], 480);
                    h[i].dwFlags &= ~WHDR_DONE;
                    if (waveOutWrite(wo, &h[i], sizeof h[i]))
                        h[i].dwFlags |= WHDR_DONE;
                    did = 1;
                }
            if (!did)
                WaitForSingleObject(ev, 20);
            else
                Sleep(1);
        }
        else
        {
            static int16_t d[960];
            vo_mix(d, 480);
            next += 10;
            int w = (int)(next - GetTickCount());
            if (w > 0)
                Sleep((DWORD)w);
            else if (w < -500)
                next = GetTickCount();
        }
    }
    vo_shut(wo, h);
    CloseHandle(ev);
    InterlockedExchange(&vo_thread_on, 0);
    return 0;
}

static void EOS_CALL vo_on_mic(const EOS_RTCAudio_OnSetInputDeviceSettingsCallbackInfo* d)
{
}

static void EOS_CALL vo_on_mics(const EOS_RTCAudio_OnQueryInputDevicesInformationCallbackInfo* d)
{
    char want[160], pick[300] = "";
    EnterCriticalSection(&vo_cs);
    strcpy(want, vo_hs);
    LeaveCriticalSection(&vo_cs);
    if (g_me.indev[0])
        snprintf(want, sizeof want, "%s", g_me.indev);
    if (d->ResultCode != EOS_Success || !vo_a)
        return;
    EOS_RTCAudio_GetInputDevicesCountOptions co = {EOS_RTCAUDIO_GETINPUTDEVICESCOUNT_API_LATEST};
    uint32_t n = p_EOS_RTCAudio_GetInputDevicesCount(vo_a, &co);
    for (uint32_t i = 0; i < n && want[0]; i++)
    {
        EOS_RTCAudio_CopyInputDeviceInformationByIndexOptions io = {EOS_RTCAUDIO_COPYINPUTDEVICEINFORMATIONBYINDEX_API_LATEST, i};
        EOS_RTCAudio_InputDeviceInformation* f = NULL;
        if (p_EOS_RTCAudio_CopyInputDeviceInformationByIndex(vo_a, &io, &f) != EOS_Success || !f)
            continue;
        if (f->DeviceName && f->DeviceId && (strstr(f->DeviceName, want) || strstr(want, f->DeviceName)) && !pick[0])
            snprintf(pick, sizeof pick, "%s", f->DeviceId);
        p_EOS_RTCAudio_InputDeviceInformation_Release(f);
    }
    InterlockedExchange(&mm_again, 1);
    EOS_RTCAudio_SetInputDeviceSettingsOptions o = {0};
    o.ApiVersion = EOS_RTCAUDIO_SETINPUTDEVICESETTINGS_API_LATEST;
    o.LocalUserId = ev_me;
    o.RealDeviceId = pick[0] ? pick : NULL;
    o.bPlatformAEC = EOS_FALSE;
    p_EOS_RTCAudio_SetInputDeviceSettings(vo_a, &o, NULL, vo_on_mic);
}

static void EOS_CALL vo_on_part(const EOS_RTCAudio_ParticipantUpdatedCallbackInfo* d)
{
    char s[40] = "";
    int32_t n = sizeof s;
    p_EOS_ProductUserId_ToString(d->ParticipantId, s, &n);
    char me[40] = "";
    n = sizeof me;
    p_EOS_ProductUserId_ToString(ev_me, me, &n);
    if (strcmp(s, me))
        vo_speak(s, d->bSpeaking && d->AudioStatus == EOS_RTCAS_Enabled);
}

static void EOS_CALL vo_on_partst(const EOS_RTC_ParticipantStatusChangedCallbackInfo* d)
{
    char s[40] = "";
    int32_t n = sizeof s;
    p_EOS_ProductUserId_ToString(d->ParticipantId, s, &n);
}

static void EOS_CALL vo_on_recv(const EOS_RTCAudio_UpdateReceivingCallbackInfo* d)
{
}

static void EOS_CALL vo_on_sending(const EOS_RTCAudio_UpdateSendingCallbackInfo* d)
{
}

static void vo_set_sending(int on)
{
    if (vo_sending == on)
        return;
    InterlockedExchange(&vo_sending, on);
    EOS_RTCAudio_UpdateSendingOptions o = {0};
    o.ApiVersion = EOS_RTCAUDIO_UPDATESENDING_API_LATEST;
    o.LocalUserId = ev_me;
    o.RoomName = vo_room;
    o.AudioStatus = on ? EOS_RTCAS_Enabled : EOS_RTCAS_Disabled;
    p_EOS_RTCAudio_UpdateSending(vo_a, &o, NULL, vo_on_sending);
}

static void EOS_CALL vo_on_data(const EOS_RTCData_DataReceivedCallbackInfo* d)
{
    if (d->DataLengthBytes != 2 || !d->Data || !d->ParticipantId)
        return;
    const uint8_t* b = (const uint8_t*)d->Data;
    if (b[0] != 'W' || b[1] > 1)
        return;
    char me[40] = "", s[40] = "";
    int32_t l = sizeof me;
    p_EOS_ProductUserId_ToString(ev_me, me, &l);
    l = sizeof s;
    p_EOS_ProductUserId_ToString(d->ParticipantId, s, &l);
    if (!strcmp(me, s))
        return;
    EnterCriticalSection(&vo_cs);
    VoP* q = vo_slot(d->ParticipantId);
    if (q)
        q->walk = b[1] ? (GetTickCount() | 1) : 0;
    LeaveCriticalSection(&vo_cs);
}

static void EOS_CALL vo_on_dsend(const EOS_RTCData_UpdateSendingCallbackInfo* d)
{
}

static void EOS_CALL vo_on_drecv(const EOS_RTCData_UpdateReceivingCallbackInfo* d)
{
}

static void vo_data_up(void)
{
    vo_data = p_EOS_RTC_GetDataInterface(vo_h);
    if (!vo_data)
    {
        return;
    }
    EOS_RTCData_AddNotifyDataReceivedOptions n = {EOS_RTCDATA_ADDNOTIFYDATARECEIVED_API_LATEST, ev_me, vo_room};
    vo_nd = p_EOS_RTCData_AddNotifyDataReceived(vo_data, &n, NULL, vo_on_data);
    EOS_RTCData_UpdateSendingOptions s = {EOS_RTCDATA_UPDATESENDING_API_LATEST, ev_me, vo_room, EOS_TRUE};
    p_EOS_RTCData_UpdateSending(vo_data, &s, NULL, vo_on_dsend);
    EOS_RTCData_UpdateReceivingOptions r = {EOS_RTCDATA_UPDATERECEIVING_API_LATEST, ev_me, vo_room, NULL, EOS_TRUE};
    p_EOS_RTCData_UpdateReceiving(vo_data, &r, NULL, vo_on_drecv);
}

static void vo_walkie(DWORD now)
{
    static int was, again;
    static DWORD t;
    int on = g_walkie && !g_dead_me && vo_in_game() && !g_solo;
    if (on != was)
    {
        was = on;
        g_walk_on = on;
        again = on ? 0 : 4;
        t = 0;
        vo_beep(on);
    }
    if ((!on && again <= 0) || now - t < (on ? 200u : 60u) || !vo_data)
        return;
    t = now;
    if (!on)
        again--;
    uint8_t b[2] = {'W', (uint8_t)on};
    EOS_RTCData_SendDataOptions o = {EOS_RTCDATA_SENDDATA_API_LATEST, ev_me, vo_room, 2, b};
    EOS_EResult r = p_EOS_RTCData_SendData(vo_data, &o);
    static int bad;
}

static void vo_room_down(void)
{
    if (!vo_up)
        return;
    if (vo_nd && vo_data)
        p_EOS_RTCData_RemoveNotifyDataReceived(vo_data, vo_nd);
    vo_nd = 0;
    vo_data = NULL;
    vo_up = 0;
    vo_sending = -1;
    if (vo_ns)
        p_EOS_RTCAudio_RemoveNotifyAudioBeforeSend(vo_a, vo_ns);
    if (vo_nr)
        p_EOS_RTCAudio_RemoveNotifyAudioBeforeRender(vo_a, vo_nr);
    if (vo_nm)
        p_EOS_RTCAudio_RemoveNotifyAudioBeforeRender(vo_a, vo_nm);
    vo_nm = 0;
    if (vo_np)
        p_EOS_RTCAudio_RemoveNotifyParticipantUpdated(vo_a, vo_np);
    if (vo_nj)
        p_EOS_RTC_RemoveNotifyParticipantStatusChanged(vo_h, vo_nj);
    vo_ns = vo_nr = vo_np = vo_nj = 0;
    vo_room[0] = 0;
    for (int i = 0; i < 100 && vo_thread_on; i++)
        Sleep(10);
    EnterCriticalSection(&vo_cs);
    memset(vo_p, 0, sizeof vo_p);
    memset(vo_s, 0, sizeof vo_s);
    vo_last[0] = 0;
    LeaveCriticalSection(&vo_cs);
    plog("Voice chat disconnected");
}

static void EOS_CALL vo_on_leave(const EOS_Lobby_LeaveLobbyCallbackInfo* d)
{
    (void)d;
}

static void vo_leave(void)
{
    vo_room_down();
    if (vo_mine && vo_lobby[0])
    {
        EOS_Lobby_LeaveLobbyOptions o = {0};
        o.ApiVersion = EOS_LOBBY_LEAVELOBBY_API_LATEST;
        o.LocalUserId = ev_me;
        o.LobbyId = vo_lobby;
        p_EOS_Lobby_LeaveLobby(ev_lob, &o, NULL, vo_on_leave);
    }
    vo_lobby[0] = 0;
    vo_mine = 0;
    vo_tries = 0;
    vo_join_t = 0;
}

static void EOS_CALL vo_on_join(const EOS_Lobby_JoinLobbyCallbackInfo* d)
{
    vo_join_busy = 0;
    if (d->ResultCode == EOS_Success)
    {
        snprintf(vo_lobby, sizeof vo_lobby, "%s", d->LobbyId);
        vo_mine = 1;
    }
    else if (vo_tries < 5)
        plog("Could not join voice chat: %s", ev_rs(d->ResultCode));
}

static void vo_volumes(DWORD now);

static int join_member(void)
{
    LONG s = g_join_state;
    return s == 4 || s == 5 || s == 9 || s == 10 || g_client;
}

static void vo_step(DWORD now)
{
    if (!vo_rtc)
        return;
    if (ev_host_open)
    {
        if (strcmp(vo_lobby, ev_lobby_id))
        {
            vo_leave();
            snprintf(vo_lobby, sizeof vo_lobby, "%s", ev_lobby_id);
        }
    }
    else if (!ev_cl_on)
    {
        if (vo_lobby[0])
            vo_leave();
    }
    else if (!join_member())
    {
        if (vo_lobby[0])
            vo_leave();
    }
    else if (!vo_lobby[0] && !vo_join_busy && ev_det && (!vo_join_t || now - vo_join_t > (vo_tries < 4 ? 10000u : 60000u)))
    {
        vo_join_busy = 1;
        vo_join_t = now;
        vo_tries++;
        EOS_Lobby_JoinLobbyOptions o = {0};
        o.ApiVersion = EOS_LOBBY_JOINLOBBY_API_LATEST;
        o.LobbyDetailsHandle = ev_det;
        o.LocalUserId = ev_me;
        o.LocalRTCOptions = vo_local();
        p_EOS_Lobby_JoinLobby(ev_lob, &o, NULL, vo_on_join);
    }
    if (!vo_lobby[0])
        return;
    if (now - vo_t > 1000)
    {
        vo_t = now;
        EOS_Bool c = EOS_FALSE;
        EOS_Lobby_IsRTCRoomConnectedOptions co = {EOS_LOBBY_ISRTCROOMCONNECTED_API_LATEST, vo_lobby, ev_me};
        EOS_EResult r = p_EOS_Lobby_IsRTCRoomConnected(ev_lob, &co, &c);
        if ((r != EOS_Success || !c) && vo_up)
            vo_room_down();
        if (r == EOS_Success && c && !vo_up)
        {
            EOS_Lobby_GetRTCRoomNameOptions ro = {EOS_LOBBY_GETRTCROOMNAME_API_LATEST, vo_lobby, ev_me};
            uint32_t l = sizeof vo_room;
            r = p_EOS_Lobby_GetRTCRoomName(ev_lob, &ro, vo_room, &l);
            if (r == EOS_Success)
            {
                EOS_RTCAudio_AddNotifyAudioBeforeSendOptions so = {EOS_RTCAUDIO_ADDNOTIFYAUDIOBEFORESEND_API_LATEST, ev_me, vo_room};
                EOS_RTCAudio_AddNotifyAudioBeforeRenderOptions no = {EOS_RTCAUDIO_ADDNOTIFYAUDIOBEFORERENDER_API_LATEST, ev_me, vo_room,
                                                                     EOS_TRUE};
                vo_ns = p_EOS_RTCAudio_AddNotifyAudioBeforeSend(vo_a, &so, NULL, vo_before_send);
                vo_nr = p_EOS_RTCAudio_AddNotifyAudioBeforeRender(vo_a, &no, NULL, vo_render);
                EOS_RTCAudio_AddNotifyAudioBeforeRenderOptions mo = {EOS_RTCAUDIO_ADDNOTIFYAUDIOBEFORERENDER_API_LATEST, ev_me, vo_room,
                                                                     EOS_FALSE};
                vo_nm = p_EOS_RTCAudio_AddNotifyAudioBeforeRender(vo_a, &mo, NULL, vo_render_all);
                EOS_RTCAudio_AddNotifyParticipantUpdatedOptions po = {EOS_RTCAUDIO_ADDNOTIFYPARTICIPANTUPDATED_API_LATEST, ev_me, vo_room};
                vo_np = p_EOS_RTCAudio_AddNotifyParticipantUpdated(vo_a, &po, NULL, vo_on_part);
                EOS_RTC_AddNotifyParticipantStatusChangedOptions jo = {EOS_RTC_ADDNOTIFYPARTICIPANTSTATUSCHANGED_API_LATEST, ev_me,
                                                                       vo_room};
                vo_nj = p_EOS_RTC_AddNotifyParticipantStatusChanged(vo_h, &jo, NULL, vo_on_partst);
                EOS_RTCAudio_UpdateReceivingOptions uo = {EOS_RTCAUDIO_UPDATERECEIVING_API_LATEST, ev_me, vo_room, NULL, EOS_TRUE};
                p_EOS_RTCAudio_UpdateReceiving(vo_a, &uo, NULL, vo_on_recv);
                vo_data_up();
                vo_up = 1;
                vo_sending = -1;
                plog("Voice chat connected");
                if (!InterlockedExchange(&vo_thread_on, 1))
                    CreateThread(NULL, 0, vo_thread, NULL, 0, NULL);
            }
            else
                plog("Could not join voice chat: %s", ev_rs(r));
        }
    }
    if (!vo_up)
        return;
    vo_volumes(now);
    if (InterlockedExchange(&vo_hs_want, 0))
    {
        EOS_RTCAudio_QueryInputDevicesInformationOptions q = {EOS_RTCAUDIO_QUERYINPUTDEVICESINFORMATION_API_LATEST};
        p_EOS_RTCAudio_QueryInputDevicesInformation(vo_a, &q, NULL, vo_on_mics);
    }
    int talk = vo_in_game() && g_me.mic > 0 && !g_dead_me;
    vo_walkie(now);
    if (talk && g_me.ptt && !g_walkie)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        talk = g_ptt_vr || (pid == GetCurrentProcessId() && (GetAsyncKeyState(g_me.key) & 0x8000));
    }
    vo_set_sending(talk ? 1 : 0);
    static DWORD lt;
    if (now - lt > 15000)
    {
        lt = now;
        char t[300];
        size_t k = 0;
        t[0] = 0;
        EnterCriticalSection(&vo_cs);
        for (int i = 0; i < 8; i++)
            if (vo_p[i].used)
            {
                float d = -200;
                const char* nm = strcmp(vo_p[i].ids, "mix") ? "?" : "everyone";
                for (int j = 0; j < vo_mn; j++)
                    if (!strcmp(vo_m[j].ids, vo_p[i].ids))
                    {
                        d = vo_m[j].d;
                        nm = vo_m[j].name;
                    }
                if (k < 220)
                    k += (size_t)snprintf(t + k, sizeof t - k,
                                          " | %.20s %.1f m level %.0f gain %.2f radio %.2f side %.2f/%.2f mouth %.2f/%.2f", nm, d / 100,
                                          vo_p[i].lvl, vo_p[i].g, vo_p[i].rg, vo_p[i].pl, vo_p[i].pr, vo_p[i].open, vo_p[i].shape);
            }
        LeaveCriticalSection(&vo_cs);
    }
}

static void EOS_CALL vo_on_vol(const EOS_RTCAudio_UpdateParticipantVolumeCallbackInfo* d)
{
    static int once;
}

static void vo_volumes(DWORD now)
{
    static DWORD t;
    static char id[8][40];
    static float last[8];
    static DWORD again;
    if (!vo_up || now - t < 200)
        return;
    t = now;
    int fresh = now - again > 5000;
    if (fresh)
        again = now;
    VoM m[8];
    int n, air[8] = {0};
    EnterCriticalSection(&vo_cs);
    memcpy(m, vo_m, sizeof m);
    n = vo_mn;
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 8; k++)
            if (vo_p[k].used && vo_p[k].walk && (int)(now - vo_p[k].walk) < 700 && !strcmp(vo_p[k].ids, m[i].ids))
                air[i] = 1;
    LeaveCriticalSection(&vo_cs);
    char me[40] = "";
    int32_t l = sizeof me;
    p_EOS_ProductUserId_ToString(ev_me, me, &l);
    for (int i = 0; i < n; i++)
    {
        if (!strcmp(m[i].ids, me))
            continue;
        float g, r;
        vo_gain(g_solo ? -1 : m[i].d, &g, &r);
        float v = vo_solo || air[i] ? 50 : (g > r ? g : r) * 50;
        if (strcmp(id[i], m[i].ids))
        {
            strcpy(id[i], m[i].ids);
            last[i] = -1;
        }
        if (!fresh && fabsf(v - last[i]) < 0.5f)
            continue;
        last[i] = v;
        EOS_RTCAudio_UpdateParticipantVolumeOptions o = {0};
        o.ApiVersion = EOS_RTCAUDIO_UPDATEPARTICIPANTVOLUME_API_LATEST;
        o.LocalUserId = ev_me;
        o.RoomName = vo_room;
        o.ParticipantId = p_EOS_ProductUserId_FromString(m[i].ids);
        o.Volume = v;
        p_EOS_RTCAudio_UpdateParticipantVolume(vo_a, &o, NULL, vo_on_vol);
    }
}

static void vo_kick(const char* ids)
{
    if (!vo_rtc || !ev_lobby_id[0])
        return;
    EOS_Lobby_KickMemberOptions o = {0};
    o.ApiVersion = EOS_LOBBY_KICKMEMBER_API_LATEST;
    o.LobbyId = ev_lobby_id;
    o.LocalUserId = ev_me;
    o.TargetUserId = p_EOS_ProductUserId_FromString(ids);
    extern void EOS_CALL vo_on_kick(const EOS_Lobby_KickMemberCallbackInfo* d);
    p_EOS_Lobby_KickMember(ev_lob, &o, NULL, vo_on_kick);
}

void EOS_CALL vo_on_kick(const EOS_Lobby_KickMemberCallbackInfo* d)
{
}

static void vo_map_set(const char* s)
{
    VoM t[8];
    int n = 0;
    memset(t, 0, sizeof t);
    while (*s && n < 8)
    {
        const char* e = strchr(s, '=');
        const char* z = strchr(s, ';');
        if (!e || !z || e > z)
            break;
        if (e - s < 40 && z - e - 1 < 40)
        {
            memcpy(t[n].ids, s, (size_t)(e - s));
            memcpy(t[n].name, e + 1, (size_t)(z - e - 1));
            t[n].d = -1;
            n++;
        }
        s = z + 1;
    }
    if (!ev_plat)
        return;
    EnterCriticalSection(&vo_cs);
    for (int i = 0; i < n; i++)
        for (int k = 0; k < vo_mn; k++)
            if (!strcmp(t[i].ids, vo_m[k].ids))
            {
                t[i].d = vo_m[k].d;
                t[i].pan = vo_m[k].pan;
                t[i].back = vo_m[k].back;
            }
    memcpy(vo_m, t, sizeof t);
    vo_mn = n;
    LeaveCriticalSection(&vo_cs);
}

static void vo_map_text(char* out, size_t n)
{
    char me[40] = "";
    size_t k = 0;
    out[0] = 0;
    if (ev_state != EV_ONLINE)
        return;
    {
        int32_t l = sizeof me;
        p_EOS_ProductUserId_ToString(ev_me, me, &l);
    }
    k += (size_t)snprintf(out, n, "%s=%s;", me, g_me.name);
    for (int i = 0; i < g_lb_n && k + 80 < n; i++)
        if (g_lb[i].pu[0])
        {
            char dn[28];
            lb_disp(i, dn, sizeof dn);
            k += (size_t)snprintf(out + k, n - k, "%s=%s;", g_lb[i].pu, dn);
        }
}

static int vo_name(const uint8_t* ps, int off, char* out)
{
    const FStr* f = (const FStr*)(ps + off);
    if (!f->d || f->n < 2 || f->n > 64 || f->m < f->n || f->m > 256 || IsBadReadPtr(f->d, (size_t)f->n * 2) || f->d[f->n - 1])
        return 0;
    int i = 0;
    for (; i < f->n - 1 && i < 39; i++)
    {
        if (f->d[i] < 32 || f->d[i] > 126)
            return 0;
        out[i] = (char)f->d[i];
    }
    out[i] = 0;
    return 1;
}

static int vo_pov(const uint8_t* p, const float* mp, float* yaw)
{
    float f[9];
    memcpy(f, p, sizeof f);
    for (int i = 0; i < 9; i++)
        if (!isfinite(f[i]))
            return 0;
    float x = f[0] - mp[0], y = f[1] - mp[1], z = f[2] - mp[2];
    if (x * x + y * y + z * z > 90000 || fabsf(f[3]) > 91 || fabsf(f[4]) > 361 || fabsf(f[5]) > 181 || f[6] < 20 || f[6] > 170 ||
        f[7] < 0 || f[7] > 170 || f[8] < 1 || f[8] > 200000)
        return 0;
    *yaw = f[4];
    return 1;
}

static int obj_alive(uint8_t* o);
static int obj_live(uint8_t* o);

static uint8_t* vo_ptr(uint8_t* p, int o)
{
    if (!p || IsBadReadPtr(p + o, 8))
        return NULL;
    uint8_t* q = *(uint8_t**)(p + o);
    return ((uintptr_t)q & 7) || IsBadReadPtr(q, 64) ? NULL : q;
}

static int vo_view(uint8_t* w, const float* mp, float* yaw)
{
    static int po, co;
    static DWORD t;
    static int logged;
    uint8_t* pc = vo_ptr(vo_ptr(vo_ptr(vo_ptr(w, 0x180), 0x38), 0), 0x30);
    if (!pc)
        return 0;
    if (po)
    {
        uint8_t* c = vo_ptr(pc, po);
        if (c && !IsBadReadPtr(c + co, 40) && vo_pov(c + co, mp, yaw))
            return 1;
    }
    if (GetTickCount() - t < 3000)
        return 0;
    t = GetTickCount();
    for (int o = 0x2A0; o <= 0x380; o += 8)
    {
        uint8_t* c = vo_ptr(pc, o);
        if (!c || IsBadReadPtr(c, 0x2000) || !obj_alive(c))
            continue;
        for (int k = 0x280; k < 0x1FC0; k += 4)
            if (vo_pov(c + k, mp, yaw))
            {
                po = o;
                co = k;
                return 1;
            }
    }
    if (!logged)
    {
        logged = 1;
    }
    return 0;
}

static int vo_off;

static void vo_mouths(uint8_t* w)
{
    if (!vo_off || !vo_up || !vo_in_game() || g_solo || !w)
        return;
    uint8_t* gs = *(uint8_t**)(w + 0x120);
    if (!gs)
        return;
    uint8_t** a = *(uint8_t***)(gs + 0x278);
    int n = *(int32_t*)(gs + 0x280);
    if (!a || n < 1 || n > 16)
        return;
    char me[40];
    snprintf(me, 40, "%s", my_disp());
    char nm[40];
    for (int i = 0; i < n; i++)
    {
        if (!a[i] || !vo_name(a[i], vo_off, nm) || !strcmp(nm, me))
            continue;
        uint8_t* p = *(uint8_t**)(a[i] + 0x2C0);
        if (!p || IsBadReadPtr(p + 0x374, 8))
            continue;
        float o[2] = {0, 0.5f};
        EnterCriticalSection(&vo_cs);
        for (int k = 0; k < vo_mn; k++)
            if (!strcmp(vo_m[k].name, nm))
                for (int j = 0; j < 8; j++)
                    if (vo_p[j].used && !strcmp(vo_p[j].ids, vo_m[k].ids) && GetTickCount() - vo_p[j].t < 400)
                    {
                        o[0] = vo_p[j].open;
                        o[1] = vo_p[j].shape;
                    }
        LeaveCriticalSection(&vo_cs);
        memcpy(p + 0x374, o, 8);
    }
}

static void vo_positions(uint8_t* w)
{
    vo_mouths(w);
    static DWORD t, tm;
    DWORD now = GetTickCount();
    if (now - t < 100)
        return;
    t = now;
    if (!vo_up || !vo_in_game() || g_solo || !w)
        return;
    if (g_hosting && now - tm > 2000)
    {
        tm = now;
        char s[600];
        EnterCriticalSection(&g_lb_cs);
        vo_map_text(s, sizeof s);
        LeaveCriticalSection(&g_lb_cs);
        vo_map_set(s);
    }
    uint8_t* gs = *(uint8_t**)(w + 0x120);
    if (!gs)
        return;
    uint8_t** a = *(uint8_t***)(gs + 0x278);
    int n = *(int32_t*)(gs + 0x280);
    if (!a || n < 1 || n > 16)
        return;
    static int off;
    const char* me = my_disp();
    char nm[40];
    if (!off)
    {
        for (int o = 0x2C8; o <= 0x3C0 && !off; o += 8)
            for (int i = 0; i < n; i++)
                if (a[i] && vo_name(a[i], o, nm) && !strcmp(nm, me))
                {
                    off = o;
                    break;
                }
        if (!off)
            return;
        vo_off = off;
    }
    float mp[3];
    int have = 0;
    for (int i = 0; i < n; i++)
        if (a[i] && vo_name(a[i], off, nm) && !strcmp(nm, me))
        {
            uint8_t* p = *(uint8_t**)(a[i] + 0x2C0);
            uint8_t* r = p ? *(uint8_t**)(p + 0x138) : NULL;
            if (r)
            {
                memcpy(mp, r + 0x124, 12);
                have = 1;
            }
        }
    if (!have)
        return;
    float yaw = 0;
    int look = vo_view(w, mp, &yaw);
    float cy = cosf(yaw * 0.0174533f), sy = sinf(yaw * 0.0174533f);
    EnterCriticalSection(&vo_cs);
    for (int k = 0; k < vo_mn; k++)
    {
        float d = 1e8f, pan = 0, back = 0;
        for (int i = 0; i < n; i++)
            if (a[i] && vo_name(a[i], off, nm) && !strcmp(nm, vo_m[k].name))
            {
                uint8_t* p = *(uint8_t**)(a[i] + 0x2C0);
                uint8_t* r = p ? *(uint8_t**)(p + 0x138) : NULL;
                if (r)
                {
                    float* l = (float*)(r + 0x124);
                    float x = l[0] - mp[0], y = l[1] - mp[1], z = l[2] - mp[2];
                    d = sqrtf(x * x + y * y + z * z);
                    float h = sqrtf(x * x + y * y);
                    if (look && h > 1)
                    {
                        float u = h > 60 ? 1 : h / 60;
                        pan = (-sy * x + cy * y) / h * u;
                        float fw = (cy * x + sy * y) / h;
                        back = fw < 0 ? -fw * u : 0;
                    }
                }
            }
        vo_m[k].d = d;
        vo_m[k].pan = pan;
        vo_m[k].back = back;
    }
    LeaveCriticalSection(&vo_cs);
}
