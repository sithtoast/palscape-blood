Palscape for Windows, written in Blood: @VERSION@

A proof of concept. Blood is an early pre-alpha, and its authors say its encryption is unaudited.
Don't use this for anything that matters yet.

1. If you used the installer, open Palscape Blood from the Start menu. If you have the zip, unzip the
   whole folder, keep "lib" beside palscape-blood.exe, and open that.
2. Sign on. Server starts as palscape.chat, and you can type another. No account
   yet? Click Get a Screen Name. palscape.chat takes an invite for that.

IMs are encrypted end to end with people whose apps can decrypt them. Nobody has audited that either.
Your keys are in %APPDATA%\Palscape Blood\Keys, protected so that only your Windows account can read
them. Signing on adds this computer to your account's devices. Remove This Computer, in the menu under
your name, takes it off again. If you tick Save password, that's kept with your keys.

Closing the buddy list puts it in the tray. Windows 11 keeps new icons there behind the ^ arrow by the
clock. To get the list back, click its icon, or right-click Palscape Blood on the taskbar and choose
Show Buddy List, or open Palscape Blood again.

To fill in your name, make a shortcut and add this after the path in Target:
   --name YourName

- The program isn't signed, so Windows may warn you the first time.
- If it says VCRUNTIME140.dll is missing, install Microsoft's Visual C++ runtime. The installer does
  that for you:
  https://aka.ms/vs/17/release/vc_redist.x64.exe
- It needs 64-bit Windows 10 or 11 and a graphics card with Direct3D 12. It has only been tested on
  Windows 11.

It asks GitHub for the latest version when it opens and tells you if there's a newer one. New Versions,
in the menu under your name, turns that off.

Source and changes: https://github.com/sithtoast/palscape-blood
Licenses: LICENSE.txt, "licenses", and the OFL and Unicode files in lib\fonts.
