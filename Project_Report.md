# PROJECT REPORT

## Pure C RDP Virtual Channel Communication System
## Date: 13th May 2026
## Version: 1.0

---

## Table of Contents

1. Introduction
2. Problem Statement
3. Objectives
4. System Architecture
5. Technology Stack
6. Implementation Details
7. Source Code Structure
8. Build and Deployment
9. Test Results
10. Technical Challenges and Solutions
11. Conclusion
12. References

---

## 1. Introduction

Remote Desktop Protocol (RDP) virtual channels provide a mechanism for extending the capabilities of an RDP connection by allowing custom data to be exchanged between a client application (running on the host PC) and a server application (running inside the remote desktop session). Virtual channels operate as named, bidirectional data pipes that run alongside the standard RDP graphics, input, and audio streams.

This project implements a **Pure C language** solution for creating and testing both types of RDP virtual channels:

- **Static Virtual Channels (SVC)**: Registered during the RDP connection handshake, available for the entire session duration.
- **Dynamic Virtual Channels (DVC)**: Created on-demand after the connection is established, providing more flexibility.

The solution is built entirely in C without any .NET, C#, or COM dependencies, using **FreeRDP** as the open-source RDP client on the host side and standard **Windows Terminal Services APIs** on the server side inside the VM.

---

## 2. Problem Statement

> **"Using the same codebase, test both Static Virtual Channel (SVC) and Dynamic Virtual Channel (DVC) communication between a Host PC and a Virtual Machine over RDP."**

### Requirements
1. A single client plugin DLL that supports both SVC and DVC modes.
2. A single server executable that supports both SVC and DVC modes via a command-line flag.
3. Bidirectional message exchange (Host → VM and VM → Host) for both channel types.
4. Cross-mode verification: SVC↔DVC mismatches should produce clear, documented errors.
5. Pure C implementation with no .NET dependencies.
6. Portable binaries with static linking (zero runtime dependencies).

---

## 3. Objectives

| # | Objective | Status |
|---|---|---|
| 1 | Implement SVC client plugin for FreeRDP in pure C | Achieved |
| 2 | Implement DVC client plugin for FreeRDP in pure C | Achieved |
| 3 | Implement server application using WTS API for both SVC/DVC | Achieved |
| 4 | Single codebase for both modes (flag-based switching) | Achieved |
| 5 | Bidirectional communication for both SVC and DVC | Achieved |
| 6 | Document cross-mode error behavior | Achieved |
| 7 | Zero external dependencies (static linking) | Achieved |

---

## 4. System Architecture

### 4.1 High-Level Architecture

```
┌───────────────────────────────────────┐
│            HOST PC (Windows 11)       │
│                                       │
│  ┌─────────────────────────────────┐  │
│  │       wfreerdp.exe              │  │
│  │    (FreeRDP RDP Client)         │  │
│  │                                 │  │
│  │  ┌───────────────────────────┐  │  │
│  │  │    HELLO-client.dll       │  │  │
│  │  │                           │  │  │
│  │  │  SVC: VirtualChannelEntryEx  │  │
│  │  │  DVC: DVCPluginEntry      │  │  │
│  │  └───────────────────────────┘  │  │
│  └──────────────┬──────────────────┘  │
│                 │                     │
└─────────────────┼─────────────────────┘
                  │ RDP Protocol (TCP 3389)
                  │ HELLO Virtual Channel
┌─────────────────┼─────────────────────┐
│                 │                     │
│  ┌──────────────┴──────────────────┐  │
│  │     Windows Terminal Server     │  │
│  │       (termsrv.dll)             │  │
│  │                                 │  │
│  │  ┌───────────────────────────┐  │  │
│  │  │      server.exe           │  │  │
│  │  │                           │  │  │
│  │  │  SVC: WTSVirtualChannel   │  │  │
│  │  │        OpenEx(flag=0)     │  │  │
│  │  │  DVC: WTSVirtualChannel   │  │  │
│  │  │        OpenEx(flag=1)     │  │  │
│  │  └───────────────────────────┘  │  │
│  └─────────────────────────────────┘  │
│                                       │
│        VIRTUAL MACHINE (Windows 10)   │
└───────────────────────────────────────┘
```

### 4.2 SVC Data Flow

