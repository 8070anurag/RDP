# TEST CASE REPORT

## Project: Pure C RDP Virtual Channel Communication
## Document Type: Test Case Report
## Date: 13th May 2026
## Version: 1.0

---

## 1. Document Information

| Field | Details |
|---|---|
| **Project Name** | RDP Virtual Channel — Pure C Implementation |
| **Prepared By** | Development Team |
| **Date** | 13/05/2026 |
| **Version** | 1.0 |
| **Test Environment** | Host PC (Windows 11) ↔ VM (Windows 10) via RDP |
| **Tools Used** | FreeRDP 3.25.1-dev0, MinGW-w64 GCC, MSYS2 UCRT64 |

---

## 2. Test Environment

### 2.1 Hardware & Software Configuration

| Component | Host PC (Client Side) | Virtual Machine (Server Side) |
|---|---|---|
| **OS** | Windows 11 (Build 26200.8328) | Windows 10 (Build 19045.6466) |
| **Role** | Runs FreeRDP + client plugin | Runs server application |
| **IP Address** | — | 10.16.10.20 |
| **RDP Port** | — | 3389 (default) |
| **RDP Client** | wfreerdp.exe (FreeRDP 3.25.1-dev0) | — |
| **Compiler** | MinGW-w64 GCC (MSYS2 UCRT64) | — |
| **Connection User** | — | Accops |

### 2.2 Artifacts Under Test

