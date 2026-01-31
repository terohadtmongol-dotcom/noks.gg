#include "gui.h"
#include "gui_font.h"
#include "gui_colors.h"
#include "imgui_freetype.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <array>
#include <map>
#include <unordered_map>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgitype.h>
#include <dxgi.h>
#include <dxgi1_2.h>
#include <wincodec.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

// Remove KeyAuth externs, assume always authenticated
bool authenticated = true; // Hardcoded true

std::vector<TabCategory> categories;

extern std::unordered_map<int, bool> key_states;
extern std::unordered_map<int, bool> toggle_states;

std::string to_lower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::tolower(c); });
    return result;
}

HRESULT CreateShaderResourceViewFromMemory(ID3D11Device* device, const unsigned char* data, size_t size, ID3D11ShaderResourceView** out_srv)
{
    if (!device || !data || !out_srv) return E_INVALIDARG;

    *out_srv = nullptr;

    CoInitialize(nullptr);

    ComPtr<IWICImagingFactory> wicFactory;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wicFactory));
    if (FAILED(hr)) return hr;

    ComPtr<IWICStream> stream;
    hr = wicFactory->CreateStream(&stream);
    if (FAILED(hr)) return hr;

    hr = stream->InitializeFromMemory(const_cast<unsigned char*>(data), static_cast<DWORD>(size));
    if (FAILED(hr)) return hr;

    ComPtr<IWICBitmapDecoder> decoder;
    hr = wicFactory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder);
    if (FAILED(hr)) return hr;

    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, &frame);
    if (FAILED(hr)) return hr;

    ComPtr<IWICFormatConverter> converter;
    hr = wicFactory->CreateFormatConverter(&converter);
    if (FAILED(hr)) return hr;

    hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) return hr;

    UINT width, height;
    hr = converter->GetSize(&width, &height);
    if (FAILED(hr)) return hr;

    UINT stride = width * 4;
    UINT bufferSize = stride * height;
    std::vector<BYTE> pixels(bufferSize);

    hr = converter->CopyPixels(nullptr, stride, bufferSize, pixels.data());
    if (FAILED(hr)) return hr;

    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = width;
    texDesc.Height = height;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.SampleDesc.Quality = 0;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    texDesc.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = pixels.data();
    initData.SysMemPitch = stride;

    ComPtr<ID3D11Texture2D> texture;
    hr = device->CreateTexture2D(&texDesc, &initData, &texture);
    if (FAILED(hr)) return hr;

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = texDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    hr = device->CreateShaderResourceView(texture.Get(), &srvDesc, out_srv);
    return hr;
}

void ui::initialize_images()
{
    // Images removed
}

void ui::initialize_fonts()
{
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.IniFilename = NULL;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    ImFontConfig spacegrotesk_cfg;
    spacegrotesk_cfg.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_ForceAutoHint | ImGuiFreeTypeBuilderFlags_LightHinting | ImGuiFreeTypeBuilderFlags_LoadColor;
    spacegrotesk_cfg.GlyphExtraSpacing.x = -1.0f;
    ImFontConfig cfg;
    cfg.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_ForceAutoHint | ImGuiFreeTypeBuilderFlags_LightHinting | ImGuiFreeTypeBuilderFlags_LoadColor;

    font.Mulish[0] = io.Fonts->AddFontFromMemoryTTF(PoppinsMedium, sizeof(PoppinsMedium), 22, &spacegrotesk_cfg, io.Fonts->GetGlyphRangesCyrillic());
    font.Mulish[1] = io.Fonts->AddFontFromMemoryTTF(PoppinsMedium, sizeof(PoppinsMedium), 14, &cfg, io.Fonts->GetGlyphRangesCyrillic());
    font.Mulish[2] = io.Fonts->AddFontFromMemoryTTF(PoppinsMedium, sizeof(PoppinsMedium), 32, &spacegrotesk_cfg, io.Fonts->GetGlyphRangesCyrillic());

    font.spacegrotesk_medium[0] = io.Fonts->AddFontFromMemoryTTF(spacegrotesk_medium, sizeof(spacegrotesk_medium), 24.0f, &spacegrotesk_cfg, io.Fonts->GetGlyphRangesCyrillic());
    font.spacegrotesk_medium[1] = io.Fonts->AddFontFromMemoryTTF(spacegrotesk_medium, sizeof(spacegrotesk_medium), 16.0f, &spacegrotesk_cfg, io.Fonts->GetGlyphRangesCyrillic());
    font.spacegrotesk_medium[2] = io.Fonts->AddFontFromMemoryTTF(spacegrotesk_medium, sizeof(spacegrotesk_medium), 20.0f, &spacegrotesk_cfg, io.Fonts->GetGlyphRangesCyrillic());

    font.tab_icon = io.Fonts->AddFontFromMemoryTTF(tab_icon, sizeof(tab_icon), 18.0f, &spacegrotesk_cfg, io.Fonts->GetGlyphRangesCyrillic());
    font.widget_icon[0] = io.Fonts->AddFontFromMemoryTTF(widget_font, sizeof(widget_font), 12.0f, &spacegrotesk_cfg, io.Fonts->GetGlyphRangesCyrillic());
    font.widget_icon[1] = io.Fonts->AddFontFromMemoryTTF(widget_font, sizeof(widget_font), 16.0f, &spacegrotesk_cfg, io.Fonts->GetGlyphRangesCyrillic());
    io.FontDefault = font.Mulish[1];
}

