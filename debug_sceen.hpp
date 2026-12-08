#pragma once
// =====================================================================
//  debug_screen.hpp  -  single-header on-screen debug console for raylib
//  Requires C++17.
//
//  Printing (any mix of types that work with std::ostream <<):
//      Debug::screen_print("pos: ", x, ", ", y, " hit: ", hit);  // this frame only
//      Debug::screen_print_col(RED, "overlap ", a, "-", b);
//      Debug::log("Collision ", id_a, "-", id_b);                // persistent (ring buffer)
//      Debug::log_col(ORANGE, "warning: ", msg);
//      Debug::screen_print(std::fixed, std::setprecision(2), dt); // manipulators work
//
//  Once per frame, after everything else:
//      Debug::update();                       // input: drag / resize / scroll
//      BeginDrawing();
//          ... your drawing ...
//          Debug::draw();                     // draws window, then clears frame lines
//      EndDrawing();
//
//  Controls:
//      F1 show/hide      F2 pause (freezes the Frame tab)
//      Drag title bar to move, drag bottom-right corner to resize
//      Mouse wheel / drag scrollbar / PgUp PgDn Home End to scroll (mouse over window)
//      Identical consecutive lines are merged and shown as "xN"
//
//  Options (#define before including):
//      DEBUG_SCREEN_DISABLE          -> every call becomes a no-op
//      DEBUG_SCREEN_RAYLIB_OSTREAM   -> adds operator<< for Vector2, Vector3, Rectangle, Color
// =====================================================================

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <mutex>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>

#ifdef DEBUG_SCREEN_RAYLIB_OSTREAM
inline std::ostream& operator<<(std::ostream& o, const Vector2& v) { return o << '(' << v.x << ", " << v.y << ')'; }
inline std::ostream& operator<<(std::ostream& o, const Vector3& v) { return o << '(' << v.x << ", " << v.y << ", " << v.z << ')'; }
inline std::ostream& operator<<(std::ostream& o, const Rectangle& r)
{
    return o << "{x " << r.x << ", y " << r.y << ", w " << r.width << ", h " << r.height << '}';
}
inline std::ostream& operator<<(std::ostream& o, const Color& c)
{
    return o << "rgba(" << (int)c.r << ", " << (int)c.g << ", " << (int)c.b << ", " << (int)c.a << ')';
}
#endif

class Debug
{
public:
    // ------------------------------------------------------------ printing
    // Shown for the current frame only. Call every frame for live values.
    template <typename... Args>
    static void screen_print(Args&&... args)
    {
#ifndef DEBUG_SCREEN_DISABLE
        State& st = s();
        push(st.frame, k_max_frame_lines, true, k_text, build(std::forward<Args>(args)...));
#else
        ((void)args, ...);
#endif
    }

    template <typename... Args>
    static void screen_print_col(Color col, Args&&... args)
    {
#ifndef DEBUG_SCREEN_DISABLE
        State& st = s();
        push(st.frame, k_max_frame_lines, true, col, build(std::forward<Args>(args)...));
#else
        (void)col; ((void)args, ...);
#endif
    }

    // Persistent: stays until scrolled away / cleared. Oldest lines drop past the cap.
    template <typename... Args>
    static void log(Args&&... args)
    {
#ifndef DEBUG_SCREEN_DISABLE
        State& st = s();
        push(st.logs, k_max_log_lines, false, k_text, build(std::forward<Args>(args)...));
#else
        ((void)args, ...);
#endif
    }

    template <typename... Args>
    static void log_col(Color col, Args&&... args)
    {
#ifndef DEBUG_SCREEN_DISABLE
        State& st = s();
        push(st.logs, k_max_log_lines, false, col, build(std::forward<Args>(args)...));
#else
        (void)col; ((void)args, ...);
#endif
    }

    static void clear_log()
    {
        State& st = s();
        std::lock_guard<std::mutex> lock(st.mtx);
        st.logs.clear();
    }

    // ------------------------------------------------------------ settings
    static void set_visible(bool v)              { s().visible = v; }
    static bool is_visible()                     { return s().visible; }
    static void set_paused(bool p)               { s().paused = p; }
    static bool is_paused()                      { return s().paused; }
    static void set_font_size(int px)            { s().font_size = std::max(10, px); }
    static void set_keys(int toggle, int pause)  { s().toggle_key = toggle; s().pause_key = pause; }
    static void set_window(Rectangle r)          { s().rect = r; }

