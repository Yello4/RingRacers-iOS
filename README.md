# Dr. Robotnik's Ring Racers for iOS (unofficial port)

An unofficial iOS / iPadOS port of [Dr. Robotnik's Ring Racers](https://www.kartkrew.org) v2.4
by Kart Krew Dev, built with SDL2 and the OpenGL ES 2 renderer backend from the
[Ring Racers Android port](https://github.com/thegreatbbd94-ux/ring-racers-srb2-port).

- arm64, iOS / iPadOS 14 or newer
- OpenGL ES 2 presentation (software renderer → GLES2 RHI backend)
- On-screen touch controls (analog steer, Gas, Brake, Drift, Item, Look back, Menu, Keyboard)
- MFi / Xbox / PlayStation controllers through SDL GameController
- Game data and add-ons are read from the app's folder in the **Files** app

**No game assets are included in this repository or in the .ipa.** You copy the free
official data in yourself (see below).

> Not affiliated with or endorsed by Kart Krew Dev or SEGA. Please report problems with
> this port here, not to Kart Krew.

## 1. Get the .ipa

Every push to `main` builds an unsigned `.ipa` on GitHub Actions:

1. Open the [Actions tab](https://github.com/Yello4/RingRacers-iOS/actions/workflows/ios.yml).
2. Click the newest green run and download the artifact `RingRacers-iOS-<commit>-unsigned.ipa`
   (you must be signed in to GitHub to download artifacts). GitHub wraps it in a `.zip`;
   unzip it to get the `.ipa`.
3. Tagged releases (`v*`) also attach the `.ipa` to the [Releases page](https://github.com/Yello4/RingRacers-iOS/releases).

## 2. Sideload with SideStore

[SideStore](https://sidestore.io) signs apps with your free Apple ID on the device itself.

1. Install SideStore by following the official guide at <https://docs.sidestore.io>
   (one-time setup with a computer: pairing file + SideStore install, and the
   LocalDevVPN / StosVPN app it asks for).
2. Copy the `.ipa` to your iPhone/iPad (AirDrop, iCloud Drive, or the Files app).
3. Open **SideStore → My Apps → +**, pick the `.ipa`, and wait for it to install.
4. With a free Apple ID the app must be refreshed every 7 days: open SideStore and tap
   **Refresh All** (or let its background refresh do it).

AltStore and Sideloadly work too: they re-sign the same unsigned `.ipa`.
If installation complains about the bundle ID, let the tool change it.

## 3. Add the game data (required)

The game data is free and distributed by Kart Krew Dev:

1. On your device, download the **Ring Racers v2.4** release zip from
   <https://github.com/KartKrewDev/RingRacers/releases> (the Windows/"assets" zip of
   the v2.4 release contains the data files).
2. In the **Files** app, tap the zip to extract it.
3. Open **Files → On My iPhone (or iPad) → Ring Racers**. (Launch the app once first
   so the folder appears; it tells you what is missing.)
4. Copy into it so it looks like this:

```
On My iPhone/
  Ring Racers/
    bios.pk3
    data/                 gfx.pk3, maps.pk3, chars.pk3, music.pk3, shaders.pk3, ...
    gamecontrollerdb.txt  (optional)
    addons/               your add-ons (.pk3 / .wad / .lua)
```

5. Start the app. Config, saves, logs (`latest-log.txt`) and screenshots are written to the
   same folder, so you can back them up from Files.

If `bios.pk3` or `data/shaders.pk3` is missing, the app shows these instructions and exits.

## Controls

| Touch                | Action (race)        | Menus            | Key it sends |
|----------------------|----------------------|------------------|--------------|
| Left half (drag)     | Analog steer         | Move cursor      | left stick axis |
| GAS                  | Accelerate           | Confirm          | `A`          |
| BRAKE                | Brake / reverse      | Back             | `D`          |
| DRIFT                | Drift                |                  | `S`          |
| ITEM                 | Use item             |                  | `Space`      |
| LOOK                 | Look back            | Back             | `Left Shift` |
| MENU (top left)      | Pause menu           | Back / open      | `Esc`        |
| KB (top left)        | Show/hide iOS keyboard (names, chat, console) | | |

You can slide a finger between GAS / DRIFT / ITEM / BRAKE without lifting it.
The touch controls post the same events as the keyboard, so the in-game control setup
menu can rebind them. Connecting a controller hides the overlay (touch the screen to bring
it back for a few seconds). Controllers use Ring Racers' normal gamepad bindings.

## Building

Requires macOS with Xcode, CMake ≥ 3.21 and Ninja.

```sh
ios/build-deps.sh "$PWD/build-deps/prefix"      # SDL2, libpng, Opus, libcurl (static, arm64, iOS 14)
ios/build-app.sh  "$PWD/build-deps/prefix" dist # -> dist/RingRacers.ipa (unsigned)
```

The CI workflow is `.github/workflows/ios.yml` (runs on `macos-latest`).

What the port changes:

- `src/ios/` – iOS CMake target (`ios.cmake`), `Info.plist` (with `UIFileSharingEnabled`
  and `LSSupportsOpeningDocumentsInPlace`), UIKit entry point, Documents setup / game-data
  check, background handling, and the C touch overlay (`ios_touch.c`).
- `src/rhi/gles2`, `src/sdl/rhi_gles2_platform.*` – GLES2 RHI from the Android port, plus
  binding SDL's UIKit framebuffer object instead of framebuffer 0.
- Small `SRB2_IOS` guards in `sdl/i_video.cpp`, `sdl/i_main.cpp`, `sdl/i_system.cpp`,
  `i_video_common.cpp`, `doomdef.h`, `cvars.cpp`.

Builds are configured with `SRB2_CONFIG_HWRENDER=OFF` (the legacy desktop OpenGL renderer),
WebM recording off and Discord RPC off.

## Credits and license

- **Dr. Robotnik's Ring Racers** – Kart Krew Dev and contributors
  (<https://github.com/KartKrewDev/RingRacers>), based on Sonic Robo Blast 2 and Doom Legacy.
- **Android port** (GLES2 renderer backend, mobile fixes, touch layout) – thegreatbbd94-ux
  (<https://github.com/thegreatbbd94-ux/ring-racers-srb2-port>).
- iOS port – this repository.

The source code is distributed under the **GNU General Public License, version 2 or later**;
see [LICENSE](LICENSE) and [LICENSE-3RD-PARTY.txt](LICENSE-3RD-PARTY.txt). The game data is
not covered by this repository and is distributed separately by Kart Krew Dev.

Dr. Robotnik's Ring Racers is a work of fan art made available for free without intent to
profit or harm the intellectual property rights of the original works it is based on.
Kart Krew Dev is in no way affiliated with SEGA Corporation.

---

The original upstream README is kept as [README-UPSTREAM.md](README-UPSTREAM.md); see also
<https://github.com/KartKrewDev/RingRacers#readme> for desktop build instructions.
