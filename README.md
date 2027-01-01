# Palscape in Blood

A proof of concept: two clients for [Palscape](https://palscape.chat) written in
[Blood](https://github.com/anomalyco/blood) 0.0.30, one for the terminal and one in native
windows that look like the Mac app. They share everything but the drawing, and speak protocol 2 to an unmodified `palscaped`.

![The windows](docs/window.png)
![The terminal](docs/im.png)

They do making an account, sign-on, a live buddy list with groups, [encrypted IMs](#encrypted-ims) (with offline delivery, typing, and [pictures and GIFs](#pictures)), group chats, rooms
(and making your own), doors, props,
away messages, statuses, what buddies are playing or streaming, going idle, appearing offline, buzzes, profiles (and editing yours), finding people, Random Chat,
blocking, warning and reporting people, and buddy requests. They work with accounts that have
[sign-in codes](#sign-in-codes) and ones signed on in several places, and read and write Palscape's colors, sizes,
highlights and `*bold*` text. The window has its sounds. Opening an IM brings back what was said in the last days. Right-click a buddy, a group or someone in a room for more.

**Don't use them for anything that matters yet.** Blood is an early pre-alpha, and its authors say
its crypto and TLS are unaudited and not for production. That goes for the encrypted IMs too.

## Download

The [releases page](https://github.com/sithtoast/palscape-blood/releases/latest) has an installer and a zip for
Windows, both with the window, and a `tar.gz` for 64-bit Linux, with the window and the terminal.

The installer (`-setup.exe`) needs no administrator. It puts Palscape Blood in the Start menu, replaces an older
version it installed, and gets Microsoft's Visual C++ runtime from Microsoft if the PC doesn't have it, which Windows
does ask about. Uninstalling leaves your settings and keys in `%APPDATA%\Palscape Blood`. It isn't signed, so Windows
may warn you.

For the zip and the `tar.gz`, unpack the whole folder; its `README.txt` says what it needs. On Linux you can run the
programs from there, or run `./install.sh`, which needs no root. It copies them to `~/.local/share/palscape-blood`, puts
Palscape Blood in the app menu, and adds the commands `palscape-blood` and `palscape-blood-terminal` in `~/.local/bin`.
(`palscape` is the regular Palscape app's command.) A newer version's `install.sh` replaces it, and
`~/.local/share/palscape-blood/install.sh --uninstall` removes it but leaves your settings and keys in
`~/.config/palscape-blood`.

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
Windows home folder, or in the folder you name. It needs
Visual Studio's C++ Build Tools with a Windows SDK, and `lib` from the steps above; the script
downloads the rest. `tools/pack-windows.sh` then makes the release's zip from it, and
`tools/setup-windows.sh` the installer from the zip's folder, with [Inno Setup](https://jrsoftware.org/isinfo.php). `ui` draws with Direct3D 12 and DirectWrite there, on the primary display's card.

## Run it

The clients connect to palscape.chat over TLS 1.3 unless told otherwise: `./palscape-blood --name <you>`.
`--host <server>` picks another. A self-signed server also needs `--cert <its cert.pem>`.

`./palscape` takes the same options and runs in the terminal. `/help` lists the commands in both.

Enter sends, and Shift-Enter starts a new line. A terminal has to tell the two apart for that, as Windows Terminal
1.25, kitty, Ghostty, WezTerm and foot do; Alt-Enter and Ctrl-J work in the rest.

`./palscape-blood --dark` starts in [dark mode](docs/window-dark.png); Settings in the menu under your name
switches too. Closing an IM or a group chat keeps its conversation, and closing a room leaves it. Closing the buddy list
puts it in the tray, where there is one; Quit is in the tray icon's menu and in the one under your name.

Windows 11 keeps new tray icons behind the **^** arrow by the clock; drag ours out to keep it in view. The buddy list
also comes back with Show Buddy List, when you right-click Palscape Blood on the taskbar or in the ⋯ menu of a
conversation, and when you start Palscape Blood again. On Linux it's the icon or the ⋯ menu.

Invite a Friend, in the menu under your name, makes an invite with a link to give them, if the server lets members
invite people. In the terminal that's `/invites`.

Share What I'm Listening To, under Settings in that menu, lets your buddies see the song that's playing in a music
player. What a browser plays is left out. It's off until you turn it on. In the terminal it's `/music on`.

Your name, and in the window the server, dark mode and sounds, are remembered for next time, unless the command
line named them. They're in `~/.config/palscape-blood/settings.json`, or `%APPDATA%\Palscape Blood\settings.json` on
Windows. Your password is only kept if you [ask for that](#your-account).

Where You're Signed On, in the menu under your name, lists your account's other devices and can sign one off. In
the terminal it's `/devices`. IMs you send or read on one show up as such on the others.

A link in a message asks before it opens your browser, unless it goes to the server you're on.

Shortly after opening, and twice a day, the clients ask GitHub which release is the latest, and say so if it's newer.
They send GitHub nothing about you, though like any website it sees your internet address. They don't download or
install anything. A switch in Settings, in the menu under your name, or `/update off` in the terminal, turns that off, and
`/update` looks right away.

[CHANGELOG.md](CHANGELOG.md) lists what changed in each version.

## Your account

Get a Screen Name on the sign-on window, or Ctrl-N in the terminal, makes an account. palscape.chat takes an invite
for that: paste the code or its whole link. Once you're on you get a recovery code. Save it somewhere: it's shown only
once, and it's what gets you back in at Forgot your password? if you ever need that.

Password and Sign-In, in the menu under your name, changes your password or makes a new recovery code. In the terminal
that's `/password` and `/recovery`.

Tick Save password to have it filled in next time, and Sign on at launch to go straight in. Both are off until you
do. The password is kept beside your encryption keys and sealed the same way, so what's said of
[those](#encrypted-ims) goes for it too: on Windows only your Windows account can read it, but on Linux any program
you run can. It's only filled in for the name and server it was saved for. Taking the tick out deletes it, and so does
Remove This Computer (`/forget`). It tries once each time it opens; `./palscape --ask` doesn't.

## Sign-in codes

If your account asks for a code from an authenticator app, the sign-on window asks for it after your password.
The server then remembers this computer, so it won't ask again here. What it's remembered by is kept as your
encryption keys are, and Remove This Computer (`/forget`) deletes it.

Password and Sign-In turns codes on or off and lists the computers that are remembered. To turn them on, scan its QR
code with your authenticator app, or type or copy the key. In the terminal it's `/codes`, `/codes on` and `/codes off`,
with the key but no QR code.

## Pictures

Pictures and GIFs go in encrypted IMs, both ways. In the window, click the picture button by Send, or copy a picture or
its file and paste it. `/picture FILE` works in both clients. What you send is made anew first, without the place and
camera a photo carries, and a large picture is made smaller. A GIF over 4 MB or 1024 pixels goes as a still picture.

Click a picture to open it in a window of its own, and right-click it to save, pause or hide it. In the terminal it's
drawn in colored blocks, and `/save 2` puts the real one in your Downloads folder. Pictures from people who aren't your
buddies are blurred until you click Show; your profile has who that goes for. The server only takes pictures for
people who have you as a buddy.

GIF by Send, or `/gif cat` in the terminal, looks for GIFs where the server has a search. The server asks KLIPY, which
so learns what was looked for but not by whom, and the one you pick goes out encrypted like any other picture. Settings
in the menu under your name, or `/gif off`, turns it off.

Your buddy icon is under Edit My Profile, or `/icon FILE`. Icons, backdrops and props that people upload aren't
encrypted: they're on the server's website for everyone. The window gets them from there, and the terminal doesn't
show them.

On Linux, pasting a copied picture needs `wl-clipboard`, or `xclip` on X11, and the picture button needs a desktop
portal, which GNOME and KDE Plasma have.

## Encrypted IMs

IMs are encrypted end to end when the other person's app can decrypt them: Palscape's own apps, or this one. The
lock over an IM says so, and clicking it shows your safety number, to compare with theirs. In the terminal it's
`/safety`. The design is Palscape's: X25519 with ML-KEM-768, Ed25519 with ML-DSA-65, and a double ratchet.

**Don't rely on it.** Nobody outside the project has reviewed the design or this code, and most of the cryptography
is Blood's own, which its authors say isn't for production.

- **Signing on makes this computer a device on your account.** Your other devices and your buddies' apps say that
  one was added, and your safety numbers change.
- **When another device joins your account**, it asks whether that one's yours. Remove It takes it off, or `/device no`
  in the terminal. Whoever knows your password can sign on and add it again, so change that too, in
  [Password and Sign-In](#your-account).
- **Done with this computer?** Remove This Computer, in the menu under your name, takes it off your account, deletes
  its keys and the IMs kept here, and signs you off. In the terminal it's `/forget`. Otherwise the server keeps the
  device until it hasn't signed on for 90 days. IMs wait for it meanwhile, for up to 30 days, and once 500 do,
  people are told you have too many waiting.
- **The keys stay on this computer**, in `~/.config/palscape-blood/keys`, or `%APPDATA%\Palscape Blood\Keys` on
  Windows. Windows protects them so that only your Windows account can read them. On Linux only your user may open
  them, but any program you run can. Don't just delete the folder: the old device would stay on your account.
- **IMs from before this computer was added** come from your history on Palscape, if you have one: the encrypted
  copy that "Keep my encrypted IMs on Palscape", in the settings of Palscape's own apps, keeps for your other devices.
  This computer asks those devices for its key. Approve it on one of them, and the last week fills in here. Get IMs
  from Other Devices in the menu under your name, or `/history` in the terminal, asks again or looks for more.
- **It works the other way too.** If this computer was your account's first device, it made that key. When another
  device asks for it, the buddy list asks you to approve it, or type `/approve yes` in the terminal. If a Palscape app
  has been waiting since before 0.10.0 and no device has the key, use Remove This Computer here, sign that app off and
  on, then sign back on here.
- **Encrypted IMs you've read or sent are kept there for 7 days**, sealed, because the server can't give them back.
- **It won't quietly go back to plain IMs.** If someone could decrypt and suddenly can't, your next IM to them
  isn't sent, and the client asks you to send it again. IMs to people whose apps never could are plain, as before.
- Group chats, rooms, buzzes, away messages and IMs to the server's own account aren't encrypted. The server always
  knows who writes to whom, and when.

## Chat logs

Nothing is saved until you turn it on: under Chat Logs in Settings, or with `/logs ims on`, `/logs rooms on` and
`/logs groups on`. From then on each conversation gets a file a day in `Palscape Blood Logs` in your Documents folder.
Choose another folder there or with `/logs folder PATH`. Messages from before aren't added.

- They're **plain text**, the encrypted IMs too, so any program on your computer can read them. On Windows, Documents is
  often in OneDrive, which copies them to Microsoft.
- Or they're **encrypted**, with a key that's kept on your computer like the ones for your IMs. Only Palscape Blood on that
  computer can read them, so they're lost if its keys are.

Read Chat Logs… in Settings shows them all, and so does `/logs read NAME` for one in the terminal. Turning them off, or
changing how they're saved, leaves the ones you have as they are.

## For operators

If you run the server you're on, Admin Panel… is in the menu under your name, and a red badge at the bottom of the buddy
list counts what's waiting: reports, messages to the server's own account, and pictures or gallery shares to approve. Its
pages are the Mac app's, and the server writes what you do in its audit log.

In the terminal it's `/admin`. `/admin members sk8` lists members, `/admin 1` opens the first and says what you can do,
and then for example `/admin suspend 3 cool off` does it. What can't easily be taken back asks for a yes or for your own
password, which is never kept.

## What's where

| Folder | |
|---|---|
| `core/` | The protocol (`wire`), the client's state (`model`), reconnecting (`link`), how others see you (`status`), pictures (`pictures`), looking for GIFs (`gifs`), buddy icons, backdrops and picture props (`media`), inviting friends (`invites`), chat logs (`logs`), what operators see and can do (`panel`), what buddies are up to (`doing`), the song that's playing (`music`), your other devices, warnings and reports (`seats`), text styles and links (`markup`), writing in them (`writing`), your rooms, doors and props (`worlds`), your password and codes (`account`) and QR codes (`qr`), all without any I/O, encryption (`crypto`, a conversation's `session`, this `device`, the `vault` its keys are in, `sealed`, which decides what's sent, and `synced`, which reads the history your other devices keep), what's remembered (`settings`), country names (`countries`), new versions (`update`), TCP and TLS (`net`), and a Linux desktop's own sockets (`socket`, `bus`) |
| `pq/` | ML-KEM-768 and ML-DSA-65, which Blood doesn't have, from the C libraries [mlkem-native](https://github.com/pq-code-package/mlkem-native) and [mldsa-native](https://github.com/pq-code-package/mldsa-native), and Windows' protection for keys |
| `terminal/` | The terminal client: drawing, asking for passwords (`ask`), and a loop that waits on the keyboard and the socket together |
| `window/` | The windows, on Blood's `ui`: what's open (`app`), the buddy list and sign-on (`view`), IMs, group chats, rooms and the directory (`talk`), Find People (`find`), profiles (`info`), Settings (`prefs`), Chat Logs (`shelf`), the Admin Panel (`admin`), editing yours (`edit`) in a box for several lines (`note`, `write`), which is also where you write messages, right-click menus (`menu`), the menu under your name and statuses (`status`), the bar over a message (`style`), pictures (`photo`), choosing and pasting them (`fetch`), icons and backdrops (`cards`), finding GIFs and inviting friends (`hunt`), the song that's playing on Windows (`playing`), making rooms, doors and props (`worlds`), your password and codes (`account`), devices, warnings, reports and links (`safety`), text with emoji and styles (`text`), sounds (`sound`), the loop (`main`), and what `ui` has no call for (`desk`): the tray's icon (`tray`, `tray_win`), the taskbar's menu on Windows (`jump`), how long you've been idle (`idle`) and getting sounds to the speakers (`pulse`). On Linux those talk to the desktop over `core`'s `bus`, and on Windows they call it directly (`win`) |

## Not here

- Games, sharing the one you're playing, uploading backdrops and props, and the rest of the Mac app. Its controls for these are left out.
- Buddy icons and picture props that move: they show as their first frame.
- Fonts, in what you write and in what others do. In the terminal sizes don't show either, but you can write in them.
- Coloring only some of a message in the terminal: `/look` is for everything you write.
- Adding to your history on Palscape, or using a backup phrase. These clients only [read it](#encrypted-ims), so IMs
  from when you had no other device aren't in it.
- Taking an old phone off your encryption devices. You can take off the computer you're on, and a new one when it
  joins. Where You're Signed On only signs devices off.
- Asking about a new certificate's fingerprint, as the other clients do.
- Sound packs you install yourself.

On Windows:

- The terminal client. It waits on the keyboard and the socket together, which Blood can't do there yet.
- A zip that starts on every PC. One without Microsoft's Visual C++ runtime needs that first
  ([blood#1470](https://github.com/anomalyco/blood/issues/1470)); the installer sees to it.
- Errors printed to a console, and `--help`: it's marked as a windowed program so that no console opens.
- ClearType. Blood can draw text with it, but that takes 48 MB more for each window, so `tools/ui-cleartype.patch`
  leaves it off. `BLOOD_UI_CLEARTYPE=1` turns it on.
- A quick start with `--host localhost` when the server only listens on IPv4: Windows takes 2 seconds to
  give up on IPv6. Use `127.0.0.1`.

In the window, on Linux:

- On Wayland the icon shows without installing only on desktops that take one from the program itself, as KDE Plasma
  does (tried on 6.3). The others, GNOME among them, look for a `.desktop` file, which `install.sh` makes.
- On GNOME with Wayland the title bar is the client's own (`tools/ui-title-bar.patch`), since GNOME leaves that to each
  program. It doesn't follow your theme, and its buttons are always on the right.
- The tray needs a desktop that has one, as KDE Plasma does. GNOME only does with its AppIndicator extension. Without
  one, closing the buddy list quits.
- Chinese, Japanese and Korean show as empty boxes: [blood#2861](https://github.com/anomalyco/blood/issues/2861).
  Emoji do too, so the client draws its own pictures. A field you're typing in still shows boxes.
- Inter stands in for Apple's San Francisco and Nunito for its rounded cut, which only Macs may use.
  The icons are drawn here for the same reason.
- `ui` can't tell whether the system is in dark mode, hence `--dark`.
- The buddy list, the directory, an IM and a room together take about 300 MB of memory on the GPU, and
  500 to 600 MB on the CPU.
- You're idle when nobody has touched the computer for a while, if the desktop says so: GNOME, KDE Plasma, Sway,
  Hyprland and others with `ext-idle-notify` do, and so does X11. WSL doesn't, so there only
  typing and clicking in Palscape counts. The terminal client counts its own keys everywhere.
- Sounds need PulseAudio, or PipeWire's stand-in for it. Without it there are none.
- On Linux you can't write with an input method, as for Chinese or Japanese: Blood's `ui` comes without the part of
  Wayland for it.
- A buzz shakes what's in the window, not the window, since Wayland doesn't let a program move its own.
- `ui` can't watch a socket, so the client checks it every 20 ms.
- Copying in one window and pasting in another of the client's doesn't work on X11. Other programs get it.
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

mlkem-native and mldsa-native are under the Apache License 2.0, the ISC License or the MIT License, whichever you
choose. `vendor.sh` puts each one's text beside it in `pkg`.

The country names in `core/countries.blood` are from Unicode's CLDR, under the
[Unicode License v3](core/UNICODE-LICENSE.txt).
