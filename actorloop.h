#define IMGUI_DEFINE_MATH_OPERATORS
#define NOMINMAX

// D3DX11 headers are deprecated and no longer included in modern Windows SDK
// #include <D3DX11core.h>
// #include <D3DX11tex.h>
#include <d3d9types.h>
#include <Uxtheme.h>
#include <algorithm>
#include <dwmapi.h>
#include <D3D11.h>
#include <stdio.h>
#include <thread>
#include <string>
#include <vector>
#include <cfloat>
#include <cmath>
#include <mutex>
#include <chrono>
#include <intrin.h>

#define __ROL8__(value, count) _rotl64(value, count)

#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "imgui_internal.h"
#include "imgui.h"
#include "offsets.h"
#include "drawing.h"
#include "driver.h"
#include "sdk.h"
#include "settings.h"
#include "gui.h"

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

std::mutex base;
std::vector<entity> entity_list;
std::vector<entity> temporary_entity_list;
float     TargetDistance = FLT_MAX;
uintptr_t TargetEntity = NULL;
uintptr_t DesyncTargetEntity = NULL;
static uintptr_t lockedTarget = NULL;
static bool wasKeyPressed = false;

// Global variables for the new aimbot keybind system
static bool aimbot_keybind_enabled = false;
static int aimbot_key = 0;