void ui::items::text_shadow(ImDrawList* draw_list, ImVec2 pos, ImColor text_color, const char* text)
{
    ImVec2 shadow_offset = ImVec2(1.0f, 1.0f);
    ImColor shadow_color = IM_COL32(0, 0, 0, text_color.Value.w * 60);

    draw_list->AddText(ImVec2(pos.x + shadow_offset.x, pos.y + shadow_offset.y), shadow_color, text);

    draw_list->AddText(pos, text_color, text);
}

void ui::initialize_tabs()
{
    categories.clear();

    categories.push_back(TabCategory{
        "Combat",
        "Aimbot",
        "A",
        { { "General" } }
        });

    categories.push_back(TabCategory{
        "Visuals",
        "Visual",
        "C",
        { { "General" } }
        });

    categories.push_back(TabCategory{
        "Combat",
        "Exploits",
        "B",
        { { "General" } }
        });
}

void ui::render_background()
{
    ImVec2 pos = ImGui::GetWindowPos();
    ImVec2 window_size = ImGui::GetWindowSize();
    ImDrawList* draw = ImGui::GetBackgroundDrawList();

    float window_rounding = ui::rounding;
    float banner_height = 46.0f;

    draw->AddRectFilled(
        pos,
        ImVec2(pos.x + window_size.x, pos.y + window_size.y),
        ImGui::GetColorU32(ui::colors::background),
        window_rounding, ImDrawFlags_RoundCornersAll
    );

    ImU32 top_col = ImGui::GetColorU32(ui::colors::top_color);
    ImU32 bottom_col = ImGui::GetColorU32(ui::colors::bottom_color);

    draw->AddRectFilledMultiColorRounding(
        pos,
        ImVec2(pos.x + window_size.x, pos.y + banner_height),
        top_col,
        top_col,
        bottom_col,
        bottom_col, window_rounding,
        ImDrawFlags_RoundCornersTop
    );

    ImColor line_color = ui::colors::background_light;

    float line_length = 12.0f;
    float spacing_x = 40.0f;
    float spacing_y = 40.0f;

    float start_y = pos.y + banner_height + 10.0f;
    float end_y = pos.y + window_size.y - 10.0f;
    float start_x = pos.x + 10.0f;
    float end_x = pos.x + window_size.x - 10.0f;

    for (float y = start_y; y < end_y; y += spacing_y)
    {
        for (float x = start_x; x < end_x; x += spacing_x)
        {
            draw->AddLine(ImVec2(x, y), ImVec2(x + line_length, y + line_length), line_color, 1.0f);
            draw->AddLine(ImVec2(x + line_length, y), ImVec2(x, y + line_length), line_color, 1.0f);
        }
    }
}

