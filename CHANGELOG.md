# Changelog

All notable changes to the Blood clients for Palscape are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/). The versions are these clients' own, not
Palscape's or Blood's. Both clients share one from 0.3.1 on; before that, the terminal client stayed
at 0.1.0.

Add new entries under **Unreleased** as you work, and say which client they're for. When cutting a
release, rename **Unreleased** to the new version and date, and set the version in `core/wire.blood`,
`terminal/package.blood` and `window/package.blood`.

## [0.19.0] - 2027-01-01

### Added
- **Admin Panel** (both), for a server's operators. In the window it's in the menu under your name, and a red badge at the
  bottom of the buddy list says how much is waiting. It has the Mac app's pages: reports, the inbox of messages to the
  server's own account, members, rooms and their categories, uploaded pictures, the gallery, invites, the server's
  settings and numbers, problems, and the audit log. In the terminal, `/admin` says what's waiting, `/admin reports` or
  another page lists it, `/admin 2` opens the second and says what you can do, like `/admin dismiss`. Banning,
  suspending, renaming and a few others take your own password each time.

### Changed
- **Chat logs** (both) set in the second and later lines of a message by four spaces, as Palscape 0.72 does, so nobody can
  write a line that looks like someone else's message. Logs you already have stay as they are.

## [0.18.0] - 2027-01-01

### Added
- **Chat logs** (both), off until you turn them on: IMs, chat rooms and group chats, one file for each conversation and
  day, in Palscape Blood Logs in your Documents folder or wherever you choose. They're plain text, or encrypted so that
  only Palscape Blood on that computer can read them. They start with what's said from then on. In the window, turn them
  on under Chat Logs in Settings, and read them from there or from Chat Logs… in a conversation's menu. In the terminal,
  `/logs ims on`, `/logs encrypted on` and `/logs read NAME`. Both clients on a computer share them, and each message is
  only saved once.
- **Times, emoticons and styles** (both): Settings, or `/show`, can leave out the times beside messages and other people's
  colors and sizes, and in the window keep :-) as it was typed.
- **Volume, and a switch for each sound** (window), with a button to hear it. There's a new sound for when someone talks
  in a room, which starts off.

### Changed
- **Settings** (window) is a window of its own, with pages for General, Sounds and Chat Logs, instead of a menu. Signing
  on automatically and when you're shown as idle are in it too.

## [0.17.0] - 2027-01-01

### Added
- **GIF search** (both), in encrypted IMs, where the server has one. In the window, click GIF by Send and type what
  you're after; one moves while the pointer rests on it. Click one and it waits over the message field, as pictures do.
  A message that's only a link to a GIF on klipy.com can go as the GIF itself. In the terminal, `/gif cat` lists some and
  `/gif 2` sends the second. The server asks KLIPY for you, so KLIPY doesn't learn who's looking.
- **Buddy icons** (both). The window shows your buddies' beside their names, in IMs, in chat rooms and in their profiles.
  Choose yours under Edit My Profile, or with `/icon FILE`. `/icon off` goes back to your emoji. An operator may have to
  approve it before others see it.
- **Uploaded backdrops and props** (window). Rooms show the picture their owner uploaded, and people wear the ones they
  picked. When someone offers you one you can wear it.
- **Share what you're listening to** (both). Buddies see the song that plays in a music player, though not in a browser.
  It's off until you turn it on, under Settings in the menu under your name or with `/music on`.
- **Invite a Friend** (both), in the menu under your name or with `/invites`: makes an invite with a link to
  give them, and shows which ones have been used.

### Changed
- **Settings**, in the menu under your name, has dark mode, the tray, sounds and the other choices that used to fill
  that menu (window).

## [0.16.1] - 2027-01-01

### Changed
- Built with Blood 0.0.30 instead of 0.0.22 (both). The programs are about a tenth smaller.
- Each notch of the mouse wheel scrolls four to five times as far as before (window). On Windows it goes by your mouse
  settings.