```
Phase 1: Connection Handshake (Pre-Connect)
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
  FreeRDP loads HELLO-client.dll
       │
       ▼
  Calls VirtualChannelEntryEx()
       │
       ▼
  Plugin calls pVirtualChannelInitEx()
  → Registers "HELLO" as SVC channel name
       │
       ▼
  FreeRDP includes "HELLO" in MCS Connect Initial PDU
       │
       ▼
  Windows Terminal Server accepts "HELLO" in MCS Connect Response
       │
       ▼
  CHANNEL_EVENT_CONNECTED callback fires
       │
       ▼
  Plugin calls pVirtualChannelOpenEx()
  → Opens the channel for data exchange


Phase 2: Data Exchange (Post-Connect)
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
  Server: WTSVirtualChannelOpenEx(session, "HELLO", 0)
       │
       ▼
  Server: WTSVirtualChannelWrite() → "Hello from Pure C Server!"
       │
       ▼                          ← RDP Protocol →
  Client: SvcOpenEventProcEx() receives data
       │
       ▼
  Client: pVirtualChannelWriteEx() → "Hello from FreeRDP Pure C Client Plugin!"
       │
       ▼                          ← RDP Protocol →
  Server: WTSVirtualChannelRead() receives reply
       │
       ▼
  Server: Echoes → "Server echoed your message!"
       │
       ▼
  (Continuous bidirectional loop)
```

### 4.3 DVC Data Flow

```
Phase 1: Plugin Registration (Post-Connect)
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
  FreeRDP loads HELLO-client.dll
       │
       ▼
  Calls DVCPluginEntry()
       │
       ▼
  Plugin calls RegisterPlugin("HELLO", &g_DvcPlugin)
       │
       ▼
  FreeRDP calls IWTSPlugin::Initialize()
       │
       ▼
  Plugin calls CreateListener("HELLO", &listenerCallback)
  → Registers DVC listener for channel name "HELLO"


Phase 2: Channel Creation (Server-Initiated)
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
  Server: WTSVirtualChannelOpenEx(session, "HELLO", WTS_CHANNEL_OPTION_DYNAMIC)
       │
       ▼
  Windows Terminal Server sends DVC Create Request PDU
       │                          ← DRDYNVC Protocol →
       ▼
  FreeRDP DRDYNVC module receives request
       │
       ▼
  Calls IWTSListenerCallback::OnNewChannelConnection()
       │
       ▼
  Plugin accepts → provides IWTSVirtualChannelCallback


Phase 3: Data Exchange
━━━━━━━━━━━━━━━━━━━━━━
  Server: WTSVirtualChannelWrite() → "Hello from Pure C Server!"
       │                          ← RDP Protocol →
       ▼
  Client: IWTSVirtualChannelCallback::OnDataReceived()
       │
       ▼
  Client: IWTSVirtualChannel::Write() → "Hello from FreeRDP DVC Plugin!"
       │                          ← RDP Protocol →
       ▼
  Server: WTSVirtualChannelRead() receives reply
       │
       ▼
  (Continuous bidirectional loop)
```

---

## 5. Technology Stack

| Component | Technology | Purpose |
|---|---|---|
| **Language** | C (C99) | All source code |
| **Compiler** | MinGW-w64 GCC (MSYS2 UCRT64) | Cross-compilation on Windows |
| **Linking** | Static (`-static`) | Zero runtime dependencies |
| **Client RDP** | FreeRDP 3.25.1-dev0 (wfreerdp.exe) | Open-source RDP client |
| **Server API** | WTS API (`wtsapi32.dll`) | Windows Terminal Services |
| **Channel API** | `cchannel.h` | RDP Virtual Channel interface |
| **Package Manager** | Chocolatey | FreeRDP installation |
| **OS (Host)** | Windows 11 | Development and client machine |
| **OS (VM)** | Windows 10 | Server-side testing |

---

## 6. Implementation Details

### 6.1 Server Application (`server.c` — 92 lines)

The server runs inside the VM's RDP session and uses the standard Windows Terminal Services Virtual Channel API (`wtsapi32.dll`).

#### Key API Calls

| API Function | SVC Mode (flag=0) | DVC Mode (flag=1) |
|---|---|---|
| `WTSVirtualChannelOpenEx()` | Opens pre-registered static channel | Creates dynamic channel via DRDYNVC |
| `WTSVirtualChannelWrite()` | Sends data to client | Sends data to client |
| `WTSVirtualChannelRead()` | Receives data from client | Receives data from client |
| `WTSVirtualChannelClose()` | Closes channel | Closes channel |