void ui::render_tabs()
{
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 window_pos = ImGui::GetWindowPos();

    const float banner_height = 46.0f;
    const float tabs_height = 40.0f;
    const float tab_rounding = 6.0f;
    const float padding_vert = 6.0f;

    ImGui::PushFont(font.Mulish[1]);

    const ImVec4 text_disabled = ui::colors::text_disabled;
    const ImVec4 text_enabled = ui::colors::text;

    static std::vector<float> tab_anims;
    if (tab_anims.size() != categories.size())
        tab_anims.resize(categories.size(), 0.0f);

    static float indicator_pos_rel = 0.0f;
    static float indicator_width = 0.0f;

    float y = window_pos.y + banner_height + padding_vert;
    float tab_width = ui::size.x / (float)categories.size();

    ImVec2 bg_min(window_pos.x, y - padding_vert);
    ImVec2 bg_max(window_pos.x + ui::size.x, y + tabs_height + padding_vert);

    draw->PushClipRect(bg_min, bg_max, true);
    ImVec4 col = ui::colors::sidebar_bottom;
    col.w *= 0.5f;
    draw->AddRectFilled(bg_min, bg_max, ImGui::GetColorU32(col), tab_rounding);

    bool any_open = false;
    for (auto& c : categories)
        if (c.open) { any_open = true; break; }
    if (!any_open && !categories.empty()) categories[0].open = true;

    const float anim_speed = 15.0f;
    float current_x = 0.0f;

    for (int i = 0; i < (int)categories.size(); ++i)
    {
        auto& cat = categories[i];
        float target = cat.open ? 1.0f : 0.0f;
        tab_anims[i] = ImLerp(tab_anims[i], target, ImClamp(anim_speed * ImGui::GetIO().DeltaTime, 0.f, 1.f));

        ImGui::PushFont(font.tab_icon);
        ImVec2 icon_size = ImGui::CalcTextSize(cat.icon.c_str());
        ImGui::PopFont();
        ImVec2 text_size = ImGui::CalcTextSize(cat.name.c_str());

        float content_width = icon_size.x + 8.0f + text_size.x;
        float icon_x = current_x + (tab_width - content_width) * 0.5f;
        float icon_y = y + (tabs_height - icon_size.y) * 0.5f - 1;
        float text_x = icon_x + icon_size.x + 8.0f;
        float text_y = y + (tabs_height - text_size.y) * 0.5f - 1;

        ImVec2 tab_min(window_pos.x + current_x, y);
        ImGui::SetCursorScreenPos(tab_min);
        ImGui::InvisibleButton(("tab_button_" + std::to_string(i)).c_str(), ImVec2(tab_width, tabs_height));
        bool hovered = ImGui::IsItemHovered();

        if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (ImGui::IsItemClicked())
        {
            for (auto& c : categories) c.open = false;
            cat.open = true;
        }

        ImVec4 col_text = ImLerp(text_disabled, text_enabled, tab_anims[i]);
        ImVec4 col_icon = ImLerp(text_disabled, ui::colors::main, tab_anims[i]);
        ImColor text_color = ImColor(col_text);
        ImColor icon_color = ImColor(col_icon);

        ImGui::PushFont(font.tab_icon);
        ui::items::text_shadow(draw, ImVec2(window_pos.x + icon_x, icon_y), icon_color, cat.icon.c_str());
        ImGui::PopFont();
        ui::items::text_shadow(draw, ImVec2(window_pos.x + text_x, text_y), text_color, cat.name.c_str());

        if (cat.open)
        {
            indicator_pos_rel = ImLerp(indicator_pos_rel, icon_x, ImClamp(anim_speed * ImGui::GetIO().DeltaTime, 0.f, 1.f));
            indicator_width = ImLerp(indicator_width, content_width, ImClamp(anim_speed * ImGui::GetIO().DeltaTime, 0.f, 1.f));
        }

        current_x += tab_width;
    }

    float indicator_y = y + tabs_height - 6.0f;
    draw->AddShadowRect(
        ImVec2(window_pos.x + indicator_pos_rel, indicator_y),
        ImVec2(window_pos.x + indicator_pos_rel + indicator_width, indicator_y + 3.0f),
        ImGui::GetColorU32(ImVec4(ui::colors::main.x, ui::colors::main.y, ui::colors::main.z, 0.35f)),
        120.0f, ImVec2(0, 0), 0.0f, ImDrawFlags_None
    );

    draw->AddRectFilled(
        ImVec2(window_pos.x + indicator_pos_rel, indicator_y),
        ImVec2(window_pos.x + indicator_pos_rel + indicator_width, indicator_y + 3.0f),
        ImGui::GetColorU32(ui::colors::main),
        tab_rounding
    );

    draw->PopClipRect();

    float line_y = y + tabs_height + padding_vert * 0.5f;
    draw->AddLine(
        ImVec2(window_pos.x + 1.0f, line_y),
        ImVec2(window_pos.x + ui::size.x - 1.0f, line_y),
        ImGui::GetColorU32(ui::colors::outline),
        1.0f
    );

    ImGui::PopFont();
}

