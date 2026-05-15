// =============================================================================
//  Obsidian UI - Custom premium widget library
// =============================================================================
#pragma once
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <string>
#include <vector>
#include <unordered_map>

namespace Obsidian
{
    // ---------------------------------------------------------------- Theme --
    struct ThemeColors {
        ImU32 Bg, Panel, PanelHdr, Border, Text, SubText, Accent, AccentDim, Input, Off, Hover, Glow;
    };

    inline ThemeColors& Theme() {
        static ThemeColors t = {
            IM_COL32( 22,  22,  26, 255), // Bg
            IM_COL32( 32,  32,  38, 255), // Panel
            IM_COL32( 26,  26,  32, 255), // PanelHdr
            IM_COL32( 50,  50,  60, 255), // Border
            IM_COL32(220, 220, 230, 255), // Text
            IM_COL32(140, 140, 150, 255), // SubText
            IM_COL32(140,  90, 230, 255), // Accent
            IM_COL32( 90,  60, 160, 255), // AccentDim
            IM_COL32( 42,  42,  50, 255), // Input
            IM_COL32( 60,  60,  70, 255), // Off
            IM_COL32( 50,  50,  58, 255), // Hover
        };
        return t;
    }

    inline ImU32 SetAlpha(ImU32 c, int a) { return (c & 0x00FFFFFF) | ((ImU32)a << 24); }

    // ---------------------------------------------------------------- State --
    struct State {
        // Window
        ImVec2 winPos, winSize;
        float headerH = 60.0f, sidebarW = 50.0f, footerH = 28.0f, pad = 10.0f;
        std::string* activeTab = nullptr; // pointer to user's tab string
        int tabIndex = 0;                 // running counter while drawing tabs

        // Groupbox
        bool inGroupbox = false;
        ImVec2 gbContentMin;
        float gbContentW = 0.0f;

        // Dropdown popups
        std::unordered_map<ImGuiID, bool> popupOpen;
    };
    inline State& S() { static State s; return s; }

    // ---------------------------------------------------------- Widget Style --
    namespace Style {
        constexpr float WidgetH      = 22.0f; // typical widget height (toggle row, button)
        constexpr float WidgetGap    = 6.0f;
        constexpr float ToggleW      = 30.0f;
        constexpr float ToggleH      = 16.0f;
        constexpr float CheckSz      = 14.0f;
        constexpr float SliderH      = 18.0f;
        constexpr float DropdownH    = 22.0f;
        constexpr float ButtonH      = 24.0f;
        constexpr float TextboxH     = 22.0f;
        constexpr float ColorBtnSz   = 18.0f;
        constexpr float Rounding     = 4.0f;
    }

    // ============================================================ Helpers ====
    inline bool ItemRect(const char* idStr, ImVec2 size, ImVec2* outScreenMin)
    {
        ImVec2 p = ImGui::GetCursorScreenPos();
        if (outScreenMin) *outScreenMin = p;
        ImGui::InvisibleButton(idStr, size);
        return ImGui::IsItemHovered();
    }

