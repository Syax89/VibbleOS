# Security Policy

VibbleOS is an independent community fork of PebbleOS. It is not affiliated
with Core Devices, and Core Devices does not support it.

## Supported versions

Only the latest `main` and, once there is one, the latest VibbleOS release get
fixes. This is experimental firmware maintained on a best effort basis: no
response time is promised.

## Reporting a vulnerability

Do not put the details in a public issue or pull request.

1. Open the repository's
   [Security tab](https://github.com/Syax89/VibbleOS/security) and select
   **Report a vulnerability**.
2. If that button is not there, open an
   [issue](https://github.com/Syax89/VibbleOS/issues) that only asks for a
   private contact, without any details.

Include:

- the version in *Settings > System > Information* and the watch model
- a description of the problem and its impact
- steps or a minimal app to reproduce it, if you have one

Never include serial numbers, Bluetooth addresses, tokens or unredacted logs.

## Code that comes from PebbleOS

Most of the code comes from PebbleOS. A problem that also exists in the official
firmware should also reach that project, following
[its security policy](https://github.com/coredevices/PebbleOS/blob/main/SECURITY.md).
VibbleOS does not send it for you.

Problems in the official Pebble mobile app or in the online services the watch
uses are not VibbleOS problems: report them to Core Devices.

## Scope

The firmware and SDK in this repository: for example, a third-party app or
watchface escaping the app sandbox, reading or writing kernel memory, or
crashing the watch through a system call.
