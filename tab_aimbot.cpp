#include "gui.h"
#include "settings.h"
#include "gui_colors.h"

void ui::tabs::aimbott(const TabCategory tab)
{
    if (ui::begin_child_left("General", 480))
    {
        static bool keybinds_initialized = false;

        if (!keybinds_initialized) {
            ui::add_keybind("Enable Aimbot", &aimbot.KeyBind, &aimbot.Active);
            keybinds_initialized = true;
        }

        int mode = 2;
        for (auto& entry : keybinds)
            if (entry.key == &aimbot.KeyBind)
                mode = entry.mode;

        static bool aimbot_active = false;
        ui::update_keybind(aimbot.KeyBind, mode, aimbot_active, aimbot.Active);
        ImGui::CheckboxKeybind("Enable Aimbot", &aimbot.Active, &aimbot.KeyBind); 
        ImGui::Checkbox("Enable Prediction", &aimbot.Prediction);
        ImGui::Checkbox("Enable Visible Check", &visuals.IsVisible);
        ImGui::Checkbox("Enable FOV Circle", &aimbot.FovCircle);
       //ImGui::Checkbox("Enable Controller Support", &aimbot.ControllerSupport);
        ImGui::Checkbox("Enable Crosshair", &aimbot.crosshair);
       // ImGui::Checkbox("Enable TriggerBot", &aimbot.TriggerBot);

        ImGui::SliderFloat("FOV", &aimbot.FovSize, 0.0f, 300.0f, "%.1f");
        ImGui::SliderFloat("Aimbot Smoothness", &aimbot.Smooth, 5.0f, 25.0f, "%.1f");
        ImGui::SliderFloat("Max Target Range", &aimbot.AimDistance, 20.0f, 320.0f, "%.1f");


    }
    ImGui::EndChild();

    if (ui::begin_child_right("Settings", 480))
    {
        static bool keybind_enabled = true;
        static int keybind = 0;
        static char input_text[128] = "Custom Label";
        static bool checkbox_picker = false;
        static float checkbox_picker_col[4] = { 1.f,1.f,1.f,1.f };

        static bool keybinds_initialized = false;
        if (!keybinds_initialized) {
            ui::add_keybind("Quick Toggle", &keybind, &keybind_enabled);
            keybinds_initialized = true;
        }
		//ImGui::SliderFloat("Trigger Bot Delay", &aimbot.TriggerDelay, 0.0f, 20.0f, "%.2f ms");
        ImGui::Combo("Crosshair Type", &settings::crosshair_type, settings::crosshair_items, IM_ARRAYSIZE(settings::crosshair_items), 3);
        ImGui::Combo("HitBox", &settings::select, settings::items, IM_ARRAYSIZE(settings::items), 3);

    }
    ImGui::EndChild();
}