#### Mode Selection
```c
// Command line: server.exe --mode svc  OR  server.exe --mode dvc
if (strcmp(argv[i+1], "dvc") == 0) {
    flags = WTS_CHANNEL_OPTION_DYNAMIC;  // flag = 1
} else {
    flags = 0;                           // flag = 0 (SVC)
}
HANDLE hChannel = WTSVirtualChannelOpenEx(WTS_CURRENT_SESSION, "HELLO", flags);
```

The only difference between SVC and DVC on the server side is the `flags` parameter passed to `WTSVirtualChannelOpenEx()`. All subsequent Read/Write/Close operations are identical.

### 6.2 Client Plugin — SVC (`client.c`, Lines 1–150)

The SVC implementation exports `VirtualChannelEntryEx`, which FreeRDP calls during the pre-connect phase.

#### FreeRDP Extended Entry Points Structure

When FreeRDP calls `VirtualChannelEntryEx`, it passes a `CHANNEL_ENTRY_POINTS_FREERDP_EX` struct (72 bytes) containing **only** Ex-variant function pointers:

```
Offset  Field                    Size
──────  ─────────────────────    ────
0       cbSize                   4 bytes
4       protocolVersion          4 bytes
8       pVirtualChannelInitEx    8 bytes (pointer)
16      pVirtualChannelOpenEx    8 bytes (pointer)
24      pVirtualChannelCloseEx   8 bytes (pointer)
32      pVirtualChannelWriteEx   8 bytes (pointer)
40      MagicNumber (0x46524450) 4 bytes ("FRDP")
44      padding                  4 bytes
48      pExtendedData            8 bytes (pointer)
56      pInterface               8 bytes (pointer)
64      context                  8 bytes (pointer)
──────                           ────
Total                            72 bytes
```

> **Critical Discovery:** FreeRDP has TWO separate structs — `CHANNEL_ENTRY_POINTS_FREERDP` (for `VirtualChannelEntry`) and `CHANNEL_ENTRY_POINTS_FREERDP_EX` (for `VirtualChannelEntryEx`). The Ex struct contains ONLY the Ex function pointers at offsets 8-32, NOT the standard Init/Open/Close/Write pointers.

#### SVC Callback Chain
```
VirtualChannelEntryEx()
  → pVirtualChannelInitEx()  — registers "HELLO" channel
      → SvcInitEventProcEx(CHANNEL_EVENT_INITIALIZED)
      → SvcInitEventProcEx(CHANNEL_EVENT_CONNECTED)
          → pVirtualChannelOpenEx("HELLO")  — opens channel
              → SvcOpenEventProcEx(CHANNEL_EVENT_DATA_RECEIVED)
                  → pVirtualChannelWriteEx()  — sends reply
```

### 6.3 Client Plugin — DVC (`client.c`, Lines 153–371)

The DVC implementation exports `DVCPluginEntry`, which FreeRDP calls during the post-connect phase via the DRDYNVC subsystem.

#### DVC Vtable Interfaces

The DVC plugin system uses COM-like C vtable interfaces (function pointer tables):

| Interface | Implemented By | Purpose |
|---|---|---|
| `IWTSPlugin` | Our plugin | Plugin lifecycle (Initialize, Connected, Terminated) |
| `IWTSListenerCallback` | Our plugin | Accept/reject incoming DVC connections |
| `IWTSVirtualChannelCallback` | Our plugin | Handle received data, channel open/close |
| `IWTSVirtualChannelManager` | FreeRDP | Create listeners for channel names |
| `IWTSVirtualChannel` | FreeRDP | Write data to the channel |
| `IDRDYNVC_ENTRY_POINTS` | FreeRDP | Register plugins with the DVC subsystem |

#### DVC Plugin Initialization Chain
```
DVCPluginEntry(pEntryPoints)
  → pEntryPoints->RegisterPlugin("HELLO", &g_DvcPlugin)
      → FreeRDP calls g_DvcPlugin.Initialize(plugin, channelMgr)
          → channelMgr->CreateListener("HELLO", &listenerCallback)
              → Listener registered. Waiting for server...

When server opens DVC:
  → listenerCallback.OnNewChannelConnection(channel)
      → Accept connection, provide channelCallback
          → channelCallback.OnDataReceived(data)
              → channel->Write(reply)
```

