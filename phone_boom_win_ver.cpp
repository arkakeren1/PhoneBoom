// Phone Boom: Win32 + GDI+
// Build (MinGW): g++ phone_boom.cpp -o PhoneBoom.exe -O2 -static -mwindows -lgdiplus -lgdi32
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <cwchar>
using namespace Gdiplus;

enum Kind { LID, BATTERY, CAMERA, CHIP, GEAR, SPARK };
struct Part { Kind k; float x, y, vx, vy, a, va, w, h, squash; };

std::vector<Part> parts;
struct Model {
    const wchar_t* name; Color body;
    float ix, iy, iw, ih;          // camera island
    int n; float lx[4], ly[4], r;  // lenses
    float fx, fy;                  // flash
    float sx, sy;                  // processor spot, beside the camera
};
const Model models[5] = {
    {L"BLAZE", Color(255,34,14,14), -80,-202,160,64, 2, {-40,40}, {-170,-170}, 23, 0,-170, 100,-170},
    {L"VOLT",  Color(255,24,26,12),   -8,-218,108,148, 3, {72,46,20}, {-192,-144,-96}, 20, 72,-102, -32,-144},
    {L"FROST", Color(255,10,30,48),  -64,-224,128,128, 4, {0,-36,36,0}, {-196,-160,-160,-124}, 18, 84,-206, 90,-160},
    {L"VIPER", Color(255,10,34,20),   48,-215,56,190, 3, {76,76,76}, {-185,-120,-55}, 21, 18,-198, 24,-120},
    {L"INFERNO", Color(255,38,18,8), -104,-222,110,110, 3, {-74,-24,-49}, {-192,-192,-142}, 20, 74,-200, 24,-167}
};
enum Screen { MENU, SELECT, TEST };
Screen screen = MENU;
int sel = 0;
float reveal = 0;
float temp = 35, t = 0, flashFx = 0;
bool boom = false, drag = false, paused = false, cooling = false;
int W = 640, H = 800;

float rnd(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }
int areaH() { return H - 170; }                 // control panel is below
RectF slider() { return RectF(40, H - 105.f, W - 180.f, 8); }
RectF button() { return RectF(40, H - 65.f, W - 80.f, 46); }
RectF pauseBtn() { return RectF(W - 76.f, 18, 52, 52); }

void rounded(GraphicsPath& p, RectF r, float c) {
    float d = c * 2;
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
}
void box(Graphics& g, RectF r, float c, Color fill) {
    GraphicsPath p; rounded(p, r, c);
    SolidBrush b(fill); Pen pen(Color(255, 110, 115, 130), 2);
    g.FillPath(&b, &p); g.DrawPath(&pen, &p);
}
void text(Graphics& g, const wchar_t* s, float x, float y, float size, Color c) {
    Font f(L"Arial", size, FontStyleBold, UnitPixel);
    StringFormat sf; sf.SetAlignment(StringAlignmentCenter); sf.SetLineAlignment(StringAlignmentCenter);
    SolidBrush b(c); g.DrawString(s, -1, &f, PointF(x, y), &sf, &b);
}
void circle(Graphics& g, float x, float y, float r, Color c) {
    SolidBrush b(c); g.FillEllipse(&b, x - r, y - r, r * 2, r * 2);
}
void camera(Graphics& g, float x, float y) {
    const Model& m = models[sel];
    float dx = x - (m.ix + m.iw / 2), dy = y - (m.iy + m.ih / 2);
    box(g, RectF(m.ix + dx, m.iy + dy, m.iw, m.ih), 26, Color(255, 45, 48, 58));
    for (int i = 0; i < m.n; i++) {
        float px = m.lx[i] + dx, py = m.ly[i] + dy;
        circle(g, px, py, m.r, Color(255, 120, 125, 140));
        circle(g, px, py, m.r - 5, Color(255, 8, 10, 25));
        circle(g, px - 4, py - 4, 4, Color(200, 120, 180, 255));
    }
    circle(g, m.fx + dx, m.fy + dy, 9, Color(255, 255, 230, 150));
}
void lid(Graphics& g) {
    const Model& m = models[sel];
    box(g, RectF(-120, -240, 240, 480), 34, m.body);
    Color accent(255, 190, 195, 210);
    {                                            // gaming trim
        const Color trim[5] = {Color(255,255,70,50), Color(255,225,255,40),
                               Color(255,60,210,255), Color(255,50,255,120), Color(255,255,140,20)};
        accent = trim[sel];
        Pen stripe(accent, 6);
        for (int i = 0; i < 3; i++) {
            g.DrawLine(&stripe, -90 + i * 22, 195, -40 + i * 22, 125);
            g.DrawLine(&stripe, 90 - i * 22, 195, 40 - i * 22, 125);
        }
        GraphicsPath p; rounded(p, RectF(-110, -230, 220, 460), 28);
        Pen rim(accent, 3); g.DrawPath(&rim, &p);
    }
    camera(g, m.ix + m.iw / 2, m.iy + m.ih / 2);
    text(g, m.name, 0, 80, 34, accent);
}
RectF startBtn() { return RectF(W / 2.f - 110, H / 2.f + 40, 220, 58); }
RectF backBtn() { return RectF(20, 22, 110, 42); }
RectF card(int i) {                       // 3 cards on top, 2 below
    float cw = 130, gap = 18;
    int cols = i < 3 ? 3 : 2, col = i < 3 ? i : i - 3;
    float x0 = (W - (cols * cw + (cols - 1) * gap)) / 2;
    return RectF(x0 + col * (cw + gap), i < 3 ? 130.f : 390.f, cw, 240);
}