## [0.16.0] - 2027-01-01

### Added
- **Pictures and GIFs in encrypted IMs** (both), to and from Palscape's own apps too. Each is encrypted with a key of
  its own, and what you send is made anew first, so it doesn't say where or with what it was taken.
  - In the window they show under the message, and GIFs move. Click one to open it in a window of its own. Right-click it
    to save, pause or hide it. To send one, click the picture button by Send, copy a picture or its file and paste, or
    type `/picture` and where it is. It waits over the message field, so you can add a few words.
  - In the terminal they show as colored blocks. `/picture FILE` sends one and `/save 2` saves one you got.
- **Whose pictures you see** (both). Ones from people who aren't your buddies are blurred until you click Show. Change
  that under Show Pictures From in your profile, or with `/profile pictures` in the terminal.
- **What your buddies are up to** (both): the song, game, show or stream their app shares. In the window, right-click
  them to join, watch or open it. In the terminal it's `/open NAME`.
- **Live alerts** (both). You hear when a buddy starts streaming, in the window with a button to watch. Turn that off in
  the menu under your name, or with `/live off`.
- **Don't Play GIFs by Themselves**, in the menu under your name (window).

### Fixed
- Right-clicking works on Wayland desktops, such as GNOME and KDE Plasma (window, Linux). It never did there.

## [0.15.1] - 2027-01-01

### Added
- **More ways back to a hidden buddy list** (window). Windows 11 keeps new tray icons behind the ^ arrow by the clock,
  so the list seemed gone once you closed it. On Windows, right-click Palscape Blood on the taskbar and choose Show
  Buddy List, or start Palscape Blood again. On Linux too, Show Buddy List is in a conversation's ⋯ menu while the list
  is hidden.
- **A notice that says where the buddy list went** (window, Windows), the first time it hides.

## [0.15.0] - 2026-12-29

### Added
- **Several lines in a message** (both). Shift-Enter starts a new line, and Enter still sends. The box grows as you
  write, up to five rows, and scrolls after that; in the window long lines wrap too. Pasted text keeps its lines. In a
  terminal that can't tell Shift-Enter from Enter, use Alt-Enter or Ctrl-J.

### Changed
- Built with Blood 0.0.22 on both systems, instead of 0.0.20 on Linux and 0.0.21 on Windows.
- The tray, telling when you're idle, sounds, opening links and shaking windows are Blood now, and no longer C (window).
  On Linux they no longer need `libdbus`, `libpulse-simple` or `libXss`. The post-quantum encryption is still two C
  libraries.

### Fixed
- Double-clicking near a word's edge picks that word, and not the space beside it (window).

## [0.14.0] - 2026-12-29

### Added
- **Writing in colors and sizes** (both). The window has a bar over the message field with sizes, colors, 🌈 and a
  highlighter, for the words you picked or else for everything you write, and B, I, U and S buttons. Ctrl-B, Ctrl-I,
  Ctrl-U and Ctrl-Shift-X do the same. A line above the field shows how the message will look. In the terminal
  `/look large purple` sets it for everything, and `/look plain` sets it back. It's remembered for next time.
- **Your own rooms** (both). New Room in Chat Rooms makes one with a topic, a list to be under and a backdrop. The ⋯
  over the people in a room changes those, locks it, and says who may come in, who helps run it and who has to leave,
  and deletes it. In the terminal it's `/room`; `/room help` lists what it does.
- **Doors** (both). Rooms show theirs, and clicking one walks through it. In your own room, Change Doors lets you drag
  new ones across the scene. In the terminal: `/doors`, `/walk` and `/room door`.
- **Props** (both). Everyone's show in rooms. My Props in the same ⋯ menu, or `/props`, puts on up to three, and
  Offer a Prop in someone's right-click menu, or `/offer`, gives them one to wear.
