# windows.ps1: the product (or the original) on the Windows box's desktop, watched. Runs inside the queue runner's session (tools/standalone/play/windows.py).
# In its own copy of the game (C:\chf-product\game), silent: a save with the three volumes at 0, and the process muted in the mixer from its first sound on.
# Keys go out only while the game's window is the foreground one: whoever sits at the machine keeps his keyboard.
# No run starts while somebody is at the machine or a recorder runs ("REFUSED" in watch.txt), and one that somebody comes to is closed at once.
# Two ways to drive: -Keys (by the clock) and -Steps (a file of steps that wait for what the game's memory says; both programs have their data at the same addresses).
param([string]$Exe = 'chantelise-standalone.exe', [string]$ExeArgs = '', [string]$Keys = '', [int]$Seconds = 60, [string]$Out = 'C:\chf-product\run\try', [switch]$Focus,
      [string]$Steps = '', [string]$GameDir = 'C:\chf-product\game', [int]$Sample = 5, [string]$Compat = '', [switch]$NoRun)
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
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int n);
  [DllImport("user32.dll")] public static extern bool PostMessageA(IntPtr h, uint m, IntPtr a, IntPtr b);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  public delegate bool Cb(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] public static extern bool EnumWindows(Cb c, IntPtr p);
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
  [DllImport("kernel32.dll")] static extern bool ReadProcessMemory(IntPtr p, IntPtr at, byte[] b, int n, out IntPtr got);
  [DllImport("user32.dll")] public static extern uint GetGuiResources(IntPtr p, uint what);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int hh, uint flags);
  [DllImport("user32.dll")] public static extern IntPtr GetMenu(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetSubMenu(IntPtr m, int i);
  [DllImport("user32.dll")] public static extern int GetMenuItemCount(IntPtr m);
  [DllImport("user32.dll")] public static extern uint GetMenuItemID(IntPtr m, int i);
  [DllImport("user32.dll")] public static extern uint GetMenuState(IntPtr m, uint i, uint flags);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetMenuStringW(IntPtr m, uint i, StringBuilder s, int n, uint flags);
  [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr h, Cb c, IntPtr p);
  [StructLayout(LayoutKind.Sequential)] public struct PT { public int x, y; }
  [StructLayout(LayoutKind.Sequential)] public struct CI { public int size, flags; public IntPtr cursor; public PT at; }
  [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(PT p);
  [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr h, uint f);
  [DllImport("user32.dll")] public static extern bool GetCursorInfo(ref CI c);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  public static PT CursorAt() { CI c = new CI(); c.size = Marshal.SizeOf(typeof(CI)); GetCursorInfo(ref c); return c.at; }
  [DllImport("user32.dll")] public static extern int GetWindowLongA(IntPtr h, int i);
  public static IntPtr At(int x, int y) { PT p; p.x = x; p.y = y; return GetAncestor(WindowFromPoint(p), 2); }
  public static string Cursor() { CI c = new CI(); c.size = Marshal.SizeOf(typeof(CI)); GetCursorInfo(ref c); return ((c.flags & 1) != 0 ? "shown" : "hidden") + " at " + c.at.x + "," + c.at.y; }
  public static int[] Extent(Bitmap b) { int[] r = { -1, -1, -1, -1 }; int y = b.Height / 2, x = b.Width / 2;
    for (int i = 0; i < b.Width; i++) if (b.GetPixel(i, y).GetBrightness() > 0.06f) { if (r[0] < 0) r[0] = i; r[1] = i; }
    for (int i = 0; i < b.Height; i++) if (b.GetPixel(x, i).GetBrightness() > 0.06f) { if (r[2] < 0) r[2] = i; r[3] = i; } return r; }
  public static long Mem(IntPtr p, long at, int n) { byte[] b = new byte[8]; IntPtr got; if (!ReadProcessMemory(p, new IntPtr(at), b, n, out got) || got.ToInt64() != n) throw new Exception("memory at 0x" + at.ToString("x")); return n == 4 ? BitConverter.ToInt32(b, 0) : BitConverter.ToInt64(b, 0); }
  public static float MemF(IntPtr p, long at) { byte[] b = new byte[4]; IntPtr got; if (!ReadProcessMemory(p, new IntPtr(at), b, 4, out got)) throw new Exception("memory at 0x" + at.ToString("x")); return BitConverter.ToSingle(b, 0); }
  public static string Children(IntPtr h) { StringBuilder o = new StringBuilder(); EnumChildWindows(h, (c, p) => { StringBuilder s = new StringBuilder(2000); GetWindowTextW(c, s, 2000); if (s.Length > 0) o.Append(s.ToString().Replace("\r", "").Replace("\n", "\\n")).Append(" | "); return true; }, IntPtr.Zero); return o.ToString(); }
  public static string Inside(IntPtr h) { StringBuilder o = new StringBuilder(); EnumChildWindows(h, (c, p) => { RECT r; GetWindowRect(c, out r); o.AppendFormat("{0} at {1},{2} {3}x{4}{5}; ", Class(c), r.l, r.t, r.r - r.l, r.b - r.t, IsWindowVisible(c) ? "" : " hidden"); return true; }, IntPtr.Zero); return o.Length > 0 ? o.ToString() : "none"; }
  public static string Menu(IntPtr m, string path) { StringBuilder o = new StringBuilder(); int n = GetMenuItemCount(m); for (int i = 0; i < n; i++) { StringBuilder s = new StringBuilder(200); GetMenuStringW(m, (uint)i, s, 200, 0x400); IntPtr sub = GetSubMenu(m, i); uint st = GetMenuState(m, (uint)i, 0x400);
    if (sub != IntPtr.Zero) o.Append(Menu(sub, path + s + "/")); else o.Append(path + s + "=" + GetMenuItemID(m, i) + ((st & 8) != 0 ? "(checked)" : "") + ((st & 3) != 0 ? "(grey)" : "") + "; "); } return o.ToString(); }
  [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)] public struct DEVMODE { [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string name; public ushort spec, drv, size, extra; public uint fields; public int px, py; public uint orient, fixedOut; public short color, duplex, yres, tt, collate; [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string form; public ushort logpix; public uint bpp, w, h, flags, hz, icm, intent, media, dither, r1, r2, pw, ph; }
  [DllImport("user32.dll", CharSet = CharSet.Ansi)] static extern bool EnumDisplaySettingsA(string dev, int mode, ref DEVMODE d);
  [DllImport("user32.dll", CharSet = CharSet.Ansi)] public static extern int ChangeDisplaySettingsA(IntPtr mode, uint flags);
  public static string Mode() { DEVMODE d = new DEVMODE(); d.size = (ushort)Marshal.SizeOf(typeof(DEVMODE)); EnumDisplaySettingsA(null, -1, ref d); return d.w + "x" + d.h + "x" + d.bpp + "@" + d.hz; }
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
public static class Mixer {
  public static string State(uint pid) { int n = 0, muted = 0; IDevice d; if (((IDevices)(new Devices())).GetDefault(0, 0, out d) != 0) return "no device"; Guid id = typeof(IManager).GUID; object o; d.Activate(ref id, 23, IntPtr.Zero, out o); ISessions s; ((IManager)o).GetSessions(out s); int c; s.GetCount(out c);
    for (int i = 0; i < c; i++) { ISession e; s.GetSession(i, out e); uint p; e.GetProcessId(out p); if (p == pid) { n++; bool m; ((IVolume)e).GetMute(out m); if (m) muted++; } } return n + " sessions, " + muted + " muted"; }
  public static int Mute(uint pid) { int n = 0; IDevice d; if (((IDevices)(new Devices())).GetDefault(0, 0, out d) != 0) return -1; Guid id = typeof(IManager).GUID; object o; d.Activate(ref id, 23, IntPtr.Zero, out o); ISessions s; ((IManager)o).GetSessions(out s); int c; s.GetCount(out c);
  for (int i = 0; i < c; i++) { ISession e; s.GetSession(i, out e); uint p; e.GetProcessId(out p); if (p == pid) { ((IVolume)e).SetMute(true, IntPtr.Zero); n++; } } return n; } }
'@
function Say($t) { $line = '{0,7:n2} {1}' -f $clock.Elapsed.TotalSeconds, $t; $line; Add-Content -Encoding UTF8 "$Out\watch.txt" $line }
function Shot($name) {                                  # the game's own window, whatever lies over it: never the screen, that is the owner's
  $r = New-Object W+RECT; [void][W]::GetWindowRect($win, [ref]$r); $w = $r.r - $r.l; $h = $r.b - $r.t; if ($w -le 0 -or $h -le 0) { return }
  $b = New-Object Drawing.Bitmap $w, $h; $g = [Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc(); [void][W]::PrintWindow($win, $dc, 2); $g.ReleaseHdc($dc); $b.Save("$Out\$name.png"); $g.Dispose(); $b.Dispose() }
function Grab($h) { $r = New-Object W+RECT; [void][W]::GetWindowRect($h, [ref]$r); $b = New-Object Drawing.Bitmap ($r.r - $r.l), ($r.b - $r.t); $g = [Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc(); [void][W]::PrintWindow($h, $dc, 2); $g.ReleaseHdc($dc); $g.Dispose(); return $b }
function Grab-Seen {                                     # a picture of the window that is not all black, and how many of the tries before it were
  $black = 0; while ($true) { $b = Grab $win; $e = [W]::Extent($b); if ($e[0] -ge 0 -or $black -ge 30) { Say "window captures: $black black before this one$(if ($e[0] -lt 0) { ' (this one too)' })" | Out-Null; return $b }; $b.Dispose(); $black++; Start-Sleep -Milliseconds 130 } }
function Box-Window { foreach ($x in [W]::Windows([uint32]$p.Id) -split ';') { if ($x -match '^(\d+)\|#32770\|') { return [IntPtr][int64]$matches[1] } }; return [IntPtr]::Zero }
function Over {                                          # what lies over the monitor's points: the game's window, or something else (the taskbar)?
  $m = [W]::Mode() -split '[x@]'; $mw = [int]$m[0]; $mh = [int]$m[1]; $mine = 0; $other = @()
  foreach ($x in 2, [int]($mw / 4), [int]($mw / 2), [int](3 * $mw / 4), ($mw - 3)) { foreach ($y in 2, [int]($mh / 2), ($mh - 3)) { $h = [W]::At($x, $y); if ($h -eq $win) { $mine++ } else { $other += "$x,$y=$([W]::Class($h))" } } }
  Say "monitor points: $mine of 15 are the game's window $($other -join ' ')" }
function Box-Look {                                      # the game's question: is it there, on top, ours to answer?
  $end = $clock.Elapsed.TotalSeconds + 5; while (($d = Box-Window) -eq [IntPtr]::Zero) { if ($clock.Elapsed.TotalSeconds -gt $end) { throw 'no box' }; Start-Sleep -Milliseconds 50 }
  Start-Sleep -Milliseconds 300; $r = New-Object W+RECT; [void][W]::GetWindowRect($d, [ref]$r); $seen = 0
  foreach ($pt in @(@(($r.l + $r.r), ($r.t + $r.b)), @(($r.l * 2 + 40), ($r.t * 2 + 80)), @(($r.r * 2 - 40), ($r.b * 2 - 40)))) { if ([W]::At([int]($pt[0] / 2), [int]($pt[1] / 2)) -eq $d) { $seen++ } }
  Say "box at $($r.l),$($r.t) $($r.r - $r.l)x$($r.b - $r.t): $seen of 3 of its points are on top; in front: $([W]::GetForegroundWindow() -eq $d); says: $([W]::Children($d))"
  $b = Grab $d; $b.Save("$Out\box.png"); $b.Dispose() }
function Box-Key($k) {                                   # answer it as a player does, by a key, only if it has the keyboard
  $d = Box-Window; if ($d -eq [IntPtr]::Zero) { throw 'no box' }; if ([W]::GetForegroundWindow() -ne $d) { throw "the box has not the keyboard (in front: $([W]::Class([W]::GetForegroundWindow())))" }
  Hold $k $false; Start-Sleep -Milliseconds 80; Hold $k $true; $end = $clock.Elapsed.TotalSeconds + 5
  while (-not $p.HasExited -and (Box-Window) -ne [IntPtr]::Zero) { if ($clock.Elapsed.TotalSeconds -gt $end) { throw "the box does not close on $k" }; Start-Sleep -Milliseconds 50 }
  $mem.at = $clock.Elapsed.TotalSeconds; if ($k -ne 'n') { [void]$p.WaitForExit(8000) }; Say "box answered by the key $k$(if ($p.HasExited) { ", the game ended, exit code $($p.ExitCode)" } else { ', the game goes on' })" }
function Front($h) {                                    # a window of ours (the game's) to the front, by the ways Windows leaves open to a program in the background
  if (-not $h) { $h = $win }
  if (-not (Alone)) { Say "somebody used the machine $([int][W]::Idle()) s ago: no focus taken"; return }
  $win = $h
  foreach ($way in 1..4) {
    switch ($way) { 1 { [void][W]::SetForegroundWindow($win) } 2 { [W]::SwitchToThisWindow($win, $true) } 3 { [void][W]::ShowWindow($win, 6); Start-Sleep -Milliseconds 400; [void][W]::ShowWindow($win, 9) }
                    4 { Hold 'alt' $false; Hold 'alt' $true; [void][W]::SetForegroundWindow($win) } }
    Start-Sleep -Milliseconds 250; if ([W]::GetForegroundWindow() -eq $win) { Say "in front (way $way)"; return } }
  Say ('cannot come to the front: ' + [W]::Class([W]::GetForegroundWindow())) }
function Yes { foreach ($x in [W]::Windows([uint32]$p.Id) -split ';') { if ($x -match '^(\d+)\|#32770\|') { [void][W]::PostMessageA([IntPtr][int64]$matches[1], 0x111, [IntPtr]6, [IntPtr]::Zero); [void][W]::PostMessageA([IntPtr][int64]$matches[1], 0x111, [IntPtr]1, [IntPtr]::Zero); Say "answered yes: $x" } } }
$scan = @{ return = 0x1c; esc = 1; up = 0x148; down = 0x150; left = 0x14b; right = 0x14d; space = 0x39; z = 0x2c; x = 0x2d; c = 0x2e; v = 0x2f; a = 0x1e; s = 0x1f; d = 0x20; f = 0x21; q = 0x10; w = 0x11; e = 0x12; lshift = 0x2a; lctrl = 0x1d; tab = 0x0f; alt = 0x38; f4 = 0x3e; y = 0x15; n = 0x31 }
# the last input, if it was a key of ours: the clock's tick, kept from run to run. Anything newer is somebody's own hand, and then the focus stays where it is
function Hold($k, $up) { if (-not $scan.ContainsKey($k)) { throw "no such key: $k" }; $was = Alone; if (-not $was -and -not $up) { return }      # somebody's own input since ours: nothing more goes down, and a key let go does not count as ours, or theirs would be forgotten
  $c = $scan[$k]; [W]::Key([uint16]($c -band 0xff), ($c -ge 0x100), $up); if ($was) { Start-Sleep -Milliseconds 5; $script:ours = [W]::Last(); Set-Content $own $script:ours } }
function Alone { $l = [W]::Last(); return ([W]::Idle() -ge 120) -or ([math]::Abs([double]$l - [double]$script:ours) -lt 60) }

# ---- the steps: what the game's memory says (tools/standalone/play/keys.py of the wine soak has the same names; src/, docs/engine/ui.md) ----
$MemI = @{ scene = 0x9b27284; map = 0x9b272dc; slot = 0x9b272ac; story = 0x9b2741c; tsub = 0x9e9f208; tfade = 0x9e9f204; tcur = 0x9e9f218; tcount = 0x9e9f1f4; tslot = 0x9e9f210; tidle = 0x9e9f1fc; tstart = 0x9e9f200; tbox = 0x9e9f220
        hold1 = 0x9dc0fdc; hold2 = 0x9dc0fe0; sign = 0x9dc0fe8; fade = 0x9b27434; event = 0x9b2728c; shop = 0x9b27290; warp = 0x9dc0fec; pausec = 0x9dc1014; prow = 0x9e88778; pcount = 0x9e6f6f8; pbox = 0x9e8872c; pboxno = 0x9e88718; ppage = 0x9e8877c; saved = 0x9e7bf14
        wplace = 0x9e88928; wrow = 0x9e8892c; wwin = 0x9e88930; wwint = 0x9e88934; wgo = 0x9e88920; shoptab = 0x9e9e680; graph = 0x57cf20; ismovie = 0x57cf34; frames = 0x9e6e024; fpsc = 0x9e6e01c; ready = 0x52a168; winmode = 0x9b2724c; stage = 0x9b272b0 }
$MemR = @{ px = 0x9c48d90; py = 0x9c48d94; pz = 0x9c48d98; hp = 0x9c48f44; wt = 0x9e8891c }
function G($n) { if ($MemR.ContainsKey($n)) { return [W]::MemF($p.Handle, $MemR[$n]) }; if ($n -eq 'loading') { return [int]((G hold1) -or (G hold2) -or (G sign)) }; if ($n -eq 'settled') { return [int](-not (G loading) -and (G fade) -eq 0 -and -not (G warp)) }; return [int][W]::Mem($p.Handle, $MemI[$n], 4) }
function Word($at) { return [int][W]::Mem($p.Handle, $at, 4) }
function Info { try { return 'scene={0} map={1} tsub={2} loading={3} fade={4} event={5} pausec={6} frames={7} fps={8} px={9:n1} pz={10:n1} hp={11:n0}' -f (G scene), (G map), (G tsub), (G loading), (G fade), (G event), (G pausec), (G frames), (G fpsc), (G px), (G pz), (G hp) } catch { return '(no memory to read)' } }
$mem = @{ looked = 0.0; frame = -1; at = 0.0; gap = 0.0; gapAll = 0.0; nextSample = 0.0; lastF = 0; lastT = 0.0; nextSlow = 0.0; cover = $null; min = $false; twin = $null; twinMute = 0 }
function Sample($tag) {
  if ($p.HasExited) { return }; $p.Refresh(); $f = 0; $sc = -1; $m = -1; try { $f = G frames; $sc = G scene; $m = G map } catch { }
  $t = $clock.Elapsed.TotalSeconds; $rate = if ($t -gt $mem.lastT) { ($f - $mem.lastF) / ($t - $mem.lastT) } else { 0 }
  Add-Content "$Out\stats.tsv" ('{0:n1}	{1}	{2:n0}	{3:n0}	{4}	{5}	{6}	{7}	{8:n1}	{9}	{10:n1}	{11:n0}	{12}	{13}' -f $t, $tag, ($p.WorkingSet64 / 1MB), ($p.PrivateMemorySize64 / 1MB), $p.HandleCount, [W]::GetGuiResources($p.Handle, 0), [W]::GetGuiResources($p.Handle, 1), $p.Threads.Count, $p.TotalProcessorTime.TotalSeconds, $f, $rate, ($mem.gap * 1000), $sc, $m)
  $mem.lastF = $f; $mem.lastT = $t; $mem.gap = 0.0 }
function Look {                                         # what every turn of every wait does
  $t = $clock.Elapsed.TotalSeconds
  if ($p.HasExited) { throw 'the program has ended' }
  if (-not (Alone)) { throw "ABORT: somebody came to the machine (last input $([int][W]::Idle()) s ago)" }
  if ($t -gt $Seconds) { throw "out of time ($Seconds s)" }
  if ($t - $mem.looked -gt 0.1) { $mem.at = $t }       # the watcher itself was away (a picture, a focus change): what the game did meanwhile is not a wait of the game's
  $mem.looked = $t
  if ($muted -lt 3 -or $t -gt $script:nextLook) { try { $n = [Mixer]::Mute([uint32]$p.Id); if ($n -gt 0) { if (-not $script:muted) { Say "muted in the mixer ($n)" }; $script:muted++ } } catch { } }
  if ($mem.twin -and -not $mem.twin.HasExited) { try { [void][Mixer]::Mute([uint32]$mem.twin.Id) } catch { } }
  if ($t -gt $script:nextLook -or $win -eq [IntPtr]::Zero) {
    $p.Refresh(); $ws = [W]::Windows([uint32]$p.Id); if ($ws -ne $script:said) { Say "windows: $ws"; $script:said = $ws
      foreach ($x in $ws -split ';') { if ($x -match '^(\d+)\|#32770\|') { Say "  box says: $([W]::Children([IntPtr][int64]$matches[1]))" } } }
    if ($ws -match '\|#32770\|chantelise-foss\|') { throw 'the program put up its message box' }
    if ($win -eq [IntPtr]::Zero) { foreach ($x in $ws -split ';') { if ($x -match '^(\d+)\|Azum[^|]*\|Chantelise') { $script:win = [IntPtr][int64]$matches[1]; $script:t0 = $t; Say 'the game window is there' } } }
    if ($t -gt $script:nextLook) { $script:nextLook = $t + 1 } }
  if ($mem.cover) { [Windows.Forms.Application]::DoEvents() }
  if ($win -ne [IntPtr]::Zero) {
    $f = -1; try { $f = G frames } catch { }
    try { if ((G graph) -ne 0) { $mem.at = $t } } catch { }           # a movie draws none of the game's frames
    if ($f -ge 0) {
      if ($f -ne $mem.frame) {
        if ($mem.frame -gt 0 -and -not $mem.min) { $g = $t - $mem.at; if ($g -gt $mem.gap) { $mem.gap = $g }; if ($g -gt $mem.gapAll) { $mem.gapAll = $g }; if ($g -gt 0.25) { Say ('no frame for {0:n0} ms ({1})' -f ($g * 1000), (Info)) } }
        elseif ($mem.frame -le 0 -and $f -gt 0) { Say 'first frame' }
        $mem.frame = $f; $mem.at = $t }
      elseif (-not $mem.min -and $t - $mem.at -gt 30 -and (G graph) -eq 0) { throw "HANG: no new frame for $([int]($t - $mem.at)) s ($(Info))" }
      if ($t -gt $mem.nextSample) { $mem.nextSample = $t + $Sample; Sample 'run' } } }
}
function Wait([scriptblock]$cond, $limit = 30, $what = '') { $end = $clock.Elapsed.TotalSeconds + $limit
  while ($true) { Look; $ok = $false; if ($win -ne [IntPtr]::Zero) { try { $ok = [bool](& $cond) } catch { if ($p.HasExited) { throw 'the program has ended' } } }
    if ($ok) { return }; if ($clock.Elapsed.TotalSeconds -gt $end) { throw "timeout ($limit s) waiting for $what ($(Info))" }; Start-Sleep -Milliseconds 5 } }
function Nap($s) { $end = $clock.Elapsed.TotalSeconds + $s; while ($clock.Elapsed.TotalSeconds -lt $end) { Look; Start-Sleep -Milliseconds 5 } }
function Ticks($n) { if ((G graph) -ne 0) { Nap ($n / 60); return }; $to = (G frames) + $n; Wait { (G frames) -ge $to } 60 "$n frames" }
function Ready-Keys { if ([W]::GetForegroundWindow() -ne $win) { Front; $mem.at = $clock.Elapsed.TotalSeconds; if ([W]::GetForegroundWindow() -ne $win) { throw "cannot put the game in front (in front: $([W]::Class([W]::GetForegroundWindow())))" } } }
$down = @{}
function Down($k) { if (-not $down[$k]) { Ready-Keys; Hold $k $false; $down[$k] = 1 } }
function Up($k) { if ($k) { if ($down[$k]) { Hold $k $true; $down.Remove($k) } } else { foreach ($x in @($down.Keys)) { Hold $x $true }; $down.Clear() } }
function Tap($k, $hold) { Down $k; if ($hold) { Nap $hold } else { Ticks 4 }; Up $k; Ticks 3 }
function Press($k, [scriptblock]$until, $limit = 30, $every = 0.4, $what = '') { $end = $clock.Elapsed.TotalSeconds + $limit
  while (-not (& $until)) { if ($clock.Elapsed.TotalSeconds -gt $end) { throw "timeout pressing $k for $what ($(Info))" }; Tap $k; $t = $clock.Elapsed.TotalSeconds + $every; Wait { (& $until) -or $clock.Elapsed.TotalSeconds -gt $t } 60 $what } }
function Title-Ready { return (G scene) -eq 0 -and (G tsub) -eq 0 -and (G tfade) -eq 0 -and (G tcount) -gt 0 -and -not (G tstart) -and -not (G tbox) -and (G settled) }
function Title($limit = 60) { Wait { Title-Ready } $limit 'the title menu'; Say 'title ready'; Ticks 10 }
function Choose($slot) {                                # title -> Start Game -> the slot; does not wait for the load
  Title; Press 'up' { (G tcur) -eq 0 } 15 0.4 'the row Start Game'; Press 'return' { (G tsub) -eq 1 } 30 0.4 'the slot page'; Wait { (G tsub) -eq 1 -and (G tfade) -eq 10 } 20 'the slots'
  Press 'down' { (G tslot) -eq $slot } 30 0.4 "slot $slot"; Ticks 3; Press 'return' { (G tstart) -gt 0 -or (G scene) -ne 0 } 30 0.4 'the choice' }
function Load($slot) { Choose $slot; Wait { (G scene) -ne 0 } 30 'leaving the title'; Wait { (G settled) } 120 'the load'; Say "loaded: $(Info)" }
function Events($limit = 180) { $end = $clock.Elapsed.TotalSeconds + $limit
  while ((G event) -or (G shop) -or ((G scene) -eq 1 -and -not (G settled))) { if ($clock.Elapsed.TotalSeconds -gt $end) { throw "an event does not end ($(Info))" }; if ((G event) -eq 1) { Tap 'return' }; Nap 0.15 } }
function Walk($x, $z, $tol = 1.5, $leave = $false) {    # the default camera: left = +x, up = +z
  $where = "$(G scene)/$(G map)"; $end = $clock.Elapsed.TotalSeconds + 25; $lx = G px; $lz = G pz; $seen = $clock.Elapsed.TotalSeconds
  try { while ($true) {
      if ("$(G scene)/$(G map)" -ne $where -or (G warp) -or (G event)) { if ($leave -or (G event)) { return }; throw "left while walking ($(Info))" }
      $dx = $x - (G px); $dz = $z - (G pz); if ([math]::Sqrt($dx * $dx + $dz * $dz) -le $tol) { return }
      foreach ($k in @(@('left', ($dx -gt $tol * 0.6)), @('right', ($dx -lt -$tol * 0.6)), @('up', ($dz -gt $tol * 0.6)), @('down', ($dz -lt -$tol * 0.6)))) { if ($k[1]) { Down $k[0] } else { Up $k[0] } }
      Look; Start-Sleep -Milliseconds 10
      if ($clock.Elapsed.TotalSeconds - $seen -gt 1.5) { if ([math]::Sqrt([math]::Pow((G px) - $lx, 2) + [math]::Pow((G pz) - $lz, 2)) -lt 0.4) { throw "stuck on the way to $x,$z ($(Info))" }; $lx = G px; $lz = G pz; $seen = $clock.Elapsed.TotalSeconds }
      if ($clock.Elapsed.TotalSeconds -gt $end) { throw "walk to $x,$z timed out ($(Info))" } } }
  finally { Up } }
function Shop {                                         # in the town: Aira's door and back by EXIT
  Walk -27 -40 1; Walk -27 -15 1; Walk -31.5 -15 1.5; Press 'z' { (G scene) -eq 6 -or (G event) } 15 1.0 "Aira's door"; if (G event) { Events }
  if ((G scene) -eq 6) { Wait { (G settled) } 60 'the shop'; Ticks 40; Shot 'shop'; Press 'right' { (G shoptab) -eq 3 } 20 0.3 'the tab EXIT'; Ticks 5; Press 'return' { (G scene) -ne 6 -or (G fade) -ne 0 } 30 1.5 'EXIT'; Wait { (G scene) -eq 1 } 60 'back from the shop'; Wait { (G settled) } 60 'the town again'; Ticks 20; Say "through Aira's door and back: $(Info)" } else { throw "no shop ($(Info))" } }
function Town-South { if ((G px) -lt -20) { Walk -27 -15 2; Walk -27 -40 2 }; Walk 0 -40 2; Walk 0 -60 1.5 $true; Wait { (G scene) -eq 8 -and (G settled) } 90 'the world map'; Say "out by the town's south edge: $(Info)" }
function Item($i) { return Word (0x9e88740 + 4 * $i) }
function Pause-Open { Wait { (G settled) } 60 'quiet before the pause'; if ((G scene) -ne 9) { Press 'esc' { (G scene) -eq 9 } 20 0.8 'the pause menu' }; Wait { (G scene) -eq 9 -and (G pausec) -ge 12 -and (G settled) -and (G pcount) -gt 0 } 60 'the pause menu'; Ticks 25 }
function Pause-Row($want) { $items = 0..((G pcount) - 1) | ForEach-Object { Item $_ }; if ($items -notcontains $want) { throw "no row $want in $items" }; Press 'down' { (Item (G prow)) -eq $want } 20 0.15 "row $want"; Ticks 12 }
function Pause-Do($what) {
  Pause-Open; Pause-Row (@{ resume = 0; save = 4; title = 5; world = 8 }[$what])
  if ($what -eq 'save') { Press 'return' { (G saved) -gt 0 } 15 1.0 "'Game Saved'"; Shot 'saved'; Say 'saved'; Wait { (G saved) -eq 0 } 20 "the end of 'Game Saved'"; return }
  if ($what -eq 'resume') { Press 'return' { (G scene) -ne 9 } 15 1.0 'resume'; return }
  Press 'return' { (G pbox) -gt 0 } 15 0.6 'the yes / no box'; Wait { (G pbox) -eq 8 } 10 'the box'; Press 'up' { (G pboxno) -eq 0 } 10 0.3 'yes'; Ticks 5; Press 'return' { (G scene) -ne 9 -or (G pbox) -eq 0 } 15 1.5 'the answer'; Wait { (G scene) -ne 9 } 30 'leaving the menu'; Wait { (G settled) } 120 'after the menu' }
function Resume { Press 'esc' { (G scene) -ne 9 } 20 1.0 'closing the menu'; Wait { (G pausec) -eq 0 } 20 'the blur' }
function World($place, $row = 0) {
  Wait { (G scene) -eq 8 -and (G settled) -and (G wt) -gt 12 } 90 'the world map'
  foreach ($k in (('up,up,up,up,up,right,up,up,up,up,up,right,up,up,up,up,up,left,down,down,down,' * 2).TrimEnd(',') -split ',')) { if ((G wplace) -eq $place) { break }; Tap $k; Ticks 12 }
  if ((G wplace) -ne $place) { throw "place $place not reached on the world map ($(G wplace))" }
  Ticks 8; Press 'return' { (G wgo) -or (G wwin) -eq 1 -or (G scene) -ne 8 } 15 0.8 "place $place"
  if ((G wwin) -eq 1 -and -not (G wgo)) { Wait { (G wwint) -eq 8 } 10 'the list'; if ($row) { foreach ($i in 1..16) { if ((G wrow) -eq $row) { break }; Tap 'down'; Ticks 6 } }; Press 'return' { (G wgo) -or (G scene) -ne 8 } 15 0.8 "row $row" }
  Wait { (G scene) -ne 8 } 30 'leaving the world map'; Wait { (G settled) } 120 "the map's load"; Say "from the world map: $(Info)" }
function Close-Game { if (-not $p.HasExited) { [void][W]::PostMessageA($win, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) } }
function Quit { Up; Say 'close'; Close-Game; $end = $clock.Elapsed.TotalSeconds + 15; $asked = $false
  while (-not $p.HasExited -and $clock.Elapsed.TotalSeconds -lt $end) { Start-Sleep -Milliseconds 200; if ([W]::Windows([uint32]$p.Id) -match '#32770') { Start-Sleep -Milliseconds 300; Yes; [void]$p.WaitForExit(2000) } }
  if ($p.HasExited) { Say "closed, exit code $($p.ExitCode)" } else { Say 'DOES NOT CLOSE' } }
function Cover { Add-Type -AssemblyName System.Windows.Forms; $f = New-Object Windows.Forms.Form; $f.Text = 'chantelise-foss test: another window'; $f.StartPosition = 'Manual'; $f.SetBounds(100, 100, 700, 500); $f.BackColor = 'DarkSlateBlue'; $f.Show(); [Windows.Forms.Application]::DoEvents(); $mem.cover = $f; Front $f.Handle; Say "another window in front: $([W]::GetForegroundWindow() -eq $f.Handle)" }
function Uncover { if ($mem.cover) { $mem.cover.Close(); $mem.cover = $null }; Start-Sleep -Milliseconds 100; if ([W]::IsIconic($win)) { [void][W]::ShowWindow($win, 9) }; Front; Say "back in front: $([W]::GetForegroundWindow() -eq $win)" }
function Rows($place) { $w = { param($i) Word (0x52d4a4 + 4 * (34 * $place + $i)) }; $every = & $w 35; $n = 2; foreach ($i in 0..($every - 2)) { if ([W]::Mem($p.Handle, 0x9c3c368 + 17068 * (G slot) + 0x3a70 + (& $w (4 + 4 * $i)), 1)) { $n++ } }; return [math]::Min($n, $every) }
function Wander($sec, $rng) { $end = $clock.Elapsed.TotalSeconds + $sec
  while ($clock.Elapsed.TotalSeconds -lt $end -and (G scene) -eq 1 -and (G hp) -gt 0 -and -not (G loading)) {
    $act = ('run,run,run,run,run,run,swing,swing,swing,jump,dodge,cast,lock,turn' -split ',')[$rng.Next(14)]
    switch ($act) {
      'run' { $k = ('up,down,left,right,up' -split ',')[$rng.Next(5)]; Down $k; Nap (0.3 + $rng.NextDouble()); if ($rng.Next(10) -lt 3) { Tap 'x' }; Up $k }
      'swing' { foreach ($i in 1..(1 + $rng.Next(4))) { Tap 'z' } }
      'jump' { Tap 'x'; Tap 'z' }
      'dodge' { Down 'left'; Down 'z'; Down 'x'; Ticks 5; Up }
      'cast' { Down 'c'; Nap (0.3 + $rng.NextDouble()); Up 'c' }
      'lock' { Tap 'v' }
      'turn' { Down (('q', 'e')[$rng.Next(2)]); Nap 0.4; Up } }
    Events } }
function Title-Load { Pause-Do 'title'; Title; Load 0; Ticks 30; Events }
function To-World { Events; if ((G scene) -eq 8) { return }
  if ((G hp) -le 0) { Say 'she fell'; Press 'return' { (G scene) -eq 8 } 40 1.0 'after the fall' } elseif ((G map) -eq 0) { Town-South; return } elseif ((G stage) -ne 0) { Pause-Do 'world'; if ((G scene) -eq 1) { Title-Load; To-World; return } } else { Title-Load; To-World; return }
  Wait { (G scene) -eq 8 -and (G settled) } 90 'the world map' }
function Pages { Pause-Open; foreach ($want in 1, 6, 7, 3) { $items = 0..((G pcount) - 1) | ForEach-Object { Item $_ }; if ($items -notcontains $want -or (G scene) -ne 9) { continue }
    Press 'down' { (Item (G prow)) -eq $want } 20 0.15 'a row'; Ticks 10; Press 'return' { (G ppage) -gt 0 } 10 0.8 'the page'; Ticks 20; foreach ($k in 'down', 'down', 'right', 'down', 'left', 'up') { Tap $k; Ticks 5 }; Press 'x' { (G ppage) -eq 0 } 10 0.8 'closing the page'; Ticks 10 }; Resume }
function Tour($minutes) {                               # every stage the save lists (Practice Mode), the town and the shop, the pause pages, the title and a load again
  $rng = New-Object Random 1; $begin = $clock.Elapsed.TotalSeconds; To-World
  $places = 0..((Word 0x52d3d0) - 1) | ForEach-Object { Word (0x9e887ac + 4 * $_) }
  $todo = @(); foreach ($pl in $places) { if ($pl -ge 1 -and $pl -le 6) { $n = Rows $pl; foreach ($r in 1..($n - 1)) { if ($n -gt 1) { $todo += , @($pl, $r) } } } }
  Say "tour: places $places, $($todo.Count) stages"; $i = 0; $maps = @{}
  while ($clock.Elapsed.TotalSeconds - $begin -lt $minutes * 60) {
    $st = $todo[$i % $todo.Count]; $i++; To-World; World $st[0] $st[1]; Events; Ticks 30; $maps["$(G map)"] = 1
    Say "tour $i`: place $($st[0]) row $($st[1]) -> $(Info)"; Sample "stage$i"
    Wander (10 + 25 * $rng.NextDouble()) $rng; Events
    if ($i % 4 -eq 0) { Shot ('tour-{0:d3}' -f $i) }
    if ($i % 5 -eq 0 -and (G scene) -eq 1 -and (G hp) -gt 0) { Pages }
    if ($i % 7 -eq 0) { To-World; World 0; Ticks 30; Events; Shop }
    if ($i % 11 -eq 0 -and (G scene) -ne 0) { To-World; World 0; Ticks 30; Events; Title-Load } }
  Say "tour: $i stages, maps $($maps.Keys -join ',') ($($maps.Count)) in $([int](($clock.Elapsed.TotalSeconds - $begin) / 60)) min" }
function Step($line) {
  $a = @($line -split '\s+'); $op = $a[0]; $r = @(); if ($a.Count -gt 1) { $r = @($a[1..($a.Count - 1)]) }
  Say "step: $line"
  switch ($op) {
    'title' { if ($r) { Title ([double]$r[0]) } else { Title } }
    'load' { Load ([int]$r[0]) }
    'choose' { Choose ([int]$r[0]) }
    'events' { Events }
    'wait' { $c = $r[0]; $limit = 30; if ($r.Count -gt 1) { $limit = [double]$r[1] }; Wait { foreach ($q in $c -split '&') { if ($q -notmatch '^(\w+)(!=|>=|<=|=|>|<)(-?[\d.]+)$') { throw "bad condition $q" }; $x = G $matches[1]; $y = [double]$matches[3]
          $ok = switch ($matches[2]) { '=' { $x -eq $y } '!=' { $x -ne $y } '>' { $x -gt $y } '<' { $x -lt $y } '>=' { $x -ge $y } '<=' { $x -le $y } }; if (-not $ok) { return $false } }; return $true } $limit $c }
    'tap' { if ($r.Count -gt 1) { Tap $r[0] ([double]$r[1]) } else { Tap $r[0] } }
    'hold' { Down $r[0]; Nap ([double]$r[1]); Up $r[0] }
    'sleep' { Nap ([double]$r[0]) }
    'ticks' { Ticks ([int]$r[0]) }
    'walk' { $tol = 1.5; if ($r.Count -gt 2) { $tol = [double]$r[2] }; Walk ([double]$r[0]) ([double]$r[1]) $tol ($r -contains 'leave') }
    'shop' { Shop }
    'south' { Town-South }
    'pause' { Pause-Do $r[0] }
    'pause-open' { Pause-Open }
    'resume' { Resume }
    'world' { $row = 0; if ($r.Count -gt 1) { $row = [int]$r[1] }; World ([int]$r[0]) $row }
    'tour' { Tour ([double]$r[0]) }
    'shot' { Shot $r[0] }
    'blacks' { $n = [int]$r[0]; $black = 0; foreach ($i in 1..$n) { $b = Grab $win; if ([W]::Extent($b)[0] -lt 0) { $black++ }; $b.Dispose(); Nap 0.09 }; Say "window captures: $black of $n all black" }
    'info' { Say "info $($r -join ' '): $(Info)" }
    'stat' { $mem.gap = [math]::Max($mem.gap, 0); Sample ($r -join '_'); Say (Get-Content "$Out\stats.tsv" -Tail 1) }
    'mixer' { Say "mixer: $([Mixer]::State([uint32]$p.Id))" }
    'mode' { Say "display $($r -join ' '): $([W]::Mode())" }
    'min' { [void][W]::ShowWindow($win, 6); $mem.min = $true; Say "minimised ($(Info))" }
    'back' { [void][W]::ShowWindow($win, 9); Front; $mem.min = $false; $mem.at = $clock.Elapsed.TotalSeconds; Say "restored, in front: $([W]::GetForegroundWindow() -eq $win)" }
    'cover' { Cover }
    'uncover' { Uncover }
    'front' { Front }
    'frames' { $f = G frames; Nap ([double]$r[0]); Say ('frames in {0} s: {1} ({2:n1} a second) {3}' -f $r[0], ((G frames) - $f), (((G frames) - $f) / [double]$r[0]), (Info)) }
    'menu' { $m = [W]::GetMenu($win); if ($m -eq [IntPtr]::Zero) { Say 'no menu' } else { Say "menu: $([W]::Menu($m, ''))" } }
    'command' { [void][W]::PostMessageA($win, 0x111, [IntPtr][int]$r[0], [IntPtr]::Zero); Nap 1 }
    'rect' { $rc = New-Object W+RECT; $cr = New-Object W+RECT; [void][W]::GetWindowRect($win, [ref]$rc); [void][W]::GetClientRect($win, [ref]$cr); Say ('window at {0},{1} size {2}x{3}, client {4}x{5}' -f $rc.l, $rc.t, ($rc.r - $rc.l), ($rc.b - $rc.t), $cr.r, $cr.b) }
    'move' { [void][W]::SetWindowPos($win, [IntPtr]::Zero, [int]$r[0], [int]$r[1], 0, 0, 0x15); Nap 0.3 }
    'size' { [void][W]::SetWindowPos($win, [IntPtr]::Zero, 0, 0, [int]$r[0], [int]$r[1], 0x16); Nap 0.5 }
    'maximize' { [void][W]::ShowWindow($win, 3); Nap 1 }
    'restore' { [void][W]::ShowWindow($win, 9); Nap 0.5 }
    'twin' { $script:mem.twin = Start-Process -PassThru -WorkingDirectory $GameDir -FilePath "$GameDir\$Exe" -ArgumentList $(if ($Exe -like '*standalone*') { "--run $Out\twin" } else { ' ' }); $null = $mem.twin.Handle; Say "a second one started (pid $($mem.twin.Id))"; Nap 6
             $mem.twin.Refresh(); if ($mem.twin.HasExited) { Say "the second ended by itself, exit code $($mem.twin.ExitCode)" } else { $ws = [W]::Windows([uint32]$mem.twin.Id); Say "the second's windows: $ws"; foreach ($x in $ws -split ';') { if ($x -match '^(\d+)\|#32770\|') { Say "  box says: $([W]::Children([IntPtr][int64]$matches[1]))" } }; Say "the second: frames $([int][W]::Mem($mem.twin.Handle, $MemI.frames, 4)), memory $([int]($mem.twin.WorkingSet64 / 1MB)) MB, mixer $([Mixer]::State([uint32]$mem.twin.Id))" } }
    'twin-quit' { if ($mem.twin -and -not $mem.twin.HasExited) { foreach ($x in [W]::Windows([uint32]$mem.twin.Id) -split ';') { if ($x -match '^(\d+)\|[^|]*\|Chantelise') { [void][W]::PostMessageA([IntPtr][int64]$matches[1], 0x10, [IntPtr]::Zero, [IntPtr]::Zero) } }; Start-Sleep 1
                  foreach ($x in [W]::Windows([uint32]$mem.twin.Id) -split ';') { if ($x -match '^(\d+)\|#32770\|') { [void][W]::PostMessageA([IntPtr][int64]$matches[1], 0x111, [IntPtr]6, [IntPtr]::Zero) } }
                  if ($mem.twin.WaitForExit(8000)) { Say "the second closed, exit code $($mem.twin.ExitCode)" } else { Say 'the second does not close: ended'; $mem.twin.Kill() } } }
    'close' { Say 'close'; Close-Game; Nap 1 }
    'answer' { Yes; Nap 1 }
    'key' { Ready-Keys; Hold $r[0] $false; Start-Sleep -Milliseconds 120; Hold $r[0] $true }      # no waiting for pictures: a box may stop them
    'box' { Box-Look }
    'boxkey' { Box-Key $r[0]; if ($p.HasExited) { $script:done = $true } }
    'over' { Over }
    'children' { Say "windows inside the game's: $([W]::Inside($win))" }
    'cursor' { Say "pointer: $([W]::Cursor())" }
    'pointer' { $was = [W]::CursorAt(); [void][W]::SetCursorPos([int]$r[0], [int]$r[1]); Nap 0.4; Say "pointer moved onto $($r[0]),$($r[1]) ($([W]::Class([W]::At([int]$r[0], [int]$r[1])))): $([W]::Cursor())"; [void][W]::SetCursorPos($was.x, $was.y) }
    'style' { Say ('window style {0:x8}, menu: {1}' -f [W]::GetWindowLongA($win, -16), ([W]::GetMenu($win) -ne [IntPtr]::Zero)) }
    'monitors' { Add-Type -AssemblyName System.Windows.Forms; Say ('monitors: ' + (([Windows.Forms.Screen]::AllScreens | ForEach-Object { "$($_.Bounds.X),$($_.Bounds.Y) $($_.Bounds.Width)x$($_.Bounds.Height)$(if ($_.Primary) { ' primary' })" }) -join '; ')) }
    'bars' { $b = Grab-Seen; $e = [W]::Extent($b); Say "picture inside the window of $($b.Width)x$($b.Height): columns $($e[0])..$($e[1]), rows $($e[2])..$($e[3])"; $b.Dispose() }
    'crop' { $b = Grab-Seen; $c = $b.Clone((New-Object Drawing.Rectangle ([int]$r[1]), ([int]$r[2]), ([int]$r[3]), ([int]$r[4])), $b.PixelFormat); $c.Save("$Out\$($r[0]).crop.png"); $c.Dispose(); $b.Dispose() }
    'no' { foreach ($x in [W]::Windows([uint32]$p.Id) -split ';') { if ($x -match '^(\d+)\|#32770\|') { [void][W]::PostMessageA([IntPtr][int64]$matches[1], 0x111, [IntPtr]7, [IntPtr]::Zero); Say "answered no: $x" } }; Nap 1 }
    'movie' { $at = $clock.Elapsed.TotalSeconds; Wait { (G graph) -ne 0 } 100 'the movie'; Say ('the movie starts after {0:n1} s; frames={1} tidle={2}; mixer: {3}' -f ($clock.Elapsed.TotalSeconds - $at), (G frames), (G tidle), [Mixer]::State([uint32]$p.Id)) }
    'movie-end' { $at = $clock.Elapsed.TotalSeconds; Wait { (G graph) -eq 0 } ([double]$r[0]) 'the end of the movie'; Say ('the movie is over {0:n1} s later; {1}' -f ($clock.Elapsed.TotalSeconds - $at), (Info)) }
    'playing' { Say "movie playing: $((G graph) -ne 0) (frames $(G frames))" }
    'quit' { Quit }
    default { throw "unknown step $op" }
  }
}
function Small {                                        # the pictures as small JPEGs: what goes over the network stays small
  foreach ($f in Get-ChildItem $Out -Recurse -Filter *.png | Where-Object { $_.Name -notlike '*.crop.png' }) { try { $i = [Drawing.Image]::FromFile($f.FullName); $w = [math]::Min(640, $i.Width); $h = [int]($i.Height * $w / $i.Width); $b = New-Object Drawing.Bitmap $i, $w, $h; $b.Save(($f.FullName -replace '\.png$', '.jpg'), [Drawing.Imaging.ImageFormat]::Jpeg); $b.Dispose(); $i.Dispose(); Remove-Item $f.FullName } catch { } } }

New-Item -ItemType Directory -Force $Out | Out-Null; Remove-Item "$Out\*" -Recurse -Force
$clock = [Diagnostics.Stopwatch]::StartNew(); $ours = 0; if (Test-Path $own) { $ours = [uint32](Get-Content $own) }
$rec = (Get-Process obs64, obs32, obs, bandicam, XSplit.Core, Streamlabs* -ErrorAction SilentlyContinue).ProcessName
if ($rec) { Say "REFUSED: a recorder runs ($($rec -join ','))"; exit 0 }
if (-not (Alone)) { Say "REFUSED: somebody is at the machine (last input $([int][W]::Idle()) s ago, in front: $([W]::Class([W]::GetForegroundWindow())))"; exit 0 }
if (Get-Process chantelise, chantelise.unpacked, chantelise-standalone -ErrorAction SilentlyContinue) { Say "REFUSED: a Chantelise runs already"; exit 0 }
$mode0 = [W]::Mode(); Say "display $mode0, last input $([int][W]::Idle()) s ago"
$clock.Restart()
$env:__COMPAT_LAYER = $Compat                      # Windows' compatibility settings for the game's process alone: nothing is written to the system
if ($Compat) { Say "compatibility layer: $Compat" }
$arg = if ($NoRun) { if ($ExeArgs) { $ExeArgs } else { ' ' } } elseif ($ExeArgs) { "$ExeArgs --run `"$Out`"" } elseif ($Exe -like '*standalone*') { "--run `"$Out`"" } else { ' ' }      # -NoRun: the log where a player's lands
$p = Start-Process -PassThru -WorkingDirectory $GameDir -FilePath "$GameDir\$Exe" -ArgumentList $arg
$null = $p.Handle; $win = [IntPtr]::Zero; $muted = 0; $t0 = 0.0; $said = ''; $nextLook = 0
if ($Steps) {
  Set-Content "$Out\stats.tsv" "at_s	tag	ws_mb	private_mb	handles	gdi	user	threads	cpu_s	frames	fps	longest_ms	scene	map"
  $done = $false
  try { foreach ($line in (Get-Content $Steps -Raw) -split '[;\r\n]+') { if ($line.Trim() -and -not $done) { Step $line.Trim() } } }
  catch { Say "STEP FAILED: $($_.Exception.Message)"
    if (-not $p.HasExited -and $win -ne [IntPtr]::Zero) { if (Alone) { try { Shot 'fail' } catch { } } }
    if (-not $p.HasExited) { foreach ($x in [W]::Windows([uint32]$p.Id) -split ';') { if ($x -match '^(\d+)\|#32770\|') { Say "  box says: $([W]::Children([IntPtr][int64]$matches[1]))" } } } }
  try { Up } catch { }
  if ($mem.cover) { $mem.cover.Close() }
  if ($mem.twin -and -not $mem.twin.HasExited) { $mem.twin.Kill(); Say 'the second one ended' }
  if (-not $p.HasExited) { $p.Refresh(); Say ("memory {0} MB (private {1}), {2} handles, {3:n1} s of the processor; longest without a frame {4:n0} ms" -f [int]($p.WorkingSet64 / 1MB), [int]($p.PrivateMemorySize64 / 1MB), $p.HandleCount, $p.TotalProcessorTime.TotalSeconds, ($mem.gapAll * 1000)); Quit; if (-not $p.HasExited) { Say 'ended'; $p.Kill() } }
  else { Say "had ended by itself, exit code $($p.ExitCode)" }
} else {
$todo = New-Object Collections.Queue; foreach ($k in ($Keys -split ';')) { if ($k.Trim()) { $todo.Enqueue($k.Trim() -split '\s+') } }
$down = @{}
while (-not $p.HasExited -and $clock.Elapsed.TotalSeconds -lt $Seconds) {
  if (-not (Alone)) { Say "somebody came to the machine: closing"; break }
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
}
$mode1 = [W]::Mode(); if ($mode1 -ne $mode0) { Start-Sleep 2; $mode1 = [W]::Mode() }
if ($mode1 -ne $mode0) { [void][W]::ChangeDisplaySettingsA([IntPtr]::Zero, 0); Start-Sleep 2; Say "display was left at $mode1; put back: $([W]::Mode()) (before: $mode0)" } else { Say "display after: $mode1" }
Small
if ($NoRun) {                                           # where did the program put its log?
  foreach ($d in "$GameDir\chantelise-foss", "$env:LOCALAPPDATA\chantelise-foss") { if (Test-Path "$d\chantelise-standalone.log") {
      if ((Get-Item "$d\chantelise-standalone.log").LastWriteTime -gt (Get-Date).AddSeconds(-$clock.Elapsed.TotalSeconds - 5)) { Say "the log is in $d"; Copy-Item "$d\chantelise-standalone.log" "$Out\chantelise-standalone.log" } } } }
foreach ($f in 'save.dat', 'chante.ini') { if (Test-Path "$GameDir\$f") { Copy-Item "$GameDir\$f" "$Out\$($f -replace '\.', '.after.')" } }
Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error', 'Windows Error Reporting'; StartTime = (Get-Date).AddSeconds(-$clock.Elapsed.TotalSeconds - 5) } -ErrorAction SilentlyContinue | Where-Object { $_.Message -match 'chantelise' } | ForEach-Object { Say ('event log: ' + ($_.Message -split "`n")[0]) }
