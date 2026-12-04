<p align="center">
  <img src="assets/banner.png" alt="GTAV Auto Gold Medals - Dual Edition" width="100%">
</p>

<h1 align="center">GTAV.AutoGoldMedals</h1>

<p align="center">
  <strong>Automatic Gold Medal Completion for Grand Theft Auto V</strong>
  <br>
  Enhanced &amp; Legacy | Dual Edition
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Version-3.7.1-B59436?style=flat-square" alt="Version">
  <img src="https://img.shields.io/badge/Language-C%2B%2B23-00599C?style=flat-square&logo=cplusplus" alt="C++23">
  <img src="https://img.shields.io/badge/Architecture-x64-555F70?style=flat-square" alt="x64">
  <img src="https://img.shields.io/badge/License-GPL--3.0-blue?style=flat-square" alt="GPL-3.0 License">
  <img src="https://img.shields.io/badge/Mode-Story%20Mode%20Only-darkred?style=flat-square" alt="Story Mode Only">
</p>

<p align="center">
  <a href="https://github.com/Gxbbykko/GTAV_AutoGoldMedals/actions/workflows/verify.yml">
    <img src="https://github.com/Gxbbykko/GTAV_AutoGoldMedals/actions/workflows/verify.yml/badge.svg?branch=main" alt="Source Verification">
  </a>
</p>

<p align="center">
  <a href="https://www.nexusmods.com/gta5enhanced/mods/2131">
    <img src="https://img.shields.io/badge/Download-Nexus%20Mods-DA8E35?style=for-the-badge&logo=nexusmods&logoColor=white" alt="Download on Nexus Mods">
  </a>
</p>

---

## Overview

GTAV.AutoGoldMedals is a standalone native ASI plugin designed to
automatically normalize eligible mission medal objectives in Grand Theft
Auto V Story Mode.

Rather than simply overriding the final medal percentage, the plugin
operates at the centralized mission objective evaluation level,
allowing the game's native statistics system to calculate, display and
record Gold Medal results.

A single implementation supports both GTA V Enhanced and GTA V Legacy,
with automatic executable identification and edition-specific runtime
validation.

No individual mission modifications, original game archive replacements,
external patching utilities or Script Hook V native calls are required.

## Features

- Automatic Gold Medal objective normalization.
- Unified support for GTA V Enhanced and GTA V Legacy.
- Automatic executable edition identification.
- Main storyline mission support.
- Strangers and Freaks mission support.
- Boolean objective normalization.
- Numerical objective normalization.
- Mission time objective correction.
- Strict five-second timer boundary policy.
- Accuracy objective normalization.
- Synchronized accuracy presentation and recorded statistics.
- Preservation of already successful measurements.
- Eligible checkpoint retry and invalidation handling.
- Native mission medal calculation.
- Native best-score retention.
- Mission Passed and Replay Mission consistency.
- Native save-game statistics persistence.
- Automatic script allocation discovery.
- Automatic reinstallation when the target script is reallocated.
- Prevention of redundant writes to normalized bytecode.
- Executable SHA-256 fingerprint validation.
- Edition-specific bytecode validation.
- Bounded runtime memory modification.
- Post-write verification.
- Session-wide patch disablement following a reported failed
  or uncertain write.
- No modifications to original game archives.
- No dependency on Script Hook V itself.

## Supported Versions

| Edition | Executable | Validated build |
| --- | --- | --- |
| GTA V Enhanced | GTA5_Enhanced.exe | 1.0.1158.16 |
| GTA V Legacy | GTA5.exe | 1.0.3889.0 |

Both editions are supported by the same compiled ASI and INI.

Compatibility is determined through the executable filename,
file size and SHA-256 fingerprint, not simply its version number.

Unsupported or modified executable fingerprints are rejected without
installing the runtime patch.

Future game updates may require new executable profiles and bytecode
verification before they can be supported.

## How It Works

The plugin targets the shared mission_stat_watcher script within
the RAGE script runtime.

Its normalization policy preserves successful objective measurements
and corrects eligible failed objectives before the native medal
statistics are finalized.

For failed whole-second upper-bound time objectives, the corrected
measurement uses a five-second boundary strictly below the required
limit.

Accuracy normalization is synchronized with both the Mission Passed
presentation and the recorded objective value.

The native game remains responsible for medal calculation, previous
best-score retention and save-game persistence.

The plugin does not automatically complete missions, bypass mission
progression or turn a failed mission into a successful mission.

