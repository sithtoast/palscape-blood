# Palscape in Blood

A proof of concept: two clients for [Palscape](https://palscape.chat) written in
[Blood](https://github.com/anomalyco/blood) 0.0.20, one for the terminal and one in native
windows that look like the Mac app. They share everything but the drawing, and speak protocol 2 to an unmodified `palscaped`.

![The windows](docs/window.png)
![The terminal](docs/im.png)

They do sign-on, a live buddy list with groups, IMs (with offline delivery and typing), group chats, rooms,
away messages, statuses, going idle, appearing offline, buzzes, profiles (and editing yours), finding people, Random Chat,
blocking and buddy requests. Opening an IM brings back what was said in the last days. Right-click a buddy, a group or someone in a room for more.

**Don't use them for anything that matters yet.** Blood is an early pre-alpha, and its authors say
its crypto and TLS are unaudited and not for production.

## Download

The [releases page](https://github.com/sithtoast/palscape-blood/releases/latest) has a zip for Windows, with the
window, and a `tar.gz` for 64-bit Linux, with the window and the terminal. Unpack the whole folder; its
`README.txt` says what it needs.

## Build

The window needs Clang 19 or newer and `wgpu-native` v29 under `/usr/local`. On this machine they
live in `~/.local/blood-ui` instead, and `tools/blood-ui-env` runs one command with them layered
over `/usr/local`, just for that command:

```bash
tools/blood-ui-env blood test core terminal window
tools/blood-ui-env blood build palscape.main -o ./palscape
tools/blood-ui-env blood build palscape.window.main -o ./palscape-blood
```

`palscape-blood` loads `lib/libwgpu_native.so`, its fonts and its emoji from `lib`, so keep `lib`
beside it. `pkg` holds copies of Blood's own packages; `./vendor.sh` fetches them again. Neither is for
committing.

A fresh clone has neither folder. Before building, run:

```bash
./vendor.sh
python3 tools/assets.py /tmp/palscape-assets
cp ~/.local/blood-ui/local/lib/libwgpu_native.so lib/
```

`tools/assets.py CACHE_DIR` makes the fonts, the emoji, the Linux icon, `window/widths.blood` and
`core/countries.blood` again. It downloads Inter, Nunito, Noto Color Emoji and Unicode's country names, and needs Python with fonttools and a Pillow built with Raqm.

### For other Linux computers

```bash
tools/build-linux.sh
```

This makes the release's `tar.gz` in `dist`. It builds in an AlmaLinux 9 container, so the programs run on
anything with glibc 2.34 or newer: a build made straight on a newer system only runs on systems as new. It needs
Docker, and `pkg` and `lib` from the steps above.

### For Windows

![The windows on Windows](docs/windows.png)

```bash
tools/build-windows.sh
```

This runs from WSL and leaves `palscape-blood.exe` and its `lib` in `src/palscape-blood/app` in your
Windows home folder, or in the folder you name. It uses Blood 0.0.21, the first release with a Windows
compiler, while the Linux programs stay on 0.0.20, the only one `tools/ui-gpu.patch` fits. It needs
Visual Studio's C++ Build Tools with a Windows SDK, and `lib` from the steps above; the script
downloads the rest. `ui` draws with Direct3D 12 and DirectWrite there, on the primary display's card.

## Run it

The clients connect to palscape.chat over TLS 1.3 unless told otherwise: `./palscape-blood --name <you>`.
`--host <server>` picks another. A self-signed server also needs `--cert <its cert.pem>`.

`./palscape` takes the same options and runs in the terminal. `/help` lists the commands in both.

`./palscape-blood --dark` starts in [dark mode](docs/window-dark.png); the menu under your name switches
too. Closing an IM or a group chat keeps its conversation, closing a room leaves it, and closing the buddy
list quits.

Your name, and in the window the server and dark mode, are filled in next time, unless the command line named
them. They're in `~/.config/palscape-blood/settings.json`, or `%APPDATA%\Palscape Blood\settings.json` on
Windows. Your password isn't.

[CHANGELOG.md](CHANGELOG.md) lists what changed in each version.

## What's where

| Folder | |
|---|---|
| `core/` | The protocol (`wire`), the client's state (`model`), reconnecting (`link`) and how others see you (`status`), all without any I/O, what's remembered (`settings`), country names (`countries`) and TCP and TLS (`net`) |
| `terminal/` | The terminal client: drawing, and a loop that waits on the keyboard and the socket together |
| `window/` | The windows, on Blood's `ui`: what's open (`app`), the buddy list and sign-on (`view`), IMs, group chats, rooms and the directory (`talk`), Find People (`find`), profiles (`info`), editing yours (`edit`) in a box for several lines (`note`), right-click menus (`menu`), the menu under your name and statuses (`status`), text with emoji (`text`), the loop (`main`), and what `ui` can't do (`native.c`) |

## Not here

- Making an account, changing your password, props, making rooms, reporting someone, pictures, rich
  text and the rest of the Mac app. Its controls for these are left out.
- End-to-end encrypted IMs. The server's placeholder text shows instead.
- Asking about a new certificate's fingerprint, as the other clients do.

On Windows:

- The terminal client. It waits on the keyboard and the socket together, which Blood can't do there yet.
- An installer. A PC without Microsoft's Visual C++ runtime needs that first
  ([blood#1470](https://github.com/anomalyco/blood/issues/1470)).
- Errors printed to a console, and `--help`: it's marked as a windowed program so that no console opens.
- A quick start with `--host localhost` when the server only listens on IPv4: Windows takes 2 seconds to
  give up on IPv6. Use `127.0.0.1`.

In the window, on Linux:

- The icon shows on X11, WSL included. Wayland takes it from an installed `.desktop` file, which there isn't.
- Chinese, Japanese and Korean show as empty boxes: [blood#2861](https://github.com/anomalyco/blood/issues/2861).
  Emoji do too, so the client draws its own pictures. A field you're typing in still shows boxes.
- Inter stands in for Apple's San Francisco and Nunito for its rounded cut, which only Macs may use.
  The icons are drawn here for the same reason.
- `ui` can't tell whether the system is in dark mode, hence `--dark`.
- A room with an uploaded backdrop shows a drawn one.
- The buddy list, the directory, an IM and a room together take about 300 MB of memory on the GPU, and
  500 to 600 MB on the CPU.
- You're idle when nobody has typed or clicked in Palscape for a while, even if you're busy in another program:
  Wayland and WSL don't say. X11 does, if `libXss` is installed. The terminal client counts its own keys everywhere.
- A buzz shakes what's in the window, not the window, since Wayland doesn't let a program move its own.
- `ui` can't watch a socket, so the client checks it every 20 ms.
- `ui` can't be a normal dependency, hence `pkg`: [blood#229](https://github.com/anomalyco/blood/issues/229).
- `ui` only draws with Vulkan, which has no usable GPU driver under WSL. `tools/ui-gpu.patch`, which
  `vendor.sh` applies, has it use OpenGL on an AMD card there, and the CPU if that fails. Two setups
  lost the Direct3D device after a few windows, which ends the program, so they stay off: Wayland
  windows (it opens X11 ones instead) and Intel graphics (used only if you set
  `MESA_D3D12_DEFAULT_ADAPTER_NAME=Intel`). NVIDIA is untested.
- `BLOOD_UI_GPU=0` draws on the CPU, and `BLOOD_UI_GPU=show` prints what each window draws with.

## License

The clients are under the [MIT License](LICENSE).

The `tools/ui-*.patch` files change code from [Blood](https://github.com/anomalyco/blood), which is under the MIT
License, Copyright (c) 2026 Anomaly. `vendor.sh` puts the license's full text in `pkg`.

The country names in `core/countries.blood` are from Unicode's CLDR, under the
[Unicode License v3](core/UNICODE-LICENSE.txt).