- **Password and Sign-In** (both), in the menu under your name. It changes your password, makes a new recovery code,
  turns sign-in codes on (with a QR code to scan) or off, and lists the computers that are remembered. In the terminal:
  `/password`, `/recovery` and `/codes`. The terminal asks for passwords without showing them.
- **A reminder to save a recovery code** (both), if your account has none. Later puts it off for a month.
- **Picking words with the mouse** (window). Drag over them, double-click a word, click three times for everything, or
  hold Shift and click. Fields only had the keyboard for that before.

### Fixed
- **Working in another program doesn't show you as idle** (window, Linux). On Wayland only typing and clicking in
  Palscape's own windows counted. Now anything you do on the computer does, on GNOME, KDE Plasma, Sway, Hyprland and
  other desktops that tell. WSL still doesn't.
- **The tail of a g on buttons** (window, Linux), such as Sign On, isn't cut off.

## [0.13.0] - 2026-12-24

### Added
- **An installer for Linux.** `./install.sh` in the unpacked folder puts Palscape Blood in the app menu, which also
  makes GNOME show its icon, and adds the commands `palscape-blood` and `palscape-blood-terminal`. It needs no root.
  Running a newer version's replaces the one before, and `--uninstall` removes it but keeps your settings and keys.
  Running the programs without installing still works.
- **The tray** (window). While you're signed on there's an icon by the clock with your status on it. Closing the buddy
  list puts it there and you stay signed on, as in the regular Palscape app; on Windows minimizing does too. Click the
  icon to get it back. Its menu has Available, Away, Sign Off and Quit. Don't Use the Tray in the menu under your name
  makes closing quit again, as it still does on desktops without a tray, like plain GNOME.

### Changed
- **The trim is red** (window), like the icon. It was purple.

### Fixed
- **Windows on GNOME have a title bar** (window, Linux). GNOME on Wayland leaves that to each program, and there was
  none. They can be moved, resized, minimized, maximized and closed as usual.
- **Signing on at launch doesn't show you as idle** (window, Linux). On Wayland it did, until you touched the window.

## [0.12.0] - 2026-12-24

### Added
- **An installer for Windows.** It needs no administrator, puts Palscape Blood in the Start menu, and replaces the
  version before when you run a newer one. If the PC doesn't have Microsoft's Visual C++ runtime, it gets that too. The
  zip is still there.

## [0.11.1] - 2026-12-24

### Fixed
- **The Palscape icon on KDE** (window, Linux). On Wayland the taskbar and title bar showed a plain Wayland one.

## [0.11.0] - 2026-12-24

### Added
- **New versions** (both). They look on GitHub when they open, and twice a day, and say when there's a newer one. In
  the window, Open Page takes you to it, Later hides it until next time and Skip It waits for the one after. The
  terminal shows the address. Nothing is downloaded or installed. New Versions in the menu under your name, or
  `/update`, looks right away, and turns the rest off (`/update off`).

## [0.10.0] - 2026-12-24

### Added
- **Get a screen name** (both). Make an account right here, with an invite code or its link if the server wants one:
  Get a Screen Name on the sign-on window, or Ctrl-N in the terminal. You then get a recovery code, which is shown
  only once and gets you back in if you forget your password.
- **Save password** and **sign on when it opens** (both). Both are off until you tick them. The password is kept as
  your encryption keys are, and taking the tick out or Remove This Computer (`/forget`) deletes it. `./palscape --ask`
  shows the sign-on screen anyway.
- **Forgot your password?** (window) opens the server's page for that.
- **Approving your other devices** (both). When one asks to read your encrypted history on Palscape, the buddy list
  asks you, or type `/approve yes` in the terminal. It waits until you've said whose every new device is.

### Changed
- A sign-on that couldn't reach the server keeps the password you typed (both).

### Fixed
- Palscape's own apps waited forever for the key to your history if the account's first device was one of these
  clients (both). The first device makes that key, and now these do too.

## [0.9.0] - 2026-12-24