### Runtime Pipeline

```mermaid
flowchart TD
    A[ASI Loader] --> B[Plugin Initialization]
    B --> C{Executable Validation}
    C -->|Enhanced| D[Enhanced Profile]
    C -->|Legacy| E[Legacy Profile]
    C -->|Unsupported| F[Disable Without Writes]
    D --> G[Registered Script Resolution]
    E --> G
    G --> H[Ownership and Bytecode Validation]
    H --> I[Deferred Patch Installation]
    I --> J[Post-write Verification]
    J --> K[Objective Normalization]
    K --> L[Native Medal Calculation]
    L --> M[Mission Results and Save Statistics]
```

## Installation

### Requirements

- A supported GTA V Enhanced or Legacy executable.
- A compatible x64 ASI Loader for the corresponding edition.
- Offline Story Mode.

Script Hook V is not required by the plugin itself.

### Installation Instructions

1. Close Grand Theft Auto V.
2. Back up your save files.
3. Download the compiled plugin from [Nexus Mods](https://www.nexusmods.com/gta5enhanced/mods/2131).
4. Extract GTAV.AutoGoldMedals.asi and GTAV.AutoGoldMedals.ini.
5. Copy both files into the game installation directory beside the
   corresponding GTA V executable.
6. Ensure that a compatible ASI Loader is installed.
7. Launch the game exclusively in offline Story Mode.

### Enhanced

```text
Grand Theft Auto V Enhanced/
|-- GTA5_Enhanced.exe
|-- GTAV.AutoGoldMedals.asi
|-- GTAV.AutoGoldMedals.ini
`-- Compatible x64 ASI Loader
```

### Legacy

```text
Grand Theft Auto V/
|-- GTA5.exe
|-- GTAV.AutoGoldMedals.asi
|-- GTAV.AutoGoldMedals.ini
`-- Compatible x64 ASI Loader
```

The Legacy static library is linked into the unified ASI at compile
time and must not be installed separately.

## Configuration

The plugin reads GTAV.AutoGoldMedals.ini during initialization.

```ini
[General]
OfflineStoryMode=1
EnableAutomaticPatch=1
EnablePausedPatch=0
```

| Setting | Default | Description |
| --- | --- | --- |
| OfflineStoryMode | 1 | Manual acknowledgement of offline Story Mode use. |
| EnableAutomaticPatch | 1 | Enables automatic runtime patch installation. |
| EnablePausedPatch | 0 | Enables the experimental manual F8 diagnostic mode when automatic mode is disabled. |

Automatic and manual patch modes must not be enabled simultaneously.

Disabling both patch modes selects read-only script resolution.

OfflineStoryMode is a manual acknowledgement, not automatic detection
of GTA Online.

The former ExactTimeLimit setting is retired and ignored.

## Runtime Logging

The plugin creates GTAV.AutoGoldMedals.log beside the ASI.

A supported Enhanced initialization reports:

```text
BUILD=3.7.1 DUAL_EDITION
PROFILE=ENHANCED_1.0.1158.16 SHA256=PASS
```

A supported Legacy initialization reports:

```text
BUILD=3.7.1 DUAL_EDITION
PROFILE=LEGACY_1.0.3889.0 SHA256=PASS
```

A verified patch installation reports:

```text
PATCH_RESULT=APPLIED_VERIFIED
```

The normalized bytecode state is reported as:

```text
STATE=ROUNDED_TIME_NORMALIZED
```

The target script may be registered, deregistered or reallocated during
gameplay. An idle resolver state does not necessarily indicate an error.

If a failed or uncertain write is reported, further patch installation
attempts are disabled for the remainder of the session.

## Technical Specifications

| Component | Specification |
| --- | --- |
| Implementation | Native C++ |
| Language Standard | C++23 |
| Architecture | x86-64 |
| Platform | Microsoft Windows |
| Compiler Toolset | MSVC v145 |
| Development Environment | Visual Studio 2026 |
| Build Configuration | Release / x64 |
| Runtime Library | Static CRT (/MT) |
| Plugin Format | ASI |
| Configuration Format | INI |
| Executable Validation | SHA-256 |
| Runtime Target | mission_stat_watcher |
| Patch Region | 229-byte edition-specific replacement |
| External Runtime Dependency | Compatible ASI Loader |

## Source Architecture

| Component | Responsibility |
| --- | --- |
| DllMain | Plugin entry point and worker initialization. |
| Plugin | Configuration, logging and runtime orchestration. |
| GameProfile | Executable validation and edition identification. |
| ScriptResolver | Registered script resolution and validation. |
| PatchManager | Validated runtime patch installation. |
| Bytecode | Enhanced references and shared bytecode handling. |
| GTAVLegacy | Legacy-specific profiles and bytecode references. |
| BytecodeTests | Portable C++23 verification tests. |
| VerifyBytecode.py | Restricted VM-model and normalization verification. |

## Building From Source

Requirements:

- Visual Studio 2026.
- Desktop development with C++ workload.
- MSVC v145 toolset.
- Windows SDK.
- C++23 compiler support.

Clone the repository:

```powershell
git clone https://github.com/Gxbbykko/GTAV_AutoGoldMedals.git
cd GTAV_AutoGoldMedals
```

Open GTAV.AutoGoldMedals.slnx in Visual Studio.

Select Release and x64, then rebuild the solution.

The main project automatically links the Legacy static library and
copies the INI into the output directory.

Expected outputs:

```text
x64/Release/
|-- GTAV.AutoGoldMedals.asi
`-- GTAV.AutoGoldMedals.ini
```

## Source Verification

The repository includes automated GitHub Actions checks for:

- Portable C++23 compilation and bytecode tests.
- Python normalization and VM-model verification.
- Native MSVC Release x64 compilation.

The local verification suite has successfully evaluated:

| Verification | Scenarios |
| --- | ---: |
| Enhanced rounded-policy tests | 66,465 |
| Legacy rounded-policy tests | 66,465 |
| Comparator tests | 2,040 |
| Normalization tests | 24,480 |
| Special-objective checks | 360 |

Portable C++23 tests:

```bash
g++ -std=c++23 -Wall -Wextra -Wpedantic \
    -I. Bytecode.cpp BytecodeTests.cpp \
    GTAVLegacy/LegacyProfile.cpp \
    GTAVLegacy/LegacyBytecode.cpp \
    -o bytecode-tests

./bytecode-tests
```

Python verification:

```bash
python VerifyBytecode.py
```

Python and the portable test executable are development utilities.
Neither is required when using the compiled ASI.

## Validation Status

Representative gameplay testing has confirmed automatic Gold Medal
normalization on both supported editions, including Mission Passed
results, Replay Mission statistics, checkpoint retries and native
save persistence.

The entire storyline has not been exhaustively tested.

Runtime ownership checks and deferred installation reduce the risk
of concurrent bytecode access, but a guaranteed VM synchronization
point has not been established.

The runtime log therefore retains VM_SAFE_POINT=UNVERIFIED.

Automated model tests and successful gameplay tests do not constitute
a formal guarantee of universal runtime compatibility.

## Distribution

GitHub is used exclusively for source code visibility,
technical documentation, version tracking and automated verification.

Compiled plugin downloads are distributed through Nexus Mods.

**Official download:** [Nexus Mods - Auto Gold Medals](https://www.nexusmods.com/gta5enhanced/mods/2131)

## Uninstallation

Close the game and remove GTAV.AutoGoldMedals.asi and
GTAV.AutoGoldMedals.ini from the game directory.

The generated GTAV.AutoGoldMedals.log may also be removed.

Previously recorded mission medals remain part of the native save
statistics. Removing the plugin does not automatically revert them.

## Important Notice

This plugin is exclusively intended for offline Story Mode.

Do not use it in GTA Online.

Back up your saves before using any runtime modification.

## Credits

Developed by **Gxbbykko**.

Grand Theft Auto V, GTA V Enhanced, Rockstar Games and their
associated trademarks and logos belong to their respective owners.

This is an independent, unofficial modification and is not affiliated
with or endorsed by Rockstar Games or Take-Two Interactive.

## License

Copyright (c) 2026 Gxbbykko.

The project's original source code is licensed under the
GNU General Public License, version 3 only (GPL-3.0-only).

You may use, modify and redistribute this software under the
terms and conditions of the GNU GPLv3.

See [LICENSE](LICENSE) for details.

Third-party trademarks, artwork and game-derived material are not
relicensed under the project's GPL-3.0 License.


---

<p align="center">
  <img src="assets/poster.png" alt="GTAV Auto Gold Medals promotional artwork" width="450">
</p>

<p align="center">
  <strong>GTAV.AutoGoldMedals v3.7.1</strong>
  <br>
  Dual Edition | Enhanced &amp; Legacy
  <br>
  Developed by Gxbbykko
</p>