void ui::update_keybind(int key, int key_style, bool& keybind_state, bool enable) {
    if (!enable) {
        keybind_state = false;
        return;
    }

    if (key <= 0) {
        keybind_state = false;
        return;
    }
    SHORT key_state = GetAsyncKeyState(key);
    keybind_state = (key_state & 0x8000) != 0;
}

std::string get_key_name(int vk_code) {
    if (vk_code < 0 || vk_code >= (int)(sizeof(keys) / sizeof(keys[0])))
        return "unknown";

    const char* name = keys[vk_code];
    if (name == nullptr || name[0] == '-')
        return "unknown";

    return std::string(name);
}

void ui::add_keybind(const char* name, int* key, bool* enabled) {
    keybinds.push_back({ name, key, enabled });
}

static float left_cursor_y = 0.0f;
static float right_cursor_y = 0.0f;
static ImVec2 base_pos_left = ImVec2(0, 0);
static ImVec2 base_pos_right = ImVec2(0, 0);
static float spacing_x = 12.0f;
static float spacing_y = 8.0f;

bool instant_switch = true;

float ui::get_tab_alpha(int index)
{
    float target = (index == selected_tab_index) ? 1.0f : 0.0f;

    if (instant_switch)
        return target;

    float speed = 6.0f;
    float delta = ImGui::GetIO().DeltaTime;

    float& value = tab_lerp_values[index];
    value = ImLerp(value, target, 1.0f - expf(-speed * delta));

    if (fabsf(value - target) < 0.001f)
        value = target;

    return value;
}

void ui::reset_positions(ImVec2 base_left, ImVec2 base_right, float space_x, float space_y)
{
    base_pos_left = base_left;
    base_pos_right = base_right;
    spacing_x = space_x;
    spacing_y = space_y;
    left_cursor_y = 0.0f;
    right_cursor_y = 0.0f;
}

bool ui::begin_child_left(const char* id, int height)
{
    ImGui::SetCursorPos(ImVec2(base_pos_left.x, base_pos_left.y + left_cursor_y));
    bool ret = ImGui::BeginChild(id, id, ImVec2(child_width, static_cast<float>(height)), true);
    ImVec2 child_size = ImGui::GetWindowSize();
    float child_height = child_size.y;

    if (ret)
        left_cursor_y += child_height + spacing_y;

    return ret;
}

bool ui::begin_child_right(const char* id, int height)
{
    ImGui::SetCursorPos(ImVec2(base_pos_right.x, base_pos_right.y + right_cursor_y));
    bool ret = ImGui::BeginChild(id, id, ImVec2(child_width, static_cast<float>(height)), true);
    ImVec2 child_size = ImGui::GetWindowSize();
    float child_height = child_size.y;

    if (ret)
        right_cursor_y += child_height + spacing_y;

    return ret;
}

void ui::render_tabs_content()
{
    ImVec2 pos = ImGui::GetWindowPos();
    ImVec2 window_size = ImGui::GetWindowSize();

    ImVec2 content_pos(pos.x, pos.y + 96);
    ImVec2 content_size(ui::size.x, ui::size.y - 96);

    static float current_width = 304.0f;
    float target_width = has_scrollbar ? 297.0f : 302.0f;

    float lerp_speed = 10.0f;
    float delta = ImGui::GetIO().DeltaTime;

    current_width = ImLerp(current_width, target_width, ImClamp(delta * lerp_speed, 0.0f, 1.0f));

    child_width = static_cast<int>(current_width);

    ImGui::SetCursorScreenPos(content_pos);

    if (ImGui::BeginChild("", "main_content", content_size, false, ImGuiWindowFlags_NoBackground))
    {
        has_scrollbar = ImGui::GetCurrentWindow()->ScrollbarY;

        float spacing_x_val = 12.0f;
        float spacing_y_val = 40.0f;

        ImVec2 base_left(12.0f, 1.0f);
        ImVec2 base_right(12.0f + child_width + spacing_x_val, 1.0f);
        reset_positions(base_left, base_right, spacing_x_val, spacing_y_val);

        for (int i = 0; i < categories.size(); ++i)
        {
            const auto& tab = categories[i];

            if (!tab.open)
                continue;

            if (tab.name == "Aimbot") {
                ui::tabs::aimbott(tab);
            }
            else if (tab.name == "Visual") {
                ui::tabs::visualsss(tab);
            }
            else if (tab.name == "Exploits") {
                ui::tabs::combat(tab);
            }
            else {
                ui::tabs::aimbott(tab);
            }
            break;
        }
    }
    ImGui::EndChild();
}

