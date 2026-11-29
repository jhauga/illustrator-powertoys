using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace Desk {

public class Win {
    public long Hwnd; public string Cls; public string Title; public int L, T, R, B; public int Pid; public bool Visible;
    public override string ToString() {
        return string.Format("0x{0:x} {1} \"{2}\" [{3},{4},{5},{6}] {7}x{8}", Hwnd, Cls, Title, L, T, R, B, R - L, B - T);
    }
}

public class MenuItem {
    public int Index; public string Text; public int L, T, R, B; public bool Checked, Disabled, Popup;
    public override string ToString() {
        return string.Format("{0,2} {1}{2}{3} \"{4}\" [{5},{6},{7},{8}]", Index, Checked ? "[x]" : "   ", Disabled ? "(off)" : "", Popup ? " >" : "", Text, L, T, R, B);
    }
}

public static class D {
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
    [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)] struct MOUSEINPUT { public int dx, dy; public uint mouseData, dwFlags, time; public IntPtr extra; }
    [StructLayout(LayoutKind.Sequential)] struct KEYBDINPUT { public ushort vk, scan; public uint flags, time; public IntPtr extra; }
    [StructLayout(LayoutKind.Explicit)] struct UNION { [FieldOffset(0)] public MOUSEINPUT mi; [FieldOffset(0)] public KEYBDINPUT ki; }
    [StructLayout(LayoutKind.Sequential)] struct INPUT { public uint type; public UNION u; }
    delegate bool EnumProc(IntPtr h, IntPtr l);

    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] static extern uint SendInput(uint n, INPUT[] inputs, int size);
    [DllImport("user32.dll")] static extern bool GetCursorPos(out POINT p);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] static extern bool BringWindowToTop(IntPtr h);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] static extern bool IsIconic(IntPtr h);
    [DllImport("user32.dll")] static extern bool AttachThreadInput(uint a, uint b, bool attach);
    [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr parent, EnumProc cb, IntPtr l);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(POINT p);
    [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr h, uint flags);
    [DllImport("user32.dll")] static extern IntPtr SendMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern int GetMenuItemCount(IntPtr m);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetMenuString(IntPtr m, uint id, StringBuilder s, int n, uint flags);
    [DllImport("user32.dll")] static extern bool GetMenuItemRect(IntPtr h, IntPtr m, uint item, out RECT r);
    [DllImport("user32.dll")] static extern uint GetMenuState(IntPtr m, uint id, uint flags);
    [DllImport("user32.dll")] static extern IntPtr GetSubMenu(IntPtr m, int pos);
    [DllImport("user32.dll")] static extern uint MapVirtualKey(uint code, uint mapType);

    const uint MOVE = 0x0001, LDOWN = 0x0002, LUP = 0x0004, RDOWN = 0x0008, RUP = 0x0010, WHEEL = 0x0800, ABS = 0x8000;
    const uint KEYUP = 0x0002, UNICODE = 0x0004, EXTENDED = 0x0001;

    public static void Init() { SetProcessDPIAware(); }

    static int W { get { return System.Windows.Forms.Screen.PrimaryScreen.Bounds.Width; } }
    static int H { get { return System.Windows.Forms.Screen.PrimaryScreen.Bounds.Height; } }

    static void Send(params INPUT[] inputs) {
        uint n = SendInput((uint)inputs.Length, inputs, Marshal.SizeOf(typeof(INPUT)));
        if (n != inputs.Length) throw new Exception("SendInput sent " + n + " of " + inputs.Length + " (error " + Marshal.GetLastWin32Error() + ")");
    }
    static INPUT Mouse(uint flags, int x, int y, uint data) {
        INPUT i = new INPUT(); i.type = 0;
        i.u.mi.dx = (int)Math.Round(x * 65535.0 / (W - 1)); i.u.mi.dy = (int)Math.Round(y * 65535.0 / (H - 1));
        i.u.mi.dwFlags = flags | ABS | MOVE; i.u.mi.mouseData = data;
        return i;
    }
    static INPUT Key(ushort vk, bool up) {
        INPUT i = new INPUT(); i.type = 1; i.u.ki.vk = vk;
        // The scan code too, as a keyboard sends: browsers read KeyboardEvent.code from it.
        i.u.ki.scan = (ushort)MapVirtualKey(vk, 0 /* MAPVK_VK_TO_VSC */);
        i.u.ki.flags = up ? KEYUP : 0;
        if (vk == 0x2E || vk == 0x2D || (vk >= 0x21 && vk <= 0x28) || vk == 0x5B || vk == 0x5C) i.u.ki.flags |= EXTENDED;
        return i;
    }

    public static void Move(int x, int y) { Send(Mouse(0, x, y, 0)); }
    public static void Glide(int x, int y, int steps, int ms) {
        POINT p; GetCursorPos(out p);
        for (int s = 1; s <= steps; s++) {
            Send(Mouse(0, p.X + (x - p.X) * s / steps, p.Y + (y - p.Y) * s / steps, 0));
            Thread.Sleep(ms);
        }
    }
    public static void Click(int x, int y) { Glide(x, y, 8, 10); Thread.Sleep(60); Send(Mouse(LDOWN, x, y, 0)); Thread.Sleep(60); Send(Mouse(LUP, x, y, 0)); }
    public static void RightClick(int x, int y) { Glide(x, y, 8, 10); Thread.Sleep(60); Send(Mouse(RDOWN, x, y, 0)); Thread.Sleep(60); Send(Mouse(RUP, x, y, 0)); }
    public static void DoubleClick(int x, int y) { Glide(x, y, 8, 10); Thread.Sleep(60); Send(Mouse(LDOWN, x, y, 0)); Send(Mouse(LUP, x, y, 0)); Thread.Sleep(80); Send(Mouse(LDOWN, x, y, 0)); Send(Mouse(LUP, x, y, 0)); }
    public static void Drag(int x1, int y1, int x2, int y2, int steps, int ms) {
        Glide(x1, y1, 8, 10); Thread.Sleep(100);
        Send(Mouse(LDOWN, x1, y1, 0)); Thread.Sleep(200);
        // A few small moves first, so the drag threshold is passed.
        for (int s = 1; s <= 4; s++) { Send(Mouse(0, x1 + s * 2 * Math.Sign(x2 - x1), y1 + s * 2 * Math.Sign(y2 - y1), 0)); Thread.Sleep(30); }
        Glide(x2, y2, steps, ms); Thread.Sleep(250);
        Send(Mouse(LUP, x2, y2, 0));
    }
    public static void Down(int x, int y) { Send(Mouse(LDOWN, x, y, 0)); }
    public static void Up(int x, int y) { Send(Mouse(LUP, x, y, 0)); }
    // notches > 0 turns the wheel away from the person (scrolls up).
    public static void Wheel(int x, int y, int notches, int ms) {
        Glide(x, y, 8, 10); Thread.Sleep(150);
        int n = Math.Abs(notches);
        for (int k = 0; k < n; k++) { Send(Mouse(WHEEL, x, y, (uint)(notches > 0 ? 120 : -120))); Thread.Sleep(ms); }
    }

    static ushort Vk(string name) {
        switch (name.ToLowerInvariant()) {
            case "ctrl": return 0x11; case "alt": return 0x12; case "shift": return 0x10; case "win": return 0x5B;
            case "enter": return 0x0D; case "esc": return 0x1B; case "tab": return 0x09; case "space": return 0x20;
            case "backspace": return 0x08; case "delete": return 0x2E; case "home": return 0x24; case "end": return 0x23;
            case "up": return 0x26; case "down": return 0x28; case "left": return 0x25; case "right": return 0x27;
            case "pageup": return 0x21; case "pagedown": return 0x22; case "f24": return 0x87;
        }
        if (name.Length > 1 && (name[0] == 'f' || name[0] == 'F')) { int f; if (int.TryParse(name.Substring(1), out f)) return (ushort)(0x6F + f); }
        if (name.Length == 1) {
            char c = char.ToUpperInvariant(name[0]);
            if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) return c;
            switch (c) { case ',': return 0xBC; case '.': return 0xBE; case '-': return 0xBD; case '=': return 0xBB; case '[': return 0xDB; case ']': return 0xDD; case '/': return 0xBF; case ';': return 0xBA; case '\'': return 0xDE; }
        }
        throw new Exception("unknown key " + name);
    }
    // "ctrl+alt+shift+9": presses in order, releases in reverse.
    public static void Keys(string combo, int holdMs) {
        string[] parts = combo.Split('+');
        List<ushort> vks = new List<ushort>();
        foreach (string p in parts) vks.Add(Vk(p.Trim()));
        foreach (ushort v in vks) { Send(Key(v, false)); Thread.Sleep(30); }
        Thread.Sleep(holdMs);
        for (int k = vks.Count - 1; k >= 0; k--) { Send(Key(vks[k], true)); Thread.Sleep(30); }
    }
    public static void Type(string text, int ms) {
        foreach (char c in text) {
            INPUT d = new INPUT(); d.type = 1; d.u.ki.scan = c; d.u.ki.flags = UNICODE;
            INPUT u = d; u.u.ki.flags = UNICODE | KEYUP;
            Send(d, u); Thread.Sleep(ms);
        }
    }

    public static int ForegroundPid() { uint pid; GetWindowThreadProcessId(GetForegroundWindow(), out pid); return (int)pid; }
    public static bool Activate(long hwnd) {
        IntPtr h = new IntPtr(hwnd);
        if (IsIconic(h)) ShowWindow(h, 9);
        IntPtr fg = GetForegroundWindow();
        uint fgPid; uint fgThread = GetWindowThreadProcessId(fg, out fgPid);
        uint me = GetCurrentThreadId();
        Send(Key(0x87, false), Key(0x87, true)); // F24: counts as input, does nothing
        bool attached = fgThread != me && AttachThreadInput(me, fgThread, true);
        BringWindowToTop(h);
        bool ok = SetForegroundWindow(h);
        if (attached) AttachThreadInput(me, fgThread, false);
        Thread.Sleep(150);
        return ok && GetForegroundWindow() == h;
    }

    static Win Describe(IntPtr h) {
        StringBuilder c = new StringBuilder(256), t = new StringBuilder(512);
        GetClassName(h, c, 256); GetWindowText(h, t, 512);
        RECT r; GetWindowRect(h, out r); uint pid; GetWindowThreadProcessId(h, out pid);
        Win w = new Win(); w.Hwnd = h.ToInt64(); w.Cls = c.ToString(); w.Title = t.ToString();
        w.L = r.L; w.T = r.T; w.R = r.R; w.B = r.B; w.Pid = (int)pid; w.Visible = IsWindowVisible(h);
        return w;
    }
    public static List<Win> Windows(int pid) {
        List<Win> list = new List<Win>();
        EnumWindows(delegate (IntPtr h, IntPtr l) {
            if (!IsWindowVisible(h)) return true;
            Win w = Describe(h);
            if (pid == 0 || w.Pid == pid) list.Add(w);
            return true;
        }, IntPtr.Zero);
        return list;
    }
    public static List<Win> Children(long hwnd) {
        List<Win> list = new List<Win>();
        EnumChildWindows(new IntPtr(hwnd), delegate (IntPtr h, IntPtr l) { if (IsWindowVisible(h)) list.Add(Describe(h)); return true; }, IntPtr.Zero);
        return list;
    }
    public static List<Win> At(int x, int y) {
        POINT p; p.X = x; p.Y = y;
        List<Win> chain = new List<Win>();
        IntPtr h = WindowFromPoint(p);
        while (h != IntPtr.Zero && chain.Count < 12) { chain.Add(Describe(h)); h = GetAncestor(h, 1); }
        return chain;
    }

    // The items of every open popup menu (class #32768), outermost first.
    public static List<List<MenuItem>> Menus() {
        List<List<MenuItem>> all = new List<List<MenuItem>>();
        EnumWindows(delegate (IntPtr h, IntPtr l) {
            if (!IsWindowVisible(h)) return true;
            StringBuilder c = new StringBuilder(64); GetClassName(h, c, 64);
            if (c.ToString() != "#32768") return true;
            IntPtr m = SendMessage(h, 0x01E1, IntPtr.Zero, IntPtr.Zero); // MN_GETHMENU
            List<MenuItem> items = new List<MenuItem>();
            int n = m == IntPtr.Zero ? 0 : GetMenuItemCount(m);
            for (int k = 0; k < n; k++) {
                StringBuilder s = new StringBuilder(512); GetMenuString(m, (uint)k, s, 512, 0x400);
                uint st = GetMenuState(m, (uint)k, 0x400);
                RECT r; GetMenuItemRect(IntPtr.Zero, m, (uint)k, out r);
                MenuItem it = new MenuItem(); it.Index = k; it.Text = s.ToString(); it.L = r.L; it.T = r.T; it.R = r.R; it.B = r.B;
                it.Checked = (st & 0x8) != 0; it.Disabled = (st & 0x3) != 0; it.Popup = GetSubMenu(m, k) != IntPtr.Zero;
                items.Add(it);
            }
            all.Insert(0, items); // EnumWindows is top first, so the newest popup comes first
            return true;
        }, IntPtr.Zero);
        return all;
    }

    public static void Shot(string path, int x, int y, int w, int h, double scale, int grid) {
        using (Bitmap b = new Bitmap(w, h, PixelFormat.Format24bppRgb)) {
            using (Graphics g = Graphics.FromImage(b)) g.CopyFromScreen(x, y, 0, 0, new Size(w, h));
            int ow = (int)(w * scale), oh = (int)(h * scale);
            using (Bitmap o = new Bitmap(ow, oh, PixelFormat.Format24bppRgb)) {
                using (Graphics g = Graphics.FromImage(o)) {
                    g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                    g.DrawImage(b, 0, 0, ow, oh);
                    if (grid > 0) {
                        using (Pen pen = new Pen(Color.FromArgb(110, 255, 0, 255), 1))
                        using (Font f = new Font("Consolas", 9))
                        using (Brush br = new SolidBrush(Color.Magenta)) {
                            int gx0 = ((x + grid - 1) / grid) * grid;
                            for (int gx = gx0; gx < x + w; gx += grid) { float px = (float)((gx - x) * scale); g.DrawLine(pen, px, 0, px, oh); g.DrawString(gx.ToString(), f, br, px + 1, 1); }
                            int gy0 = ((y + grid - 1) / grid) * grid;
                            for (int gy = gy0; gy < y + h; gy += grid) { float py = (float)((gy - y) * scale); g.DrawLine(pen, 0, py, ow, py); g.DrawString(gy.ToString(), f, br, 1, py + 1); }
                        }
                    }
                }
                o.Save(path, ImageFormat.Png);
            }
        }
    }
}
}
