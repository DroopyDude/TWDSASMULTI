// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define TK_Q 1024
static volatile LONG tk_drop;

typedef struct
{
    char s[1100];
    int peer;
} TkMsg;

static TkMsg tk_out[TK_Q], tk_in[TK_Q];
static volatile LONG tk_oh, tk_ot, tk_ih, tk_it;

static void tk_post(const char* s)
{
    LONG h = tk_oh;
    if (h - tk_ot >= TK_Q)
    {
        return;
    }
    snprintf(tk_out[h & (TK_Q - 1)].s, 1100, "%s", s);
    InterlockedIncrement(&tk_oh);
}

static void tk_net(void)
{
    for (int k = 0; tk_ot < tk_oh && k < 24; k++)
    {
        EOS_P2P_GetPacketQueueInfoOptions qo = {EOS_P2P_GETPACKETQUEUEINFO_API_LATEST};
        EOS_P2P_PacketQueueInfo qi = {0};
        if (p_EOS_P2P_GetPacketQueueInfo(ev_p2p, &qo, &qi) == EOS_Success && qi.OutgoingPacketQueueCurrentSizeBytes > 524288)
            return;
        const char* s = tk_out[tk_ot & (TK_Q - 1)].s;
        for (int i = 0; i < EV_PEERS; i++)
            if (ev_p[i].used && ev_p[i].live && (ev_p[i].role == 2 || ev_p[i].auth))
                ev_send(i, 3, s, (int)strlen(s) + 1);
        InterlockedIncrement(&tk_ot);
    }
}

static void tk_got(int peer, const uint8_t* b, uint32_t n)
{
    LONG h = tk_ih;
    if (!n || n > 1100 || b[n - 1] || h - tk_it >= TK_Q)
        return;
    if (h - tk_it >= TK_Q / 2 && n > 4 && b[0] == 'V' && b[1] == '|' && b[3] == '|' && (b[2] == 'n' || b[2] == 'K' || b[2] == 'e'))
        return;
    memcpy(tk_in[h & (TK_Q - 1)].s, b, n);
    tk_in[h & (TK_Q - 1)].peer = peer;
    InterlockedIncrement(&tk_ih);
}