void ui::tabs::visualsss(const TabCategory tab)
{
    if (ui::begin_child_left("General", 480))
    {
        ImGui::Checkbox("Enable Visuals", &visuals.active);

        ImGui::Checkbox("Enable ESP", &visuals.box);
        ImGui::Checkbox("Enable Skeleton", &visuals.skeleton);
        ImGui::Checkbox("Curved Skeleton", &visuals.curved_skeleton);
        ImGui::Checkbox("Enable Username", &visuals.name);
        ImGui::Checkbox("Enable Weapon", &visuals.Weapon);
        ImGui::Checkbox("Enable Distance", &visuals.distance);
        ImGui::Checkbox("Enable Tracers", &visuals.tracers);
        ImGui::Checkbox("Enable Team", &visuals.team);
        ImGui::Checkbox("Enabled Rank", &visuals.rank);
        ImGui::Checkbox("Enable Platform", &visuals.platform);
        ImGui::Checkbox("Enable Aim Lines", &visuals.AimLines);
        ImGui::Checkbox("Enable FOV Arrow", &visuals.FOVArrow);
        //ImGui::SliderFloat("Text Size", &visuals.TextSize, 1.5f, 5.0f, "%.1f");
        //ImGui::SliderFloat("Head Box Thickness", &visuals.head_box_tickness, 0.5f, 5.0f, "%.1f");
        // ImGui::SliderFloat("Text Size", &visuals.TextSize, 1.5f, 3.0f, "%.1f");
        // ImGui::Checkbox("Visible Check", &visuals.IsVisible);
    }
    ImGui::EndChild();

    if (ui::begin_child_right("Colors & Settings", 480))
    {
        static bool color_keybind_enabled = true;
        static int color_keybind = 0;
        static char custom_text[128] = "Custom ESP Text";

        static bool color_keybinds_initialized = false;
        if (!color_keybinds_initialized) {
            ui::add_keybind("Color Toggle", &color_keybind, &color_keybind_enabled);
            color_keybinds_initialized = true;
        }

        static const char* box_types[] = { "Normal", "Cornered", "Filled" };
        ImGui::Combo("Box Type", &current_item, box_types, 3);

        static bool enable_visible_box = true;
        ImGui::CheckPicker("Box Color", "Visible Box Color", &enable_visible_box, (float*)&colorss.VisibleBoxColor);

        static bool enable_invisible_box = true;
        ImGui::CheckPicker("Invisible Box Color", "Invisible Box Color", &enable_invisible_box, (float*)&colorss.InvisibleBoxColor);

        static bool enable_skeleton_color = true;
        ImGui::CheckPicker("Skeleton Color", "Skeleton ESP Color", &enable_skeleton_color, (float*)&colorss.VisibleSkeletonColor);

        static bool enable_tracers_color = true;
        ImGui::CheckPicker("Tracers Color", "Tracers ESP Color", &enable_tracers_color, (float*)&colorss.TracersColor); 

		static bool enable_fov_circle_color = true;
		ImGui::CheckPicker("FOV Circle Color", "FOV Circle Color", &enable_fov_circle_color, (float*)&colorss.FovCircleColor);

        ImGui::SliderFloat("Tracers Thickness", &visuals.tracers_tickness, 0.5f, 5.0f, "%.1f");
        ImGui::SliderFloat("Box Thickness", &visuals.box_tickness, 0.5f, 5.0f, "%.1f");
        ImGui::SliderFloat("Skeleton Thickness", &visuals.skeleton_tickness, 0.5f, 5.0f, "%.1f");

        //static bool enable_text_color = true;
        //ImGui::CheckPicker("Text Color", "Text ESP Color", &enable_text_color, (float*)&colorss.TextColor);
        //static bool enable_head_box_color = true;
        //ImGui::CheckPicker("Head Box Color", "Head Box Color", &enable_head_box_color, (float*)&colorss.HeadBoxColor);
        //ImGui::Checkbox("Spinbot", &exploits.spinbot);
        //ImGui::Checkbox("Enable Radar", &radar.radar);
        //ImGui::Checkbox("Radar Cross", &radar.cross);
        //ImGui::Checkbox("Local Player", &radar.local_player);
        //ImGui::SliderFloat("Radar Range", &radar.range, 10.0f, 200.0f, "%.0f");
        //ImGui::SliderInt("Dot Size", &radar.RedDotSize, 1, 10);
        //ImGui::Button("Apply Visual Settings", ImVec2(ImGui::GetContentRegionAvail().x, 30));
    }
    ImGui::EndChild();
}


void ui::tabs::combat(const TabCategory tab)
{
    if (ui::begin_child_left("General", 480))
    {
        //ImGui::Checkbox("Enable Silent Aim", &aimbot.SilentAim);
        ImGui::Checkbox("FOV Changer", &exploits.fov_changer);
        ImGui::SliderFloat("FOV Value", &exploits.fov_value, 60.0f, 150.0f, "%.0f");
        //ImGui::Checkbox("Spinbot", &exploits.spinbot);
    }
    ImGui::EndChild();

    if (ui::begin_child_right("NIGGER", 480))
    {
        ImGui::Text("NO EXPLOITS CUS UR GAY...");
    }
    ImGui::EndChild();
}
