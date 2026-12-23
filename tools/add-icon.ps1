# Puts an .ico into a Windows program as its icon 1, which Explorer and Blood's `ui` both show.
param([string]$Exe, [string]$Ico)
$ErrorActionPreference = 'Stop'
Add-Type -Namespace Win -Name Res -MemberDefinition @'
[DllImport("kernel32", CharSet=CharSet.Unicode, SetLastError=true)] public static extern IntPtr BeginUpdateResource(string file, bool deleteExisting);
[DllImport("kernel32", CharSet=CharSet.Unicode, SetLastError=true)] public static extern bool UpdateResource(IntPtr h, IntPtr type, IntPtr name, ushort lang, byte[] data, int size);
[DllImport("kernel32", CharSet=CharSet.Unicode, SetLastError=true)] public static extern bool EndUpdateResource(IntPtr h, bool discard);
'@
function Check($ok) { if (-not $ok) { throw (New-Object ComponentModel.Win32Exception ([Runtime.InteropServices.Marshal]::GetLastWin32Error())) } }
$b = [IO.File]::ReadAllBytes($Ico)
$n = [BitConverter]::ToUInt16($b, 4)
$h = [Win.Res]::BeginUpdateResource($Exe, $false); Check ($h -ne [IntPtr]::Zero)
# An .ico lists each picture's place in the file; a program's icon group lists its resource number.
$group = New-Object Collections.Generic.List[byte]
$group.AddRange([byte[]]$b[0..5])
for ($i = 0; $i -lt $n; $i++) {
    $e = 6 + 16 * $i
    $size = [BitConverter]::ToInt32($b, $e + 8); $at = [BitConverter]::ToInt32($b, $e + 12)
    $group.AddRange([byte[]]$b[$e..($e + 11)]); $group.AddRange([BitConverter]::GetBytes([uint16]($i + 1)))
    Check ([Win.Res]::UpdateResource($h, [IntPtr]3, [IntPtr]($i + 1), 0, [byte[]]$b[$at..($at + $size - 1)], $size))
}
Check ([Win.Res]::UpdateResource($h, [IntPtr]14, [IntPtr]1, 0, $group.ToArray(), $group.Count))
Check ([Win.Res]::EndUpdateResource($h, $false))