### Added
- **Encrypted IMs from your other devices** (both). A computer you've just added starts with the last week of them,
  if another device keeps your history on Palscape. Approve this computer there when it asks, and older IMs fill in,
  even in a conversation that's open. After that it looks for more every 10 minutes, or when you choose Get IMs from
  Other Devices in the menu under your name, or type `/history`. These clients only read that history; they don't add
  to it.

## [0.8.0] - 2026-12-24

### Added
- **Sign-in codes** (both). An account that asks for a code from an authenticator app can sign on: the code gets its
  own field after your password. The server then remembers this computer, so it only asks once, and a dropped
  connection comes back without one. Codes are turned on and off in Palscape's own apps.
- **Several devices** (both). IMs you send or read on another device show here, and so does your away message. You're
  told when one signs on, and Where You're Signed On in the menu, or `/devices` in the terminal, lists them and signs
  them off.
- **Text styles** (both): `*bold*`, `_italic_`, `__underline__` and `~strike~`, and the colors, rainbows, highlights
  and sizes people send. The terminal has one size of text, so sizes don't show there.
- **Links** (both) are underlined. In the window they can be clicked, and it asks before it opens your browser.
- **Warn** (both), from a right-click, the new ⋯ button over an IM, or `/warn NAME`. Warning levels show beside
  buddies, and yours under your name.
- **Report** (both), in the same places or `/report NAME`. It shows which messages go to the server's operators, and
  you can leave them out. Encrypted IMs come with proof that they're real.
- **Sounds** (window): doors, IMs, buzzes and the rest, as in Palscape's Chiptune or Soft pack. Sounds in the menu
  under your name changes the pack or turns them off.

### Changed
- An away message you ended on another device no longer comes back when the connection does (both).

## [0.7.0] - 2026-12-24

### Added
- **Encrypted IMs** (both). IMs are encrypted end to end with anyone whose app can decrypt them, Palscape's own
  included, and what was sent while you were off is too. The lock over an IM, or `/safety` in the terminal, says
  whether they are and shows the safety number to compare. Nobody has audited this: don't rely on it.
  - Signing on adds this computer to your account's devices, which your buddies' apps mention.
  - You're told when someone's devices change.
  - When a device joins your own account, it asks whether it's yours. **Remove It**, or `/device no` in the terminal,
    takes it off. It asks again at each sign-on until you answer.
  - If someone who could decrypt suddenly can't, the next IM isn't sent until you send it again.
  - The keys, and the encrypted IMs of the last 7 days, are kept on this computer.
- **IMs that waited say so** (both): "Sent while you were offline", encrypted or not.
- **Remove This Computer** (both), in the menu under your name or `/forget` in the terminal: takes this computer off
  your account's devices, deletes its keys and the encrypted IMs kept here, and signs you off. It asks first.

## [0.6.0] - 2026-12-23

### Added
- **It remembers you** (both). Your name is filled in next time. The window also keeps the server, encryption and
  dark mode. Never the password, and nothing the command line said.
- **Buzz** (both): the bell beside Send, or `/buzz`, shakes their window. Yours shakes when they buzz you; the
  terminal rings its bell.
- **Statuses** (both): "🎮 Gaming", busy or not, from the menu under your name. Set a Status takes your own words
  and can clear itself later. In the terminal, `/status`, `/busy` and `/status off`.
- **Appear Offline** (both), and Visible To for the people who should still see you: `/invisible`, `/visible`,
  `/visible NAME` and `/hide NAME`.
- **You go idle** (both) after 10 minutes without typing or clicking, and come back when you do. Show Me as Idle in
  the menu, or `/idle MINUTES`, changes that.
- **Past IMs** (both): opening an IM brings back what the server still has, and scrolling to the top gets more.
- **Dates between messages** (both) from different days.
- **Statuses and idle times** in the terminal's buddy list.

### Changed
- **The program is called `palscape-blood`** (window), `palscape-blood.exe` on Windows. It was `palscape-window`, so
  shortcuts to that need changing. The terminal client is still `palscape`.