    // True while the mouse is over or dragging the window - use it to stop
    // your game reacting to clicks meant for the debug window.
    static bool wants_mouse()
    {
        State& st = s();
        return st.visible &&
               (st.dragging || st.resizing || st.sb_drag || hit(GetMousePosition(), st.rect));
    }

    // ------------------------------------------------------------ update
    static void update()
    {
#ifndef DEBUG_SCREEN_DISABLE
        State& st = s();
        std::lock_guard<std::mutex> lock(st.mtx);

        if (IsKeyPressed(st.toggle_key)) st.visible = !st.visible;
        if (!st.visible) { st.dragging = st.resizing = st.sb_drag = false; return; }
        if (IsKeyPressed(st.pause_key)) st.paused = !st.paused;

        const Vector2 m = GetMousePosition();
        const Vector2 d = GetMouseDelta();
        Layout L = layout();

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            if      (hit(m, L.tab0))  st.tab = 0;
            else if (hit(m, L.tab1))  st.tab = 1;
            else if (hit(m, L.pause)) st.paused = !st.paused;
            else if (hit(m, L.clear))
            {
                if (st.tab == 0) { st.shown.clear(); st.shown_dropped = 0; }
                else             { st.logs.clear(); }
            }
            else if (hit(m, L.grip))  st.resizing = true;
            else if (hit(m, L.bar))   st.sb_drag  = true;
            else if (hit(m, L.title)) st.dragging = true;
        }
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) st.dragging = st.resizing = st.sb_drag = false;

        // move / resize, kept inside the screen
        Rectangle& r = st.rect;
        if (st.dragging) { r.x += d.x;     r.y += d.y; }
        if (st.resizing) { r.width += d.x; r.height += d.y; }
        const float sw = (float)GetScreenWidth();
        const float sh = (float)GetScreenHeight();
        r.width  = std::clamp(r.width,  k_min_w, std::max(k_min_w, sw));
        r.height = std::clamp(r.height, k_min_h, std::max(k_min_h, sh));
        r.x = std::clamp(r.x, 0.0f, std::max(0.0f, sw - r.width));
        r.y = std::clamp(r.y, 0.0f, std::max(0.0f, sh - r.height));
        L = layout();

        // scrolling
        float& sc = st.scroll[st.tab];
        const float lh = line_h();
        const float max_s = max_scroll(L);
        const float before = sc;

        if (hit(m, r))
        {
            sc -= GetMouseWheelMove() * lh * 3.0f;
            if (IsKeyPressed(KEY_PAGE_UP))   sc -= L.content.height;
            if (IsKeyPressed(KEY_PAGE_DOWN)) sc += L.content.height;
            if (IsKeyPressed(KEY_HOME))      sc = 0.0f;
            if (IsKeyPressed(KEY_END))       sc = max_s;
        }
        if (st.sb_drag)
        {
            const float track = L.bar.height - thumb_h(L);
            if (track > 0.0f) sc += d.y * max_s / track;
        }
        sc = std::clamp(sc, 0.0f, max_s);
        if (sc != before) st.stick[st.tab] = (sc >= max_s - 1.0f); // at bottom -> follow new lines
