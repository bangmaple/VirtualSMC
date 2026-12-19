# VirtualSMC for the HP ProBook 4 G1i (branch `hp-probook-4-g1i`)

This branch is acidanthera/VirtualSMC **ebea726** (1.3.9 source, current `master` when forked) plus two sensor-plugin
changes for the HP ProBook 4 G1i hackintosh (Arrow Lake). VirtualSMC itself and the other plugins are unchanged.

Full machine project (EFI, SSDTs, notes, other kexts): https://github.com/bangmaple/HP-PROBOOK-4-G1i-HACKINTOSH

## Changes

### SMCSuperIO 1.3.9d1: fan RPM without racing AppleACPIEC
- Problem: about two `AppleACPIEC: EC OBF=1 poll timed out` per hour. The Generic EC device (`ECDevice.cpp`
  readBytePMIO/sendECCommand) used raw inb/outb on EC ports 0x62/0x66 without AppleACPIEC's lock, and
  `sendECCommand` drained the output buffer first, which could eat the byte AppleACPIEC was waiting for. The ACPI EC
  transaction (battery, `_Qxx` events, hotkeys, AC) then failed.
- Fix: a 4-character `fanN-acpi` device property (on the LPC device, e.g. `PciRoot(0x0)/Pci(0x1f,0x0)`
  `fan0-acpi = "XFRM"`) makes the tachometer read evaluate that method on the PNP0C09 EC device. No port I/O for that fan.
- On this machine `EC0.XFRM` comes from `SSDT-HPFANRD` in the main repo (it calls the firmware's `\_TZ.GFRM`, which takes
  the EC mutex). Without the property SMCSuperIO behaves as upstream.

### SMCBatteryManager 1.3.10d5: HP battery and adapter information
- Real adapter rating from the optional ACPI method `AC.ACWT` (HP EC `ACPR`): `ACID` SMC key, PDTR clamp, VD0R/ID0R.
- Battery health (BDVT), PPBR/PSTR(Psys)/PDTR power keys, CBIS persistence.
- AlDente charge-limit keys BCLM/CH0B/CH0C through `BAT0.CHGS`/`BAT0.CHGI` (HP WMI battery-control mode 1 only),
  only with boot-arg `-smcbmchg`.
- The ACPI methods come from `SSDT-HPBATS` in the main repo; use the plugin together with that SSDT.

## Builds

| kext | version | sha256 of the installed executable |
|---|---|---|
| SMCSuperIO | 1.3.9d1 | `fb5561032ba79f242601f0100ee44e1276b79ca7568b32e7f1868d673beaa97a` |
| SMCBatteryManager | 1.3.10d5 | `3f1d0a7fe521541a74782ebe592a0ff31381c8f7bb1b039e3ca14071006aa083` |

Command-line build, no Xcode (Lilu 05001c3 source and MacKernelSDK 3f75008 in `$DEPS`):

```
DEPS=/path/to/deps VERSION=1.3.9d1  OUT=/path/to/out bash hp/build-smcsio.sh
DEPS=/path/to/deps VERSION=1.3.10d5 OUT=/path/to/out bash hp/build-smcbm.sh
```

A rebuild from this branch with Apple clang 21 has `__TEXT` and `__DATA` identical to the installed binaries
(`otool -tV`/`-dV`); only the 16-byte LC_UUID in the header differs, so the sha256 differs.

## Boot-args

| boot-arg | effect |
|---|---|
| `-smcbmchg` | enable the BCLM/CH0B/CH0C charge-control keys (off by default) |

## Credit and license

VirtualSMC is by vit9696, joedm, usrsse2 and the acidanthera contributors, BSD-3-Clause (see `LICENSE.txt`,
unchanged). The HP changes are under the same license.
