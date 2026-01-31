#pragma once
#include <imgui.h>

namespace ui
{
    namespace colors
    {
        // 🖤 Base backgrounds (almost black)
        inline ImVec4 background = ImColor(10, 10, 10, 235);
        inline ImVec4 background_dark = ImColor(6, 6, 6, 235);
        inline ImVec4 background_light = ImColor(18, 18, 18, 235);

        inline ImVec4 top_color = ImColor(14, 14, 14, 255);
        inline ImVec4 bottom_color = ImColor(8, 8, 8, 255);
        inline ImVec4 tab_hover = ImColor(255, 40, 40, 120); // neon glow hover

        inline ImVec4 sidebar_top = ImColor(12, 12, 12, 255);
        inline ImVec4 sidebar_bottom = ImColor(8, 8, 8, 255);

        // ✨ Outlines
        inline ImVec4 outline = ImColor(255, 40, 40, 40);
        inline ImVec4 outline_inner = ImColor(255, 40, 40, 80);

        // 🔴 Main neon accent
        inline ImVec4 main = ImColor(255, 35, 35, 255); // PURE NEON RED
        inline ImVec4 text = ImColor(245, 245, 245, 255);
        inline ImVec4 text_disabled = ImColor(140, 80, 80, 255);

        namespace child
        {
            inline ImVec4 top_background = colors::background_dark;
            inline ImVec4 bottom_background = colors::background_dark;
            inline ImVec4 outline = ImColor(255, 40, 40, 25);
        };

        namespace checkbox
        {
            inline ImVec4 circle_inactive = ImColor(40, 10, 10, 255);
            inline ImVec4 background = ImColor(14, 14, 14, 255);
            inline ImVec4 outline_background = ImColor(255, 40, 40, 40);
            inline float rounding = 6;
        }

        namespace slider
        {
            inline ImVec4 background = ImColor(14, 14, 14, 255);
            inline ImVec4 outline_background = ImColor(255, 40, 40, 40);
            inline ImVec4 grabber = ImColor(255, 50, 50, 255);
        }

        namespace combo
        {
            inline ImVec4 background = ImColor(14, 14, 14, 255);
            inline ImVec4 outline_background = ImColor(255, 40, 40, 40);
        }

        namespace keybind
        {
            inline ImVec4 background = ImColor(14, 14, 14, 255);
            inline ImVec4 outline_background = ImColor(255, 40, 40, 40);
        }

        namespace button
        {
            inline ImVec4 background = ImColor(20, 10, 10, 255);
            inline ImVec4 background_light = ImColor(255, 40, 40, 80); // glow on hover
            inline ImVec4 outline_background = ImColor(255, 40, 40, 60);
        }

        namespace input
        {
            inline ImVec4 background = ImColor(16, 12, 12, 255);
            inline ImVec4 background_light = ImColor(255, 40, 40, 60);
            inline ImVec4 outline_background = ImColor(255, 40, 40, 60);
        }

        namespace picker
        {
            inline ImVec4 background = ImColor(14, 14, 14, 255);
            inline ImVec4 outline_background = ImColor(255, 40, 40, 60);
        }
    };
};