### 6.4 Exported Entry Points

The plugin DLL exports three entry points via `exports.def`:

| Export Name | Calling Convention | Called By | Purpose |
|---|---|---|---|
| `VirtualChannelEntry` | `__cdecl` | mstsc.exe | Standard SVC (stub, returns FALSE) |
| `VirtualChannelEntryEx` | `__cdecl` | FreeRDP (`/vc:HELLO`) | Extended SVC initialization |
| `DVCPluginEntry` | `__cdecl` | FreeRDP (`/dvc:HELLO`) | DVC plugin registration |

> **Important:** The export name `DVCPluginEntry` must use all-caps "DVC". FreeRDP uses `GetProcAddress()` which is case-sensitive. Using `DvcPluginEntry` (lowercase vc) will fail to load.

---

## 7. Source Code Structure

### 7.1 File Overview

```
D:\RDP\C_Project\
├── client.c          # Client plugin (SVC + DVC) — 371 lines
├── server.c          # Server application — 92 lines
├── exports.def       # DLL export definitions — 4 lines
├── HELLO-client.dll  # Compiled plugin (output)
└── server.exe        # Compiled server (output)
```

### 7.2 `client.c` Structure

| Section | Lines | Description |
|---|---|---|
| Header includes & comments | 1-15 | Windows headers, cchannel.h, documentation |
| SVC type definitions | 17-59 | Ex callback types, function pointer types, struct |
| SVC global state | 61-63 | Entry points, handles |
| SVC callbacks | 65-116 | `SvcOpenEventProcEx`, `SvcInitEventProcEx` |
| SVC entry points | 118-150 | `VirtualChannelEntryEx`, `VirtualChannelEntry` |
| DVC type definitions | 153-235 | Vtable interface structs, IDRDYNVC_ENTRY_POINTS |
| DVC global state | 237-240 | Channel pointer |
| DVC channel callback | 242-286 | `OnDataReceived`, `OnOpen`, `OnClose` |
| DVC listener callback | 288-307 | `OnNewChannelConnection` |
| DVC plugin implementation | 309-349 | `Initialize`, `Connected`, `Disconnected`, `Terminated` |
| DVC entry point | 351-370 | `DVCPluginEntry` |

### 7.3 `server.c` Structure

| Section | Lines | Description |
|---|---|---|
| Headers & constants | 1-9 | Windows headers, WTS_CHANNEL_OPTION_DYNAMIC |
| Main function | 11-91 | Argument parsing, channel open, write, read loop |
| Mode selection | 19-30 | `--mode svc` (flag=0) / `--mode dvc` (flag=1) |
| Channel operations | 35-88 | Open, Write greeting, Read loop with echo |

---

## 8. Build and Deployment

### 8.1 Build Commands

```powershell
# Set compiler path
$env:PATH="C:\msys64\ucrt64\bin;" + $env:PATH

# Compile client plugin
gcc -shared -static client.c exports.def -o HELLO-client.dll

# Compile server
gcc -static server.c -o server.exe -lwtsapi32
```

### 8.2 Deployment

```powershell
# Deploy plugin to FreeRDP (requires Admin)
Copy-Item -Force HELLO-client.dll `
    C:\ProgramData\chocolatey\lib\freerdp.portable\tools\HELLO-client.dll