#endif
    }

    // ------------------------------------------------------------ draw
    static void draw()
    {
#ifndef DEBUG_SCREEN_DISABLE
        State& st = s();
        std::lock_guard<std::mutex> lock(st.mtx);

        // This frame's prints become what the Frame tab shows (unless paused)
        if (!st.paused) { st.shown.swap(st.frame); st.shown_dropped = st.frame_dropped; }
        st.frame.clear();
        st.frame_dropped = 0;

        if (!st.visible) return;

        const Layout L = layout();
        const Rectangle& r = st.rect;
        const Vector2 m = GetMousePosition();
        const int fs = st.font_size;
        const float lh = line_h();
        char buf[64];

        // frame + title bar
        DrawRectangleRec(r, k_bg);
        DrawRectangleRec(L.title, k_title);
        DrawRectangleLinesEx(r, 1.0f, k_border);
        DrawText(st.paused ? "DEBUG ||" : "DEBUG", (int)r.x + 8, (int)(r.y + (k_title_h - 14) / 2), 14,
                 st.paused ? k_warn : k_text);

        std::snprintf(buf, sizeof buf, "Frame %zu%s", st.shown.size(), st.shown_dropped ? "+" : "");
        button(L.tab0, buf, st.tab == 0, m);
        std::snprintf(buf, sizeof buf, "Log %zu", st.logs.size());
        button(L.tab1, buf, st.tab == 1, m);
        button(L.pause, st.paused ? "Resume" : "Pause", st.paused, m);
        button(L.clear, "Clear", false, m);

        // content
        const Lines& lines = current();
        float& sc = st.scroll[st.tab];
        const float max_s = max_scroll(L);
        if (st.stick[st.tab]) sc = max_s;
        sc = std::clamp(sc, 0.0f, max_s);

        BeginScissorMode((int)L.content.x, (int)L.content.y, (int)L.content.width, (int)L.content.height);
        size_t i = (size_t)(sc / lh);
        float y = L.content.y - std::fmod(sc, lh);
        for (; i < lines.size() && y < L.content.y + L.content.height; ++i, y += lh)
        {
            const Line& ln = lines[i];
            int x = (int)L.content.x;

            if (st.tab == 1)
            {
                std::snprintf(buf, sizeof buf, "[%.2f] ", ln.time);
                DrawText(buf, x, (int)y, fs, k_dim);
                x += MeasureText(buf, fs);
            }
            DrawText(ln.text.c_str(), x, (int)y, fs, ln.col);
            if (ln.count > 1)
            {
                x += MeasureText(ln.text.c_str(), fs) + 8;
                std::snprintf(buf, sizeof buf, "x%d", ln.count);
                DrawText(buf, x, (int)y, fs, k_warn);
            }
        }
        if (st.tab == 0 && st.shown_dropped && y < L.content.y + L.content.height)
        {
            std::snprintf(buf, sizeof buf, "... %zu more lines dropped", st.shown_dropped);
            DrawText(buf, (int)L.content.x, (int)y, fs, k_warn);
        }
        EndScissorMode();

        // scrollbar
        if (max_s > 0.0f)
        {
            DrawRectangleRec(L.bar, k_track);
            const float th = thumb_h(L);
            const float ty = L.bar.y + (L.bar.height - th) * (sc / max_s);
            DrawRectangleRec({ L.bar.x, ty, L.bar.width, th }, st.sb_drag ? k_active : k_thumb);
        }

        // resize grip
        for (int g = 1; g <= 3; ++g)
        {
            const float o = g * 4.0f;
            DrawLineV({ r.x + r.width - o, r.y + r.height - 2 }, { r.x + r.width - 2, r.y + r.height - o }, k_border);
        }
#endif
    }