bool ui::is_tab_and_subtab_selected(const std::string& tab_name, const std::string& subtab_name) {
    for (const auto& tab : categories) {
        if (tab.open && tab.name == tab_name) {
            int index = tab.active_subtab;
            if (index >= 0 && index < static_cast<int>(tab.subtabs.size())) {
                return tab.subtabs[index].name == subtab_name;
            }
        }
    }
    return false;
}

void ui::render_watermark()
{
    const char* username = "User"; // Hardcoded fallback

    int fps = ImGui::GetIO().Framerate;
    int days_left = 29;
    const float top_height = 50.0f;
    const ImVec2 padding = ImVec2(14, 0);

    const char* title = "4NOKS.GG";
    std::string title_str = title;
    size_t dot_pos = title_str.find('.');

    ImDrawList* draw = ImGui::GetBackgroundDrawList();

    ImGui::PushFont(font.Mulish[0]);

    float text_height = ImGui::GetFontSize();
    float centered_y = padding.y + (top_height - text_height) * 0.5f - 1;
    ImVec2 text_pos = ImVec2(padding.x, centered_y);

    std::string first_line = std::string(title) + " | " + username + " | FPS: " + std::to_string(fps);
    ImVec2 first_line_size = ImGui::CalcTextSize(first_line.c_str());
    ImVec2 bg_min = ImVec2(text_pos.x - 8, text_pos.y - 4);
    ImVec2 bg_max = ImVec2(text_pos.x + first_line_size.x + 16, text_pos.y + first_line_size.y + 4);

    draw->AddRectFilled(bg_min, bg_max, ImGui::GetColorU32(ui::colors::background), 3.0f);
    draw->AddRect(bg_min, bg_max, ImGui::GetColorU32(ui::colors::outline), 3.0f);

    draw->PushClipRect(bg_min, bg_max, true);

    if (dot_pos != std::string::npos)
    {
        std::string first_part = title_str.substr(0, dot_pos);
        std::string second_part = title_str.substr(dot_pos);

        float first_width = ImGui::CalcTextSize(first_part.c_str()).x;
        ImVec2 second_pos = ImVec2(text_pos.x + first_width, text_pos.y);
        ImVec2 second_size = ImGui::CalcTextSize(second_part.c_str());

        ui::items::text_shadow(draw, text_pos, ImColor(250, 250, 250), first_part.c_str());
        ui::items::text_shadow(draw, second_pos, ImGui::GetColorU32(ui::colors::main), second_part.c_str());

        draw->AddShadowRect(
            second_pos,
            ImVec2(second_pos.x + second_size.x, second_pos.y + second_size.y),
            ImGui::GetColorU32(ImVec4(ui::colors::main.x, ui::colors::main.y, ui::colors::main.z, 0.35f)),
            120.0f, ImVec2(0, 0), 0.0f, ImDrawFlags_None
        );
    }
    else
    {
        ui::items::text_shadow(draw, text_pos, ImColor(250, 250, 250), title);
    }

    ImVec2 username_pos = ImVec2(text_pos.x + ImGui::CalcTextSize(title).x + 4, text_pos.y);
    ui::items::text_shadow(draw, username_pos, ImColor(250, 250, 250), "|");
    username_pos.x += ImGui::CalcTextSize("|").x + 4;
    ui::items::text_shadow(draw, username_pos, ImGui::GetColorU32(ui::colors::main), username);

    ImVec2 username_size = ImGui::CalcTextSize(username);
    draw->AddShadowRect(
        username_pos,
        ImVec2(username_pos.x + username_size.x, username_pos.y + username_size.y),
        ImGui::GetColorU32(ImVec4(ui::colors::main.x, ui::colors::main.y, ui::colors::main.z, 0.35f)),
        120.0f, ImVec2(0, 0), 0.0f, ImDrawFlags_None
    );

    ImVec2 fps_pos = ImVec2(username_pos.x + ImGui::CalcTextSize(username).x + 4, text_pos.y);
    ui::items::text_shadow(draw, fps_pos, ImColor(250, 250, 250), "|");
    fps_pos.x += ImGui::CalcTextSize("|").x + 4;
    ui::items::text_shadow(draw, fps_pos, ImColor(250, 250, 250), "FPS: ");
    fps_pos.x += ImGui::CalcTextSize("FPS: ").x + 4;
    ui::items::text_shadow(draw, fps_pos, ImGui::GetColorU32(ui::colors::main), std::to_string(fps).c_str());

    ImVec2 fps_size = ImGui::CalcTextSize(std::to_string(fps).c_str());
    draw->AddShadowRect(
        fps_pos,
        ImVec2(fps_pos.x + fps_size.x, fps_pos.y + fps_size.y),
        ImGui::GetColorU32(ImVec4(ui::colors::main.x, ui::colors::main.y, ui::colors::main.z, 0.35f)),
        120.0f, ImVec2(0, 0), 0.0f, ImDrawFlags_None
    );

    draw->PopClipRect();

    ImGui::PopFont();
}