    // =============================================================== Window ==
    inline void PushBaseStyle()
    {
        auto& T = Theme();
        ImGui::PushStyleColor(ImGuiCol_WindowBg,   ImGui::ColorConvertU32ToFloat4(T.Bg));
        ImGui::PushStyleColor(ImGuiCol_ChildBg,    ImGui::ColorConvertU32ToFloat4(T.Panel));
        ImGui::PushStyleColor(ImGuiCol_PopupBg,    ImGui::ColorConvertU32ToFloat4(T.Panel));
        ImGui::PushStyleColor(ImGuiCol_Border,     ImGui::ColorConvertU32ToFloat4(T.Border));
        ImGui::PushStyleColor(ImGuiCol_Text,       ImGui::ColorConvertU32ToFloat4(T.Text));
        ImGui::PushStyleColor(ImGuiCol_FrameBg,    ImGui::ColorConvertU32ToFloat4(T.Input));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::ColorConvertU32ToFloat4(T.Hover));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive,  ImGui::ColorConvertU32ToFloat4(T.Hover));
        ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0,0,0,0));
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImGui::ColorConvertU32ToFloat4(T.Off));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,  6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,  Style::Rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,  6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,  ImVec2(0,0));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,    ImVec2(8, Style::WidgetGap));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,   ImVec2(6, 3));
    }
    inline void PopBaseStyle()
    {
        ImGui::PopStyleVar(7);
        ImGui::PopStyleColor(10);
    }

    // BeginWindow draws the chrome (header/sidebar/footer/background).
    // The user must follow with calls to TabButton(...) for each tab,
    // then BeginBody() to render content for the active tab.
    inline bool BeginWindow(const char* idTitle, ImVec2 size, std::string* activeTab)
    {
        PushBaseStyle();
        ImGui::SetNextWindowSize(size, ImGuiCond_Always);
        bool open = ImGui::Begin(idTitle, nullptr,
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoTitleBar      | ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse);
        if (!open) { ImGui::End(); PopBaseStyle(); return false; }

        State& s = S();
        s.winPos    = ImGui::GetWindowPos();
        s.winSize   = ImGui::GetWindowSize();
        s.activeTab = activeTab;
        s.tabIndex  = 0;
        return true;
    }

    inline void DrawHeader(const char* title, const char* desc)
    {
        State& s = S();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        auto& T = Theme();
        ImVec2 a = s.winPos;
        ImVec2 b = { a.x + s.winSize.x, a.y + s.headerH };

        dl->AddRectFilled(a, b, T.PanelHdr, 8.0f, ImDrawFlags_RoundCornersTop);
        dl->AddLine({ a.x, b.y }, { b.x, b.y }, T.Border, 1.0f);

        // Logo
        float lx = a.x + 26.0f, ly = a.y + s.headerH * 0.5f;
        dl->AddCircleFilled({ lx, ly }, 14.0f, T.Accent);
        ImVec2 nSz = ImGui::CalcTextSize("N");
        dl->AddText({ lx - nSz.x * 0.5f, ly - nSz.y * 0.5f }, IM_COL32_WHITE, "N");

        // Title (bold-feel via larger scale)
        ImFont* f = ImGui::GetFont();
        float prev = f->Scale;
        f->Scale = 1.3f; ImGui::PushFont(f);
        dl->AddText({ a.x + 50.0f, a.y + 10.0f }, T.Text, title);
        f->Scale = prev; ImGui::PopFont();

        if (desc && *desc)
            dl->AddText({ a.x + 50.0f, a.y + 32.0f }, T.SubText, desc);

        // Search bar (visual)
        float sw = 180.0f, sh = 24.0f;
        ImVec2 sp{ b.x - sw - 50.0f, a.y + (s.headerH - sh) * 0.5f };
        dl->AddRectFilled(sp, { sp.x + sw, sp.y + sh }, T.Input, 6.0f);
        dl->AddText({ sp.x + 10.0f, sp.y + 5.0f }, T.SubText, "Search..");

        // Move icon (decorative)
        float dx = b.x - 24.0f, dy = a.y + s.headerH * 0.5f;
        dl->AddLine({ dx - 6, dy }, { dx + 6, dy }, T.SubText, 1.5f);
        dl->AddLine({ dx, dy - 6 }, { dx, dy + 6 }, T.SubText, 1.5f);
    }

    inline void DrawSidebar() {
        State& s = S();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        auto& T = Theme();
        ImVec2 a = { s.winPos.x, s.winPos.y + s.headerH };
        ImVec2 b = { s.winPos.x + s.sidebarW, s.winPos.y + s.winSize.y - s.footerH };
        dl->AddRectFilled(a, b, T.PanelHdr);
        dl->AddLine({ b.x, a.y }, { b.x, b.y }, T.Border, 1.0f);
    }

    inline void DrawFooter(const char* version) {
        State& s = S();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        auto& T = Theme();
        ImVec2 a = { s.winPos.x, s.winPos.y + s.winSize.y - s.footerH };
        ImVec2 b = { s.winPos.x + s.winSize.x, s.winPos.y + s.winSize.y };
        dl->AddRectFilled(a, b, T.PanelHdr, 8.0f, ImDrawFlags_RoundCornersBottom);
        dl->AddLine(a, { b.x, a.y }, T.Border, 1.0f);
        if (version && *version) {
            ImVec2 sz = ImGui::CalcTextSize(version);
            dl->AddText({ a.x + (s.winSize.x - sz.x) * 0.5f, a.y + (s.footerH - sz.y) * 0.5f }, T.SubText, version);
        }
    }

    inline void EndWindow() {
        ImGui::End();
        PopBaseStyle();
    }

    // ================================================================== Tab ==
    // TabButton call for each tab. Place AFTER BeginWindow, BEFORE BeginBody.
    // Each tab is drawn as an icon-style button on the sidebar; clicking sets activeTab.
    inline bool TabButton(const char* tabId, const char* shortLabel)
    {
        State& s = S();
        if (!s.activeTab) return false;
        auto& T = Theme();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        int i = s.tabIndex++;
        float iy = s.winPos.y + s.headerH + 14.0f + i * 44.0f;
        ImVec2 mn{ s.winPos.x + 6.0f, iy };
        ImVec2 mx{ s.winPos.x + s.sidebarW - 6.0f, iy + 36.0f };

        ImGui::PushID(tabId);
        ImGui::SetCursorScreenPos(mn);
        bool hov = ImGui::InvisibleButton("##tab", { mx.x - mn.x, mx.y - mn.y });
        bool hovered = ImGui::IsItemHovered();
        bool active = (*s.activeTab == tabId);

        if (active)        dl->AddRectFilled(mn, mx, T.Panel, 6.0f);
        else if (hovered)  dl->AddRectFilled(mn, mx, T.Hover, 6.0f);
        if (active)
            dl->AddRectFilled({ mn.x - 6, mn.y + 6 }, { mn.x - 4, mx.y - 6 }, T.Accent);

        ImVec2 ls = ImGui::CalcTextSize(shortLabel);
        dl->AddText({ mn.x + ((mx.x - mn.x) - ls.x) * 0.5f,
                      mn.y + ((mx.y - mn.y) - ls.y) * 0.5f },
                    active ? T.Text : T.SubText, shortLabel);

        bool clicked = hov;
        if (clicked) *s.activeTab = tabId;
        ImGui::PopID();
        return *s.activeTab == tabId;
    }

    // ================================================================ Body ==
    // BeginBody starts the 2-column body region for the active tab.
    inline void BeginColumn(int idx, float widthFrac = 0.5f)
    {
        State& s = S();
        float colW = (s.winSize.x - s.sidebarW - s.pad * 3.0f) * widthFrac
                   + (widthFrac < 0.999f ? -2.0f : 0.0f);
        float colH = s.winSize.y - s.headerH - s.footerH - s.pad * 2.0f;
        float colX = s.sidebarW + s.pad + idx * ((s.winSize.x - s.sidebarW - s.pad * 3.0f) * 0.5f + s.pad);
        float colY = s.headerH + s.pad;
        ImGui::SetCursorPos({ colX, colY });

        ImGui::PushID(idx + 1);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0,0,0,0));
        ImGui::BeginChild("##col", ImVec2(colW, colH), false,
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse);
    }

    inline void EndColumn() {
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::PopID();
    }

    // ============================================================= Groupbox ==
    // Groupbox = panel with a header bar showing title.
    // Returns true if expanded (always true here; collapse not implemented).
    inline bool BeginGroupbox(const char* title)
    {
        State& s = S();
        auto& T = Theme();

        ImGui::PushID(title);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(T.Panel));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 8));

        // We don't know content height yet, so use 0,0 = auto
        // But ImGui::BeginChild requires a known size to layout. Use AlwaysAutoResize-ish
        // approach: open child with full available width and dynamic height via fitting content.
        float availW = ImGui::GetContentRegionAvail().x;
        ImGui::BeginChild(title, ImVec2(availW, 0), true,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
            ImGuiWindowFlags_AlwaysAutoResize);

        // Header bar
        ImVec2 cMin = ImGui::GetWindowPos();
        ImVec2 cSize = ImGui::GetWindowSize();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(cMin, { cMin.x + cSize.x, cMin.y + 26.0f }, T.PanelHdr, 6.0f, ImDrawFlags_RoundCornersTop);
        dl->AddLine({ cMin.x, cMin.y + 26.0f }, { cMin.x + cSize.x, cMin.y + 26.0f }, T.Border, 1.0f);
        dl->AddText({ cMin.x + 10.0f, cMin.y + 6.0f }, T.Text, title);

        // accent caret on right
        float cx = cMin.x + cSize.x - 16.0f, cy = cMin.y + 12.0f;
        dl->AddTriangleFilled({ cx - 4, cy - 2 }, { cx + 4, cy - 2 }, { cx, cy + 3 }, T.SubText);

        // Push cursor below header
        ImGui::Dummy(ImVec2(0, 18.0f));

        s.inGroupbox = true;
        s.gbContentMin = cMin;
        s.gbContentW = cSize.x;
        return true;
    }

    inline void EndGroupbox()
    {
        State& s = S();
        ImGui::Dummy(ImVec2(0, 4.0f)); // bottom pad
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::PopID();
        s.inGroupbox = false;
        ImGui::Dummy(ImVec2(0, 4.0f)); // gap between groupboxes
    }

    // =============================================================== Label ==
    inline void Label(const char* text)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 p = ImGui::GetCursorScreenPos();
        dl->AddText(p, Theme().SubText, text);
        ImVec2 sz = ImGui::CalcTextSize(text);
        ImGui::Dummy(ImVec2(sz.x, sz.y));
    }

    inline void Spacer(float h = 4.0f) { ImGui::Dummy(ImVec2(0, h)); }

    // ============================================================== Toggle ==
    inline bool Toggle(const char* label, bool* v)
    {
        auto& T = Theme();
        ImGui::PushID(label);
        ImVec2 textSz = ImGui::CalcTextSize(label);
        float rowH = ImMax(Style::ToggleH + 6.0f, textSz.y + 4.0f);
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 togMin{ p.x, p.y + (rowH - Style::ToggleH) * 0.5f };
        ImVec2 togMax{ togMin.x + Style::ToggleW, togMin.y + Style::ToggleH };

        bool clicked = ImGui::InvisibleButton("##tog",
            ImVec2(Style::ToggleW + 8.0f + textSz.x, rowH));
        if (clicked) *v = !*v;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImU32 bg = *v ? T.Accent : T.Off;
        dl->AddRectFilled(togMin, togMax, bg, Style::ToggleH * 0.5f);
        float r = (Style::ToggleH - 4.0f) * 0.5f;
        float hx = *v ? togMax.x - 2.0f - r : togMin.x + 2.0f + r;
        dl->AddCircleFilled({ hx, togMin.y + Style::ToggleH * 0.5f }, r, IM_COL32_WHITE);
        dl->AddText({ togMax.x + 8.0f, togMin.y + (Style::ToggleH - textSz.y) * 0.5f },
                    T.Text, label);

        ImGui::PopID();
        return clicked;
    }

    // ============================================================ Checkbox ==
    inline bool Checkbox(const char* label, bool* v)
    {
        auto& T = Theme();
        ImGui::PushID(label);
        ImVec2 textSz = ImGui::CalcTextSize(label);
        float rowH = ImMax(Style::CheckSz + 4.0f, textSz.y + 4.0f);
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 chkMin{ p.x, p.y + (rowH - Style::CheckSz) * 0.5f };
        ImVec2 chkMax{ chkMin.x + Style::CheckSz, chkMin.y + Style::CheckSz };

        bool clicked = ImGui::InvisibleButton("##chk",
            ImVec2(Style::CheckSz + 8.0f + textSz.x, rowH));
        if (clicked) *v = !*v;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(chkMin, chkMax, *v ? T.Accent : T.Input, 3.0f);
        dl->AddRect(chkMin, chkMax, *v ? T.Accent : T.Border, 3.0f, 0, 1.0f);
        if (*v) {
            float cs = Style::CheckSz;
            ImVec2 a{ chkMin.x + cs * 0.22f, chkMin.y + cs * 0.50f };
            ImVec2 b{ chkMin.x + cs * 0.42f, chkMin.y + cs * 0.72f };
            ImVec2 c{ chkMin.x + cs * 0.78f, chkMin.y + cs * 0.28f };
            dl->AddLine(a, b, IM_COL32_WHITE, 2.0f);
            dl->AddLine(b, c, IM_COL32_WHITE, 2.0f);
        }
        dl->AddText({ chkMax.x + 8.0f, chkMin.y + (Style::CheckSz - textSz.y) * 0.5f - 1.0f },
                    T.Text, label);
        ImGui::PopID();
        return clicked;
    }

    // ============================================================== Button ==
    inline bool Button(const char* label, float widthOverride = 0.0f)
    {
        auto& T = Theme();
        ImGui::PushID(label);
        float w = widthOverride > 0.0f ? widthOverride : ImGui::GetContentRegionAvail().x;
        if (w <= 0.0f) w = 100.0f;
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 sz{ w, Style::ButtonH };

        bool clicked = ImGui::InvisibleButton("##btn", sz);
        bool hovered = ImGui::IsItemHovered();
        bool held = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImU32 bg = held ? T.Border : (hovered ? T.Hover : T.Input);
        dl->AddRectFilled(p, { p.x + sz.x, p.y + sz.y }, bg, Style::Rounding);
        dl->AddRect      (p, { p.x + sz.x, p.y + sz.y }, T.Border, Style::Rounding, 0, 1.0f);
        ImVec2 ts = ImGui::CalcTextSize(label);
        dl->AddText({ p.x + (sz.x - ts.x) * 0.5f, p.y + (sz.y - ts.y) * 0.5f }, T.Text, label);
        ImGui::PopID();
        return clicked;
    }

    // ============================================================== Slider ==
    namespace Internal {
        inline bool DragSlider(const char* id, float* v, float vMin, float vMax,
                               ImVec2 size, const char* fmt, bool isInt = false)
        {
            auto& T = Theme();
            ImGui::PushID(id);
            ImVec2 p = ImGui::GetCursorScreenPos();
            bool clicked = ImGui::InvisibleButton("##drag", size);
            bool active  = ImGui::IsItemActive();
            bool hovered = ImGui::IsItemHovered();
            bool changed = false;

            if (active) {
                float t = ImClamp((ImGui::GetIO().MousePos.x - p.x) / size.x, 0.0f, 1.0f);
                float nv = vMin + (vMax - vMin) * t;
                if (isInt) nv = (float)(int)(nv + (nv >= 0 ? 0.5f : -0.5f));
                if (nv != *v) { *v = nv; changed = true; }
            }

            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImU32 bg = T.Input, fg = T.Accent;
            dl->AddRectFilled(p, { p.x + size.x, p.y + size.y }, bg, Style::Rounding);
            float t = (vMax > vMin) ? ImClamp((*v - vMin) / (vMax - vMin), 0.0f, 1.0f) : 0.0f;
            if (t > 0.001f)
                dl->AddRectFilled(p, { p.x + size.x * t, p.y + size.y }, fg, Style::Rounding);
            dl->AddRect(p, { p.x + size.x, p.y + size.y }, T.Border, Style::Rounding, 0, 1.0f);

            char buf[64];
            if (isInt) snprintf(buf, sizeof(buf), fmt, (int)*v);
            else       snprintf(buf, sizeof(buf), fmt, *v);
            ImVec2 ts = ImGui::CalcTextSize(buf);
            dl->AddText({ p.x + (size.x - ts.x) * 0.5f, p.y + (size.y - ts.y) * 0.5f },
                        T.Text, buf);

            ImGui::PopID();
            return changed;
        }
    }

    inline bool Slider(const char* label, float* v, float vMin, float vMax, const char* fmt = "%.2f")
    {
        Label(label);
        float w = ImGui::GetContentRegionAvail().x;
        return Internal::DragSlider(label, v, vMin, vMax, ImVec2(w, Style::SliderH), fmt, false);
    }

    inline bool SliderInt(const char* label, int* v, int vMin, int vMax, const char* fmt = "%d")
    {
        Label(label);
        float w = ImGui::GetContentRegionAvail().x;
        float fv = (float)*v;
        bool ch = Internal::DragSlider(label, &fv, (float)vMin, (float)vMax,
                                       ImVec2(w, Style::SliderH), fmt, true);
        if (ch) *v = (int)fv;
        return ch;
    }

    // ============================================================ Dropdown ==
    inline bool Dropdown(const char* label, std::string* val,
                         const std::vector<std::string>& options)
    {
        auto& T = Theme();
        ImGui::PushID(label);
        Label(label);

        float w = ImGui::GetContentRegionAvail().x;
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 sz{ w, Style::DropdownH };
        bool clicked = ImGui::InvisibleButton("##dd", sz);
        bool hovered = ImGui::IsItemHovered();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImU32 bg = hovered ? T.Hover : T.Input;
        dl->AddRectFilled(p, { p.x + sz.x, p.y + sz.y }, bg, Style::Rounding);
        dl->AddRect      (p, { p.x + sz.x, p.y + sz.y }, T.Border, Style::Rounding, 0, 1.0f);

        const char* disp = val->empty() ? "---" : val->c_str();
        ImVec2 ts = ImGui::CalcTextSize(disp);
        dl->AddText({ p.x + 8.0f, p.y + (sz.y - ts.y) * 0.5f }, T.Text, disp);

        // chevron
        float cx = p.x + sz.x - 12.0f, cy = p.y + sz.y * 0.5f;
        dl->AddTriangleFilled({ cx - 4, cy - 2 }, { cx + 4, cy - 2 }, { cx, cy + 3 }, T.SubText);

        ImGuiID id = ImGui::GetID("##ddpop");
        if (clicked) ImGui::OpenPopupEx(id);

        ImGui::SetNextWindowPos({ p.x, p.y + sz.y + 2.0f });
        ImGui::SetNextWindowSize({ sz.x, 0 });
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4, 4));
        bool changed = false;
        if (ImGui::BeginPopupEx(id, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize))
        {
            for (size_t i = 0; i < options.size(); ++i) {
                const std::string& opt = options[i];
                bool sel = (*val == opt);
                ImGui::PushID((int)i);
                ImVec2 ip = ImGui::GetCursorScreenPos();
                ImVec2 iSz{ sz.x - 8.0f, Style::DropdownH };
                bool ic = ImGui::InvisibleButton("##it", iSz);
                bool ih = ImGui::IsItemHovered();
                ImDrawList* idl = ImGui::GetWindowDrawList();
                if (sel)      idl->AddRectFilled(ip, { ip.x + iSz.x, ip.y + iSz.y }, T.AccentDim, Style::Rounding);
                else if (ih)  idl->AddRectFilled(ip, { ip.x + iSz.x, ip.y + iSz.y }, T.Hover,     Style::Rounding);
                ImVec2 ots = ImGui::CalcTextSize(opt.c_str());
                idl->AddText({ ip.x + 8.0f, ip.y + (iSz.y - ots.y) * 0.5f }, T.Text, opt.c_str());
                if (ic) { *val = opt; changed = true; ImGui::CloseCurrentPopup(); }
                ImGui::PopID();
            }
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
        ImGui::PopID();
        return changed;
    }

    // =========================================================== ColorBtn ==
    inline bool ColorButton(const char* label, ImVec4* col)
    {
        auto& T = Theme();
        ImGui::PushID(label);
        ImVec2 textSz = ImGui::CalcTextSize(label);
        float rowH = ImMax(Style::ColorBtnSz + 4.0f, textSz.y + 4.0f);
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 cMin{ p.x, p.y + (rowH - Style::ColorBtnSz) * 0.5f };
        ImVec2 cMax{ cMin.x + Style::ColorBtnSz, cMin.y + Style::ColorBtnSz };

        bool clicked = ImGui::InvisibleButton("##cb",
            ImVec2(Style::ColorBtnSz + 8.0f + textSz.x, rowH));

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImU32 cu = ImGui::ColorConvertFloat4ToU32(*col);
        dl->AddRectFilled(cMin, cMax, cu, 3.0f);
        dl->AddRect(cMin, cMax, T.Border, 3.0f, 0, 1.0f);
        dl->AddText({ cMax.x + 8.0f, cMin.y + (Style::ColorBtnSz - textSz.y) * 0.5f - 1.0f },
                    T.Text, label);

        ImGuiID id = ImGui::GetID("##cbpop");
        if (clicked) ImGui::OpenPopupEx(id);

        bool changed = false;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        if (ImGui::BeginPopupEx(id, ImGuiWindowFlags_AlwaysAutoResize)) {
            changed = ImGui::ColorPicker4("##picker", (float*)col,
                ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoSmallPreview);
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
        ImGui::PopID();
        return changed;
    }

    // ============================================================ Textbox ==
    inline bool Textbox(const char* label, char* buf, size_t bufSize)
    {
        auto& T = Theme();
        ImGui::PushID(label);
        Label(label);
        float w = ImGui::GetContentRegionAvail().x;
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 sz{ w, Style::TextboxH };

        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, { p.x + sz.x, p.y + sz.y }, T.Input, Style::Rounding);
        dl->AddRect      (p, { p.x + sz.x, p.y + sz.y }, T.Border, Style::Rounding, 0, 1.0f);

        // Use ImGui::InputText for actual editing; transparent frame.
        ImGui::PushStyleColor(ImGuiCol_FrameBg,        ImVec4(0,0,0,0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0,0,0,0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive,  ImVec4(0,0,0,0));
        ImGui::PushStyleColor(ImGuiCol_Border,         ImVec4(0,0,0,0));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 4));
        ImGui::PushItemWidth(w);
        bool changed = ImGui::InputText("##itx", buf, bufSize);
        ImGui::PopItemWidth();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(4);
        ImGui::PopID();
        return changed;
    }

    // ============================================================ Hotkey ==
    inline void Hotkey(const char* label, int* keycode)
    {
        auto& T = Theme();
        ImGui::PushID(label);
        ImVec2 textSz = ImGui::CalcTextSize(label);
        float rowH = ImMax(Style::TextboxH, textSz.y + 4.0f);
        float boxW = 80.0f;
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 boxMin{ p.x + textSz.x + 12.0f, p.y + (rowH - Style::TextboxH) * 0.5f };
        ImVec2 boxMax{ boxMin.x + boxW, boxMin.y + Style::TextboxH };

        // Label first
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddText({ p.x, p.y + (rowH - textSz.y) * 0.5f }, T.Text, label);
        // Box bg
        dl->AddRectFilled(boxMin, boxMax, T.Input, Style::Rounding);
        dl->AddRect      (boxMin, boxMax, T.Border, Style::Rounding, 0, 1.0f);

        // Use existing ImGui::Hotkey (from utils.hpp) for key capture, drawn over our box.
        ImGui::SetCursorScreenPos({ boxMin.x, boxMin.y });
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0,0,0,0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0,0,0,0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0,0,0,0));
        ImGui::Hotkey(keycode, ImVec2(boxW, Style::TextboxH));
        ImGui::PopStyleColor(3);

        // Reserve full row size
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(textSz.x + 12.0f + boxW, rowH));
        ImGui::PopID();
    }

    // =========================================================== Section ==
    // A lighter divider when multiple subsections inside one Groupbox.
    inline void Section(const char* title)
    {
        auto& T = Theme();
        Spacer(2.0f);
        ImVec2 p = ImGui::GetCursorScreenPos();
        float w = ImGui::GetContentRegionAvail().x;
        ImVec2 ts = ImGui::CalcTextSize(title);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddText({ p.x, p.y }, T.Accent, title);
        dl->AddLine({ p.x + ts.x + 6.0f, p.y + ts.y * 0.5f },
                    { p.x + w,           p.y + ts.y * 0.5f }, T.Border, 1.0f);
        ImGui::Dummy(ImVec2(0, ts.y + 4.0f));
    }
}
