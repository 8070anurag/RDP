#include <windows.h>
#include <cchannel.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Pure C FreeRDP Client Plugin — Supports BOTH SVC and DVC
 *
 * SVC: wfreerdp /vc:HELLO   → calls VirtualChannelEntryEx
 * DVC: wfreerdp /dvc:HELLO  → calls DVCPluginEntry (via DVCPluginEntry export)
 *
 * Based on: https://github.com/FreeRDP/FreeRDP/blob/master/include/freerdp/svc.h
 *           https://github.com/FreeRDP/FreeRDP/blob/master/include/freerdp/dvc.h
 */

/* =====================================================================
 * PART 1: SVC (Static Virtual Channel) — /vc:HELLO
 * ===================================================================== */

typedef VOID VCAPITYPE CHANNEL_INIT_EVENT_EX_FN(
    LPVOID lpUserParam, LPVOID pInitHandle,
    UINT event, LPVOID pData, UINT dataLength);
typedef CHANNEL_INIT_EVENT_EX_FN* PCHANNEL_INIT_EVENT_EX_FN;

typedef VOID VCAPITYPE CHANNEL_OPEN_EVENT_EX_FN(
    LPVOID lpUserParam, DWORD openHandle,
    UINT event, LPVOID pData, UINT32 dataLength,
    UINT32 totalLength, UINT32 dataFlags);
typedef CHANNEL_OPEN_EVENT_EX_FN* PCHANNEL_OPEN_EVENT_EX_FN;

typedef UINT (VCAPITYPE* PVIRTUALCHANNELINITEX)(
    LPVOID lpUserParam, LPVOID clientContext, LPVOID pInitHandle,
    PCHANNEL_DEF pChannel, INT channelCount,
    ULONG versionRequested, PCHANNEL_INIT_EVENT_EX_FN pCb);

typedef UINT (VCAPITYPE* PVIRTUALCHANNELOPENEX)(
    LPVOID pInitHandle, LPDWORD pOpenHandle,
    PCHAR pChannelName, PCHANNEL_OPEN_EVENT_EX_FN pCb);

typedef UINT (VCAPITYPE* PVIRTUALCHANNELCLOSEEX)(
    LPVOID pInitHandle, DWORD openHandle);

typedef UINT (VCAPITYPE* PVIRTUALCHANNELWRITEEX)(
    LPVOID pInitHandle, DWORD openHandle,
    LPVOID pData, ULONG dataLength, LPVOID pUserData);

typedef struct {
    UINT32 cbSize;
    UINT32 protocolVersion;
    PVIRTUALCHANNELINITEX pVirtualChannelInitEx;
    PVIRTUALCHANNELOPENEX pVirtualChannelOpenEx;
    PVIRTUALCHANNELCLOSEEX pVirtualChannelCloseEx;
    PVIRTUALCHANNELWRITEEX pVirtualChannelWriteEx;
    UINT32 MagicNumber;
    LPVOID pExtendedData;
    LPVOID pInterface;
    LPVOID context;
} CHANNEL_ENTRY_POINTS_FREERDP_EX;

static CHANNEL_ENTRY_POINTS_FREERDP_EX g_SvcEntryPoints;
static DWORD g_SvcOpenHandle = 0;
static LPVOID g_SvcInitHandle = NULL;

static VOID VCAPITYPE SvcOpenEventProcEx(
    LPVOID lpUserParam, DWORD openHandle,
    UINT event, LPVOID pData, UINT32 dataLength,
    UINT32 totalLength, UINT32 dataFlags)
{
    if (event == CHANNEL_EVENT_DATA_RECEIVED) {
        char* buf = (char*)malloc(dataLength + 1);
        if (buf) {
            memcpy(buf, pData, dataLength);
            buf[dataLength] = '\0';
            printf("[SVC Client] Received %u bytes: '%s'\n", dataLength, buf);
            fflush(stdout);
            free(buf);
        }
        const char* reply = "Hello from FreeRDP Pure C Client Plugin!";
        if (g_SvcEntryPoints.pVirtualChannelWriteEx) {
            printf("[SVC Client] Sending reply...\n");
            fflush(stdout);
            g_SvcEntryPoints.pVirtualChannelWriteEx(
                g_SvcInitHandle, openHandle, (LPVOID)reply, (ULONG)strlen(reply), NULL);
        }
    }
}

