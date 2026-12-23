# windows.ps1: the product (or the original) on the Windows box's desktop, watched. Runs inside the queue runner's session (tools/standalone/play/windows.py).
# In its own copy of the game (C:\chf-product\game), silent: a save with the three volumes at 0, and the process muted in the mixer from its first sound on.
# Keys go out only while the game's window is the foreground one: whoever sits at the machine keeps his keyboard.
param([string]$Exe = 'chantelise-standalone.exe', [string]$ExeArgs = '', [string]$Keys = '', [int]$Seconds = 60, [string]$Out = 'C:\chf-product\run\try', [switch]$Focus)
$ErrorActionPreference = 'Stop'
$own = 'C:\chf-product\run\own-key.txt'
Add-Type -ReferencedAssemblies System.Drawing, System.Windows.Forms @'
using System; using System.Drawing; using System.Runtime.InteropServices; using System.Text;
public static class W {
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int n);
  [DllImport("user32.dll")] public static extern bool PostMessageA(IntPtr h, uint m, IntPtr a, IntPtr b);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  public delegate bool Cb(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] public static extern bool EnumWindows(Cb c, IntPtr p);
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
  [StructLayout(LayoutKind.Sequential)] struct LII { public uint n, t; }
  [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref LII l);
  public static uint Last() { LII l = new LII(); l.n = 8; GetLastInputInfo(ref l); return l.t; }
  public static double Idle() { LII l = new LII(); l.n = 8; GetLastInputInfo(ref l); return unchecked((uint)Environment.TickCount - l.t) / 1000.0; }
  public struct RECT { public int l, t, r, b; }
  [StructLayout(LayoutKind.Sequential)] struct KI { public ushort vk, scan; public uint flags, time; public IntPtr extra; }
  [StructLayout(LayoutKind.Explicit, Size = 40)] struct INPUT64 { [FieldOffset(0)] public uint type; [FieldOffset(8)] public KI ki; }
  [StructLayout(LayoutKind.Explicit, Size = 28)] struct INPUT32 { [FieldOffset(0)] public uint type; [FieldOffset(4)] public KI ki; }
  [DllImport("user32.dll", EntryPoint = "SendInput")] static extern uint S64(uint n, INPUT64[] i, int size);
  [DllImport("user32.dll", EntryPoint = "SendInput")] static extern uint S32(uint n, INPUT32[] i, int size);
  public static void Key(ushort scan, bool ext, bool up) {
    KI k = new KI(); k.scan = scan; k.flags = 8u | (ext ? 1u : 0u) | (up ? 2u : 0u);
    if (IntPtr.Size == 8) { INPUT64 i = new INPUT64(); i.type = 1; i.ki = k; S64(1, new INPUT64[] { i }, 40); } else { INPUT32 i = new INPUT32(); i.type = 1; i.ki = k; S32(1, new INPUT32[] { i }, 28); } }
  public static string Text(IntPtr h) { StringBuilder s = new StringBuilder(200); GetWindowTextW(h, s, 200); return s.ToString(); }
  public static string Class(IntPtr h) { StringBuilder s = new StringBuilder(200); GetClassNameW(h, s, 200); return s.ToString(); }
  public static string Windows(uint pid) { StringBuilder o = new StringBuilder(); EnumWindows((h, p) => { uint q; GetWindowThreadProcessId(h, out q); if (q == pid && IsWindowVisible(h)) { RECT r; GetWindowRect(h, out r); o.AppendFormat("{0}|{1}|{2}|{3},{4},{5}x{6};", h, Class(h), Text(h), r.l, r.t, r.r - r.l, r.b - r.t); } return true; }, IntPtr.Zero); return o.ToString(); }
}
[ComImport, Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class Devices { }
[Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IDevices { int f1(int a, int b, out IntPtr c); int GetDefault(int flow, int role, out IDevice d); }
[Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IDevice { int Activate(ref Guid id, int ctx, IntPtr p, [MarshalAs(UnmanagedType.IUnknown)] out object o); }
[Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IManager { int f1(IntPtr a, int b, out IntPtr c); int f2(IntPtr a, int b, out IntPtr c); int GetSessions(out ISessions s); }
[Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ISessions { int GetCount(out int n); int GetSession(int i, out ISession s); }
[Guid("BFB7FF88-7239-4FC9-8FA2-07C950BE9C6D"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ISession { int GetState(out int s); int f2(out IntPtr a); int f3(IntPtr a, IntPtr b); int f4(out IntPtr a); int f5(IntPtr a, IntPtr b); int f6(out Guid g); int f7(IntPtr a, IntPtr b); int f8(IntPtr a); int f9(IntPtr a); int f10(out IntPtr a); int f11(out IntPtr a); int GetProcessId(out uint pid); }
[Guid("87CE5498-68D6-44E5-9215-6DA47EF883D8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IVolume { int SetMaster(float v, IntPtr g); int GetMaster(out float v); int SetMute([MarshalAs(UnmanagedType.Bool)] bool m, IntPtr g); int GetMute([MarshalAs(UnmanagedType.Bool)] out bool m); }
public static class Mixer { public static int Mute(uint pid) { int n = 0; IDevice d; if (((IDevices)(new Devices())).GetDefault(0, 0, out d) != 0) return -1; Guid id = typeof(IManager).GUID; object o; d.Activate(ref id, 23, IntPtr.Zero, out o); ISessions s; ((IManager)o).GetSessions(out s); int c; s.GetCount(out c);
  for (int i = 0; i < c; i++) { ISession e; s.GetSession(i, out e); uint p; e.GetProcessId(out p); if (p == pid) { ((IVolume)e).SetMute(true, IntPtr.Zero); n++; } } return n; } }
'@
function Say($t) { $line = '{0,7:n2} {1}' -f $clock.Elapsed.TotalSeconds, $t; $line; Add-Content "$Out\watch.txt" $line }
function Shot($name) {                                  # the game's own window, whatever lies over it: never the screen, that is the owner's
  $r = New-Object W+RECT; [void][W]::GetWindowRect($win, [ref]$r); $w = $r.r - $r.l; $h = $r.b - $r.t; if ($w -le 0 -or $h -le 0) { return }
  $b = New-Object Drawing.Bitmap $w, $h; $g = [Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc(); [void][W]::PrintWindow($win, $dc, 2); $g.ReleaseHdc($dc); $b.Save("$Out\$name.png"); $g.Dispose(); $b.Dispose() }
function Front {                                        # the game's window to the front, by the ways Windows leaves open to a program in the background
  if (-not (Alone)) { Say "somebody used the machine $([int][W]::Idle()) s ago: no focus taken"; return }
  foreach ($way in 1..4) {
    switch ($way) { 1 { [void][W]::SetForegroundWindow($win) } 2 { [W]::SwitchToThisWindow($win, $true) } 3 { [void][W]::ShowWindow($win, 6); Start-Sleep -Milliseconds 400; [void][W]::ShowWindow($win, 9) }
                    4 { Hold 'alt' $false; Hold 'alt' $true; [void][W]::SetForegroundWindow($win) } }
    Start-Sleep -Milliseconds 250; if ([W]::GetForegroundWindow() -eq $win) { Say "in front (way $way)"; return } }
  Say ('cannot come to the front: ' + [W]::Class([W]::GetForegroundWindow())) }
function Yes { foreach ($x in [W]::Windows([uint32]$p.Id) -split ';') { if ($x -match '^(\d+)\|#32770\|') { [void][W]::PostMessageA([IntPtr][int64]$matches[1], 0x111, [IntPtr]6, [IntPtr]::Zero); [void][W]::PostMessageA([IntPtr][int64]$matches[1], 0x111, [IntPtr]1, [IntPtr]::Zero); Say "answered yes: $x" } } }
$scan = @{ return = 0x1c; esc = 1; up = 0x148; down = 0x150; left = 0x14b; right = 0x14d; space = 0x39; z = 0x2c; x = 0x2d; c = 0x2e; v = 0x2f; a = 0x1e; s = 0x1f; d = 0x20; f = 0x21; q = 0x10; w = 0x11; e = 0x12; lshift = 0x2a; lctrl = 0x1d; tab = 0x0f; alt = 0x38; f4 = 0x3e }
# the last input, if it was a key of ours: the clock's tick, kept from run to run. Anything newer is somebody's own hand, and then the focus stays where it is
function Hold($k, $up) { $c = $scan[$k]; [W]::Key([uint16]($c -band 0xff), ($c -ge 0x100), $up); Start-Sleep -Milliseconds 5; $script:ours = [W]::Last(); Set-Content $own $script:ours }
function Alone { $l = [W]::Last(); return ([W]::Idle() -ge 120) -or ([math]::Abs([double]$l - [double]$script:ours) -lt 60) }
New-Item -ItemType Directory -Force $Out | Out-Null; Remove-Item "$Out\*" -Recurse -Force
$clock = [Diagnostics.Stopwatch]::StartNew(); $ours = 0; if (Test-Path $own) { $ours = [uint32](Get-Content $own) }
$p = Start-Process -PassThru -WorkingDirectory C:\chf-product\game -FilePath "C:\chf-product\game\$Exe" -ArgumentList $(if ($ExeArgs) { "$ExeArgs --run $Out" } elseif ($Exe -like '*standalone*') { "--run $Out" } else { ' ' })
$null = $p.Handle; $win = [IntPtr]::Zero; $muted = 0; $t0 = 0.0; $said = ''
$todo = New-Object Collections.Queue; foreach ($k in ($Keys -split ';')) { if ($k.Trim()) { $todo.Enqueue($k.Trim() -split '\s+') } }
$down = @{}; $nextLook = 0
while (-not $p.HasExited -and $clock.Elapsed.TotalSeconds -lt $Seconds) {
  if ($muted -lt 3 -or $clock.Elapsed.TotalSeconds -gt $nextLook) { try { $n = [Mixer]::Mute([uint32]$p.Id); if ($n -gt 0) { if (-not $muted) { Say "muted in the mixer ($n)" }; $muted++ } } catch { } }
  if ($clock.Elapsed.TotalSeconds -gt $nextLook) {
    $nextLook = $clock.Elapsed.TotalSeconds + 1; $p.Refresh(); $ws = [W]::Windows([uint32]$p.Id); if ($ws -ne $said) { Say "windows: $ws"; $said = $ws }
    if ($win -eq [IntPtr]::Zero) { foreach ($x in $ws -split ';') { if ($x -match '^(\d+)\|[^|]*\|Chantelise') { $win = [IntPtr][int64]$matches[1]; $t0 = $clock.Elapsed.TotalSeconds; Say 'the game window is there'; if ($Focus) { Front } } } }
  }
  if ($win -ne [IntPtr]::Zero) {
    $t = $clock.Elapsed.TotalSeconds - $t0
    foreach ($k in @($down.Keys)) { if ($t -ge $down[$k]) { Hold $k $true; $down.Remove($k) } }
    while ($todo.Count -and $t -ge [double]$todo.Peek()[0]) {
      $a = $todo.Dequeue(); $k = $a[1]
      if ($k -like 'shot:*') { Shot $k.Substring(5) } elseif ($k -eq 'yes') { Yes } elseif ($k -eq 'front') { Front } elseif ($k -eq 'close') { Say 'close'; [void][W]::PostMessageA($win, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) }
      elseif ($k -eq 'min') { [void][W]::ShowWindow($win, 6); Say 'minimised' } elseif ($k -eq 'back') { [void][W]::ShowWindow($win, 9); Front; Say 'restored' }
      elseif (-not (Alone)) { Say "key $k not sent: somebody is at the machine" }
      elseif ([W]::GetForegroundWindow() -ne $win) { Say "key $k not sent: another window is in front ($([W]::Class([W]::GetForegroundWindow())))" }
      else { Hold $k $false; $down[$k] = $t + $(if ($a.Count -gt 2) { [double]$a[2] } else { 0.1 }) }
    }
    if ($down.Count -and [W]::GetForegroundWindow() -ne $win) { foreach ($k in @($down.Keys)) { Hold $k $true }; $down.Clear(); Say 'another window came to the front: all keys let go' }
  }
  Start-Sleep -Milliseconds 15
}
foreach ($k in @($down.Keys)) { Hold $k $true }
if ($p.HasExited) { Say "ended by itself, exit code $($p.ExitCode)" } else {
  $p.Refresh(); Say ("memory {0} MB, {1} handles, {2:n1} s of the processor" -f [int]($p.WorkingSet64 / 1MB), $p.HandleCount, $p.TotalProcessorTime.TotalSeconds)
  if ($win -ne [IntPtr]::Zero) { [void][W]::PostMessageA($win, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) }
  Start-Sleep -Milliseconds 700; Yes
  if ($p.WaitForExit(8000)) { Say "closed, exit code $($p.ExitCode)" } else { Say 'does not close: ended'; $p.Kill() } }
Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error', 'Windows Error Reporting'; StartTime = (Get-Date).AddSeconds(-$clock.Elapsed.TotalSeconds - 5) } -ErrorAction SilentlyContinue | Where-Object { $_.Message -match 'chantelise' } | ForEach-Object { Say ('event log: ' + ($_.Message -split "`n")[0]) }
