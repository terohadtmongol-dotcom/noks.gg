#pragma once
#include <string>
#include "imgui.h"
#include <windows.h>

inline ImVec2 radarSize = { 200, 200 };
inline ImVec2 radarPos = { 10, 35 };

namespace settings {
    inline int tab = 0;
    inline int sliderint = 150;
    inline int select = 0;
    inline const char* items[3] = { "Head", "Chest", "Pelvis" };

    inline int crosshair_type = 0;
    inline const char* crosshair_items[3] = { "Cross", "Dot", "Normal" };
}

class radar_t {
public:
    int RedDotSize = 3;
    bool radar = false;
    bool cross = false;
    bool local_player = false;
    float range = 50.0f;
};
inline radar_t radar;

class colors_tt {
public:
    ImColor BoxColor = ImColor(255, 0, 0);
    ImColor VisibleBoxColor = ImColor(255, 0, 0);
    ImColor InvisibleBoxColor = ImColor(160, 32, 240); //make it purple
    ImColor VisibleSkeletonColor = ImColor(255, 0, 0);
    ImColor InvisibleSkeletonColor = ImColor(160, 32, 240); //purp
    ImColor TracersColor = ImColor(255, 0, 0);
    ImColor HeadBoxColor = ImColor(255, 0, 0);
    ImColor TextColor = ImColor(211, 3, 252);
    ImColor FovCircleColor = ImColor(255, 0, 0);
    ImColor AimLineColor = ImColor(255, 0, 0);
};
inline colors_tt colorss;

class expoits_t {
public:
    bool fov_changer = false;
    float fov_value = 90.f;
    bool spinbot = false;
};
inline expoits_t exploits;

class visuals_t {
public:
    float box_tickness = 2.5f;
    float skeleton_tickness = 2.5f;
    float tracers_tickness = 2.7f;
    float head_box_tickness = 2.7f;
    float TextSize = 1.5f;
    bool IsVisible = false;
    bool active = true;
    bool AimLines = true;
    bool box = true;
    bool corner = false;
    bool skeleton_joints = false;
    bool skeleton = true;
    bool curved_skeleton = false;
    bool head_box = false;
    bool tracers = true;
    bool name = false;
    bool Weapon = false;
    bool FOVArrow = true;
    bool distance = true;
    bool team = false;
    bool rank = false;
    bool Penis = false;
    bool platform = true;
    bool Watermark = false;
};
inline visuals_t visuals;

inline const char* items[3] = { "Normal", "Cornered", "Filled" };
inline int current_item = 0;

class globals_t {
public:
    HWND window_handle;
    bool show_menu = true;
    bool vsync = false;
    int ScreenWidth;
    int ScreenHeight;
};
inline globals_t globals;

class aimbot_t {
public:
    bool Active = true;
    bool TargetLine = false;
    float AimDistance = 100.0f;
    bool TriggerBot = false;
    bool Prediction = false;
    bool SilentAim = false;
    bool FovCircle = true;
    bool MagicBullet = false;
    bool crosshair = false;
    bool ControllerSupport = false;
    float TriggerDelay = 20.0f;

    float FovSize = 75.f;
    float Smooth = 7.f;
    int Mode = 0;
    int KeyBind = 28;
    int KeyBindMode = 0;
    int GetHitboxBone() {
        switch (settings::select) {
        case 0: return 110;
        case 1: return 66;
        case 2: return 2;
        default: return 110;
        }
    }
};
inline aimbot_t aimbot;

class structs
{
public:
    uintptr_t
        WeaponData,
        UWorld,
        GameInstance,
        GameState,
        LocalPlayer,
        AcknownledgedPawn,
        PlayerState,
        PlayerController,
        RootComponent,
        Mesh,
        PlayerArray,
        LocalWeapon,
        cameraIDK,
        LocalVehicle;

    std::string Platform;
    int32_t AmmoCount;
    int TeamIndex,
        PlayerArraySize,
        player_count;
};
inline structs CachePointers;

class entity {
public:
    uintptr_t
        entity,
        skeletal_mesh,
        root_component,
        player_state;

    char IgnoreDeads;
    int team_index, kills;
    char team_number;
    float lastrendertime;
    bool is_visible;
    std::string platform;
};