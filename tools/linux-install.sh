#!/bin/sh
# Installs Palscape Blood for you: in the app menu, with its icon, and as two commands. It needs no root.
#   ./install.sh               installs it, or replaces the version that's installed
#   ./install.sh --uninstall   removes it again, but not your settings and keys
set -eu

fail() { echo "$*" >&2; exit 1; }

# Only what's ours gets replaced or removed.
ours() { [ -f "$app/install.sh" ] && [ -f "$app/palscape-blood" ] && [ -d "$app/lib" ]; }
ours_link() { [ -L "$bin/$1" ] && case $(readlink "$bin/$1") in "$app"/*) true ;; *) false ;; esac; }

# link PROGRAM COMMAND
link() {
    if { [ -e "$bin/$2" ] || [ -L "$bin/$2" ]; } && ! ours_link "$2"; then
        echo "Left $bin/$2 alone, because something else put it there."
    else
        ln -sfn "$app/$1" "$bin/$2"
    fi
}

install() {
    for f in palscape palscape-blood lib/icon.argb lib/palscape-blood.png lib/libwgpu_native.so; do
        [ -f "$here/$f" ] || fail "$here/$f is missing. Unpack the whole folder, and run install.sh from there."
    done
    [ "$here" != "$app" ] || fail "This is the installed copy. To update, run install.sh from the folder you unpacked."
    version=$("$here/palscape" --version) || fail "This computer can't run it. README.txt says what it needs."
    if [ -e "$app" ] && ! ours; then fail "$app is there already, and isn't Palscape Blood. Move it away first."; fi

    # All of it is there before the old one goes.
    mkdir -p "$data/applications" "$bin"
    new=$(mktemp -d "$data/.palscape-blood.XXXXXX"); trap 'rm -rf "$new"' EXIT
    mkdir "$new/app"
    for f in palscape palscape-blood lib licenses LICENSE.txt README.txt install.sh; do cp -R "$here/$f" "$new/app/"; done
    if [ -e "$app" ]; then mv "$app" "$new/old"; fi
    if ! mv "$new/app" "$app"; then
        if [ -e "$new/old" ]; then mv "$new/old" "$app"; fi
        fail "It couldn't be put in $app."
    fi

    link palscape-blood palscape-blood
    # `palscape` is the regular Palscape app's command.
    link palscape palscape-blood-terminal
    # Desktops match its windows to this file by its name.
    cat > "$new/desktop" <<X
[Desktop Entry]
Type=Application
Name=Palscape Blood
GenericName=Instant Messenger
Comment=A Palscape client written in Blood
Exec="$app/palscape-blood"
Icon=$app/lib/palscape-blood.png
Terminal=false
Categories=Network;InstantMessaging;
Keywords=chat;im;buddy;
StartupWMClass=palscape-blood
X
    chmod 644 "$new/desktop"; mv "$new/desktop" "$entry"

    echo "Installed Palscape Blood $version. It's in your app menu."
    case ":$PATH:" in
        *":$bin:"*) echo "In a terminal, run palscape-blood-terminal." ;;
        *) echo "In a terminal, run $bin/palscape-blood-terminal." ;;
    esac
    echo "You can delete the folder you unpacked. To uninstall, run: \"$app/install.sh\" --uninstall"

    missing=$(ldd "$app/palscape-blood" 2>/dev/null | sed -n 's/^[[:space:]]*\([^ ]*\) => not found.*/\1/p' | sort -u)
    if found=$(PATH="$PATH:/usr/sbin:/sbin" ldconfig -p 2>/dev/null) && [ -n "$found" ]; then
        case $found in *libvulkan.so.1*) ;; *) missing="$missing libvulkan.so.1" ;; esac
    fi
    if [ -n "$missing" ]; then
        echo; echo "The windows won't open yet: this computer doesn't have" $missing
        echo "README.txt lists the packages to install."
    fi
}

uninstall() {
    for l in palscape-blood palscape-blood-terminal; do if ours_link $l; then rm "$bin/$l"; fi; done
    if [ -f "$entry" ] && grep -qF "Exec=\"$app/palscape-blood\"" "$entry"; then rm "$entry"; fi
    if ours; then rm -rf "$app"; echo "Removed Palscape Blood."; else echo "Palscape Blood isn't installed in $app."; fi
    kept=${XDG_CONFIG_HOME:-$HOME/.config}/palscape-blood
    if [ -d "$kept" ]; then
        echo "Your settings and encryption keys, and your password if you saved it, are still in $kept."
        echo "Delete that folder if you won't use Palscape Blood here again."
    fi
}

# In a function, so the shell has read all of it before the file goes.
main() {
    if [ "$(id -u)" = 0 ] && [ -n "${SUDO_USER:-}" ]; then fail "Run it without sudo. It installs for you, not for everyone."; fi
    [ -n "${HOME:-}" ] || fail "HOME isn't set."
    here=$(cd "$(dirname "$0")" && pwd -P)
    mkdir -p "${XDG_DATA_HOME:-$HOME/.local/share}"; data=$(cd "${XDG_DATA_HOME:-$HOME/.local/share}" && pwd -P)
    app=$data/palscape-blood; bin=$HOME/.local/bin; entry=$data/applications/palscape-blood.desktop
    # A .desktop file has its own meaning for these.
    case $app in *[\"\`\$\\%]*) fail "It can't be installed in $app, because of the characters in that path." ;; esac
    case ${1:-} in
        "") install ;;
        --uninstall) uninstall ;;
        *) fail "Usage: ./install.sh [--uninstall]" ;;
    esac
}
main "$@"; exit