# Copy server to VM
# Place server.exe at: C:\Users\Accops\Desktop\freerdp\server.exe
```

### 8.3 Execution Commands

| Test | Host PC Command | VM Command |
|---|---|---|
| **SVC** | `wfreerdp /v:10.16.10.20 /u:Accops /vc:HELLO /cert:ignore` | `server.exe --mode svc` |
| **DVC** | `wfreerdp /v:10.16.10.20 /u:Accops /dvc:HELLO /cert:ignore` | `server.exe --mode dvc` |

---

## 9. Test Results

All test cases passed. Detailed results are available in the separate Test Case Report.

| Test Case | Description | Status |
|---|---|---|
| TC-01 | SVC ↔ SVC bidirectional communication | **PASS** |
| TC-02 | DVC ↔ DVC bidirectional communication | **PASS** |
| TC-03 | Cross-mode: SVC client, DVC server (Error 1168) | **PASS** |
| TC-04 | Cross-mode: DVC client, SVC server (Error 50) | **PASS** |
| TC-05 | No plugin: mstsc.exe (Errors 50/1168) | **PASS** |
| TC-06 | Same codebase verification | **PASS** |

**Overall Pass Rate: 6/6 (100%)**

---

## 10. Technical Challenges and Solutions

### Challenge 1: FreeRDP Plugin Loading
**Problem:** FreeRDP could not find our DLL. It searches specific paths with a specific naming convention.
**Solution:** Named the DLL `HELLO-client.dll` (matching FreeRDP's `<channelname>-client.dll` pattern) and placed it in FreeRDP's tools directory.

### Challenge 2: Struct Layout Mismatch
**Problem:** The plugin crashed when calling `pVirtualChannelInitEx`. FreeRDP's struct layout was different from what we assumed.
**Solution:** By reading FreeRDP's actual source code (`svc.h`), we discovered that `VirtualChannelEntryEx` receives `CHANNEL_ENTRY_POINTS_FREERDP_EX` — a completely different struct that contains ONLY Ex function pointers, not the standard ones. The MagicNumber field (`0x46524450` = "FRDP") at offset 40 confirmed the correct layout.

### Challenge 3: Function Pointer Signature Mismatch
**Problem:** `pVirtualChannelOpenEx` crashed because our typedef used `DWORD` (32-bit) for the second parameter, but FreeRDP uses `LPVOID pInitHandle` (64-bit pointer). On x86-64, this truncated the pointer.
**Solution:** Corrected all Ex function pointer typedefs to match FreeRDP's actual signatures from the WinPR headers.

### Challenge 4: Case-Sensitive Export Name
**Problem:** FreeRDP's DVC loader searches for `DVCPluginEntry` (all caps "DVC"), but our exports.def initially had `DvcPluginEntry` (mixed case). Windows `GetProcAddress()` is case-sensitive.
**Solution:** Renamed the export to `DVCPluginEntry` in both the C source and the `.def` file.

### Challenge 5: DVC Interface Implementation
**Problem:** FreeRDP's DVC system uses COM-like vtable interfaces in C, requiring precise struct layout matching between our MinGW GCC-compiled plugin and FreeRDP's MSVC-compiled binary.
**Solution:** Defined all vtable structures (`IWTSPlugin`, `IWTSListenerCallback`, `IWTSVirtualChannelCallback`, etc.) based on FreeRDP's `dvc.h` source code. The x86-64 Windows ABI ensures identical struct layouts between MSVC and GCC.

---

## 11. Conclusion

This project successfully demonstrates bidirectional communication between a Host PC and a Virtual Machine through both Static Virtual Channels (SVC) and Dynamic Virtual Channels (DVC) using RDP. The implementation achieves all stated objectives:

1. **Single Codebase**: One `client.c` (371 lines) produces a single DLL supporting both SVC and DVC. One `server.c` (92 lines) produces a single executable with mode selection via `--mode svc/dvc`.

2. **Pure C Implementation**: The entire solution is written in C with no .NET, C#, or COM dependencies. Static linking ensures zero runtime dependencies.

3. **Bidirectional Communication**: Both SVC and DVC modes demonstrate continuous, real-time message exchange between the host and VM.

4. **Protocol-Level Understanding**: The cross-mode tests (TC-03, TC-04) demonstrate a deep understanding of how SVC and DVC differ at the protocol level — SVC channels are negotiated during the MCS handshake, while DVC channels are created dynamically via the DRDYNVC subsystem.

5. **Compatibility**: The plugin integrates with FreeRDP 3.x's internal APIs by correctly matching struct layouts, vtable interfaces, and function signatures reverse-engineered from FreeRDP's open-source codebase.

---

## 12. References

1. FreeRDP Source Code — SVC Interface: `https://github.com/FreeRDP/FreeRDP/blob/master/include/freerdp/svc.h`
2. FreeRDP Source Code — DVC Interface: `https://github.com/FreeRDP/FreeRDP/blob/master/include/freerdp/dvc.h`
3. Microsoft RDP Virtual Channel Reference: `https://learn.microsoft.com/en-us/windows/win32/termserv/virtual-channels`
4. Microsoft WTS API Reference: `https://learn.microsoft.com/en-us/windows/win32/api/wtsapi32/`
5. MS-RDPEDYC — Dynamic Virtual Channels Extension: `https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-rdpedyc/`

---

*End of Project Report*