static VOID VCAPITYPE SvcInitEventProcEx(
    LPVOID lpUserParam, LPVOID pInitHandle,
    UINT event, LPVOID pData, UINT dataLength)
{
    switch (event) {
        case CHANNEL_EVENT_INITIALIZED:
            printf("[SVC Client] Channel Initialized.\n");
            fflush(stdout);
            break;
        case CHANNEL_EVENT_CONNECTED:
            printf("[SVC Client] Connected! Opening 'HELLO' channel...\n");
            fflush(stdout);
            if (g_SvcEntryPoints.pVirtualChannelOpenEx) {
                UINT err = g_SvcEntryPoints.pVirtualChannelOpenEx(
                    pInitHandle, &g_SvcOpenHandle, "HELLO", SvcOpenEventProcEx);
                if (err != CHANNEL_RC_OK)
                    printf("[SVC Client] Failed to open, err=%u\n", err);
                else
                    printf("[SVC Client] Opened 'HELLO', handle=%lu\n", g_SvcOpenHandle);
                fflush(stdout);
            }
            break;
        case CHANNEL_EVENT_DISCONNECTED:
            printf("[SVC Client] Disconnected.\n"); fflush(stdout); break;
        case CHANNEL_EVENT_TERMINATED:
            printf("[SVC Client] Terminated.\n"); fflush(stdout); break;
    }
}

__declspec(dllexport) BOOL VCAPITYPE VirtualChannelEntryEx(
    PCHANNEL_ENTRY_POINTS pEntryPoints, PVOID pInitHandle)
{
    printf("[SVC Client] VirtualChannelEntryEx loaded!\n"); fflush(stdout);
    if (!pEntryPoints || !pInitHandle) return FALSE;
    g_SvcInitHandle = pInitHandle;

    DWORD copySize = pEntryPoints->cbSize;
    if (copySize > sizeof(g_SvcEntryPoints)) copySize = sizeof(g_SvcEntryPoints);
    memset(&g_SvcEntryPoints, 0, sizeof(g_SvcEntryPoints));
    memcpy(&g_SvcEntryPoints, pEntryPoints, copySize);

    CHANNEL_DEF cd; memset(&cd, 0, sizeof(cd));
    strncpy(cd.name, "HELLO", sizeof(cd.name));
    cd.options = CHANNEL_OPTION_INITIALIZED | CHANNEL_OPTION_ENCRYPT_RDP;

    if (g_SvcEntryPoints.pVirtualChannelInitEx) {
        UINT err = g_SvcEntryPoints.pVirtualChannelInitEx(
            NULL, NULL, pInitHandle, &cd, 1,
            VIRTUAL_CHANNEL_VERSION_WIN2000, SvcInitEventProcEx);
        if (err != CHANNEL_RC_OK) {
            printf("[SVC Client] InitEx failed: %u\n", err); fflush(stdout);
            return FALSE;
        }
        printf("[SVC Client] InitEx successful!\n"); fflush(stdout);
    }
    return TRUE;
}

__declspec(dllexport) BOOL VCAPITYPE VirtualChannelEntry(PCHANNEL_ENTRY_POINTS p) {
    printf("[SVC Client] VirtualChannelEntry (standard) - not used with FreeRDP.\n");
    return FALSE;
}


/* =====================================================================
 * PART 2: DVC (Dynamic Virtual Channel) — /dvc:HELLO
 * ===================================================================== */

/* --- Forward declarations for DVC vtable types --- */
typedef struct s_IWTSVirtualChannelManager IWTSVirtualChannelManager;
typedef struct s_IWTSListener IWTSListener;
typedef struct s_IWTSVirtualChannel IWTSVirtualChannel;
typedef struct s_IWTSPlugin IWTSPlugin;
typedef struct s_IWTSListenerCallback IWTSListenerCallback;
typedef struct s_IWTSVirtualChannelCallback IWTSVirtualChannelCallback;

/* wStream — FreeRDP's stream buffer */
typedef struct {
    BYTE* buffer;
    BYTE* pointer;
    size_t length;
    size_t capacity;
} wStream;

/* rdpSettings / rdpContext — opaque, we just need forward decls */
typedef void rdpSettings;
typedef void rdpContext;
typedef void ADDIN_ARGV;

/* --- IWTSVirtualChannel (implemented by FreeRDP) --- */
struct s_IWTSVirtualChannel {
    UINT (*Write)(IWTSVirtualChannel* pChannel, ULONG cbSize, const BYTE* pBuffer, void* pReserved);
    UINT (*Close)(IWTSVirtualChannel* pChannel);
};