void explode() {
    boom = true; drag = false; flashFx = 1; parts.clear();
    float cx = W / 2.f, cy = areaH() / 2.f;
    auto add = [&](Kind k, float w, float h) {
        parts.push_back({k, cx + rnd(-60, 60), cy + rnd(-100, 100), rnd(-700, 700),
                         rnd(-900, -100), rnd(0, 360), rnd(-400, 400), w, h, 0});
    };
    add(LID, 130, 260); add(BATTERY, 120, 170); add(CAMERA, models[sel].iw, models[sel].ih);
    for (int i = 0; i < 6; i++) add(CHIP, 54, 54);
    for (int i = 0; i < 7; i++) add(GEAR, 56, 56);
    for (int i = 0; i < 60; i++) add(SPARK, 8, 8);
}
void hot() {                       // reached 120
    if (sel == 2 || sel == 4) { temp = 120; cooling = true; drag = false; ReleaseCapture(); }
    else explode();
}
void reset() { cooling = false; boom = false; temp = 35; parts.clear(); flashFx = 0; paused = false; }

void update(float dt) {
    t += dt; reveal = min(1.f, reveal + dt * 1.6f); flashFx = max(0.f, flashFx - dt * 2);
    if (cooling) {                 // slider slides back by itself
        temp -= 14 * dt;
        if (temp <= 35) { temp = 35; cooling = false; }
    }
    for (auto& p : parts) {
        p.vy += 1300 * dt; p.x += p.vx * dt; p.y += p.vy * dt; p.a += p.va * dt;
        p.squash = max(0.f, p.squash - dt * 3);
        // collision radius shrinks the lid scale into account
        float rx = p.w / 2, ry = p.h / 2, floor = (float)areaH();
        if (p.x < rx)     { p.x = rx;     p.vx = fabsf(p.vx) * .85f; p.squash = .3f; }
        if (p.x > W - rx) { p.x = W - rx; p.vx = -fabsf(p.vx) * .85f; p.squash = .3f; }
        if (p.y < ry)     { p.y = ry;     p.vy = fabsf(p.vy) * .85f; }
        if (p.y > floor - ry) {
            p.y = floor - ry; p.squash = .35f;
            p.vy = -fabsf(p.vy) * .75f; p.vx *= .98f;
            if (fabsf(p.vy) < 180 && p.k != SPARK) {   // never rest: silly hop
                p.vy = -rnd(350, 800); p.vx += rnd(-200, 200); p.va = rnd(-500, 500);
            }
        }
    }
    parts.erase(std::remove_if(parts.begin(), parts.end(),
        [](const Part& p) { return p.k == SPARK && t > 0 && fabsf(p.vy) < 60; }), parts.end());
}

void drawPart(Graphics& g, const Part& p) {
    GraphicsState s = g.Save();
    g.TranslateTransform(p.x, p.y);
    g.ScaleTransform(1 + p.squash, 1 - p.squash);
    g.RotateTransform(p.a);
    if (p.k == LID) { g.ScaleTransform(.55f, .55f); lid(g); }
    else if (p.k == CAMERA) camera(g, 0, 0);
    else if (p.k == BATTERY) {
        box(g, RectF(-55, -80, 110, 160), 10, Color(255, 190, 195, 205));
        text(g, L"BATTERY\n  + \u2013", 0, 0, 18, Color(255, 30, 30, 40));
    } else if (p.k == CHIP) {
        Pen pin(Color(255, 230, 190, 70), 4);
        for (int i = -15; i <= 15; i += 10) {
            g.DrawLine(&pin, i, -27, i, 27); g.DrawLine(&pin, -27, i, 27, i);
        }
        box(g, RectF(-20, -20, 40, 40), 4, Color(255, 30, 120, 70));
        text(g, L"x_x", 0, 0, 14, Color(255, 255, 255, 255));
    } else if (p.k == GEAR) {
        SolidBrush b(Color(255, 215, 165, 60));
        for (int i = 0; i < 8; i++) { g.FillRectangle(&b, -6, -28, 12, 14); g.RotateTransform(45); }
        circle(g, 0, 0, 20, Color(255, 215, 165, 60));
        circle(g, 0, 0, 7, Color(255, 60, 45, 20));
    } else circle(g, 0, 0, 4, Color(255, 255, (BYTE)(100 + rand() % 155), 0));
    g.Restore(s);
}

