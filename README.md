# Shapez DSi

A Nintendo DS / DSi homebrew factory-building game inspired by Shapez.

## Current features

- 256 x 256 seeded world with shape and color resource deposits.
- Original-style factory graphics and machine sprites generated during CI.
- Extractor, conveyor, cutter, rotater, painter, mixer, stacker, two-input balancer, item trash station and paired underground tunnels.
- Belt drawing with continuous orthogonal paths, visible shape geometry and layers on moving items.
- Paired tunnel endpoints that transfer items between distant belt sections.
- Hub delivery with exact shape-code matching and rejected-item counting.
- Twenty-six campaign Hub orders for star, circles, cutting, rectangles, colors, mixing and stacked layers.
- Endless freeplay after the campaign, with recurring four-layer shape challenges.
- Gradual machine unlocks tied to campaign delivery and color-production milestones.
- Move and delete tools, plus camera panning.
- Three save slots, manual save and 10-second autosave when FAT storage is available.

## Controls

| Input | Action |
|---|---|
| Double-tap Down | Enable lower-screen map controls |
| Double-tap Up | Return to upper-screen tool controls |
| Upper-screen mode: Left / Right | Select tool |
| Lower-screen mode: D-pad | Pan the world camera |
| Upper-screen mode: A | Rotate selected machine orientation |
| X while Rotater is selected | Cycle CW / CCW / 180-degree processing mode |
| B | Cancel tool action; in map mode, recenter on the Hub |
| Stylus tap | Place a machine |
| Stylus drag with Belt selected | Draw a belt path |
| Stylus tap with Delete selected | Delete a machine or belt |
| Tunnel tool | Place two endpoints; their links are bidirectional |
| Stylus drag with Move selected | Move a machine |
| Start | Save the current slot |
| Y | Open the upgrade panel; spend one Hub reward token per level |
| R | Open / close the in-game field guide |
| Left / Right in upgrades | Select a speed category |
| A in upgrades | Buy the selected upgrade |
| Select | Pause / resume the factory |
| A / B while paused | Resume |
| X while paused | Save the current slot |
| X on the save-slot menu | Delete the selected save slot |

## Save support

Save files are stored as `shapez_slot1.sav`, `shapez_slot2.sav` and `shapez_slot3.sav` on the mounted FAT drive. On a DSi or compatible flashcart this requires working DLDI/FAT support. Emulators that do not expose a FAT drive will display saving as disabled.

## Build

GitHub Actions builds the ROM with BlocksDS and uploads an artifact named **Shapez-DSi**. The original sprite archive is uploaded separately as **Shapez-Original-Sprites**.

## Status

The main gameplay systems are implemented and the latest CI build is used as the current test candidate. Actual DSi / flashcart testing is still needed to verify touch feel, delivery layouts and persistent saves on hardware.
