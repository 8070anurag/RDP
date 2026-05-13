#include <windows.h>
#include <wtsapi32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef WTS_CHANNEL_OPTION_DYNAMIC
#define WTS_CHANNEL_OPTION_DYNAMIC 0x00000001
#endif

int main(int argc, char* argv[]) {
    printf("==================================================\n");
    printf("   RdpChannel Server (Pure C Implementation)\n");
    printf("==================================================\n\n");

    DWORD flags = 0; // Default SVC
    const char* modeStr = "SVC";

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
            if (strcmp(argv[i+1], "dvc") == 0) {
                flags = WTS_CHANNEL_OPTION_DYNAMIC;
                modeStr = "DVC";
            } else if (strcmp(argv[i+1], "svc") == 0) {
                flags = 0;
                modeStr = "SVC";
            }
            i++;
        }
    }

    printf("[Server] Mode selected: %s\n", modeStr);
    printf("[Server] Opening channel 'HELLO'...\n");

    HANDLE hChannel = WTSVirtualChannelOpenEx(WTS_CURRENT_SESSION, "HELLO", flags);
    if (hChannel == NULL) {
        DWORD err = GetLastError();
        printf("[Server] Failed to open channel. Win32 error=%lu\n", err);
        if (err == 50) {
            printf("\nError 50 (ERROR_NOT_SUPPORTED) Note:\n");
            printf("  - If running in standard mstsc.exe, static channels must be requested during login.\n");
            printf("  - Use FreeRDP with /vc:HELLO to successfully initialize static virtual channels.\n");
        }
        return 1;
    }

    printf("[Server] Channel successfully opened! Handle=%p\n", hChannel);

    // Send greeting message
    const char* msg = "Hello from Pure C Server!";
    ULONG bytesWritten = 0;
    printf("[Server] Sending greeting message...\n");
    
    BOOL bSuccess = WTSVirtualChannelWrite(hChannel, (PCHAR)msg, (ULONG)strlen(msg), &bytesWritten);
    if (!bSuccess) {
        printf("[Server] Failed to write to channel. Win32 error=%lu\n", GetLastError());
    } else {
        printf("[Server] Successfully wrote %lu bytes.\n", bytesWritten);
    }

    // Read responses in loop
    printf("[Server] Waiting for incoming messages from client...\n");
    char buffer[4096];
    ULONG bytesRead = 0;

    while (1) {
        memset(buffer, 0, sizeof(buffer));
        bSuccess = WTSVirtualChannelRead(hChannel, 5000, buffer, sizeof(buffer) - 1, &bytesRead);
        if (bSuccess) {
            if (bytesRead > 0) {
                printf("[Server] Received %lu bytes: '%s'\n", bytesRead, buffer);
                
                // Echo response back
                const char* reply = "Server echoed your message!";
                WTSVirtualChannelWrite(hChannel, (PCHAR)reply, (ULONG)strlen(reply), &bytesWritten);
            }
        } else {
            DWORD err = GetLastError();
            // If timeout, just continue waiting
            if (err == ERROR_IO_INCOMPLETE || err == ERROR_TIMEOUT || err == WAIT_TIMEOUT) {
                continue;
            }
            printf("[Server] Read loop terminated. Win32 error=%lu\n", err);
            break;
        }
    }

    WTSVirtualChannelClose(hChannel);
    printf("[Server] Exiting.\n");
    return 0;
}