void render(Graphics& g) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.Clear(Color(255, 17, 19, 26));
    Pen grid(Color(255, 33, 37, 48), 1);
    for (int i = W / 2 % 90; i < W; i += 90) g.DrawLine(&grid, i, 0, i, areaH());
    for (int i = 30; i < areaH(); i += 90) g.DrawLine(&grid, 0, i, W, i);
    float heat = (temp - 20) / 100.f, cx = W / 2.f, cy = areaH() / 2.f;
    Color white(255, 235, 238, 245);
    if (screen == MENU) {
        text(g, L"PHONE BOOM", cx, H / 2.f - 100, 58, Color(255, 255, 120, 50));
        text(g, L"Processor heat test", cx, H / 2.f - 45, 22, white);
        box(g, startBtn(), 29, Color(255, 70, 120, 220));
        text(g, L"Start test", cx, startBtn().Y + 29, 24, white);
        return;
    }
    if (screen == SELECT) {
        text(g, L"Select a phone to test", cx, 80, 30, white);
        int keep = sel;
        for (sel = 0; sel < 5; sel++) {
            RectF c = card(sel);
            box(g, c, 18, Color(255, 40, 42, 49));
            GraphicsState s = g.Save();
            g.TranslateTransform(c.X + c.Width / 2, c.Y + 105);
            g.ScaleTransform(.38f, .38f); lid(g); g.Restore(s);
            text(g, models[sel].name, c.X + c.Width / 2, c.Y + 218, 18, white);
        }
        sel = keep;
        return;
    }
    if (!boom) {
        GraphicsState s = g.Save();
        float shake = temp > 95 && !paused ? (temp - 95) * .25f : 0;
        float sc = min(1.f, (areaH() - 40) / 520.f);
        g.TranslateTransform(cx + rnd(-shake, shake), cy + rnd(-shake, shake));
        g.ScaleTransform(sc * sinf(reveal * 1.5708f), sc);   // flip-in reveal
        lid(g);
        if (heat > 0) {                            // glow shining through the cover
            GraphicsPath clip; rounded(clip, RectF(-120, -240, 240, 480), 34);
            g.SetClip(&clip);
            float r = 80 + heat * 220 + sinf(t * 8) * 8 * heat;
            GraphicsPath e; e.AddEllipse(models[sel].sx - r, models[sel].sy - r, r * 2, r * 2);
            PathGradientBrush glow(&e);
            glow.SetCenterColor(Color((BYTE)(235 * heat), 255, (BYTE)(60 + 150 * heat), 0));
            Color edge(0, 255, 0, 0); int n = 1; glow.SetSurroundColors(&edge, &n);
            g.FillPath(&glow, &e);
            g.ResetClip();
        }
        if (sel == 4 && cooling) {             // fire jet from the side, by the CPU
            float fade = max(0.f, (temp - 35) / 85.f);   // 1 at 120, 0 at 35
            for (int i = 0; i < 70; i++) {
                float u = fmodf(t * 1.8f + i * .137f, 1.f);
                float r = (8 + 20 * sinf(u * 3.14f)) * (.4f + .6f * fade);
                circle(g, 118 + u * 165 * fade, -167 + sinf(i * 7.3f + t * 9) * 38 * u, r,
                       Color((BYTE)(230 * (1 - u) * fade), 255, (BYTE)(230 * (1 - u)), 20));
            }
        }
        g.Restore(s);
        // processor marker with leader line
        float dir = models[sel].sx < models[sel].ix ? -1.f : 1.f;   // label on the dot's side
        float px = cx + models[sel].sx * sc, py = cy + models[sel].sy * sc;
        float lx = cx + dir * 145 * sc, ly = py + (sel == 4 ? 85 : 40) * sc;
        Pen lead(Color(255, 170, 190, 215), 2);
        g.DrawLine(&lead, px, py, lx - dir * 20, ly); g.DrawLine(&lead, lx - dir * 20, ly, lx, ly);
        circle(g, px, py, 11, Color(255, 10, 10, 12));
        circle(g, px, py, 8, Color(255, 255, (BYTE)(170 - 150 * heat), 50));
        wchar_t tag[32]; swprintf(tag, 32, L"SoC %d \u00B0C", (int)temp);
        text(g, tag, lx + dir * 48, ly, 18, Color(255, 235, 238, 245));
    } else {
        for (auto& p : parts) drawPart(g, p);
        text(g, L"BOOM!", cx, 70, 80 + flashFx * 50, Color(255, 235, 70, 20));
    }
    if (flashFx > 0) {
        SolidBrush f(Color((BYTE)(230 * flashFx), 255, 240, 170));
        g.FillRectangle(&f, 0, 0, W, areaH());
    }
    if (cooling) text(g, L"\u2744 Auto cooling...", cx, 90, 24, Color(255, 90, 215, 255));
    box(g, backBtn(), 21, Color(255, 62, 66, 76));
    text(g, L"\u2039 Phones", 75, 43, 18, white);
    RectF q = pauseBtn();
    circle(g, q.X + 26, q.Y + 26, 26, Color(255, 62, 66, 76));
    text(g, paused ? L"\u25BA" : L"II", q.X + 26, q.Y + 26, 22, Color(255, 255, 255, 255));
    SolidBrush panel(Color(255, 40, 42, 49)); g.FillRectangle(&panel, 0, areaH(), W, 170);
    text(g, L"Processor temperature", 145, H - 140.f, 19, Color(255, 180, 184, 194));
    RectF r = slider();
    SolidBrush track(Color(255, 72, 76, 88)), fill(Color(255, 170, 214, 255));
    g.FillRectangle(&track, r);
    g.FillRectangle(&fill, r.X, r.Y, r.Width * heat, r.Height);
    circle(g, r.X + r.Width * heat, r.Y + 4, 15, Color(255, 170, 214, 255));
    wchar_t buf[32]; swprintf(buf, 32, L"%d\u00B0C", (int)temp);
    text(g, buf, W - 75.f, r.Y + 4, 21, Color(255, 235, 238, 245));
    GraphicsPath bp; rounded(bp, button(), 23);
    Pen edge(Color(255, 90, 95, 108), 2); g.DrawPath(&edge, &bp);
    text(g, L"\u21BB  Reset phone", W / 2.f, button().Y + 23, 19, Color(255, 235, 238, 245));
}

