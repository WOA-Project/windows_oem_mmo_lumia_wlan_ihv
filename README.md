# WLAN IHV extension

`wlan_ihv.dll` is the Lumia Qualcomm user-mode WLAN extensibility component.
It connects the Windows WLAN extension callbacks to vendor NAN control
messages and translates vendor indications back into WLAN notifications.
It is not a kernel WLAN driver, a firmware implementation, or a complete
authentication stack.

## Service, adapters and callbacks

The [export definition](wlan_ihv.def) preserves
`Dot11ExtIhvGetVersionInfo` at ordinal 1, `Dot11ExtIhvInitService` at ordinal 2,
and `DllMain` at ordinal 3. [`src/service.c`](src/service.c) negotiates
extension version 0, retains the framework's `DOT11EXT_APIS`, and supplies the
19-entry SDK `DOT11EXT_IHV_HANDLERS` table. DLL attachment initializes shared
state, reads `HKLM\SOFTWARE\QUALCOMM\NAN\NanLogEnable`, and opens `IhvNaN.txt`
in `w+` mode. This retained file-opening side effect does not mean the original
diagnostic logging has been reconstructed.

[`src/adapter.c`](src/adapter.c) maintains an adapter list under a Windows
critical section. Records contain the interface GUID, description, operating
mode, connection state and reference count. Adapter initialization registers
EtherType `0x8899`. Asynchronous work records retain their adapter and callback
context; completion releases the reference and decrements the global worker
count. Service shutdown stops new work, waits for workers in 100-ms intervals,
then resets adapters and releases the copied framework API table. Adapter
stop/reset retains the original reference-count polling behavior rather than
introducing a new cancellation protocol.

The [callback implementation](src/callbacks.c) deliberately preserves limited
original behavior. The session callback succeeds without pending UI.
Profile validation returns reason `0x90002` with status `0x4e5`; capability
matching returns reason `0x10001` with status `0x491`. Packet-completion, UI and
802.1X callbacks return `ERROR_CALL_NOT_IMPLEMENTED`. The pre-association worker
also preserves its invalid-parameter completion after successful acquisition.
These paths must not be interpreted as a working authentication handshake.

[`src/profiles.c`](src/profiles.c) supplies three discovery profiles using
framework-owned allocation/free callbacks. They share connectivity XML and
select no-full-security, certificate WAPI, or PSK WAPI security fragments.
The WAPI fragments name `WPISMS4`; supplying that XML does not implement a
cipher or prove compatibility with a particular access point.

## Vendor request and indication flow

[`src/control.c`](src/control.c) accepts an outer request of at least 24 bytes
and extracts its selector from the 16-bit field at offset 16, shifted right
four bits. Selectors 0-10 and 99 feed the wire builders; selector 98 creates a
local version notification. Unknown selectors return success without sending
a request, and the callback does not use its output-buffer/bytes-returned
parameters. These are recovered vendor selectors, **not Windows IOCTL
function numbers**.

[`src/nan_requests.c`](src/nan_requests.c) and
[`src/nan_wire.c`](src/nan_wire.c) construct little-endian packets, translate
TLV identifiers and social-channel values, and bound variable-length copies.
Enable, publish, subscribe and configuration requests have separate layouts;
selector 99 provides a bounded raw-payload path. Declared wire lengths remain
distinct from bounded copied fields, and native pointer sizes are not inserted
into the serialized records.

[`src/transport.c`](src/transport.c) lazily opens a Windows WLAN API version-2
handle and enumerates interfaces. A sole interface is selected directly;
with multiple interfaces, selection uses the description substring `Atheros`.
The code adds a 24-byte vendor envelope and calls `WlanIhvControl` with
`wlan_ihv_control_type_driver`. It retains the original behavior of ignoring
that call's result after successful setup: a successful callback result is
not proof that firmware accepted a command.

The reverse path begins in [`src/indication.c`](src/indication.c).
NIC-specific indications with discriminator `0x037f0300` are decoded as fixed
responses or translated by [`src/nan_events.c`](src/nan_events.c). The latter
handles event IDs 7, 8, 13, 14, 15, 16, 19, 26, 29 and 32, including bounded
MAC, service/discovery and variable-data fields. Results are wrapped in
`L2_NOTIFICATION_DATA` with source `0x40`, code 3 and the adapter GUID, then
delivered through `Dot11ExtSendNotification`. Receive-packet handling itself
mostly manages adapter acquisition/release; this DLL is not a general
data-plane packet processor.

## Build

Requires EWDK 16299, MSVC 14.13.26128 and Windows SDK 10.0.16299.0.
Mount the EWDK at `E:\`, or specify its actual root:

```powershell
.\Build.ps1 -EwdkRoot E:\ -Configuration Release
.\Build.ps1 -EwdkRoot E:\ -Configuration Debug
```

The wrapper builds [wlan_ihv.sln](wlan_ihv.sln), containing
[wlan_ihv.vcxproj](wlan_ihv.vcxproj). Both configurations target ARM64 and
produce `build\ARM64\<configuration>\wlan_ihv.dll`. The depot includes all
production source, headers and the original export-name/ordinal definition.
It needs no recovery workspace, original binaries or tests.

## Release boundaries

This is reconstructed source, not original private source or a
hardware-certified replacement. Original diagnostic logging is omitted.
Bounded malformed-input and allocation-failure handling differs from the
original; adapter-reference, interface-selection and transport-result quirks
are retained. The Windows WLAN service, a compatible vendor driver and firmware
are runtime dependencies whose interoperability still requires validation.
No installation, signing material, development tests or test fixtures are
included.
