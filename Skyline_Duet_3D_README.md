# Skyline Duet 3D

**Full Project Title:** *Skyline Duet 3D: A Proposed Voice-Controlled Gaming Framework for Enhanced Learning in the Skill Ecosystem*  
**Release:** Windows Portable Release Candidate  
**Version:** `0.1.2+20261126.3`  
**Project Type:** 3D rooftop parkour game  
**Technology:** C++14, Raylib 5, Windows

> **Release status:** This is a release candidate, and candidate qualification is incomplete. Review the accompanying release work report before promoting this build as a final release.

## 1. Project Overview

Skyline Duet 3D is a Windows-based 3D rooftop parkour game in which two sisters, Naya and Sol, move across connected high-rise rooftops and negotiate traversal challenges. The game combines keyboard-based movement with an offline voice-control option built around the Windows Speech API (SAPI) recognizer and an included command grammar.

The project explores voice interaction as an additional way to control gameplay. Its proposed learning-oriented framing focuses on giving players an interactive environment in which to practise movement decisions, timing, directional control, coordination, and route navigation. The educational value of the framework is a project objective, not a claim of independently validated learning outcomes.

## 2. Abstract

Skyline Duet 3D presents a 3D rooftop parkour experience and a proposed voice-controlled gaming framework for the skill ecosystem. Developed in C++14 using Raylib 5, the Windows application follows Naya and Sol as they traverse high-rise rooftops using running, jumping, lane movement, dashing, wall kicks, and coordinated actions. Alongside keyboard input, the release candidate includes offline voice interaction through the Windows SAPI recognizer and a predefined command grammar. The project aims to explore how voice commands can provide an alternative gameplay interaction method while creating opportunities to practise timing, directional decisions, coordination, and spatial navigation. This README describes the project's purpose, gameplay, technical structure, controls, build process, and release-package behaviour.

## 3. Project Objectives

The key objectives of Skyline Duet 3D are to:

1. Develop a 3D parkour game set across connected rooftop environments.
2. Provide responsive movement mechanics, including running, jumping, lane shifting, dashing, wall kicks, and coordinated leaps.
3. Implement an offline voice-control option alongside conventional keyboard controls.
4. Explore voice-based interaction as a proposed approach for engaging players in movement timing, directional decisions, coordination, and route navigation.
5. Organize the C++ game runtime into modules for gameplay, world logic, rendering, HUD, content, and camera responsibilities.
6. Package the Windows release with the runtime assets and DLL dependencies required by the supplied executable.

## 4. Project Description

The game centres on Naya and Sol, two sisters who pursue a kite across a series of rooftops. Players guide the runners through rooftop routes and traversal elements such as gaps, ledges, vents, rails, ducts, and climbable wall tops. The project includes a story lobby before runner and mission selection, and the current design is focused on mission-based rooftop play rather than an open-world sandbox.

Naya and Sol have different gameplay specializations. Naya is designed as the speed-focused runner, with stronger dash and vault momentum. Sol is designed as the precision-focused runner, with wider landing tolerance and steadier recovery. The game also includes systems such as stamina, focus, combo flow, sync leaps, checkpoint recovery, rooftop lane guides, and visual effects.

Movement support includes swept landing checks, ledge assistance, coyote-time jumps, buffered jumps, wall kicks, and mantle recovery. These systems are intended to make rooftop traversal more readable and forgiving while preserving the timing and route choices central to parkour gameplay.

## 5. Voice-Controlled Interaction

The Windows portable release candidate includes offline voice control using the Windows SAPI recognizer and the bundled command grammar. Supported campaign-mission command patterns include:

- `Run`
- `Jump`
- `Go left` / `Move left`
- `Go right` / `Move right`
- `Jump left` / `Jump right`
- `Move left and jump` / `Move right and jump`
- `Left then jump` / `Right then jump`

Left and right voice commands steer across the roof while campaign forward momentum continues. Press `F4` to toggle voice control. The HUD reports microphone and recognition status. Voice control requires a working microphone and Windows speech-recognition support; keyboard controls remain available.

## 6. Controls

| Action | Keyboard / Mouse |
|---|---|
| Start or continue from Home | `Enter` or Play |
| Open Customize | `C` |
| Open Skills | `K` |
| Open Audio Settings | `O` |
| Run along rooftops | `A` / `D` or `Left` / `Right` |
| Shift depth lane | `W` / `S` or `Up` / `Down` |
| Jump or wall kick | `Space` |
| Dash | `Shift` |
| Swap lead runner | `Q` |
| Perform sync leap when sync is high | `E` |
| Pause | `P` |
| Restart | `R` |
| Toggle voice control | `F4` |
| Orbit follow camera | Hold right mouse button and move mouse |
| Back out of menus / quit gameplay | `Escape` |

## 7. Technology and Architecture

- **Language:** C++14
- **Graphics and game framework:** Raylib 5
- **Platform:** Windows
- **Voice recognition:** Windows SAPI recognizer with the included command grammar
- **Audio:** Raylib audio, generated high-definition stereo WAV assets, and the legacy `Sfx` fallback directory

The source project is organized around the following responsibilities:

| Path | Responsibility |
|---|---|
| `src\main.cpp` | Application entry point |
| `src\app` | Application shell and runtime startup |
| `src\core` | Raylib/Win32 platform includes and MinGW compatibility shims |
| `src\game\SkylineRuntime.cpp` | Runtime composition |
| `src\game\runtime` | Gameplay, world, rendering, HUD, content, and camera modules |
| `src\legacy` | Preserved earlier monolithic and partial-split code for reference |

## 8. Build and Package

### Development build

Run the following command from the project root:

```bat
build.bat
```

The development executable is written to:

```text
build\SkylineDuet3D.exe
```

### Optimized portable release package

From the project root, run:

```bat
build_release.bat
powershell -ExecutionPolicy Bypass -File tools\package_release.ps1
```

The package builder validates runtime assets and DLL dependencies, writes the portable release folder to `Build\Release\SkylineDuet3D\`, and creates the portable ZIP and SHA-256 file. `VERSION.txt` is the release version source.

## 9. Portable Release Contents and Data

The portable release package includes the `GraphicsPack`, `Sfx`, and `AudioPack` resources, character models, voice grammar, configuration, and MinGW runtime DLLs required by the supplied executable. The legacy multi-gigabyte `res\graphics_pack` data files remain in the development project and are not used by this manifest-driven release package.

When the game folder is writable, settings and portable saves are stored beside the game. In protected install locations, user data is stored under:

```text
%LOCALAPPDATA%\SkylineDuet3D
```

Existing user data from the original development project is not copied into this distribution. The game manages its data directory; do not remove or edit its files while the game is running.

## 10. Troubleshooting and Notices

For startup diagnostics, review:

```text
logs\game_startup.log
```

The MinGW runtime license texts are provided in `licenses\`. Third-party notices are provided in `THIRD-PARTY-NOTICES.txt`.

For installation and first-run instructions, see **Skyline_Duet_3D_Installation_Guide.pdf**.
