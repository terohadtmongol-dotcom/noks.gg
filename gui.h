#pragma once

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "imgui_internal.h"
#include <d3d11.h>
// D3DX11tex.h is deprecated and no longer included in modern Windows SDK
// #include <D3DX11tex.h>
// #pragma comment(lib, "D3DX11.lib")

#include <string>
#include <vector>
#include <unordered_map>
#include <cctype> 
#include <ranges>
#include <algorithm>

inline const char* keys[] =
{
	"None",
	"Mouse 1",
	"Mouse 2",
	"Cn",
	"Mouse 3",
	"Mouse 4",
	"Mouse 5",
	"-",
	"Back",
	"Tab",
	"-",
	"-",
	"Clr",
	"Enter",
	"-",
	"-",
	"Shift",
	"Ctrl",
	"Menu",
	"Pause",
	"Caps Lock",
	"Kan",
	"-",
	"Jun",
	"Fin",
	"Kan",
	"-",
	"Escape",
	"Con",
	"Nco",
	"Acc",
	"Mad",
	"Space",
	"Pgu",
	"Pgd",
	"End",
	"Home",
	"Left",
	"Up",
	"Right",
	"Down",
	"Sel",
	"Pri",
	"Exe",
	"Pri",
	"Ins",
	"Delete",
	"Hel",
	"0",
	"1",
	"2",
	"3",
	"4",
	"5",
	"6",
	"7",
	"8",
	"9",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"A",
	"B",
	"C",
	"D",
	"E",
	"F",
	"G",
	"H",
	"I",
	"J",
	"K",
	"L",
	"M",
	"N",
	"O",
	"P",
	"Q",
	"R",
	"S",
	"T",
	"U",
	"V",
	"W",
	"X",
	"Y",
	"Z",
	"Win",
	"Win",
	"App",
	"-",
	"Sle",
	"Numpad 0",
	"Numpad 1",
	"Numpad 2",
	"Numpad 3",
	"Numpad 4",
	"Numpad 5",
	"Numpad 6",
	"Numpad 7",
	"Numpad 8",
	"Numpad 9",
	"Mul",
	"Add",
	"Sep",
	"Min",
	"Delete",
	"Div",
	"F1",
	"F2",
	"F3",
	"F4",
	"F5",
	"F6",
	"F7",
	"F8",
	"F9",
	"F10",
	"F11",
	"F12",
	"F13",
	"F14",
	"F15",
	"F16",
	"F17",
	"F18",
	"F19",
	"F20",
	"F21",
	"F22",
	"F23",
	"F24",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"Num",
	"Scr",
	"Equ",
	"Mas",
	"Toy",
	"Oya",
	"Oya",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"-",
	"Shift",
	"Shift",
	"Ctrl",
	"Ctrl",
	"Alt",
	"Alt"
};


inline ID3D11Device* g_pd3dDevice = nullptr;
inline ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
inline IDXGISwapChain* g_pSwapChain = nullptr;
inline UINT            g_ResizeWidth = 0, g_ResizeHeight = 0;
inline ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

namespace images
{
    // Images removed
};

struct Fonts {
    ImFont* spacegrotesk_medium[3];
    ImFont* Mulish[3];
    ImFont* widget_icon[3];
    ImFont* tab_icon;
}; inline Fonts font;

struct TabSub
{
	std::string name;
};

struct TabCategory {
	std::string category_name; 
	std::string name;  
	std::string icon;

	struct Subtab {
		std::string name;
	};

	std::vector<Subtab> subtabs;

	bool open = false;
	int active_subtab = 0;

	float anim_open = 0.0f;
	float arrow_anim = 0.0f;
	std::vector<float> subtab_anim;
	std::vector<float> subtab_alpha;
};

extern std::vector<TabCategory> categories;
inline int selected_tab_index = 0;
inline std::vector<float> tab_lerp_values;
inline bool has_scrollbar = false;
inline int child_width = 320;

enum KeyStyle {
	ALWAYS_ON = 0,
	TOGGLE,
	HOLD,
};

inline std::unordered_map<int, bool> key_states;

struct KeybindEntry {
	std::string name;
	int* key;
	bool* enabled;
	int mode = 2;
	float alpha = 0.f; 
};

inline std::unordered_map<int, bool> toggle_states;
inline std::vector<KeybindEntry> keybinds;
inline ImVec2 list_pos = ImVec2(400, 300);
inline bool dragging = false;
inline ImVec2 drag_offset;

struct SubTabAnimState {
    int last_subtab = -1;
    int current_subtab = 0;
    float alpha_in = 0.0f; 
    float alpha_out = 1.0f;
    float transition_timer = 0.0f;
};
inline SubTabAnimState subtab_anim_states[64];

struct MinimizeData {
    bool target_minimized = false;
    float animated_height = 0.0f;
    float arrow_rotation = 0.0f; 
};

static std::unordered_map<ImGuiID, MinimizeData> minimize_data;
static float ui_alpha = 0.0f;

namespace ui
{
    inline ImVec2 size = ImVec2(640, 600);
    const float rounding = 6.f;

    // intialize font
    void initialize_fonts();

	void initialize_intro_anim();

    // initialize images
    void initialize_images();

    // initialize tabs
    void initialize_tabs();

    // render background
    void render_background();

	// get tab alpha
	float get_tab_alpha(int index);

	void reset_positions(ImVec2 base_left, ImVec2 base_right, float space_x, float space_y);
	bool begin_child_left(const char* id, int height);
	bool begin_child_right(const char* id, int height);

	// render tabs
	void render_tabs();

	// render tabs content
	void render_tabs_content();

	// render title
	void render_title();

	// update keybind
	void update_keybind(int key, int key_style, bool& keybind_state, bool enable);

	void add_keybind(const char* name, int* key, bool* enabled);

	bool is_tab_and_subtab_selected(const std::string& tab_name, const std::string& subtab_name);

	void render_watermark();

    // render outline
    void render_outline();

    namespace tabs
    {
		void aimbott(const TabCategory tab);
		void visualsss(const TabCategory tab);
		void combat(const TabCategory tab);

	};

    namespace items
    {
        void text_shadow(ImDrawList* draw_list, ImVec2 pos, ImColor text_color, const char* text);
    };
};