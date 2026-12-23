# Changelog

All notable changes to the Blood clients for Palscape are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/). The versions are these clients' own, not
Palscape's or Blood's. Both clients share one from 0.3.1 on; before that, the terminal client stayed
at 0.1.0.

Add new entries under **Unreleased** as you work, and say which client they're for. When cutting a
release, rename **Unreleased** to the new version and date, and set the version in `core/wire.blood`,
`terminal/package.blood` and `window/package.blood`.

## Unreleased

## [0.3.2] - 2026-12-23

### Added
- **The Palscape icon, in red** (window). Windows shows it on the program, the title bar and the
  taskbar, and Linux on X11 windows.

### Changed
- **The server logs say which client it is** (both), as "Palscape 0.3.2-blood". It was "Palscape Blood 0.3.1".

### Fixed
- **Less memory on PCs with two graphics cards** (window, Windows). It drew on the low-power card even
  when the display was on the other, which cost each window about 35 MB more.

## [0.3.1] - 2026-12-23

### Changed
- **palscape.chat is the default server** (both). It was `localhost`, which now needs
  `--host localhost`, or typing in the window's Server field.
- **Both clients have the same version number** (both), and the terminal client goes from 0.1.0 to 0.3.1.

### Fixed
- **The server is told the right version** (both). Both clients always said they were 0.1.0.

## [0.3.0] - 2026-12-23

### Added
- **A Windows version** (window). It runs as a native Windows program, drawn with Direct3D 12, and
  does everything the Linux one does. `tools/build-windows.sh` builds it from WSL with Blood 0.0.21.
  The Linux clients stay on Blood 0.0.20.

### Fixed
- **The sign-on window names both versions** (window), such as "Palscape 0.2.0 · Blood 0.0.21". It
  used to say "Blood 0.2.0", which was the client's version and not Blood's.

## [0.2.0] - 2026-12-23

### Added
- **Native windows** (window, Linux). The buddy list, the room directory and each conversation have
  a window of their own, styled after the Mac app in light and dark. Rooms show the scene, with
  people you can see walk around and talk in balloons. Emoji are drawn in color.
- **Drawing on the GPU under WSL** (window). On an AMD card the windows take about half the memory
  they do on the CPU, which is still used when the GPU can't start. `BLOOD_UI_GPU=0` turns it off.

## [0.1.0] - 2026-12-23

### Added
- **The first client** (terminal). It signs on to an unmodified Palscape server over TLS 1.3, and has
  a live buddy list, IMs with offline delivery and typing, rooms and away messages.