// Catmull-Rom Spline function for curved skeleton
std::vector<ImVec2> GetCatmullRomSpline(const std::vector<ImVec2>& controlPoints, int segments)
{
    std::vector<ImVec2> spline;
    if (controlPoints.size() < 2)
        return spline;

    // Duplicate the endpoints to better handle endpoints.
    std::vector<ImVec2> pts;
    pts.push_back(controlPoints.front());
    pts.insert(pts.end(), controlPoints.begin(), controlPoints.end());
    pts.push_back(controlPoints.back());

    // For each segment between pts[i] and pts[i+1], interpolate using pts[i-1], pts[i], pts[i+1], pts[i+2]
    for (size_t i = 1; i < pts.size() - 2; i++)
    {
        for (int j = 0; j < segments; j++)
        {
            float t = j / (float)segments;
            float t2 = t * t;
            float t3 = t2 * t;
            ImVec2 p0 = pts[i - 1];
            ImVec2 p1 = pts[i];
            ImVec2 p2 = pts[i + 1];
            ImVec2 p3 = pts[i + 2];

            ImVec2 point;
            point.x = 0.5f * ((2 * p1.x) + (-p0.x + p2.x) * t + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * t2 + (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * t3);
            point.y = 0.5f * ((2 * p1.y) + (-p0.y + p2.y) * t + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * t2 + (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * t3);
            spline.push_back(point);
        }
    }
    // Ensure the last control point is added.
    spline.push_back(pts[pts.size() - 2]);
    return spline;
}
static bool aimbot_active = false;

struct AimLineAnimation {
    ImVec2 current_target{ 0, 0 };
    ImVec2 target_position{ 0, 0 };
    float fade_alpha = 0.0f;
    float line_thickness = 1.0f;
    bool is_active = false;
    bool was_shooting = false;
    float shooting_animation_time = 0.0f;

    void update(float delta_time, bool should_show, const ImVec2& new_target, bool is_shooting = false) {
        if (should_show) {
            target_position = new_target;
            is_active = true;
            fade_alpha = std::min(fade_alpha + delta_time * 5.0f, 1.0f);
            if (is_shooting && !was_shooting) {
                shooting_animation_time = 0.5f;
            }
            was_shooting = is_shooting;

            if (shooting_animation_time > 0.0f) {
                shooting_animation_time -= delta_time;
                float pulse = sin(shooting_animation_time * 15.0f) * 0.5f + 0.5f;
                line_thickness = 1.5f + pulse * 2.0f;
            }
            else {
                line_thickness = std::min(line_thickness + delta_time * 4.0f, 2.0f);
            }
        }
        else {
            fade_alpha = std::max(fade_alpha - delta_time * 8.0f, 0.0f);
            line_thickness = std::max(line_thickness - delta_time * 6.0f, 1.0f);
            shooting_animation_time = 0.0f;
            if (fade_alpha <= 0.0f) {
                is_active = false;
            }
        }
        const float lerp_speed = 15.0f;
        float lerp_factor = 1.0f - exp(-lerp_speed * delta_time);
        current_target.x += (target_position.x - current_target.x) * lerp_factor;
        current_target.y += (target_position.y - current_target.y) * lerp_factor;
    }
};
static AimLineAnimation aim_line_anim{};

std::string get_weapon_name(uintptr_t current_actor) {
    if (!current_actor) return "No Item";

    uintptr_t current_weapon = Kernel->read<uintptr_t>(current_actor + CURRENT_WEAPON);
    if (!current_weapon) return "No Item";

    uintptr_t weapon_data = Kernel->read<uintptr_t>(current_weapon + WEAPON_DATA);
    if (!weapon_data) return "No Item";

    uintptr_t item_name = Kernel->read<uintptr_t>(weapon_data + ITEM_NAME);
    if (!item_name) return "No Item";

    uintptr_t fdata = Kernel->read<uintptr_t>(item_name + 0x20);
    int flength = Kernel->read<int>(item_name + 0x28);

    if (flength > 0 && flength < 50) {
        wchar_t* weapon_buffer = new wchar_t[flength];
        Kernel->read_physical((void*)fdata, (PVOID)weapon_buffer, flength * sizeof(wchar_t));
        std::wstring wstr_buf(weapon_buffer);
        std::string weapon_name(wstr_buf.begin(), wstr_buf.end());
        delete[] weapon_buffer;
        if (!weapon_name.empty()) {
            return weapon_name;
        }
    }
    return "No Item";
}

std::string get_rank_name(int tier)
{
    switch (tier)
    {
    case 0: return "Bronze 1";
    case 1: return "Bronze 2";
    case 2: return "Bronze 3";
    case 3: return "Silver 1";
    case 4: return "Silver 2";
    case 5: return "Silver 3";
    case 6: return "Gold 1";
    case 7: return "Gold 2";
    case 8: return "Gold 3";
    case 9: return "Platinum 1";
    case 10: return "Platinum 2";
    case 11: return "Platinum 3";
    case 12: return "Diamond 1";
    case 13: return "Diamond 2";
    case 14: return "Diamond 3";
    case 15: return "Elite";
    case 16: return "Champion";
    case 17: return "Unreal";
    default: return "Unranked";
    }
}

ImVec4 get_rank_color(int tier)
{
    switch (tier)
    {
    case 0: return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    case 1:
    case 2: return ImVec4(0.902f, 0.580f, 0.227f, 1.0f);
    case 3:
    case 4:
    case 5: return ImVec4(0.843f, 0.843f, 0.843f, 1.0f);
    case 6:
    case 7:
    case 8: return ImVec4(1.0f, 0.871f, 0.0f, 1.0f);
    case 9:
    case 10:
    case 11: return ImVec4(0.0f, 0.7f, 0.7f, 1.0f);
    case 12:
    case 13:
    case 14: return ImVec4(0.1686f, 0.3294f, 0.8235f, 1.0f);
    case 15: return ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
    case 16: return ImVec4(1.0f, 0.6f, 0.0f, 1.0f);
    case 17: return ImVec4(0.6f, 0.0f, 0.6f, 1.0f);
    default: return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

bool IsBot(uintptr_t player_state)
{
    uintptr_t username_component = Kernel->read<uintptr_t>(player_state + USERNAME_COMPONENT);
    return (username_component == 0 || username_component == NULL);
}

std::string get_platform(uintptr_t player_state)
{
    if (IsBot(player_state)) {
        return "";
    }

    uintptr_t platform_ptr = Kernel->read<uintptr_t>(player_state + PLATFORM);
    if (!platform_ptr) return "";

    wchar_t platform[64];
    Kernel->read_physical((PVOID)platform_ptr, (size_t*)platform, sizeof(platform));
    std::wstring platform_wstr(platform);
    std::string platform_str(platform_wstr.begin(), platform_wstr.end());

    if (platform_str == "WIN") return "Windows";
    else if (platform_str == "PSN" || platform_str == "PS5") return "PlayStation";
    else if (platform_str == "XBL" || platform_str == "XSX" || platform_str == "XSS") return "Xbox";
    else if (platform_str == "SWT") return "Switch";
    else if (platform_str == "AND") return "Android";
    else if (platform_str == "IOS") return "iOS";
    else return platform_str;
}

static inline float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(v, hi));
}
static inline ImU32 AdjustAlpha(ImU32 col, float alpha01) {
    ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
    c.w = clampf(alpha01, 0.0f, 1.0f);
    return ImGui::ColorConvertFloat4ToU32(c);
}

static inline float AlphaFromThickness(float t) { return clampf(t / 10.0f, 0.0f, 1.0f); }
static inline float StrokeFromThickness(float t) { return clampf(t, 0.5f, 10.0f); }
static inline float TextScaleFromThickness(float t) { return clampf(t, 0.5f, 3.0f); }

bool memory_event(fvector newpos)
{
    Kernel->write<fvector>(CachePointers.PlayerController + RotationInput, newpos);
    return true;
}

fvector GetLocation(fvector Location)
{
    fvector Loc = fvector(Location.x, Location.y, Location.z);
    return Loc;
}

fvector CalcRotation(fvector& zaz, fvector& daz) {
    fvector dalte = zaz - daz;
    fvector ongle;
    float hpm = sqrtf(dalte.x * dalte.x + dalte.y * dalte.y);
    ongle.y = atan(dalte.y / dalte.x) * 57.295779513082f;
    ongle.x = (atan(dalte.z / hpm) * 57.295779513082f) * -1.f;
    if (dalte.x >= 0.f) ongle.y += 180.f;
    return ongle;
}

bool IsVisible(uintptr_t mesh)
{
    auto Seconds = Kernel->read<double>(CachePointers.UWorld + 0x190);
    auto LastRenderTime = Kernel->read<float>(mesh + 0x32C);
    return Seconds - LastRenderTime <= 0.06f;
}

void memory_move(fvector head3d)
{
    fvector2d head2d = game_helper.ProjectWorldToScreen(head3d);

    if (aimbot.Mode == 0) {

        fvector2d target{};
        const float screencx = static_cast<float>(globals.ScreenWidth) * 0.5f;
        const float screency = static_cast<float>(globals.ScreenHeight) * 0.5f;

        float deltaX = 0.0f;
        float deltaY = 0.0f;

        if (head2d.x != 0) {
            if (head2d.x > screencx) {
                deltaX = -(screencx - head2d.x);
            }
            else if (head2d.x < screencx) {
                deltaX = head2d.x - screencx;
            }
        }

        if (head2d.y != 0) {
            if (head2d.y > screency) {
                deltaY = -(screency - head2d.y);
            }
            else if (head2d.y < screency) {
                deltaY = head2d.y - screency;
            }
        }

        float adjustedSmooth = aimbot.Smooth + 3.0f;
        if (adjustedSmooth < 4.0f) adjustedSmooth = 4.0f;
        if (adjustedSmooth > 23.0f) adjustedSmooth = 23.0f;

        float baseSmooth = adjustedSmooth;

        float distance = sqrtf(deltaX * deltaX + deltaY * deltaY);
        float distanceMultiplier = 1.0f;
        if (distance > 0.0f) {
            if (distance < 50.0f) {
                distanceMultiplier = 0.6f + (50.0f - distance) / 100.0f;
            }
            else if (distance > 100.0f) {
                distanceMultiplier = 1.3f + (distance - 100.0f) / 500.0f;
                if (distanceMultiplier > 2.0f) distanceMultiplier = 2.0f;
            }
        }
        float effectiveSmooth = baseSmooth * distanceMultiplier;
        target.x = deltaX / effectiveSmooth;
        target.y = deltaY / effectiveSmooth;
        static fvector2d lastTarget = { 0.0f, 0.0f };
        static fvector2d velocity = { 0.0f, 0.0f };
        static fvector2d acceleration = { 0.0f, 0.0f };

        float dynamicSmoothFactor = 0.4f / (adjustedSmooth * 0.1f + 0.5f);
        if (dynamicSmoothFactor > 0.4f) dynamicSmoothFactor = 0.4f;
        if (dynamicSmoothFactor < 0.05f) dynamicSmoothFactor = 0.05f;

        fvector2d targetVelocity = {
            (target.x - lastTarget.x) * dynamicSmoothFactor,
            (target.y - lastTarget.y) * dynamicSmoothFactor
        };

        acceleration.x = (targetVelocity.x - velocity.x) * 0.3f;
        acceleration.y = (targetVelocity.y - velocity.y) * 0.3f;

        velocity.x = velocity.x * 0.85f + acceleration.x;
        velocity.y = velocity.y * 0.85f + acceleration.y;

        target.x = lastTarget.x + (target.x - lastTarget.x) * dynamicSmoothFactor + velocity.x * 0.4f;
        target.y = lastTarget.y + (target.y - lastTarget.y) * dynamicSmoothFactor + velocity.y * 0.4f;

        lastTarget = target;
        float maxMovement = 30.0f + (distance / 20.0f);
        if (maxMovement > 60.0f) maxMovement = 60.0f;

        target.x = clampf(target.x, -maxMovement, maxMovement);
        target.y = clampf(target.y, -maxMovement, maxMovement);
        if (target.x + screencx > screencx * 2) target.x = 0;
        if (target.x + screencx < 0) target.x = 0;
        if (target.y + screency > screency * 2) target.y = 0;
        if (target.y + screency < 0) target.y = 0;

        float sensitivityScale = 2.0f + (adjustedSmooth * 0.8f);
        memory_event(fvector(-target.y / sensitivityScale, target.x / sensitivityScale, 0.0f));
    }
}

inline uint64_t decryptUWorld(uint64_t world)
{
    return (world ^ 0xFFFFFFFF30B9BBF9);
}

void cache_loop() {
    temporary_entity_list.clear();
    std::lock_guard<std::mutex> lock(base);
    uintptr_t encryptedUWorld = Kernel->read<uintptr_t>(base_address + UWORLD);
    CachePointers.UWorld = decryptUWorld(encryptedUWorld);
    CachePointers.GameInstance = Kernel->read<uintptr_t>(CachePointers.UWorld + GAME_INSTANCE);
    CachePointers.LocalPlayer = Kernel->read<uintptr_t>(Kernel->read<uintptr_t>(CachePointers.GameInstance + LOCAL_PLAYERS));
    CachePointers.PlayerController = Kernel->read<uintptr_t>(CachePointers.LocalPlayer + PLAYER_CONTROLLER);
    CachePointers.AcknownledgedPawn = Kernel->read<uintptr_t>(CachePointers.PlayerController + ACKNOWLEDGED_PAWN);
    CachePointers.Mesh = CachePointers.AcknownledgedPawn ? Kernel->read<uintptr_t>(CachePointers.AcknownledgedPawn + MESH) : 0;
    CachePointers.RootComponent = CachePointers.AcknownledgedPawn ? Kernel->read<uintptr_t>(CachePointers.AcknownledgedPawn + ROOT_COMPONENT) : 0;
    CachePointers.GameState = Kernel->read<uintptr_t>(CachePointers.UWorld + GAME_STATE);
    CachePointers.PlayerArray = Kernel->read<uintptr_t>(CachePointers.GameState + PLAYER_ARRAY);
    CachePointers.PlayerArraySize = Kernel->read<int>(CachePointers.GameState + (PLAYER_ARRAY + sizeof(uintptr_t)));
    CachePointers.cameraIDK = Kernel->read<uintptr_t>(CachePointers.PlayerController + PLAYERCAMERAMANAGER);
    CachePointers.TeamIndex = 0;
    for (int i = 0; i < CachePointers.PlayerArraySize; ++i) {
        uintptr_t ps = Kernel->read<uintptr_t>(CachePointers.PlayerArray + i * sizeof(uintptr_t));
        if (!ps) continue;
        uintptr_t pawn_private = Kernel->read<uintptr_t>(ps + PAWN_PRIVATE);
        if (pawn_private == CachePointers.AcknownledgedPawn) {
            CachePointers.TeamIndex = Kernel->read<char>(ps + TEAM_INDEX);
            break;
        }
    }
    entity_list.clear();
    entity_list = temporary_entity_list;
}

void render_crosshair() {
    if (!aimbot.crosshair) return;

    ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
    ImVec2 screen_center(globals.ScreenWidth / 2.0f, globals.ScreenHeight / 2.0f);
    ImU32 crosshair_color = IM_COL32(255, 255, 255, 255);
    float size = 8.0f;
    float thickness = 1.5f;

    switch (settings::crosshair_type) {
    case 0:
    {
        draw_list->AddLine(
            ImVec2(screen_center.x - size, screen_center.y),
            ImVec2(screen_center.x + size, screen_center.y),
            crosshair_color, thickness
        );
        draw_list->AddLine(
            ImVec2(screen_center.x, screen_center.y - size),
            ImVec2(screen_center.x, screen_center.y + size),
            crosshair_color, thickness
        );
        break;
    }
    case 1:
    {
        draw_list->AddCircleFilled(screen_center, size * 0.3f, crosshair_color);
        draw_list->AddCircle(screen_center, size * 0.3f, IM_COL32(0, 0, 0, 150), 12, thickness * 0.5f);
        break;
    }
    case 2:
    {
        float gap = size * 0.5f;
        draw_list->AddLine(
            ImVec2(screen_center.x, screen_center.y - size),
            ImVec2(screen_center.x, screen_center.y - gap),
            crosshair_color, thickness
        );
        draw_list->AddLine(
            ImVec2(screen_center.x, screen_center.y + gap),
            ImVec2(screen_center.x, screen_center.y + size),
            crosshair_color, thickness
        );
        draw_list->AddLine(
            ImVec2(screen_center.x - size, screen_center.y),
            ImVec2(screen_center.x - gap, screen_center.y),
            crosshair_color, thickness
        );
        draw_list->AddLine(
            ImVec2(screen_center.x + gap, screen_center.y),
            ImVec2(screen_center.x + size, screen_center.y),
            crosshair_color, thickness
        );
        break;
    }
    }
}

void actor_loop() {
    ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
    uintptr_t game_state = Kernel->read<uintptr_t>(CachePointers.UWorld + GAME_STATE);
    uintptr_t player_array = Kernel->read<uintptr_t>(game_state + PLAYER_ARRAY);
    CachePointers.player_count = Kernel->read<int>(game_state + (PLAYER_ARRAY + sizeof(uintptr_t)));

    bool isAimbotKeyHeld = (GetAsyncKeyState(aimbot.KeyBind) & 0x8000) != 0;
    bool isRightMousePressed = GetAsyncKeyState(VK_RBUTTON) & 0x8000;

    static auto last_time = std::chrono::high_resolution_clock::now();
    auto current_time = std::chrono::high_resolution_clock::now();
    float delta_time = std::chrono::duration<float>(current_time - last_time).count();
    last_time = current_time;

    ImVec2 screen_center(globals.ScreenWidth / 2.0f, globals.ScreenHeight / 2.0f);
    ImVec2 my_position(globals.ScreenWidth / 2.0f, globals.ScreenHeight - 0.0f);

    ImVec2 closest_target_pos{ 0, 0 };
    float closest_distance = FLT_MAX;
    bool target_found = false;
    bool is_shooting = false;

    if (!isAimbotKeyHeld && wasKeyPressed) {
        lockedTarget = NULL;
    }
    wasKeyPressed = isAimbotKeyHeld;

    for (int i = 0; i < CachePointers.player_count; i++) {
        uintptr_t player_state = Kernel->read<uintptr_t>(player_array + i * sizeof(uintptr_t));
        if (!player_state) continue;
        uintptr_t current_actor = Kernel->read<uintptr_t>(player_state + PAWN_PRIVATE);
        if (!current_actor) continue;
        uintptr_t skeletalmesh = Kernel->read<uintptr_t>(current_actor + MESH);
        if (!skeletalmesh) continue;
        if (current_actor == CachePointers.AcknownledgedPawn) {
            continue;
        }
        fvector head3d = game_helper.getsocketlocation(skeletalmesh, 110);
        fvector2d head2d = game_helper.ProjectWorldToScreen(fvector(head3d.x, head3d.y, head3d.z + 20));
        fvector bottom3d = game_helper.getsocketlocation(skeletalmesh, 0);
        fvector2d bottom2d = game_helper.ProjectWorldToScreen(bottom3d);
        fvector2d head_box = game_helper.ProjectWorldToScreen(fvector(head3d.x, head3d.y, head3d.z + 15));
        float  distance = camera_postion.location.distance(bottom3d) / 100.f;
        float  box_height = fabsf(head2d.y - bottom2d.y);
        float  box_width = box_height * 0.40f;
        fvector  root_bone = game_helper.getsocketlocation(skeletalmesh, 0);
        fvector2d root_box = game_helper.ProjectWorldToScreen(fvector(root_bone.x, root_bone.y, root_bone.z - 10));
        const float halfWidth = box_width * 0.5f;
        ImVec2 topLeft(head_box.x - halfWidth, head_box.y);
        ImVec2 bottomRight(root_box.x + halfWidth, root_box.y);
        bool withinAimDistance = (distance <= aimbot.AimDistance);

        // Magic bullet - only works when aimbot is active AND key is held
        if (aimbot.MagicBullet && aimbot.Active && isAimbotKeyHeld && withinAimDistance) {
            fvector targetPosition = game_helper.getsocketlocation(skeletalmesh, aimbot.GetHitboxBone());
            fvector cameraLocation = camera_postion.location;
            auto currentweapon = Kernel->read<uintptr_t>(CachePointers.AcknownledgedPawn + CURRENT_WEAPON);
            fvector weaponLocation = camera_postion.location;
            fvector direction = {
            targetPosition.x - weaponLocation.x,
            targetPosition.y - weaponLocation.y,
            targetPosition.z - weaponLocation.z
            };
            Kernel->write<fvector>(currentweapon + 0x1048, direction);
            Kernel->write<fvector>(currentweapon + 0x1060, direction);
            Kernel->write<fvector>(currentweapon + 0x1078, direction);
        }

        // Aimbot - only works when active AND key is held
        if (aimbot.Active && isAimbotKeyHeld && withinAimDistance) {
            // Use the selected bone from settings
            fvector head3d_aim = game_helper.getsocketlocation(skeletalmesh, aimbot.GetHitboxBone());
            fvector2d head2d_aim = game_helper.ProjectWorldToScreen(head3d_aim);
            const float screencx = static_cast<float>(globals.ScreenWidth) * 0.5f;
            const float screency = static_cast<float>(globals.ScreenHeight) * 0.5f;
            float crossDist = static_cast<float>(get_cross_distance(head2d_aim.x, head2d_aim.y, screencx, screency));
            float fovRadius = aimbot.FovSize * 1.0f;
            bool canAim = true;

            // Visibility check
            if (visuals.IsVisible) {
                canAim = IsVisible(skeletalmesh);
            }

            if (lockedTarget != NULL) {
                if (current_actor == lockedTarget && canAim) {
                    ImGui::GetBackgroundDrawList()->AddCircle(ImVec2((float)head2d_aim.x, (float)head2d_aim.y), 4.0f, IM_COL32(255, 0, 0, 255));
                    ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2((float)head2d_aim.x, (float)head2d_aim.y), 3.0f, IM_COL32(255, 255, 255, 255));
                    memory_move(head3d_aim);
                    if (isRightMousePressed) {
                        is_shooting = true;
                        target_found = true;
                        closest_target_pos = ImVec2(head2d_aim.x, head2d_aim.y);
                    }
                }
            }
            else {
                if (head2d_aim.x > 0 && head2d_aim.y > 0 && crossDist <= fovRadius && canAim) {
                    if (crossDist < closest_distance) {
                        closest_distance = crossDist;
                        if (isRightMousePressed) {
                            closest_target_pos = ImVec2(head2d_aim.x, head2d_aim.y);
                            target_found = true;
                        }
                    }

                    lockedTarget = current_actor;
                    ImGui::GetBackgroundDrawList()->AddCircle(ImVec2((float)head2d_aim.x, (float)head2d_aim.y), 4.0f, IM_COL32(0, 255, 0, 255));
                    ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2((float)head2d_aim.x, (float)head2d_aim.y), 3.0f, IM_COL32(255, 255, 255, 255));
                    memory_move(head3d_aim);
                    if (isRightMousePressed) {
                        is_shooting = true;
                    }
                }
            }
        }

        bool isPlayerVisible = IsVisible(skeletalmesh);

        if (visuals.active && visuals.box)
        {
            ImVec2 tl = topLeft;
            ImVec2 br = bottomRight;

            auto finite = [](const ImVec2& p) { return std::isfinite(p.x) && std::isfinite(p.y); };
            if (!finite(tl) || !finite(br))
                continue;

            if (tl.x > br.x) std::swap(tl.x, br.x);
            if (tl.y > br.y) std::swap(tl.y, br.y);

            const ImVec2 screen = ImGui::GetIO().DisplaySize;
            tl.x = std::clamp(tl.x, 0.0f, screen.x - 1.0f);
            tl.y = std::clamp(tl.y, 0.0f, screen.y - 1.0f);
            br.x = std::clamp(br.x, 0.0f, screen.x - 1.0f);
            br.y = std::clamp(br.y, 0.0f, screen.y - 1.0f);

            float bw = br.x - tl.x;
            float bh = br.y - tl.y;
            if (bw < 2.0f || bh < 2.0f || bw > screen.x * 1.5f || bh > screen.y * 1.5f)
                continue;

            tl.x = IM_FLOOR(tl.x) + 0.5f;
            tl.y = IM_FLOOR(tl.y) + 0.5f;
            br.x = IM_FLOOR(br.x) + 0.5f;
            br.y = IM_FLOOR(br.y) + 0.5f;

            float box_thickness = StrokeFromThickness(visuals.box_tickness);
            box_thickness = std::clamp(box_thickness, 1.0f, 6.0f);

            ImU32 box_color = isPlayerVisible ? colorss.VisibleBoxColor : colorss.InvisibleBoxColor;

            if (current_item == 0)
            {
                draw_list->AddRect(tl, br, box_color, 0.0f, 0, box_thickness);
            }
            else if (current_item == 1)
            {
                drawing::DrawCornerBox(draw_list, tl, br, box_color, box_thickness);
            }
            else if (current_item == 2)
            {
                drawing::DrawFilledBox(draw_list, tl, br, box_color, box_thickness);
            }
        }
        if (visuals.active && visuals.skeleton) {
            float sk_thickness = StrokeFromThickness(visuals.skeleton_tickness);

            ImU32 sk_color = isPlayerVisible ? colorss.VisibleSkeletonColor : colorss.InvisibleSkeletonColor;

            fvector head3d = game_helper.getsocketlocation(skeletalmesh, 110);
            fvector neck3d = game_helper.getsocketlocation(skeletalmesh, 67);
            fvector chest3d = game_helper.getsocketlocation(skeletalmesh, 66);
            fvector spine3d = game_helper.getsocketlocation(skeletalmesh, 3);
            fvector pelvis3d = game_helper.getsocketlocation(skeletalmesh, 2);

            fvector left_shoulder3d = game_helper.getsocketlocation(skeletalmesh, 9);
            fvector left_elbow3d = game_helper.getsocketlocation(skeletalmesh, 10);
            fvector left_hand3d = game_helper.getsocketlocation(skeletalmesh, 11);

            fvector right_shoulder3d = game_helper.getsocketlocation(skeletalmesh, 38);
            fvector right_elbow3d = game_helper.getsocketlocation(skeletalmesh, 39);
            fvector right_hand3d = game_helper.getsocketlocation(skeletalmesh, 40);

            fvector left_hip3d = game_helper.getsocketlocation(skeletalmesh, 71);
            fvector left_knee3d = game_helper.getsocketlocation(skeletalmesh, 72);
            fvector left_foot3d = game_helper.getsocketlocation(skeletalmesh, 75);

            fvector right_hip3d = game_helper.getsocketlocation(skeletalmesh, 78);
            fvector right_knee3d = game_helper.getsocketlocation(skeletalmesh, 79);
            fvector right_foot3d = game_helper.getsocketlocation(skeletalmesh, 82);

            fvector2d head2d = game_helper.ProjectWorldToScreen(head3d);
            fvector2d neck2d = game_helper.ProjectWorldToScreen(neck3d);
            fvector2d chest2d = game_helper.ProjectWorldToScreen(chest3d);
            fvector2d spine2d = game_helper.ProjectWorldToScreen(spine3d);
            fvector2d pelvis2d = game_helper.ProjectWorldToScreen(pelvis3d);

            fvector2d left_shoulder2d = game_helper.ProjectWorldToScreen(left_shoulder3d);
            fvector2d left_elbow2d = game_helper.ProjectWorldToScreen(left_elbow3d);
            fvector2d left_hand2d = game_helper.ProjectWorldToScreen(left_hand3d);

            fvector2d right_shoulder2d = game_helper.ProjectWorldToScreen(right_shoulder3d);
            fvector2d right_elbow2d = game_helper.ProjectWorldToScreen(right_elbow3d);
            fvector2d right_hand2d = game_helper.ProjectWorldToScreen(right_hand3d);

            fvector2d left_hip2d = game_helper.ProjectWorldToScreen(left_hip3d);
            fvector2d left_knee2d = game_helper.ProjectWorldToScreen(left_knee3d);
            fvector2d left_foot2d = game_helper.ProjectWorldToScreen(left_foot3d);

            fvector2d right_hip2d = game_helper.ProjectWorldToScreen(right_hip3d);
            fvector2d right_knee2d = game_helper.ProjectWorldToScreen(right_knee3d);
            fvector2d right_foot2d = game_helper.ProjectWorldToScreen(right_foot3d);

            auto isValidBone = [](const fvector2d& bone) -> bool {
                return bone.x != 0 && bone.y != 0 &&
                    bone.x > -300 && bone.x < globals.ScreenWidth + 300 &&
                    bone.y > -300 && bone.y < globals.ScreenHeight + 300;
                };

            if (visuals.curved_skeleton) {
                // Curved skeleton mode using Catmull-Rom splines
                ImColor outlineColor = ImColor(0, 0, 0, 255);
                float outlineThickness = sk_thickness + 1.0f;

                // Compute shoulder center for better arm curves
                ImVec2 centerShoulders((left_shoulder2d.x + right_shoulder2d.x) / 2.0f,
                    (left_shoulder2d.y + right_shoulder2d.y) / 2.0f);

                // Left arm: center -> LShoulder -> LElbow -> LHand
                std::vector<ImVec2> leftArmChain;
                leftArmChain.push_back(centerShoulders);
                if (isValidBone(left_shoulder2d)) leftArmChain.push_back(ImVec2(left_shoulder2d.x, left_shoulder2d.y));
                if (isValidBone(left_elbow2d)) leftArmChain.push_back(ImVec2(left_elbow2d.x, left_elbow2d.y));
                if (isValidBone(left_hand2d)) leftArmChain.push_back(ImVec2(left_hand2d.x, left_hand2d.y));

                // Right arm: center -> RShoulder -> RElbow -> RHand
                std::vector<ImVec2> rightArmChain;
                rightArmChain.push_back(centerShoulders);
                if (isValidBone(right_shoulder2d)) rightArmChain.push_back(ImVec2(right_shoulder2d.x, right_shoulder2d.y));
                if (isValidBone(right_elbow2d)) rightArmChain.push_back(ImVec2(right_elbow2d.x, right_elbow2d.y));
                if (isValidBone(right_hand2d)) rightArmChain.push_back(ImVec2(right_hand2d.x, right_hand2d.y));

                // Left leg: Pelvis -> LHip -> LKnee -> LFoot
                std::vector<ImVec2> leftLegChain;
                if (isValidBone(pelvis2d)) leftLegChain.push_back(ImVec2(pelvis2d.x, pelvis2d.y));
                if (isValidBone(left_hip2d)) leftLegChain.push_back(ImVec2(left_hip2d.x, left_hip2d.y));
                if (isValidBone(left_knee2d)) leftLegChain.push_back(ImVec2(left_knee2d.x, left_knee2d.y));
                if (isValidBone(left_foot2d)) leftLegChain.push_back(ImVec2(left_foot2d.x, left_foot2d.y));

                // Right leg: Pelvis -> RHip -> RKnee -> RFoot
                std::vector<ImVec2> rightLegChain;
                if (isValidBone(pelvis2d)) rightLegChain.push_back(ImVec2(pelvis2d.x, pelvis2d.y));
                if (isValidBone(right_hip2d)) rightLegChain.push_back(ImVec2(right_hip2d.x, right_hip2d.y));
                if (isValidBone(right_knee2d)) rightLegChain.push_back(ImVec2(right_knee2d.x, right_knee2d.y));
                if (isValidBone(right_foot2d)) rightLegChain.push_back(ImVec2(right_foot2d.x, right_foot2d.y));

                // Spine: Neck -> Pelvis
                std::vector<ImVec2> spineChain;
                if (isValidBone(neck2d)) spineChain.push_back(ImVec2(neck2d.x, neck2d.y));
                if (isValidBone(pelvis2d)) spineChain.push_back(ImVec2(pelvis2d.x, pelvis2d.y));

                // Collect all chains to draw
                std::vector<std::vector<ImVec2>> chainsToDraw = { leftArmChain, rightArmChain, leftLegChain, rightLegChain, spineChain };

                // For each chain, generate and draw a Catmull-Rom spline
                for (const auto& controlPoints : chainsToDraw)
                {
                    if (controlPoints.size() < 2)
                        continue;
                    std::vector<ImVec2> splinePoints = GetCatmullRomSpline(controlPoints, 10);
                    if (splinePoints.size() < 2)
                        continue;

                    // Draw outline
                    draw_list->AddPolyline(splinePoints.data(), splinePoints.size(), outlineColor, false, outlineThickness);
                    // Draw main line
                    draw_list->AddPolyline(splinePoints.data(), splinePoints.size(), sk_color, false, sk_thickness);
                }
            }
            else {
                // Normal skeleton mode with straight lines
                auto drawBone = [&](const fvector2d& from, const fvector2d& to) {
                    if (isValidBone(from) && isValidBone(to)) {
                        float lineLength = sqrt(pow(to.x - from.x, 2) + pow(to.y - from.y, 2));
                        if (lineLength > 1.0f && lineLength < 500.0f) {
                            draw_list->AddLine(ImVec2(from.x, from.y), ImVec2(to.x, to.y), sk_color, sk_thickness);
                        }
                    }
                    };

                drawBone(head2d, neck2d);
                drawBone(neck2d, chest2d);
                drawBone(chest2d, spine2d);
                drawBone(spine2d, pelvis2d);
                drawBone(left_shoulder2d, neck2d);
                drawBone(right_shoulder2d, neck2d);
                drawBone(left_shoulder2d, left_elbow2d);
                drawBone(left_elbow2d, left_hand2d);
                drawBone(right_shoulder2d, right_elbow2d);
                drawBone(right_elbow2d, right_hand2d);
                drawBone(pelvis2d, left_hip2d);
                drawBone(pelvis2d, right_hip2d);
                drawBone(left_hip2d, left_knee2d);
                drawBone(left_knee2d, left_foot2d);
                drawBone(right_hip2d, right_knee2d);
                drawBone(right_knee2d, right_foot2d);
            }
        }

        if (visuals.active && visuals.tracers) {
            float tr_thickness = StrokeFromThickness(visuals.tracers_tickness);
            ImU32 tr_color = colorss.TracersColor;
            float boxCenterX = (bottomRight.x + topLeft.x) * 0.5f;
            ImVec2 p1 = ImVec2(globals.ScreenWidth / 2.0f, globals.ScreenHeight);
            ImVec2 p2 = ImVec2(boxCenterX, bottomRight.y);
            draw_list->AddLine(p1, p2, tr_color, tr_thickness);
        }

        if (visuals.active && visuals.head_box) {
            float head_box_thickness = StrokeFromThickness(visuals.head_box_tickness);
            ImU32 head_box_color = colorss.HeadBoxColor;

            fvector head3d_hb = game_helper.getsocketlocation(skeletalmesh, 110);
            fvector neck3d = game_helper.getsocketlocation(skeletalmesh, 67);

            fvector2d head2d_hb = game_helper.ProjectWorldToScreen(head3d_hb);
            fvector2d neck2d = game_helper.ProjectWorldToScreen(neck3d);

            if (head2d_hb.x == 0 || head2d_hb.y == 0 || neck2d.x == 0 || neck2d.y == 0)
                continue;

            float dx = head2d_hb.x - neck2d.x;
            float dy = head2d_hb.y - neck2d.y;

            float radius = std::sqrt(dx * dx + dy * dy) * 1.2f;

            if (radius > 0.0f)
                draw_list->AddCircle(ImVec2(head2d_hb.x, head2d_hb.y), radius, head_box_color, 32, head_box_thickness);
        }

        if (visuals.active && visuals.Penis) {
            fvector pelvis3d = game_helper.getsocketlocation(skeletalmesh, 2);
            fvector left_hip3d = game_helper.getsocketlocation(skeletalmesh, 71);
            fvector right_hip3d = game_helper.getsocketlocation(skeletalmesh, 78);

            fvector2d pelvis2d = game_helper.ProjectWorldToScreen(pelvis3d);
            fvector2d left_hip2d = game_helper.ProjectWorldToScreen(left_hip3d);
            fvector2d right_hip2d = game_helper.ProjectWorldToScreen(right_hip3d);

            if (pelvis2d.x > 0 && pelvis2d.y > 0 && left_hip2d.x > 0 && left_hip2d.y > 0) {
                float penis_length = box_height * 0.14f;
                float penis_base_width = penis_length * 0.50f;
                float penis_tip_width = penis_base_width * 0.75f;

                float testicle_radius = penis_base_width * 0.55f;
                float testicle_separation = testicle_radius * 1.5f;
                ImVec2 penis_base = ImVec2(
                    pelvis2d.x,
                    pelvis2d.y + testicle_radius * 0.2f
                );
                ImVec2 scrotum_center = ImVec2(
                    pelvis2d.x,
                    penis_base.y + penis_length * 0.3f
                );

                ImVec2 left_testicle = ImVec2(scrotum_center.x - testicle_separation * 0.5f, scrotum_center.y + testicle_radius * 0.1f);
                ImVec2 right_testicle = ImVec2(scrotum_center.x + testicle_separation * 0.5f, scrotum_center.y);

                const int segments = 8;
                std::vector<ImVec2> shaft_points;

                for (int i = 0; i <= segments; i++) {
                    float t = (float)i / segments;

                    float curve_offset = sin(t * 3.14159f * 0.5f) * (penis_length * 0.05f);

                    ImVec2 segment_pos = ImVec2(
                        penis_base.x + curve_offset,
                        penis_base.y + (penis_length * t)
                    );

                    shaft_points.push_back(segment_pos);
                }
                ImU32 penis_base_color = IM_COL32(205, 145, 120, 230);
                ImU32 penis_mid_color = IM_COL32(220, 160, 135, 220);
                ImU32 penis_tip_color = IM_COL32(200, 140, 115, 225);
                ImU32 glans_color = IM_COL32(190, 130, 110, 220);
                ImU32 outline_color = IM_COL32(165, 105, 85, 250);
                ImU32 highlight_color = IM_COL32(235, 175, 150, 170);
                ImU32 shadow_color = IM_COL32(145, 95, 75, 110);

                for (int i = 0; i < segments; i++) {
                    float t1 = (float)i / segments;
                    float t2 = (float)(i + 1) / segments;
                    float thickness_base = 0.9f + sin(t1 * 3.14159f) * 0.2f;
                    float w1 = ImLerp(penis_base_width, penis_tip_width, t1) * thickness_base;
                    float w2 = ImLerp(penis_base_width, penis_tip_width, t2) * thickness_base;

                    ImVec2 p1 = shaft_points[i];
                    ImVec2 p2 = shaft_points[i + 1];

                    float radius1 = w1 * 0.5f;
                    float radius2 = w2 * 0.5f;
                    ImU32 segment_color1, segment_color2;
                    if (t1 < 0.5f) {
                        float blend = t1 * 2.0f;
                        segment_color1 = IM_COL32(
                            (int)(205 + (220 - 205) * blend),
                            (int)(145 + (160 - 145) * blend),
                            (int)(120 + (135 - 120) * blend),
                            230 - (int)(10 * blend)
                        );
                    }
                    else {
                        float blend = (t1 - 0.5f) * 2.0f;
                        segment_color1 = IM_COL32(
                            (int)(220 + (200 - 220) * blend),
                            (int)(160 + (140 - 160) * blend),
                            (int)(135 + (115 - 135) * blend),
                            220 - (int)(5 * blend)
                        );
                    }
                    if (t2 < 0.5f) {
                        float blend = t2 * 2.0f;
                        segment_color2 = IM_COL32(
                            (int)(205 + (220 - 205) * blend),
                            (int)(145 + (160 - 145) * blend),
                            (int)(120 + (135 - 120) * blend),
                            230 - (int)(10 * blend)
                        );
                    }
                    else {
                        float blend = (t2 - 0.5f) * 2.0f;
                        segment_color2 = IM_COL32(
                            (int)(220 + (200 - 220) * blend),
                            (int)(160 + (140 - 160) * blend),
                            (int)(135 + (115 - 135) * blend),
                            220 - (int)(5 * blend)
                        );
                    }
                    draw_list->AddCircleFilled(p1, radius1 + 1.0f, outline_color);
                    draw_list->AddCircleFilled(p1, radius1, segment_color1);
                    ImVec2 left1 = ImVec2(p1.x - radius1, p1.y);
                    ImVec2 right1 = ImVec2(p1.x + radius1, p1.y);
                    ImVec2 left2 = ImVec2(p2.x - radius2, p2.y);
                    ImVec2 right2 = ImVec2(p2.x + radius2, p2.y);
                    ImVec2 connect_points[4] = { left1, left2, right2, right1 };
                    draw_list->AddConvexPolyFilled(connect_points, 4, segment_color1);
                    draw_list->AddPolyline(connect_points, 4, outline_color, ImDrawFlags_Closed, 1.0f);
                    ImVec2 highlight_pos1 = ImVec2(p1.x - radius1 * 0.3f, p1.y);
                    ImVec2 highlight_pos2 = ImVec2(p2.x - radius2 * 0.3f, p2.y);
                    draw_list->AddLine(highlight_pos1, highlight_pos2, highlight_color, 1.5f);
                    ImVec2 shadow_pos1 = ImVec2(p1.x + radius1 * 0.3f, p1.y);
                    ImVec2 shadow_pos2 = ImVec2(p2.x + radius2 * 0.3f, p2.y);
                    draw_list->AddLine(shadow_pos1, shadow_pos2, shadow_color, 1.0f);
                }
                ImVec2 final_point = shaft_points[segments];
                float final_radius = penis_tip_width * 0.5f * (0.9f + sin(1.0f * 3.14159f) * 0.2f);
                draw_list->AddCircleFilled(final_point, final_radius + 1.0f, outline_color);
                draw_list->AddCircleFilled(final_point, final_radius, penis_tip_color);
                ImVec2 glans_center = shaft_points[segments];
                float glans_radius = penis_tip_width * 0.8f;
                draw_list->AddCircleFilled(glans_center, glans_radius + 1.5f, outline_color);
                draw_list->AddCircleFilled(glans_center, glans_radius, glans_color);
                draw_list->AddCircleFilled(glans_center, glans_radius * 0.7f,
                    IM_COL32(195, 135, 115, 200));
                ImVec2 glans_highlight = ImVec2(
                    glans_center.x - glans_radius * 0.35f,
                    glans_center.y - glans_radius * 0.35f
                );
                draw_list->AddCircleFilled(glans_highlight, glans_radius * 0.4f, highlight_color);
                draw_list->AddCircleFilled(ImVec2(glans_center.x, glans_center.y + glans_radius * 0.1f),
                    2.0f, IM_COL32(125, 75, 55, 220));
                ImU32 scrotum_color = IM_COL32(195, 135, 110, 210);
                ImU32 scrotum_outline = IM_COL32(155, 95, 75, 250);
                draw_list->AddCircleFilled(left_testicle, testicle_radius + 1.5f, scrotum_outline);
                draw_list->AddCircleFilled(left_testicle, testicle_radius, scrotum_color);
                draw_list->AddCircleFilled(left_testicle, testicle_radius * 0.7f,
                    IM_COL32(200, 140, 115, 180));
                ImVec2 left_highlight = ImVec2(left_testicle.x - testicle_radius * 0.3f,
                    left_testicle.y - testicle_radius * 0.3f);
                draw_list->AddCircleFilled(left_highlight, testicle_radius * 0.3f,
                    IM_COL32(220, 160, 135, 150));
                draw_list->AddCircleFilled(right_testicle, testicle_radius + 1.5f, scrotum_outline);
                draw_list->AddCircleFilled(right_testicle, testicle_radius, scrotum_color);
                draw_list->AddCircleFilled(right_testicle, testicle_radius * 0.7f,
                    IM_COL32(200, 140, 115, 180));
                ImVec2 right_highlight = ImVec2(right_testicle.x - testicle_radius * 0.3f,
                    right_testicle.y - testicle_radius * 0.3f);
                draw_list->AddCircleFilled(right_highlight, testicle_radius * 0.3f,
                    IM_COL32(220, 160, 135, 150));
                ImVec2 seam_start = ImVec2(scrotum_center.x, scrotum_center.y - testicle_radius * 0.6f);
                ImVec2 seam_end = ImVec2(scrotum_center.x, scrotum_center.y + testicle_radius * 0.6f);
                draw_list->AddLine(seam_start, seam_end, IM_COL32(165, 105, 80, 190), 2.0f);
                ImVec2 shadow_offset = ImVec2(2.5f, 3.5f);
                for (int i = 0; i <= segments; i++) {
                    float t = (float)i / segments;
                    float thickness_var = 0.9f + sin(t * 3.14159f) * 0.2f;
                    float w = ImLerp(penis_base_width, penis_tip_width, t) * thickness_var;
                    ImVec2 shadow_center = ImVec2(shaft_points[i].x + shadow_offset.x,
                        shaft_points[i].y + shadow_offset.y);
                    draw_list->AddCircleFilled(shadow_center, w * 0.35f, IM_COL32(0, 0, 0, 20));
                }
                draw_list->AddCircleFilled(ImVec2(glans_center.x + shadow_offset.x,
                    glans_center.y + shadow_offset.y), glans_radius * 0.85f, IM_COL32(0, 0, 0, 25));
                draw_list->AddCircleFilled(ImVec2(left_testicle.x + shadow_offset.x,
                    left_testicle.y + shadow_offset.y), testicle_radius * 0.9f, IM_COL32(0, 0, 0, 25));
                draw_list->AddCircleFilled(ImVec2(right_testicle.x + shadow_offset.x,
                    right_testicle.y + shadow_offset.y), testicle_radius * 0.9f, IM_COL32(0, 0, 0, 25));
            }
        }

        float standard_font_size = ImGui::GetFontSize() * TextScaleFromThickness(visuals.TextSize * 0.67f);
        float boxCenterX = (bottomRight.x + topLeft.x) * 0.5f;
        ImU32 white_text_color = IM_COL32(255, 255, 255, 255);

        if (visuals.active && (visuals.name || visuals.team)) {
            std::string displayText;
            if (visuals.name) {
                displayText = decryption.GetPlayerName(player_state);
            }
            if (visuals.team) {
                if (!displayText.empty()) {
                    displayText += " ";
                }
                displayText += "TEAM ID :" + std::to_string(CachePointers.TeamIndex) + "";
            }
            ImVec2 text_size = ImGui::GetFont()->CalcTextSizeA(standard_font_size, FLT_MAX, 0.0f, displayText.c_str(), nullptr);
            const float yOffsetTop = 10.0f;
            ImVec2 pos(head_box.x - text_size.x * 0.5f, head_box.y - yOffsetTop - text_size.y * 0.5f);
            draw_list->AddText(ImGui::GetFont(), standard_font_size, pos, white_text_color, displayText.c_str());
        }
        if (visuals.active && visuals.platform) {
            std::string platform_str = get_platform(player_state);
            if (!platform_str.empty()) {
                ImVec2 text_size = ImGui::GetFont()->CalcTextSizeA(standard_font_size, FLT_MAX, 0.0f, platform_str.c_str(), nullptr);
                const float yOffsetPlatform = -30.0f;
                ImVec2 pos(boxCenterX - text_size.x * 0.5f, head_box.y + yOffsetPlatform - text_size.y * 0.5f);
                draw_list->AddText(ImGui::GetFont(), standard_font_size, pos, white_text_color, platform_str.c_str());
            }
        }
        if (visuals.active && visuals.Weapon) {
            std::string weapon_str = get_weapon_name(current_actor);
            ImVec2 text_size = ImGui::GetFont()->CalcTextSizeA(standard_font_size, FLT_MAX, 0.0f, weapon_str.c_str(), nullptr);
            const float yOffsetWeapon = 55.0f;
            ImVec2 pos(boxCenterX - text_size.x * 0.5f, bottomRight.y + yOffsetWeapon);
            draw_list->AddText(ImGui::GetFont(), standard_font_size, pos, white_text_color, weapon_str.c_str());
        }
        if (visuals.active && visuals.rank) {
            uintptr_t habenaro = Kernel->read<uintptr_t>(player_state + HABANERO_COMPONENT);
            int32_t ranked_progress = Kernel->read<int32_t>(habenaro + 0xD8 + 0x10);
            std::string rank_name = get_rank_name(ranked_progress);
            ImVec4 rank_color = get_rank_color(ranked_progress);
            ImVec2 text_size = ImGui::GetFont()->CalcTextSizeA(standard_font_size, FLT_MAX, 0.0f, rank_name.c_str(), nullptr);
            ImVec2 pos = ImVec2(boxCenterX - text_size.x / 2, bottomRight.y + 34.0f);

            ImU32 rank_color_u32 = ImGui::ColorConvertFloat4ToU32(rank_color);
            draw_list->AddText(ImGui::GetFont(), standard_font_size, pos, rank_color_u32, rank_name.c_str());
        }

        if (visuals.active && visuals.distance) {
            std::string distanceText = "[ " + std::to_string(static_cast<int>(distance)) + "m" + " ]";
            ImVec2 text_size = ImGui::GetFont()->CalcTextSizeA(standard_font_size, FLT_MAX, 0.0f, distanceText.c_str(), nullptr);

            ImVec2 pos(boxCenterX - text_size.x * 0.5f, bottomRight.y + 10.0f);
            draw_list->AddText(ImGui::GetFont(), standard_font_size, pos, white_text_color, distanceText.c_str());
        }
        if (visuals.active && visuals.FOVArrow) {
            fvector root_bone_arrow = game_helper.getsocketlocation(skeletalmesh, 0);
            bool isVisible = IsVisible(skeletalmesh);
            decryption.AddPlayerToFovCircle(root_bone_arrow, distance, isVisible, ImColor(255, 0, 0));
        }
        if (exploits.fov_changer) {
            Kernel->write<float>(CachePointers.cameraIDK + 0x2BC + 0x4, exploits.fov_value);
            Kernel->write<float>(CachePointers.cameraIDK + 0x370, exploits.fov_value);
        }
    }
    aim_line_anim.update(delta_time, target_found&& isAimbotKeyHeld, closest_target_pos, is_shooting);
    if (aim_line_anim.is_active && aim_line_anim.fade_alpha > 0.0f) {
        ImVec4 base_color = ImGui::ColorConvertU32ToFloat4(colorss.AimLineColor);
        base_color.w *= aim_line_anim.fade_alpha;
        ImU32 animated_color = ImGui::ColorConvertFloat4ToU32(base_color);
        draw_list->AddLine(my_position, aim_line_anim.current_target, animated_color, std::max(aim_line_anim.line_thickness, 2.5f));
        draw_list->AddCircleFilled(aim_line_anim.current_target, 4.0f + (aim_line_anim.line_thickness - 1.0f) * 0.5f, animated_color);
        draw_list->AddCircle(aim_line_anim.current_target, 5.0f + (aim_line_anim.line_thickness - 1.0f) * 0.5f, IM_COL32(0, 0, 0, 150), 12, 1.5f);
        draw_list->AddCircleFilled(my_position, 3.0f, IM_COL32(0, 255, 0, 150));
    }

    if (aimbot.Active && aimbot.FovCircle) {
        ImVec2 screen_center(globals.ScreenWidth / 2.0f, globals.ScreenHeight / 2.0f);
        ImU32 color = colorss.FovCircleColor;
        float radius = aimbot.FovSize * 1.5;
        ImGui::GetBackgroundDrawList()->AddCircle(screen_center, radius, color, 64, 1.5f);
    }
}