void setFromMouse(int x) {
    RectF r = slider();
    temp = roundf(20 + 100 * max(0.f, min(1.f, (x - r.X) / r.Width)));
    if (temp >= 120) hot();
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
    switch (m) {
    case WM_SIZE: if (LOWORD(lp)) { W = LOWORD(lp); H = HIWORD(lp); } return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize = {500, 690}; return 0;
    case WM_LBUTTONDOWN:
        if (screen == MENU) {
            if (startBtn().Contains((REAL)x, (REAL)y)) screen = SELECT;
        } else if (screen == SELECT) {
            for (int i = 0; i < 5; i++)
                if (card(i).Contains((REAL)x, (REAL)y)) {
                    sel = i; reset(); reveal = 0; screen = TEST;
                }
        } else if (backBtn().Contains((REAL)x, (REAL)y)) { reset(); screen = SELECT; }
        else if (button().Contains((REAL)x, (REAL)y)) reset();
        else if (pauseBtn().Contains((REAL)x, (REAL)y)) paused = !paused;
        else if (!boom && !cooling && abs(y - (H - 101)) < 22) { drag = true; SetCapture(h); setFromMouse(x); }
        return 0;
    case WM_MOUSEMOVE: if (drag) setFromMouse(x); return 0;
    case WM_LBUTTONUP: drag = false; ReleaseCapture(); return 0;
    case WM_KEYDOWN:
        if (screen != TEST) return 0;
        if (wp == 'R') reset();
        else if (!boom && !cooling && (wp == VK_LEFT || wp == VK_RIGHT)) {
            temp = max(20.f, min(120.f, temp + (wp == VK_RIGHT ? 5 : -5)));
            if (temp >= 120) hot();
        }
        return 0;
    case WM_TIMER: if (!paused) update(.016f); InvalidateRect(h, NULL, FALSE); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        { Bitmap back(W, H); Graphics bg(&back); render(bg); Graphics(dc).DrawImage(&back, 0, 0); }
        EndPaint(h, &ps); return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    GdiplusStartupInput in; ULONG_PTR token; GdiplusStartup(&token, &in, NULL);
    WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = inst;
    wc.lpszClassName = L"PhoneBoom"; wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);
    HWND h = CreateWindowW(L"PhoneBoom", L"Phone Boom", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 656, 839, NULL, NULL, inst, NULL);
    ShowWindow(h, show); SetTimer(h, 1, 16, NULL);
    MSG msg; while (GetMessageW(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    GdiplusShutdown(token); return 0;
}