/* --- IWTSVirtualChannelCallback (we implement) --- */
struct s_IWTSVirtualChannelCallback {
    UINT (*OnDataReceived)(IWTSVirtualChannelCallback* pCb, wStream* data);
    UINT (*OnOpen)(IWTSVirtualChannelCallback* pCb);
    UINT (*OnClose)(IWTSVirtualChannelCallback* pCb);
    void* pInterface;
};

/* --- IWTSListenerCallback (we implement) --- */
struct s_IWTSListenerCallback {
    UINT (*OnNewChannelConnection)(IWTSListenerCallback* pCb,
        IWTSVirtualChannel* pChannel, BYTE* Data, BOOL* pbAccept,
        IWTSVirtualChannelCallback** ppCallback);
    void* pInterface;
};

/* --- IWTSListener (implemented by FreeRDP) --- */
struct s_IWTSListener {
    UINT (*GetConfiguration)(IWTSListener* pListener, void** ppPropertyBag);
    void* pInterface;
};

/* --- IWTSVirtualChannelManager (implemented by FreeRDP) --- */
struct s_IWTSVirtualChannelManager {
    UINT (*CreateListener)(IWTSVirtualChannelManager* pMgr, const char* pszChannelName,
        ULONG ulFlags, IWTSListenerCallback* pListenerCallback, IWTSListener** ppListener);
    UINT32 (*GetChannelId)(IWTSVirtualChannel* channel);
    IWTSVirtualChannel* (*FindChannelById)(IWTSVirtualChannelManager* pMgr, UINT32 ChannelId);
    const char* (*GetChannelName)(IWTSVirtualChannel* channel);
    UINT (*DestroyListener)(IWTSVirtualChannelManager* pMgr, IWTSListener* pListener);
};

/* --- IWTSPlugin (we implement) --- */
struct s_IWTSPlugin {
    UINT (*Initialize)(IWTSPlugin* pPlugin, IWTSVirtualChannelManager* pChannelMgr);
    UINT (*Connected)(IWTSPlugin* pPlugin);
    UINT (*Disconnected)(IWTSPlugin* pPlugin, DWORD dwDisconnectCode);
    UINT (*Terminated)(IWTSPlugin* pPlugin);
    UINT (*Attached)(IWTSPlugin* pPlugin);
    UINT (*Detached)(IWTSPlugin* pPlugin);
    void* pInterface;
};

/* --- IDRDYNVC_ENTRY_POINTS (passed to DVCPluginEntry) --- */
typedef struct S_IDRDYNVC_ENTRY_POINTS IDRDYNVC_ENTRY_POINTS;
struct S_IDRDYNVC_ENTRY_POINTS {
    UINT (*RegisterPlugin)(IDRDYNVC_ENTRY_POINTS* pEntryPoints, const char* name, IWTSPlugin* pPlugin);
    IWTSPlugin* (*GetPlugin)(IDRDYNVC_ENTRY_POINTS* pEntryPoints, const char* name);
    const ADDIN_ARGV* (*GetPluginData)(IDRDYNVC_ENTRY_POINTS* pEntryPoints);
    rdpSettings* (*GetRdpSettings)(IDRDYNVC_ENTRY_POINTS* pEntryPoints);
    rdpContext* (*GetRdpContext)(IDRDYNVC_ENTRY_POINTS* pEntryPoints);
};

/* ========== Our DVC Plugin Implementation ========== */

/* We store the channel pointer so our callback can write back */
static IWTSVirtualChannel* g_DvcChannel = NULL;

/* --- Channel Callback: handles data received on the DVC --- */
static UINT DvcChannelCb_OnDataReceived(IWTSVirtualChannelCallback* pCb, wStream* data) {
    if (!data) return 0;

    /* Read data from wStream: pointer is current position, length is total */
    size_t remaining = data->length - (size_t)(data->pointer - data->buffer);
    BYTE* ptr = data->pointer;

    char* buf = (char*)malloc(remaining + 1);
    if (buf) {
        memcpy(buf, ptr, remaining);
        buf[remaining] = '\0';
        printf("[DVC Client] Received %zu bytes: '%s'\n", remaining, buf);
        fflush(stdout);
        free(buf);
    }

    /* Send reply */
    if (g_DvcChannel && g_DvcChannel->Write) {
        const char* reply = "Hello from FreeRDP DVC Plugin!";
        printf("[DVC Client] Sending reply...\n");
        fflush(stdout);
        g_DvcChannel->Write(g_DvcChannel, (ULONG)strlen(reply), (const BYTE*)reply, NULL);
    }

    return 0; /* CHANNEL_RC_OK */
}