private:
    struct Line
    {
        std::string text;
        Color       col;
        int         count;
        double      time;
    };
    using Lines = std::deque<Line>;

    struct Layout { Rectangle title, tab0, tab1, pause, clear, content, bar, grip; };

    struct State
    {
        std::mutex mtx;
        Lines      frame;               // filled during this frame
        Lines      shown;               // displayed in the Frame tab
        Lines      logs;                // persistent log
        size_t     frame_dropped = 0;
        size_t     shown_dropped = 0;
        Rectangle  rect { 10, 10, 560, 340 };
        bool       visible  = true;
        bool       paused   = false;
        int        tab      = 0;        // 0 = Frame, 1 = Log
        float      scroll[2] { 0, 0 };
        bool       stick[2]  { false, true };
        bool       dragging = false, resizing = false, sb_drag = false;
        int        font_size  = 16;
        int        toggle_key = KEY_F1;
        int        pause_key  = KEY_F2;
    };

    static constexpr size_t k_max_frame_lines = 5000;
    static constexpr size_t k_max_log_lines   = 2000;
    static constexpr float  k_title_h = 24.0f;
    static constexpr float  k_pad     = 6.0f;
    static constexpr float  k_bar_w   = 8.0f;
    static constexpr float  k_grip    = 14.0f;
    static constexpr float  k_min_w   = 420.0f;
    static constexpr float  k_min_h   = 120.0f;

    static constexpr Color k_bg     { 18, 18, 22, 225 };
    static constexpr Color k_title  { 40, 40, 50, 255 };
    static constexpr Color k_border { 90, 90, 110, 255 };
    static constexpr Color k_button { 55, 55, 68, 255 };
    static constexpr Color k_hover  { 75, 75, 92, 255 };
    static constexpr Color k_active { 70, 100, 160, 255 };
    static constexpr Color k_text   { 230, 230, 230, 255 };
    static constexpr Color k_dim    { 130, 130, 140, 255 };
    static constexpr Color k_warn   { 255, 200, 60, 255 };
    static constexpr Color k_track  { 35, 35, 42, 255 };
    static constexpr Color k_thumb  { 100, 100, 120, 255 };

    static State& s() { static State st; return st; }

    template <typename... Args>
    static std::string build(Args&&... args)
    {
        std::ostringstream oss;
        oss << std::boolalpha;
        (void)(oss << ... << std::forward<Args>(args));
        return oss.str();
    }

    static bool same(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; }
    static bool hit(Vector2 p, Rectangle r) { return CheckCollisionPointRec(p, r); }

    // Splits on '\n', merges identical consecutive lines, enforces the cap.
    // frame buffers drop new lines when full; the log drops its oldest.
    static void push(Lines& lines, size_t max, bool is_frame, Color col, std::string text)
    {
        State& st = s();
        std::lock_guard<std::mutex> lock(st.mtx);
        const double t = GetTime();

        size_t start = 0;
        while (true)
        {
            const size_t nl = text.find('\n', start);
            std::string part = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);

            if (!lines.empty() && lines.back().text == part && same(lines.back().col, col))
            {
                ++lines.back().count;
                lines.back().time = t;
            }
            else if (lines.size() >= max && is_frame)
            {
                ++st.frame_dropped;
            }
            else
            {
                if (lines.size() >= max) lines.pop_front();
                lines.push_back({ std::move(part), col, 1, t });
            }

            if (nl == std::string::npos) break;
            start = nl + 1;
        }
    }

    static Layout layout()
    {
        const Rectangle& r = s().rect;
        const float top = r.y + k_title_h;
        const float bh  = k_title_h - 6;
        Layout L;
        L.title   = { r.x, r.y, r.width, k_title_h };
        L.tab0    = { r.x + 80,  r.y + 3, 100, bh };
        L.tab1    = { r.x + 184, r.y + 3, 100, bh };
        L.pause   = { r.x + r.width - 116, r.y + 3, 54, bh };
        L.clear   = { r.x + r.width - 58,  r.y + 3, 54, bh };
        L.content = { r.x + k_pad, top + k_pad, r.width - 2 * k_pad - k_bar_w - 2, r.height - k_title_h - 2 * k_pad };
        L.bar     = { r.x + r.width - k_bar_w - 3, top + 3, k_bar_w, r.height - k_title_h - k_grip - 6 };
        L.grip    = { r.x + r.width - k_grip, r.y + r.height - k_grip, k_grip, k_grip };
        return L;
    }

    static float line_h() { return (float)s().font_size + 3.0f; }

    static const Lines& current()
    {
        State& st = s();
        return st.tab == 0 ? st.shown : st.logs;
    }

    static float content_h()
    {
        State& st = s();
        size_t n = current().size();
        if (st.tab == 0 && st.shown_dropped) ++n; // "... dropped" line
        return n * line_h();
    }

    static float max_scroll(const Layout& L) { return std::max(0.0f, content_h() - L.content.height); }

    static float thumb_h(const Layout& L)
    {
        const float ch = content_h();
        if (ch <= 0.0f) return L.bar.height;
        return std::clamp(L.bar.height * (L.content.height / ch), 20.0f, L.bar.height);
    }

    static void button(Rectangle b, const char* label, bool active, Vector2 m)
    {
        DrawRectangleRec(b, active ? k_active : (hit(m, b) ? k_hover : k_button));
        const int w = MeasureText(label, 12);
        DrawText(label, (int)(b.x + (b.width - w) / 2), (int)(b.y + (b.height - 12) / 2), 12, k_text);
    }
};