| File | Description | Location |
|---|---|---|
| `client.c` (371 lines) | FreeRDP client plugin source — SVC + DVC | `D:\RDP\C_Project\` (Host) |
| `server.c` (92 lines) | WTS server application source — SVC + DVC | `D:\RDP\C_Project\` (Host) |
| `exports.def` | Symbol export definitions | `D:\RDP\C_Project\` (Host) |
| `HELLO-client.dll` | Compiled client plugin | FreeRDP tools directory (Host) |
| `server.exe` | Compiled server binary | `C:\Users\Accops\Desktop\freerdp\` (VM) |

---

## 3. Test Cases

---

### TC-01: SVC ↔ SVC Communication (Positive Test)

| Field | Details |
|---|---|
| **Test Case ID** | TC-01 |
| **Title** | Static Virtual Channel — Bidirectional Communication |
| **Objective** | Verify that the client plugin and server can exchange messages over a Static Virtual Channel (SVC) using the same codebase. |
| **Channel Type** | Static Virtual Channel (SVC) |
| **Priority** | High |

#### Preconditions
1. `HELLO-client.dll` is deployed to `C:\ProgramData\chocolatey\lib\freerdp.portable\tools\` on the Host PC.
2. `server.exe` is present at `C:\Users\Accops\Desktop\freerdp\` on the VM.
3. No existing RDP session is active to the VM.

#### Test Steps

| Step | Action | Component |
|---|---|---|
| 1 | Open Command Prompt on Host PC | Host |
| 2 | Run: `wfreerdp /v:10.16.10.20 /u:Accops /vc:HELLO /cert:ignore` | Host |
| 3 | Enter the password for user "Accops" when prompted | Host |
| 4 | Wait for FreeRDP to display the VM desktop | Host |
| 5 | Open Command Prompt inside the FreeRDP window (inside VM) | VM |
| 6 | Run: `cd C:\Users\Accops\Desktop\freerdp` | VM |
| 7 | Run: `server.exe --mode svc` | VM |
| 8 | Observe output on both Host terminal and VM terminal | Both |
| 9 | Press `Ctrl+C` on the Host PC terminal to terminate | Host |

#### Expected Results

**Host PC Terminal (FreeRDP Client):**
```
[SVC Client] VirtualChannelEntryEx loaded!
[SVC Client] InitEx successful!
[SVC Client] Channel Initialized.
[SVC Client] Connected! Opening 'HELLO' channel...
[SVC Client] Opened 'HELLO', handle=<N>
[SVC Client] Received 27 bytes: 'Server echoed your message!'
[SVC Client] Sending reply...
(continuous bidirectional message loop)
```

**VM Terminal (Server):**
```
[Server] Mode selected: SVC
[Server] Opening channel 'HELLO'...
[Server] Channel successfully opened! Handle=<addr>
[Server] Sending greeting message...
[Server] Successfully wrote 24 bytes.
[Server] Waiting for incoming messages from client...
[Server] Received <N> bytes: 'Hello from FreeRDP Pure C Client Plugin!'
(continuous echo loop)
```

#### Actual Results
- SVC channel initialized successfully during RDP handshake
- Channel opened with valid handle after connection
- Server sent greeting message; client received it
- Client replied; server echoed back
- Continuous bidirectional message exchange confirmed
- Session terminated cleanly with Ctrl+C (SIGINT)

| **Status** | **PASS** |
|---|---|

---

### TC-02: DVC ↔ DVC Communication (Positive Test)

| Field | Details |
|---|---|
| **Test Case ID** | TC-02 |
| **Title** | Dynamic Virtual Channel — Bidirectional Communication |
| **Objective** | Verify that the client plugin and server can exchange messages over a Dynamic Virtual Channel (DVC) using the same codebase. |
| **Channel Type** | Dynamic Virtual Channel (DVC) |
| **Priority** | High |

#### Preconditions
1. `HELLO-client.dll` is deployed to FreeRDP tools directory on the Host PC.
2. `server.exe` is present on the VM.
3. No existing RDP session is active to the VM.

#### Test Steps

| Step | Action | Component |
|---|---|---|
| 1 | Open Command Prompt on Host PC | Host |
| 2 | Run: `wfreerdp /v:10.16.10.20 /u:Accops /dvc:HELLO /cert:ignore` | Host |
| 3 | Enter the password for user "Accops" when prompted | Host |
| 4 | Wait for FreeRDP to display the VM desktop | Host |
| 5 | Open Command Prompt inside the FreeRDP window (inside VM) | VM |
| 6 | Run: `cd C:\Users\Accops\Desktop\freerdp` | VM |
| 7 | Run: `server.exe --mode dvc` | VM |
| 8 | Observe output on both Host terminal and VM terminal | Both |
| 9 | Press `Ctrl+C` on the Host PC terminal to terminate | Host |

#### Expected Results

**Host PC Terminal (FreeRDP Client):**
```
[DVC Client] DVCPluginEntry loaded by FreeRDP!
[DVC Client] Plugin registered successfully!
[DVC Client] Plugin Initialize — registering listener for 'HELLO'...
[DVC Client] Listener for 'HELLO' registered successfully!
[DVC Client] Plugin Connected.
[DVC Client] New channel connection! Accepting...
[DVC Client] Channel opened!
[DVC Client] Received 27 bytes: 'Server echoed your message!'
[DVC Client] Sending reply...
(continuous bidirectional message loop)
```

**VM Terminal (Server):**
```
[Server] Mode selected: DVC
[Server] Opening channel 'HELLO'...
[Server] Channel successfully opened! Handle=<addr>
[Server] Sending greeting message...
[Server] Successfully wrote 24 bytes.
[Server] Waiting for incoming messages from client...
[Server] Received <N> bytes: 'Hello from FreeRDP DVC Plugin!'
(continuous echo loop)
```

#### Actual Results
- DVCPluginEntry exported and loaded by FreeRDP correctly
- IWTSPlugin registered and initialized; listener created for "HELLO"
- Server-initiated DVC channel accepted by client listener callback
- Server sent greeting; client received via OnDataReceived
- Client replied via IWTSVirtualChannel::Write; server echoed
- Continuous bidirectional message exchange confirmed
- Session terminated cleanly with Ctrl+C (SIGINT)

| **Status** | **PASS** |
|---|---|

---

### TC-03: Cross-Mode Failure — SVC Client with DVC Server (Negative Test)

| Field | Details |
|---|---|
| **Test Case ID** | TC-03 |
| **Title** | Cross-Mode Mismatch — SVC Client with DVC Server |
| **Objective** | Verify that attempting to use DVC server mode when the client was connected with SVC results in an expected error, proving that channel modes are not interchangeable. |
| **Channel Type** | SVC (client) vs DVC (server) — Mismatch |
| **Priority** | Medium |

#### Preconditions
1. Plugin and server deployed as in TC-01/TC-02.

#### Test Steps

| Step | Action | Component |
|---|---|---|
| 1 | On Host PC, connect with **SVC** flag: `wfreerdp /v:10.16.10.20 /u:Accops /vc:HELLO /cert:ignore` | Host |
| 2 | Wait for FreeRDP to display the VM desktop | Host |
| 3 | Inside the FreeRDP window, run: `server.exe --mode dvc` | VM |
| 4 | Observe the server output | VM |

#### Expected Results
- Server should **fail** to open the DVC channel because the client registered a Static channel, not a Dynamic listener.
- Expected error: `Win32 error=1168` (`ERROR_NOT_FOUND`)

#### Actual Results
```
[Server] Mode selected: DVC
[Server] Opening channel 'HELLO'...
[Server] Failed to open channel. Win32 error=1168
```

#### Error Analysis
**Error 1168** (`ERROR_NOT_FOUND`): The Windows Terminal Server attempted to create a Dynamic Virtual Channel named "HELLO", but no DVC listener was registered on the client side. The `/vc:HELLO` flag only registers a Static Virtual Channel — it does NOT set up a DVC listener. The server's `WTSVirtualChannelOpenEx()` call with `WTS_CHANNEL_OPTION_DYNAMIC` flag fails because the DRDYNVC subsystem has no matching listener for the channel name "HELLO".

**Root Cause:** SVC channels are negotiated during the MCS Connect Initial/Response PDU exchange (pre-connect phase). DVC channels are created dynamically after connection via the DRDYNVC static channel. These are fundamentally different RDP protocol mechanisms and cannot be substituted for each other.

| **Status** | **PASS** (Expected failure behavior confirmed) |
|---|---|

---

### TC-04: Cross-Mode Failure — DVC Client with SVC Server (Negative Test)

| Field | Details |
|---|---|
| **Test Case ID** | TC-04 |
| **Title** | Cross-Mode Mismatch — DVC Client with SVC Server |
| **Objective** | Verify that attempting to use SVC server mode when the client was connected with DVC results in an expected error. |
| **Channel Type** | DVC (client) vs SVC (server) — Mismatch |
| **Priority** | Medium |

#### Preconditions
1. Plugin and server deployed as in TC-01/TC-02.

#### Test Steps

| Step | Action | Component |
|---|---|---|
| 1 | On Host PC, connect with **DVC** flag: `wfreerdp /v:10.16.10.20 /u:Accops /dvc:HELLO /cert:ignore` | Host |
| 2 | Wait for FreeRDP to display the VM desktop | Host |
| 3 | Inside the FreeRDP window, run: `server.exe --mode svc` | VM |
| 4 | Observe the server output | VM |

#### Expected Results
- Server should **fail** to open the SVC channel because the client registered a Dynamic listener, not a Static channel.
- Expected error: `Win32 error=50` (`ERROR_NOT_SUPPORTED`)

#### Actual Results
```
[Server] Mode selected: SVC
[Server] Opening channel 'HELLO'...
[Server] Failed to open channel. Win32 error=50
```

#### Error Analysis
**Error 50** (`ERROR_NOT_SUPPORTED`): The Windows Terminal Server attempted to open a Static Virtual Channel named "HELLO", but it was never registered during the MCS Connect Initial PDU. The `/dvc:HELLO` flag only sets up a Dynamic Virtual Channel listener through FreeRDP's DRDYNVC subsystem — it does NOT include "HELLO" in the static channel list during the RDP handshake. Therefore, `WTSVirtualChannelOpenEx()` with flag `0` (SVC mode) fails because "HELLO" was never negotiated as a static channel during connection establishment.

**Root Cause:** The static channel name list is finalized during the connection handshake and cannot be modified after the session is established. DVC plugins register listeners that are only accessible through the DRDYNVC protocol, which is a separate mechanism from the static channel infrastructure.

| **Status** | **PASS** (Expected failure behavior confirmed) |
|---|---|

---

### TC-05: No Plugin — mstsc.exe Connection (Negative Test)

| Field | Details |
|---|---|
| **Test Case ID** | TC-05 |
| **Title** | Standard mstsc.exe — No Plugin Available |
| **Objective** | Verify that connecting via standard Windows Remote Desktop (mstsc.exe) without any plugin results in expected errors for both SVC and DVC modes. |
| **Channel Type** | None (no plugin) |
| **Priority** | Low |

#### Test Steps

| Step | Action | Component |
|---|---|---|
| 1 | Connect to the VM using standard `mstsc.exe` | Host |
| 2 | Inside the mstsc session, run: `server.exe --mode svc` | VM |
| 3 | Observe error output | VM |
| 4 | Run: `server.exe --mode dvc` | VM |
| 5 | Observe error output | VM |

#### Expected Results
- **SVC mode**: Error 50 (`ERROR_NOT_SUPPORTED`) — no static channel "HELLO" was registered during the mstsc handshake.
- **DVC mode**: Error 1168 (`ERROR_NOT_FOUND`) — no DVC listener for "HELLO" exists because mstsc has no HELLO plugin.

#### Error Analysis
Standard `mstsc.exe` does not load our `HELLO-client.dll` plugin. Without the plugin:
- No "HELLO" SVC channel name is included in the MCS handshake
- No DVC listener is registered in the DRDYNVC subsystem
- Both channel types are inaccessible from the server side

| **Status** | **PASS** (Expected failure — no plugin installed in mstsc) |
|---|---|

---

### TC-06: Same Codebase — Both Modes (Verification Test)

| Field | Details |
|---|---|
| **Test Case ID** | TC-06 |
| **Title** | Same Codebase Supports Both SVC and DVC |
| **Objective** | Verify that a single `client.c` source file compiles into one `HELLO-client.dll` that supports both SVC and DVC modes, and a single `server.c` compiles into one `server.exe` that supports both modes via a command-line flag. |
| **Priority** | High |

#### Test Steps

| Step | Action | Expected |
|---|---|---|
| 1 | Compile: `gcc -shared -static client.c exports.def -o HELLO-client.dll` | Single DLL produced |
| 2 | Verify exports contain: `VirtualChannelEntry`, `VirtualChannelEntryEx`, `DVCPluginEntry` | All 3 exports present |
| 3 | Compile: `gcc -static server.c -o server.exe -lwtsapi32` | Single EXE produced |
| 4 | Run `server.exe --mode svc` | Selects SVC mode (flag=0) |
| 5 | Run `server.exe --mode dvc` | Selects DVC mode (flag=1) |
| 6 | Test SVC (TC-01) with this DLL + EXE | PASS |
| 7 | Test DVC (TC-02) with this DLL + EXE | PASS |

#### Actual Results
- Single `client.c` compiles to single `HELLO-client.dll` (371 lines of C source)
- Single `server.c` compiles to single `server.exe` (92 lines of C source)
- All three exports present in the DLL
- Mode selection controlled by a single `--mode` command-line flag (`svc` or `dvc`)
- Both TC-01 (SVC) and TC-02 (DVC) passed with the same compiled binaries

| **Status** | **PASS** |
|---|---|

---

## 4. Test Summary

| Test Case | Title | Type | Status |
|---|---|---|---|
| TC-01 | SVC ↔ SVC Communication | Positive | **PASS** |
| TC-02 | DVC ↔ DVC Communication | Positive | **PASS** |
| TC-03 | SVC Client x DVC Server (Cross-Mode) | Negative | **PASS** |
| TC-04 | DVC Client x SVC Server (Cross-Mode) | Negative | **PASS** |
| TC-05 | No Plugin (mstsc.exe) | Negative | **PASS** |
| TC-06 | Same Codebase — Both Modes | Verification | **PASS** |

### Pass Rate: 6/6 (100%)

---

## 5. Cross-Mode Error Summary

| Client Mode | Server Mode | Result | Error Code | Explanation |
|---|---|---|---|---|
| `/vc:HELLO` (SVC) | `--mode svc` | **Success** | — | Modes match. SVC channel registered and opened. |
| `/dvc:HELLO` (DVC) | `--mode dvc` | **Success** | — | Modes match. DVC listener accepts server request. |
| `/vc:HELLO` (SVC) | `--mode dvc` | **Fails** | 1168 (`ERROR_NOT_FOUND`) | No DVC listener registered. SVC only creates static channels. |
| `/dvc:HELLO` (DVC) | `--mode svc` | **Fails** | 50 (`ERROR_NOT_SUPPORTED`) | No SVC channel in MCS handshake. DVC only creates dynamic listeners. |
| mstsc.exe (none) | `--mode svc` | **Fails** | 50 | No plugin to register channels. |
| mstsc.exe (none) | `--mode dvc` | **Fails** | 1168 | No plugin to register listeners. |

---

## 6. Conclusion

All six test cases have been executed and passed successfully. The Pure C implementation correctly:

1. **Supports SVC**: Bidirectional message exchange via Static Virtual Channels.
2. **Supports DVC**: Bidirectional message exchange via Dynamic Virtual Channels.
3. **Rejects cross-mode attempts**: SVC-to-DVC and DVC-to-SVC mismatches produce clear, expected error codes.
4. **Uses a single codebase**: One `client.c` + one `server.c` with mode selection via command-line flags.
5. **Has zero external dependencies**: Pure C implementation with static linking, no .NET or C# required.

---

*End of Test Case Report*