- **`/help` is shorter** (both), so it fits on one screen.
- **Scrolling up shows more than 200 lines** (window).

### Fixed
- **Closing a window could crash the client on Linux** (window), most likely with NVIDIA's driver on Wayland. All
  windows now share one Vulkan instance, and no longer load OpenGL they don't use.
- **The windows group together in the taskbar on Wayland** (window). Each one used to look like a separate program.
  Desktops now know the app as `palscape-blood` too.

## [0.5.0] - 2026-12-23

### Added
- **Reconnecting** (both). A dropped connection comes back by itself, with your conversations, rooms and away
  message as they were. What you typed stays in its box meanwhile, and IMs sent in the gap show up when
  you're back. If it's quick, nobody sees you leave. The buddy list says when the next try is, and has a
  Sign Off button.
- **A dead connection is noticed** (both) within about 40 seconds, as after the computer slept. It used to look
  fine until you sent something.

### Changed
- **You can quit while it's connecting** (both). The screen used to freeze for up to 8 seconds per address.

## [0.4.1] - 2026-12-23

### Added
- **A download for Linux** (both), for Ubuntu 22.04, Debian 12, Fedora 35 and anything newer.

### Fixed
- **`/me waves` works when you type it** (both), in IMs, group chats and rooms. It used to say there's no such
  command.
- **`/me` lines read "\* n00b waves"** (terminal), as they do in the window.

## [0.4.0] - 2026-12-23

### Added
- **Find People** (both): search the White Pages by name, place or interest. The window opens from the
  magnifying glass under the buddy list, and can look in one country or only at who's online. Click someone
  for their profile, right-click for more, or click an interest in a profile to find others who share it.
  The terminal has `/find WORDS`.
- **Random Chat** (both), at the bottom of Find People or as `/random INTEREST`: an IM with someone who's
  online and has opted in.
- **Edit My Profile** (both): what you write about yourself, your location, country and interests, whether
  Random Chat can pick you, and who can find you, message you or add you. In the window it's a button on
  your own profile and in Find People. The terminal has `/profile`; `/profile help` lists what it changes.
- **Changing your screen name and emoji** (both) while signed on, there or with `/rename` and `/avatar`.
- **Others see when you're typing** (both), in IMs and group chats, until you send it, empty the box or close
  the window. Commands don't count.
- **Group chats** (both), with up to 20 people. In the window they sit atop the buddy list: click + to
  start one, and answer invitations there. The button on a chat's title strip, or a right-click, invites
  people, renames it, mutes it or leaves for good. What you missed is there when you sign back on. The
  terminal has `/group NAME, NAME`, `/accept`, `/decline`, `/invite`, `/name`, `/mute` and `/leave`.
- **`/who`** (both) lists who's in a room or group chat.
- **Right-click menus** (window), on buddies, groups, people in a room and the top of an IM: move a buddy
  to another group, remove or block them, and make, rename, reorder or delete groups.
- **Get Info** (both): someone's profile, from those menus, the button on an IM, or `/info NAME`. Your own
  is in the menu under your name.
- **Blocking** (both), also as `/block NAME` and `/unblock NAME`.
- **Buddy requests** (both), if your account asks before people can add you. The window asks you, and the
  terminal takes `/allow NAME` or `/deny NAME`.
- **`/move NAME to GROUP`** (both).

### Changed
- **Profiles name the country** (both) instead of giving its two-letter code.
- **The server logs say "Palscape Blood X.Y.Z" again** (both), as they did before 0.3.2.

### Fixed
- **When a buddy or someone in your room changes their screen name** (both), an open IM with them follows
  instead of keeping the old name. The server doesn't announce anyone else's change.
- **"Is typing…" goes away** (both) after 20 seconds without word, as in the Mac app, instead of staying up
  when someone walks away from a half-typed message.
- **A long run of emoji wraps** (window) instead of running off the edge.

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