void watermark(ImDrawList* draw_list) {
    ui::render_watermark();
}

void ui::render_title()
{
    ImVec2 pos = ImGui::GetWindowPos();
    ImVec2 window_size = ImGui::GetWindowSize();

    ImGui::PushFont(font.Mulish[0]);

    const float top_height = 46;
    const float left_padding = 16.0f;

    const char* title = ImGui::GetCurrentWindow()->Name;
    std::string title_str = title;
    size_t dot_pos = title_str.find('.');

    float text_height = ImGui::GetFontSize();
    float centered_y = pos.y + (top_height - text_height) * 0.5f - 2;

    ImVec2 text_pos = ImVec2(pos.x + left_padding, centered_y);
    ImDrawList* draw = ImGui::GetBackgroundDrawList();


    ImVec2 clip_min = ImVec2(pos.x, pos.y);
    ImVec2 clip_max = ImVec2(pos.x + window_size.x, pos.y + top_height);
    draw->PushClipRect(clip_min, clip_max, true);

    if (dot_pos != std::string::npos)
    {
        std::string first_part = title_str.substr(0, dot_pos);
        std::string second_part = title_str.substr(dot_pos);

        float first_part_width = ImGui::CalcTextSize(first_part.c_str()).x;
        ImVec2 second_part_pos = ImVec2(text_pos.x + first_part_width, text_pos.y);
        ImVec2 second_part_size = ImGui::CalcTextSize(second_part.c_str());

        ImVec2 shadow_min = second_part_pos;
        ImVec2 shadow_max = ImVec2(second_part_pos.x + second_part_size.x, second_part_pos.y + second_part_size.y);

        ui::items::text_shadow(draw, text_pos, ImColor(250, 250, 250), first_part.c_str());
        ui::items::text_shadow(draw, second_part_pos, ImGui::GetColorU32(ui::colors::main), second_part.c_str());

        draw->AddShadowRect(
            shadow_min, shadow_max,
            ImGui::GetColorU32(ImVec4(ui::colors::main.x, ui::colors::main.y, ui::colors::main.z, 0.45f)),
            120, ImVec2(0, 0), 0, 0
        );
    }
    else
    {
        ui::items::text_shadow(draw, text_pos, ImColor(250, 250, 250), title);
    }

    draw->PopClipRect();

    ImGui::PopFont();
}

void ui::render_outline()
{
    ImVec2 pos(ImGui::GetWindowPos());
    ImVec2 rect_size(pos.x + ui::size.x, pos.y + ui::size.y);

    ImGui::GetBackgroundDrawList()->AddRect(
        pos,
        rect_size,
        IM_COL32(
            ui::colors::outline.x * 255,
            ui::colors::outline.y * 255,
            ui::colors::outline.z * 255,
            ui::colors::outline.w * 255),
        ui::rounding - 1,
        ImDrawFlags_RoundCornersAll);
}