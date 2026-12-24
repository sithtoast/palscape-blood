Palscape for Linux, written in Blood: @VERSION@

A proof of concept. Blood is an early pre-alpha, and its authors say its encryption is unaudited.
Don't use this for anything that matters yet.

1. Unpack the whole folder. Keep "lib" beside palscape-blood.
2. Run ./palscape-blood for windows, or ./palscape in a terminal. Or run ./install.sh, without sudo: it
   puts Palscape Blood in your app menu, and palscape-blood-terminal is the terminal one's command.
3. Sign on. They connect to palscape.chat. No account yet? Click Get a Screen Name, or
   press Ctrl-N in the terminal. palscape.chat takes an invite for that.

IMs are encrypted end to end with people whose apps can decrypt them. Nobody has audited that either.
Your keys are in ~/.config/palscape-blood/keys: anyone who can read that folder can read your IMs,
and your password if you tick Save password.
Signing on adds this computer to your account's devices. Remove This Computer in the menu under your
name, or /forget in the terminal, takes it off again.

Both take --name YourName to fill in your name, and --host to pick another server. --help lists the
rest, and /help lists the commands once you're on.

They need a 64-bit Intel or AMD processor with AVX2 (most have it since about 2013), and glibc 2.34:
Ubuntu 22.04, Debian 12, Fedora 35, or anything newer.

palscape-blood also needs a Vulkan driver, a sans-serif font and a few libraries, which desktops
usually have already:
   Debian, Ubuntu:  sudo apt install libwayland-client0 libxkbcommon0 libxcb1 libxcb-randr0 \
                      libharfbuzz0b libfontconfig1 libfreetype6 mesa-vulkan-drivers
   Fedora:          sudo dnf install libwayland-client libxkbcommon libxcb harfbuzz fontconfig \
                      freetype mesa-vulkan-drivers
   Arch:            sudo pacman -S wayland libxkbcommon libxcb harfbuzz fontconfig freetype2 \
                      ttf-dejavu vulkan-swrast    (or your card's own Vulkan driver)

It has been tried on Ubuntu 22.04, Debian 12, Fedora 43 and 45, and Arch, on X11 without a graphics
card. Someone also uses it on Arch with KDE. Other desktops and most cards are untested.

Both ask GitHub for the latest version when they open and tell you if there's a newer one. New Versions
in the menu under your name, or /update off in the terminal, turns that off.

To update, unpack the new version and run its install.sh. To uninstall, run
   ~/.local/share/palscape-blood/install.sh --uninstall
which leaves your settings and keys in ~/.config/palscape-blood.

Source and changes: https://github.com/sithtoast/palscape-blood
Licenses: LICENSE.txt, "licenses", and the OFL and Unicode files in lib/fonts.