static UINT DvcChannelCb_OnOpen(IWTSVirtualChannelCallback* pCb) {
    printf("[DVC Client] Channel opened!\n"); fflush(stdout);
    return 0;
}

static UINT DvcChannelCb_OnClose(IWTSVirtualChannelCallback* pCb) {
    printf("[DVC Client] Channel closed.\n"); fflush(stdout);
    g_DvcChannel = NULL;
    return 0;
}

static IWTSVirtualChannelCallback g_DvcChannelCb = {
    DvcChannelCb_OnDataReceived,
    DvcChannelCb_OnOpen,
    DvcChannelCb_OnClose,
    NULL
};

/* --- Listener Callback: accepts incoming DVC connections --- */
static UINT DvcListenerCb_OnNewChannelConnection(
    IWTSListenerCallback* pCb,
    IWTSVirtualChannel* pChannel, BYTE* Data, BOOL* pbAccept,
    IWTSVirtualChannelCallback** ppCallback)
{
    printf("[DVC Client] New channel connection! Accepting...\n");
    fflush(stdout);

    *pbAccept = TRUE;
    *ppCallback = &g_DvcChannelCb;
    g_DvcChannel = pChannel;

    return 0;
}

static IWTSListenerCallback g_DvcListenerCb = {
    DvcListenerCb_OnNewChannelConnection,
    NULL
};

/* --- Plugin: Initialize registers a listener for "HELLO" --- */
static UINT DvcPlugin_Initialize(IWTSPlugin* pPlugin, IWTSVirtualChannelManager* pChannelMgr) {
    printf("[DVC Client] Plugin Initialize — registering listener for 'HELLO'...\n");
    fflush(stdout);

    if (!pChannelMgr || !pChannelMgr->CreateListener) {
        printf("[DVC Client] ERROR: No channel manager!\n"); fflush(stdout);
        return 1;
    }

    IWTSListener* pListener = NULL;
    UINT err = pChannelMgr->CreateListener(pChannelMgr, "HELLO", 0, &g_DvcListenerCb, &pListener);
    if (err != 0) {
        printf("[DVC Client] CreateListener failed: %u\n", err); fflush(stdout);
        return err;
    }
    printf("[DVC Client] Listener for 'HELLO' registered successfully!\n"); fflush(stdout);
    return 0;
}

static UINT DvcPlugin_Connected(IWTSPlugin* p) {
    printf("[DVC Client] Plugin Connected.\n"); fflush(stdout); return 0;
}
static UINT DvcPlugin_Disconnected(IWTSPlugin* p, DWORD code) {
    printf("[DVC Client] Plugin Disconnected.\n"); fflush(stdout); return 0;
}
static UINT DvcPlugin_Terminated(IWTSPlugin* p) {
    printf("[DVC Client] Plugin Terminated.\n"); fflush(stdout); return 0;
}
static UINT DvcPlugin_Attached(IWTSPlugin* p) { return 0; }
static UINT DvcPlugin_Detached(IWTSPlugin* p) { return 0; }

static IWTSPlugin g_DvcPlugin = {
    DvcPlugin_Initialize,
    DvcPlugin_Connected,
    DvcPlugin_Disconnected,
    DvcPlugin_Terminated,
    DvcPlugin_Attached,
    DvcPlugin_Detached,
    NULL
};

/* --- DVCPluginEntry: called by FreeRDP when using /dvc:HELLO --- */
__declspec(dllexport) UINT VCAPITYPE DVCPluginEntry(IDRDYNVC_ENTRY_POINTS* pEntryPoints) {
    printf("[DVC Client] DVCPluginEntry loaded by FreeRDP!\n");
    fflush(stdout);

    if (!pEntryPoints || !pEntryPoints->RegisterPlugin) {
        printf("[DVC Client] ERROR: No entry points!\n"); fflush(stdout);
        return 1;
    }

    UINT err = pEntryPoints->RegisterPlugin(pEntryPoints, "HELLO", &g_DvcPlugin);
    if (err != 0) {
        printf("[DVC Client] RegisterPlugin failed: %u\n", err); fflush(stdout);
        return err;
    }

    printf("[DVC Client] Plugin registered successfully!\n");
    fflush(stdout);
    return 0;
}
