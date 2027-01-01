#include <pstdlib.h>
#include <pio.h>

#include <ltdl.h>

#include <Common/err-codes.h>
#include <Common/paths.h>
#include <Common/event-sys/keycodes.h>
#include <Common/application_connector.h>

#include <Engine/pheonix-engine.h>
#include <Engine/event-sys/menu-events.h>
#include <Engine/event-sys/scene_context_panel_events.h>
#include <Engine/editor.h>

#include <Systems/utils.h>
#include <Systems/window-sys.h>
#include <Systems/event-sys.h>
#include <Systems/rendering-sys.h>
#include <Systems/font.h>
#include <Systems/rendering-sys/loader.h>
#include <Systems/core/initializer.h>

typedef struct {
    bool valid;
    bool build_psdf;
    char* build_psdf_json;
    char* build_psdf_out;
    bool help;
	bool vsync;
	PX_EditorMode base_scene_type;
	PX_GPU_Backend gpu_backend;
} t_args;

typedef struct engine_ui_panel {
	bool fixed;

	struct engine_ui_panel* bottom;
	struct engine_ui_panel* top;
	struct engine_ui_panel* right;
	struct engine_ui_panel* left;

	PX_AnchorRect* anchor;
} t_engine_ui_panel;

// Main
char* engine_exec_path = NULL;
static bool engine_running = false;

#ifdef _WIN32
	HINSTANCE g_main_hinstance; // windows.h already included by pheonix-engine.h
#endif

// Window Info
static int engine_window_main_w = 1000;
static int engine_window_main_h = 800;
static const PX_WindowDesign engine_window_main_design = (const PX_WindowDesign){
    .bg_color = 0xFFFFFFFF,
    .fg_color = 0x000000FF,
    .border_radius = 0,
    .border_thickness = 0,
    .border_color = 0x00000000,
    .title_bar_height = 0,
    .title_bar_color = 0x00000000,
    .title_text_color = 0x00000000
};

// Window Contexts
PX_WContext engine_window_context_main = {0};

// Windows
PX_Window engine_window_main = (PX_Window){
    .width = 1000,
    .height = 800,
    .title = "Pheonix Engine",
    .handle = -1,
    .vsync_off = false
};

// Fonts
PX_Font* engine_font_ui = NULL;

// Themes
// Dark Theme
const PX_Color4 engine_2d_theme_dark_text_color = (const PX_Color4){(float)0xFF, (float)0xFF, (float)0xFF, (float)0xFF};
const PX_Color4 engine_2d_theme_dark_text_hover_color = (const PX_Color4){(float)0xD4, (float)0xD4, (float)0xD4, (float)0xFF};
const PX_Color4 engine_2d_theme_dark_panel_color1 = (const PX_Color4){(float)0x1A, (float)0x1A, (float)0x1A, (float)0xFF};
const PX_Color4 engine_2d_theme_dark_subpanel_color1 = (const PX_Color4){(float)0x36, (float)0x36, (float)0x36, (float)0xFF};
const float engine_2d_theme_dark_cradius = 0.0f;
const float engine_2d_theme_dark_noise = 0.0f;

// Mouse Info
static int engine_mouse_x = 0;
static int engine_mouse_y = 0;
static int engine_mouse_last_x = 0;
static int engine_mouse_last_y = 0;
static int engine_mouse_saved_x = 0;
static int engine_mouse_saved_y = 0;
static bool engine_mouse_locked = false;
static bool engine_mouse_ignore1 = false;
static bool engine_mouse_down = false;
static PX_EKeycodes engine_mouse_down_keycode = EKeycode_Unknown;

// Dropdowns
static usize_t engine_menu_dropdown_widget_identifier = 0;
static PX_Dropdown engine_menu_dropdown = {
	.text_start_offset = (const PX_Vector2){4, 8},
	.node_spacing = 16.0f,
	.font_size = 16.0f,
	.panel_color = engine_2d_theme_dark_panel_color1,
	.subpanel_color = engine_2d_theme_dark_subpanel_color1,
	.text_hover_color = engine_2d_theme_dark_text_hover_color,
	.text_color = engine_2d_theme_dark_text_color,
	.noise = engine_2d_theme_dark_noise,
	.cradius = engine_2d_theme_dark_cradius,
	.hover_index = -1,
	.visible = true,
	.screen_pos_fixed = true
};
static usize_t engine_scene_panel_context_menu_widget_identifier = 0;
static PX_Dropdown engine_scene_panel_context_menu = {
	.text_start_offset = (const PX_Vector2){4, 8},
	.node_spacing = 16.0f,
	.font_size = 16.0f,
	.panel_color = engine_2d_theme_dark_subpanel_color1,
	.subpanel_color = engine_2d_theme_dark_subpanel_color1,
	.text_hover_color = engine_2d_theme_dark_text_hover_color,
	.text_color = engine_2d_theme_dark_text_color,
	.noise = engine_2d_theme_dark_noise,
	.cradius = engine_2d_theme_dark_cradius,
	.hover_index = -1,
	.visible = false,
	.screen_pos_fixed = true
};

// Engine 3D Objects
PX_EditorGrid_3D engine_3drenderer_editor_grid = {
    .visible = true,
    .half_size = 100,
    .color = (const PX_Color4){(float)0x24, (float)0x24, (float)0x24, (float)0xFF},
    .spacing = 5.0f
};
static usize_t engine_3drenderer_gizmo_idx;
// Engine 2D Objects

PX_EditorGrid_2D engine_2drenderer_editor_grid = {
    .visible = true,
    .half_size = 100,
    .color = (const PX_Color4){(float)0x24, (float)0x24, (float)0x24, (float)0xFF},
    .spacing = 0.05f
};
static usize_t engine_2drenderer_gizmo_idx;

// 3D Renderer
PX_Scene_3D engine_3drenderer_main_scene = {0};
static float engine_3drenderer_scene_cam_speed = 1.0f;
static bool engine_3drenderer_scene_cam_speed_doubled = false;
static bool engine_3drenderer_hover_on_gizmo = false;

// 2D Renderer
PX_Scene_2D engine_2drenderer_main_scene = {0};
static float engine_2drenderer_scene_cam_speed = 6.0f;
static bool engine_2drenderer_scene_cam_speed_doubled = false;
static bool engine_2drenderer_hover_on_gizmo = false;

// Anchors
static PX_AnchorRect engine_anchor_menubar = {
    .x = 0.0f, .y = 0.0f,
    .w = 1.0f, .h = 0.05f,
	.window = (void*)&engine_window_main
};
static PX_AnchorRect engine_anchor_scene_panel = {
    .x = 0.0f, .y = 0.06f,
    .w = 0.25f, .h = 0.45f,
	.window = (void*)&engine_window_main
};
static PX_AnchorRect engine_anchor_scene_properties_panel = {
    .x = 0.0f, .y = 0.52f,
    .w = 0.25f, .h = 0.48f,
	.window = (void*)&engine_window_main
};
static PX_AnchorRect engine_anchor_scene_editor = {
    .x = 0.25f, .y = 0.05f,
    .w = 0.75f, .h = 0.95f,
	.window = (void*)&engine_window_main
};
static PX_AnchorRect engine_anchor_all = {
    .x = 0.0f, .y = 0.0f,
    .w = 1.0f, .h = 1.0f,
	.window = (void*)&engine_window_main
};

// Engine UI Panels
static t_engine_ui_panel engine_ui_panel_menubar = {
	.fixed = true,
	.anchor = &engine_anchor_menubar
};
static t_engine_ui_panel engine_ui_panel_scene_panel = {
	.fixed = false,
	.anchor = &engine_anchor_scene_panel
};
static t_engine_ui_panel engine_ui_panel_scene_properties_panel = {
	.fixed = false,
	.anchor = &engine_anchor_scene_properties_panel
};
static t_engine_ui_panel engine_ui_panel_scene_editor = {
	.fixed = false,
	.anchor = &engine_anchor_scene_editor
};

static bool engine_flag_panel_resize = false;
static bool engine_flag_panel_resize_y = false;
static bool engine_flag_panel_resize_x = false;
static t_engine_ui_panel* engine_flag_panel_resize_panel = NULL;
static PX_Vector2 engine_flag_panel_resize_og_mouse_pos = (PX_Vector2){0};

// Picker and Gizmo
static u32 engine_picker_last_hover_id = 0x0;
static u32 engine_picker_dragging_gizmo = 0x0;

static void print_help(void) {
    fprint("Usage: pheonix-engine [--COMMANDS]\n");
    fprint("Commands:\n");
    fprint("\tbuild-psdf <.json file containing SDF info> <output PSDF path>: Builds PSDF files from SDF files\n");
	fprint("\tbase-scene-type <3d|2d>: Specifies the starting scene type. Value can be only '3d' or '2d'\n");
	fprint("\tgpu-backend <vulkan|opengl>: Specifies the GPU Backend API to use. Value can be only 'vulkan' or 'opengl'\n");
	fprint("\tno-vsync: Turns off Vertical Synchronization\n");
    fprint("\thelp: Prints this help message\n");
}

static void parse_args(t_args* args, int argc, char** argv) {
    args->valid = true;
    args->help = false;
    args->build_psdf = false;
    args->build_psdf_json = NULL;
    args->build_psdf_out = NULL;
	args->base_scene_type = PX_EDITOR_MODE_3D;
	args->gpu_backend = PX_RS_GPU_BACKEND_OPENGL;
	args->vsync = true;
    
    for (int i = 1; i < argc; i++) {
        char* opt = argv[i];

        if (strcmp(opt, "--help") == 0) {
            args->help = true;
        } else if (strcmp(opt, "--build-psdf") == 0) {
            if (i + 2 >= argc) {
                fprints(s_stderr, "Usage: pheonix-engine --build-psdf <json> <output>\n\tUse --help for more info!\n");
                args->valid = false;
                break;
            }
           
            args->build_psdf = true;
            args->build_psdf_json = argv[++i];
            args->build_psdf_out = argv[++i];
        } else if (strcmp(opt, "--base-scene-type") == 0) {
			if (i + 1 >= argc) {
                fprints(s_stderr, "Usage: pheonix-engine --base-scene-type <3d|2d>\n\tUse --help for more info!\n");
                args->valid = false;
                break;
            }

			char* type = argv[++i];
			if (strcmp(type, "3d") == 0) {
				args->base_scene_type = PX_EDITOR_MODE_3D;
			} else if (strcmp(type, "2d") == 0) {
				args->base_scene_type = PX_EDITOR_MODE_2D;
			} else {
				fprints(s_stderr, "Usage: pheonix-engine --base-scene-type <3d|2d>\n\tBase Scene Type can only be '3d' or '2d'\n\tUse --help for more info!\n");
                args->valid = false;
                break;
			}
		} else if (strcmp(opt, "--gpu-backend") == 0) {
			if (i + 1 >= argc) {
                fprints(s_stderr, "Usage: pheonix-engine --gpu-backend <vulkan|opengl>\n\tUse --help for more info!\n");
                args->valid = false;
                break;
            }

			char* type = argv[++i];
			if (strcmp(type, "vulkan") == 0) {
				args->gpu_backend = PX_RS_GPU_BACKEND_VULKAN;
			} else if (strcmp(type, "opengl") == 0) {
				args->gpu_backend = PX_RS_GPU_BACKEND_OPENGL;
			} else {
				fprints(s_stderr, "Usage: pheonix-engine --gpu-backend <vulkan|opengl>\n\tGPU Backend API can only be 'vulkan' or 'opengl'\n\tUse --help for more info!\n");
                args->valid = false;
                break;
			}
		} else if (strcmp(opt, "--no-vsync") == 0) {
			args->vsync = false;
		} else {
            fprints(s_stderr, "Usage: pheonix-engine [--COMMANDS]\n\tUse --help for more info!\n");
            args->valid = false;
            break;
        }
    }
}

void enginef_deinit_3drenderer_main_scene(void) {
	for (usize_t i = 0; i < engine_3drenderer_main_scene.object_count; i++) {
		PX_3D_Object* obj = &engine_3drenderer_main_scene.objects[i];
		px_util_destroy_3d_object(obj);
	}
}

void enginef_deinit_2drenderer_main_scene(void) {
	for (usize_t i = 0; i < engine_2drenderer_main_scene.object_count; i++) {
		PX_2D_Object* obj = &engine_2drenderer_main_scene.objects[i];
		px_util_destroy_2d_object(obj);
	}
}

static void enginef_cleanup(void) {
	enginef_deinit_3drenderer_main_scene();
	enginef_deinit_2drenderer_main_scene();

	event_sys_deinit();

	if (engine_menu_dropdown_widget_identifier > 0) event_unregister_widget(engine_menu_dropdown_widget_identifier);
    px_util_dropdown_destroy(&engine_menu_dropdown);
	
	if (engine_scene_panel_context_menu_widget_identifier > 0) event_unregister_widget(engine_scene_panel_context_menu_widget_identifier);
	px_util_dropdown_destroy(&engine_scene_panel_context_menu);

    px_font_destroy(engine_font_ui);
    px_rs_shutdown();
    px_ws_destroy(&engine_window_main);
    px_ws_shutdown();

	if (engine_exec_path) { dealloc(engine_exec_path); engine_exec_path = NULL; }
	lt_dlexit();
}

static bool enginef_init_dropdowns(void) {
	// Main Menu Bar
    PX_Transform2 menubar_t = px_util_convert_anchor_to_transform(engine_anchor_menubar);

    engine_menu_dropdown.font = engine_font_ui;
    engine_menu_dropdown.transform = (PX_Transform2){.pos = menubar_t.pos, .scale = menubar_t.scale, .rot = 0.0f};

    PX_DropdownNode* root = px_util_dropdown_node_create(NULL, NULL, 0, engine_menu_dropdown.font, engine_menu_dropdown.font_size, NULL);
    if (!root) return false;
	root->open = true;
	root->vertical = false;
	root->scale = engine_menu_dropdown.transform.scale;
	root->rot =	engine_menu_dropdown.transform.rot;

    // File
    PX_DropdownNode* file = px_util_dropdown_node_create("File", root, 1, engine_menu_dropdown.font, engine_menu_dropdown.font_size, NULL);
	if (!file) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* file_new = px_util_dropdown_node_create("New", file, 1000, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!file_new) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* file_open = px_util_dropdown_node_create("Open", file, 1001, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!file_open) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* file_save = px_util_dropdown_node_create("Save", file, 1002, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!file_save) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* file_save_as = px_util_dropdown_node_create("Save As", file, 1003, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!file_save_as) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* file_import = px_util_dropdown_node_create("Import", file, 1004, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!file_import) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* file_exit = px_util_dropdown_node_create("Exit", file, 1005, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!file_exit) goto menu_bar_cleanup_n_exit;

	// File -> New File
    PX_DropdownNode* new_project = px_util_dropdown_node_create("Project", file_new, 10001, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!new_project) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* new_scene = px_util_dropdown_node_create("Scene", file_new, 10002, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!new_scene) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* new_file = px_util_dropdown_node_create("File", file_new, 10003, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
    if (!new_file) goto menu_bar_cleanup_n_exit;


    // Edit
    PX_DropdownNode* edit = px_util_dropdown_node_create("Edit", root, 2, engine_menu_dropdown.font, engine_menu_dropdown.font_size, NULL);
	if (!edit) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* edit_undo = px_util_dropdown_node_create("Undo", edit, 2000, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!edit_undo) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* edit_redo = px_util_dropdown_node_create("Redo", edit, 2001, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
    if (!edit_redo) goto menu_bar_cleanup_n_exit;


    // View
    PX_DropdownNode* view = px_util_dropdown_node_create("View", root, 3, engine_menu_dropdown.font, engine_menu_dropdown.font_size, NULL);
	if (!view) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* view_fullscreen = px_util_dropdown_node_create("Fullscreen", view, 3000, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
	if (!view_fullscreen) goto menu_bar_cleanup_n_exit;
	PX_DropdownNode* view_toggle_3d_2d = px_util_dropdown_node_create("Toggle 3D/2D", view, 3001, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
    if (!view_toggle_3d_2d) goto menu_bar_cleanup_n_exit;

    // Help
    PX_DropdownNode* help = px_util_dropdown_node_create("Help", root, 4, engine_menu_dropdown.font, engine_menu_dropdown.font_size, NULL);
	if (!help) goto menu_bar_cleanup_n_exit;
    PX_DropdownNode* help_about = px_util_dropdown_node_create("About", help, 4000, engine_menu_dropdown.font, engine_menu_dropdown.font_size, menu_evs_handle_events);
    if (!help_about) goto menu_bar_cleanup_n_exit;

    engine_menu_dropdown.root = root;

	PX_Event_Widget dd_w = {
		.type=PX_EVENT_WIDGET_TYPE_DROPDOWN,
		.dropdown={
			.dd=&engine_menu_dropdown,
			.close_main_panel_too=false
		}
	};
	
	engine_menu_dropdown_widget_identifier = event_register_widget(&dd_w);
	if (engine_menu_dropdown_widget_identifier < 1) goto menu_bar_cleanup_n_exit;

	// Scene Panel Context Menu
    engine_scene_panel_context_menu.font = engine_font_ui;
    engine_scene_panel_context_menu.transform = (PX_Transform2){.pos = (PX_Vector2){0}, .scale = (PX_Scale2){100, 100}, .rot = 0.0f};
    PX_DropdownNode* context_root = px_util_dropdown_node_create(NULL, NULL, 0, engine_scene_panel_context_menu.font, engine_scene_panel_context_menu.font_size, NULL);
	if (!context_root) goto scene_panel_context_menu_cleanup_n_exit;

	// Create
    PX_DropdownNode* create = px_util_dropdown_node_create("Create", context_root, 1, engine_scene_panel_context_menu.font, engine_scene_panel_context_menu.font_size, NULL);
	if (!create) goto scene_panel_context_menu_cleanup_n_exit;
    PX_DropdownNode* create_2d = px_util_dropdown_node_create("2D", create, 1000, engine_scene_panel_context_menu.font, engine_scene_panel_context_menu.font_size, NULL);
	if (!create_2d) goto scene_panel_context_menu_cleanup_n_exit;

	// Create -> 2D
	PX_DropdownNode* create_2d_panel = px_util_dropdown_node_create("Panel", create_2d, 10001, engine_scene_panel_context_menu.font, engine_scene_panel_context_menu.font_size, scene_context_panel_evs_handle_events);
    if (!create_2d_panel) goto scene_panel_context_menu_cleanup_n_exit;
	PX_DropdownNode* create_2d_circle = px_util_dropdown_node_create("Cricle", create_2d, 10002, engine_scene_panel_context_menu.font, engine_scene_panel_context_menu.font_size, scene_context_panel_evs_handle_events);
    if (!create_2d_circle) goto scene_panel_context_menu_cleanup_n_exit;

	context_root->open = true;
	context_root->vertical = true;
	context_root->scale = engine_scene_panel_context_menu.transform.scale;
	context_root->rot =	engine_scene_panel_context_menu.transform.rot;

    engine_scene_panel_context_menu.root = context_root;
	dd_w = (PX_Event_Widget){
		.type=PX_EVENT_WIDGET_TYPE_DROPDOWN,
		.dropdown={
			.dd=&engine_scene_panel_context_menu,
			.close_main_panel_too=true
		}
	};
	
	engine_scene_panel_context_menu_widget_identifier = event_register_widget(&dd_w);
	if (engine_scene_panel_context_menu_widget_identifier < 1) goto scene_panel_context_menu_cleanup_n_exit;

    return true;

	scene_panel_context_menu_cleanup_n_exit: {
		px_util_dropdown_node_destroy(context_root);
		engine_scene_panel_context_menu.root = NULL;
	}
	menu_bar_cleanup_n_exit: {
		px_util_dropdown_node_destroy(root);
		engine_menu_dropdown.root = NULL;
		return false;
	}
}

static void enginef_init_ui_panels(void) {
	// Menubar (Fixed)
	engine_ui_panel_menubar.top = NULL;
	engine_ui_panel_menubar.right = NULL;
	engine_ui_panel_menubar.left = NULL;
	engine_ui_panel_menubar.bottom = NULL;

	// Scene Panel
	engine_ui_panel_scene_panel.top = &engine_ui_panel_menubar;
	engine_ui_panel_scene_panel.right = &engine_ui_panel_scene_editor;
	engine_ui_panel_scene_panel.left = NULL;
	engine_ui_panel_scene_panel.bottom = &engine_ui_panel_scene_properties_panel;

	// Scene Properties Panel
	engine_ui_panel_scene_properties_panel.top = &engine_ui_panel_scene_panel;
	engine_ui_panel_scene_properties_panel.right = &engine_ui_panel_scene_editor;
	engine_ui_panel_scene_properties_panel.left = NULL;
	engine_ui_panel_scene_properties_panel.bottom = NULL;

	// Scene Editor
	engine_ui_panel_scene_editor.top = &engine_ui_panel_menubar;
	engine_ui_panel_scene_editor.right = NULL;
	engine_ui_panel_scene_editor.left = &engine_ui_panel_scene_panel;
	engine_ui_panel_scene_editor.bottom = NULL;
}

static void enginef_event_mouse_click(void) {
    // Scene Panel
    editor_click_scene_panel((PX_Vector2){engine_mouse_x, engine_mouse_y}, px_util_convert_anchor_to_transform(engine_anchor_scene_panel));
	return;

	// Resize Check
	// Scene Panel (x)
	PX_AnchorRect edge_anchor_x = {
		.window = &engine_window_main,
		.x = engine_anchor_scene_panel.x, .y = engine_anchor_scene_panel.y,
		.w = 2, .h = engine_anchor_scene_panel.h
	};
	if (is_mouse_on_anchor(edge_anchor_x)) {
		engine_flag_panel_resize_panel = &engine_ui_panel_scene_panel,
		engine_flag_panel_resize_og_mouse_pos = (PX_Vector2){engine_mouse_x, engine_mouse_y};
		engine_flag_panel_resize = true;
		engine_flag_panel_resize_x = true;
		engine_flag_panel_resize_y = false;
	}

	PX_AnchorRect edge_anchor_y = {
		.window = &engine_window_main,
		.x = engine_anchor_scene_panel.x, .y = engine_anchor_scene_panel.y,
		.w = engine_anchor_scene_panel.w, .h = 2
	};
	if (is_mouse_on_anchor(edge_anchor_y)) {
		engine_flag_panel_resize_panel = &engine_ui_panel_scene_panel,
		engine_flag_panel_resize_og_mouse_pos = (PX_Vector2){engine_mouse_x, engine_mouse_y};
		engine_flag_panel_resize = true;
		engine_flag_panel_resize_y = true;
		engine_flag_panel_resize_x = false;
	}
}

static void enginef_event_mouse_down(void) {
	// Gizmos
	if ((engine_3drenderer_hover_on_gizmo || engine_picker_dragging_gizmo != 0x0) && engine_3drenderer_main_scene.active_object) {
		// TODO: Implement proper 3D Gizmo handling

		// if (engine_picker_dragging_gizmo == 0x0) engine_picker_dragging_gizmo = engine_picker_last_hover_id;
		// engine_3drenderer_hover_on_gizmo = true;

		// PX_Vector2 delta = (PX_Vector2){engine_mouse_x - engine_mouse_last_x, engine_mouse_y - engine_mouse_last_y};
		
		// u8 subID = (engine_picker_dragging_gizmo >> 8) & 0xFF;
		// switch (subID) {
		// 	case 0: engine_3drenderer_main_scene.active_object->local_transform.pos.x += delta.x; // X
		// 	case 1: engine_3drenderer_main_scene.active_object->local_transform.pos.y += delta.y; // Y
		// 	case 2: engine_3drenderer_main_scene.active_object->local_transform.pos.z += delta.z; // Z
		// }
	} else if ((engine_2drenderer_hover_on_gizmo || engine_picker_dragging_gizmo != 0x0) && engine_2drenderer_main_scene.active_object) {
		if (engine_picker_dragging_gizmo == 0x0) engine_picker_dragging_gizmo = engine_picker_last_hover_id;
		engine_2drenderer_hover_on_gizmo = true;

		PX_Vector2 delta = (PX_Vector2){engine_mouse_x - engine_mouse_last_x, engine_mouse_y - engine_mouse_last_y};
		u8 subID = (engine_picker_dragging_gizmo >> 8) & 0xFF;

		float zoom = px_rs_get_scene_cam_2d_zoom();
		switch (subID) {
			case 0: engine_2drenderer_main_scene.active_object->local_transform.pos.x += delta.x/zoom; break; // X
			case 1: engine_2drenderer_main_scene.active_object->local_transform.pos.y += delta.y/zoom; break; // Y
			default: break;
		}
	}
}

static void enginef_event_mouse_up(void) {
	engine_picker_dragging_gizmo = false;
}

static void enginef_event_mouse_right_click(void) {
	if (is_mouse_on_anchor(engine_anchor_scene_panel)) {
		// Show Context Dropdown
		engine_scene_panel_context_menu.transform.pos = (PX_Vector2){engine_mouse_x, engine_mouse_y};
		engine_scene_panel_context_menu.visible = true;
		return;
	}

	if (engine_scene_panel_context_menu.visible) engine_scene_panel_context_menu.visible = false;
	if (is_mouse_on_anchor(engine_anchor_scene_editor)) {
		engine_mouse_locked = true;
		engine_mouse_saved_x = engine_mouse_x;
		engine_mouse_saved_y = engine_mouse_y;
		px_ws_set_mouse_locked(&engine_window_main, true);
	}
}

static void enginef_core_render(void) {
    // Scene Panel
    editor_draw_scene_panel(engine_anchor_all, (PX_Vector2){engine_mouse_x, engine_mouse_y}, px_util_convert_anchor_to_transform(engine_anchor_scene_panel));

	// Scene Properties Panel
    editor_draw_properties_panel(engine_anchor_all, px_util_convert_anchor_to_transform(engine_anchor_scene_properties_panel));

    // Dropdowns
    PX_Transform2 menubar_t = px_util_convert_anchor_to_transform(engine_anchor_menubar);
    engine_menu_dropdown.transform.scale = menubar_t.scale;
    engine_menu_dropdown.transform.pos = menubar_t.pos;
    px_rs_draw_dropdown(engine_anchor_all, &engine_menu_dropdown);
	px_rs_draw_dropdown(engine_anchor_all, &engine_scene_panel_context_menu);

    // Gizmos
    if (engine_3drenderer_main_scene.active_object != NULL) {
        if (engine_3drenderer_gizmo_idx < engine_3drenderer_main_scene.editor_object_count) {
            PX_3D_Editor_Object* gizmo = &engine_3drenderer_main_scene.editor_objects[engine_3drenderer_gizmo_idx];
            gizmo->world_transform = (PX_Transform3){.pos=(PX_Vector3){0}, .scale=(PX_Scale3){1,1,1}, .rot=(PX_Orientation3){0,0,0,1}};

			PX_3D_Object* c = engine_3drenderer_main_scene.active_object;
			PX_Transform3 finalT = px_util_transform3_combine(c->local_transform, c->world_transform);

			while (c) {
				c = c->parent;
				if (!c) break;

				PX_Transform3 finalPT = px_util_transform3_combine(c->local_transform, c->world_transform);
				finalT = px_util_transform3_combine(finalPT, finalT);
			}

			gizmo->local_transform = finalT;
            gizmo->active = true;
        }
    } else if (engine_3drenderer_gizmo_idx < engine_3drenderer_main_scene.editor_object_count) {
		PX_3D_Editor_Object* gizmo = &engine_3drenderer_main_scene.editor_objects[engine_3drenderer_gizmo_idx];
        gizmo->active = false;
	}
	if (engine_2drenderer_main_scene.active_object != NULL) {
        if (engine_2drenderer_gizmo_idx < engine_2drenderer_main_scene.editor_object_count) {
            PX_2D_Editor_Object* gizmo = &engine_2drenderer_main_scene.editor_objects[engine_2drenderer_gizmo_idx];
            gizmo->world_transform = (PX_Transform2){.pos=(PX_Vector2){0}, .scale=(PX_Scale2){1,1}, .rot=0.0f};

			PX_2D_Object* c = engine_2drenderer_main_scene.active_object;
			PX_Transform2 finalT = px_util_transform2_combine(c->world_transform, c->local_transform);

			while (c) {
				c = c->parent;
				if (!c) break;

				PX_Transform2 finalPT = px_util_transform2_combine(c->world_transform, c->local_transform);
				finalT = px_util_transform2_combine(finalPT, finalT);
			}

			gizmo->local_transform = finalT;
            gizmo->active = true;
        }
    } else if (engine_2drenderer_gizmo_idx < engine_2drenderer_main_scene.editor_object_count) {
		PX_2D_Editor_Object* gizmo = &engine_2drenderer_main_scene.editor_objects[engine_2drenderer_gizmo_idx];
		gizmo->active = false;
	}

	// Resize Handling
	if (engine_flag_panel_resize && engine_flag_panel_resize_panel && engine_flag_panel_resize_panel->anchor && engine_flag_panel_resize_panel->anchor->window) {
		t_engine_ui_panel* panel = engine_flag_panel_resize_panel;

		float x_diff = engine_mouse_x - engine_flag_panel_resize_og_mouse_pos.x;
		// float y_diff = engine_mouse_y - engine_flag_panel_resize_og_mouse_pos.y;

		float normalized_x_diff = x_diff / ((PX_Window*)panel->anchor->window)->width;
		// float normalized_y_diff = y_diff / ((PX_Window*)panel->anchor->window)->height;

		if (engine_flag_panel_resize_x) {
			t_engine_ui_panel* neighbor = NULL;
			if (normalized_x_diff > 0.0f) neighbor = panel->right;
			else neighbor = panel->left;

			bool neighbor_fixed = neighbor && neighbor->fixed;
			if (!neighbor_fixed) {
				panel->anchor->w += normalized_x_diff;
				// if (neighbor && neighbor->anchor) {
				// 	neighbor->anchor->w -= normalized_x_diff;
				// 	neighbor->anchor->x -= normalized_x_diff;
				// }
			} else {
				// Don't resize into a fixed panel.
				// if (normalized_x_diff > 0.0f) panel->anchor->w += normalized_x_diff;
				// else panel->anchor->w += normalized_x_diff;
			}
		}

		panel->anchor->w = max(0.0f, min(1.0f, panel->anchor->w));
    	panel->anchor->h = max(0.0f, min(1.0f, panel->anchor->h));

		if (panel->right && panel->right->anchor) panel->right->anchor->w = max(0.0f, min(1.0f, panel->right->anchor->w));
		if (panel->left && panel->left->anchor) panel->left->anchor->w = max(0.0f, min(1.0f, panel->left->anchor->w));
		if (panel->top && panel->top->anchor) panel->top->anchor->h = max(0.0f, min(1.0f, panel->top->anchor->h));
		if (panel->bottom && panel->bottom->anchor) panel->bottom->anchor->h = max(0.0f, min(1.0f, panel->bottom->anchor->h));

		engine_flag_panel_resize_og_mouse_pos.x = engine_mouse_x;
    	engine_flag_panel_resize_og_mouse_pos.y = engine_mouse_y;
	}
}

static void enginef_core_handle_core_signals(PX_Event_GSignal* core_signal, bool core_signal_active) {
    if (!core_signal || !core_signal_active) goto non_gsignal_checks;

    switch (core_signal->type) {
        case EVENT_GSIGNAL_CORE_QUIT: engine_running = false; break;
        default: break;
    }

	non_gsignal_checks: {}

	// Picker FBO
	if (engine_picker_last_hover_id != 0x0) {
		// ID: 16 bits, SubID: 8 bits, 0xFF: 8 bits
		u16 id = (engine_picker_last_hover_id >> 16) & 0xFFFF;
		
		switch (id) {
			case 1: { // 3D Gizmo
				engine_3drenderer_hover_on_gizmo = true;
				engine_2drenderer_hover_on_gizmo = false;
				break;
			}
			case 3: { // 2D Gizmo
				engine_2drenderer_hover_on_gizmo = true;
				engine_3drenderer_hover_on_gizmo = false;
				break;
			}

			default: goto gizmo_hover_reset;
		}
	} else {
		gizmo_hover_reset: {
			engine_3drenderer_hover_on_gizmo = false;
			engine_2drenderer_hover_on_gizmo = false;
		}
	}
}

void enginef_init_3drenderer_main_scene(void) {
    PX_3D_Editor_Object gridlines = {
        .active = true,
        .name = "Grid Lines",
        .type = PX_RS_OBJECT_3D_EDITOR_GRID,
        .has_children = false,
        .static_object = true,
        .local_transform = (PX_Transform3){.pos=(PX_Vector3){0, 0, 0}, .scale=(PX_Scale3){1, 1, 1}, .rot=(PX_Orientation3){.w=1}},
        .world_transform = (PX_Transform3){.pos=(PX_Vector3){0, 0, 0}, .scale=(PX_Scale3){1, 1, 1}, .rot=(PX_Orientation3){.w=1}},
        .ex_data_type = PX_RS_OBJECT_3D_EDITOR_GRID,
        .ex_data = &engine_3drenderer_editor_grid,
        .id = 0
    };
    engine_3drenderer_main_scene.editor_objects[engine_3drenderer_main_scene.editor_object_count++] = gridlines;
    PX_3D_Editor_Object gizmo = {
        .active = false,
        .name = "3D Position Gizmo",
        .type = PX_RS_OBJECT_3D_EDITOR_GIZMO,
        .has_children = false,
        .static_object = true,
        .local_transform = (PX_Transform3){.pos=(PX_Vector3){0, 0, 0}, .scale=(PX_Scale3){1, 1, 1}, .rot=(PX_Orientation3){.w=1}},
        .world_transform = (PX_Transform3){.pos=(PX_Vector3){0, 0, 0}, .scale=(PX_Scale3){1, 1, 1}, .rot=(PX_Orientation3){.w=1}},
        .ex_data_type = PX_RS_OBJECT_3D_EDITOR_GIZMO,
        .ex_data = &engine_3drenderer_hover_on_gizmo,
        .id = 1
    };
    engine_3drenderer_gizmo_idx = engine_3drenderer_main_scene.editor_object_count;
    engine_3drenderer_main_scene.editor_objects[engine_3drenderer_main_scene.editor_object_count++] = gizmo;
}

void enginef_init_2drenderer_main_scene(void) {
    PX_2D_Editor_Object gridlines = {
        .active = true,
        .name = "Grid Lines",
        .type = PX_RS_OBJECT_2D_EDITOR_GRID,
        .has_children = false,
        .static_object = true,
        .local_transform = (PX_Transform2){.pos=(PX_Vector2){0, 0}, .scale=(PX_Scale2){1, 1}, .rot=0},
        .world_transform = (PX_Transform2){.pos=(PX_Vector2){0, 0}, .scale=(PX_Scale2){1, 1}, .rot=0},
        .ex_data_type = PX_RS_OBJECT_2D_EDITOR_GRID,
        .ex_data = &engine_2drenderer_editor_grid,
        .id = 2
    };
    engine_2drenderer_main_scene.editor_objects[engine_2drenderer_main_scene.editor_object_count++] = gridlines;
    PX_2D_Editor_Object gizmo = {
        .active = false,
        .name = "2D Position Gizmo",
        .type = PX_RS_OBJECT_2D_EDITOR_GIZMO,
        .has_children = false,
        .static_object = true,
        .local_transform = (PX_Transform2){.pos=(PX_Vector2){0, 0}, .scale=(PX_Scale2){1, 1}, .rot=0},
        .world_transform = (PX_Transform2){.pos=(PX_Vector2){0, 0}, .scale=(PX_Scale2){1, 1}, .rot=0},
        .ex_data_type = PX_RS_OBJECT_2D_EDITOR_GIZMO,
        .ex_data = &engine_2drenderer_hover_on_gizmo,
        .id = 3
    };
    engine_2drenderer_gizmo_idx = engine_2drenderer_main_scene.editor_object_count;
    engine_2drenderer_main_scene.editor_objects[engine_2drenderer_main_scene.editor_object_count++] = gizmo;
}

static double enginef_core_get_time(void) {
	return (double)time_ns() / 1000000000.0;
}

int main(int argc, char** argv) {
	#ifdef _WIN32
		// Since pheonix-engine.h already includes windows.h, this will work fine
		g_main_hinstance = GetModuleHandleW(NULL);
	#endif

	if (lt_dlinit() != 0) {
		fprints(s_stderr, "Failed to initialize loader: %s\n", lt_dlerror());
		return ERR_MAIN_INIT_FAILED;
	}
	if (!aexitf(enginef_cleanup)) {
		fprints(s_stderr, "Failed to initialize exit handlers!\n");
		return ERR_MAIN_INIT_FAILED;
	}
	
    // Important Variables
    t_err_codes last_err = ERR_SUCCESS;

    // Parse Args
    t_args passed_args = {0};
    parse_args(&passed_args, argc, argv);

    if (!passed_args.valid) {
        return ERR_USAGE;
    }

    if (passed_args.build_psdf) {
        if (!passed_args.build_psdf_json || !passed_args.build_psdf_out) return ERR_USAGE;
        PX_SDFBuildDesc psdf_desc = {
            .pixel_size = 64, // 128 - HIGH DPI
            .atlas_size = 512, // 1024 - EXT
            .sdf_range = 8, // 16 - EXT
            .ascii_only = true // false - EXT
        };
        return px_sdf_build_font(passed_args.build_psdf_json, passed_args.build_psdf_out, &psdf_desc);
    }

    if (passed_args.help) {
        print_help();
        return ERR_SUCCESS;
    }

	// Set Exec Path
	engine_exec_path = px_util_get_exec_path();
	if (!engine_exec_path) {
		fprints(s_stderr, "Error: Failed to get executable path!\n");
		return ERR_FAILURE;
	}

	ConnectionInterface connection_interface = (ConnectionInterface){
		.executable_directory_path = engine_exec_path
	};
	#ifdef _WIN32
	connection_interface._win32_instance_handle = g_main_hinstance;
	#else
	connection_interface._win32_instance_handle = NULL;
	#endif

	last_err = px_initialize(connection_interface);
	if (last_err != ERR_SUCCESS) {
		fprints(s_stderr, "Error: Failed to initialize pheonix systems library! (%u)\n", last_err);
        return last_err;
	}

	// Initialize SubSystems
    last_err = px_ws_init();
    if (last_err != ERR_SUCCESS) {
        fprints(s_stderr, "Error: Failed to initialize window system! (%u)\n", last_err);
        return last_err;
    } 

    last_err = px_ws_show_splash();
    if (last_err != ERR_SUCCESS) {
        fprints(s_stderr, "Error: Failed to display splash screen! (%u)\n", last_err);
        px_ws_destroy(&engine_window_main);
        px_ws_shutdown();
        return last_err;
    }

    last_err = px_ws_create(&engine_window_main, passed_args.gpu_backend);
    if (last_err != ERR_SUCCESS) {
        fprints(s_stderr, "Error: Failed to create window! (%u)\n", last_err);
        px_ws_shutdown();
        return last_err;
    }

    px_ws_window_design(&engine_window_main, (PX_WindowDesign*)&engine_window_main_design);
    engine_window_main.vsync_off = !passed_args.vsync;
    px_ws_create_ctx(&engine_window_main);

	last_err = px_ws_get_ctx(&engine_window_main, &engine_window_context_main);
	if (last_err != ERR_SUCCESS) {
        fprints(s_stderr, "Error: Failed to retrieve Window-GPU Context! (%u)\n", last_err);
        px_ws_destroy(&engine_window_main);
        px_ws_shutdown();
        return last_err;
    }

	last_err = px_rs_change_backend(passed_args.gpu_backend);
	if (last_err != ERR_SUCCESS) {
        fprints(s_stderr, "Error: Failed to change GPU API Backend! (%u)\n", last_err);
        px_ws_destroy(&engine_window_main);
        px_ws_shutdown();
        return last_err;
    }

    last_err = px_rs_init(&engine_window_context_main);
    if (last_err != ERR_SUCCESS) {
        fprints(s_stderr, "Error: Failed to initialize rendering system! (%u)\n", last_err);
        px_ws_destroy(&engine_window_main);
        px_ws_shutdown();
        return last_err;
    }

    last_err = px_rs_init_2d(engine_anchor_all);
    if (last_err != ERR_SUCCESS) {
        fprints(s_stderr, "Error: Failed to initialize UI rendering system! (%u)\n", last_err);
        px_ws_destroy(&engine_window_main);
        px_ws_shutdown();
        return last_err;
    }

    last_err = px_rs_init_3d(engine_anchor_scene_editor);
    if (last_err != ERR_SUCCESS) {
        fprints(s_stderr, "Error: Failed to initialize 3D rendering system! (%u)\n", last_err);
        px_ws_destroy(&engine_window_main);
        px_ws_shutdown();
        return last_err;
    }

    event_sys_init((PX_Scale2){engine_window_main_w, engine_window_main_h}, (PX_Vector2){0});

    // Load Fonts
	usize_t tmp_path_len = strlen(engine_exec_path) + PX_OS_BASE_DIR_RELPATH_LEN + 32; // +32 because : PX_OS_PATH_SLASH + PX_OS_PATH_SLASH + main path + NULL
	char* tmp_path = (char*)zalloc(tmp_path_len);
	if (!tmp_path) {
		fperror("Error: Failed to allocate memory!\n");
        px_ws_destroy(&engine_window_main);
        px_ws_shutdown();
        return ERR_ALLOC_FAILED;
	}

	fmsprint(tmp_path, tmp_path_len, "%s" PX_OS_PATH_SLASH PX_OS_BASE_DIR_RELPATH PX_OS_PATH_SLASH "assets" PX_OS_PATH_SLASH "fonts" PX_OS_PATH_SLASH "psdf" PX_OS_PATH_SLASH "roboto.psdf", engine_exec_path);

    engine_font_ui = px_font_load(tmp_path);
	dealloc(tmp_path);
	tmp_path = NULL;
	tmp_path_len = 0;
	
    if (!engine_font_ui) {
        fprints(s_stderr, "Error: Failed to load UI font\n");
		
		event_sys_deinit();
        
		px_rs_shutdown();
        px_ws_destroy(&engine_window_main);
        px_ws_shutdown();
        return ERR_COULD_NOT_OPEN_FILE;
    }

    // Load Objects
	// UI Panels
	enginef_init_ui_panels();

    // Dropdowns
	if (!enginef_init_dropdowns()) {
		fprints(s_stderr, "Error: Failed to initialize UI Elements!\n");
		
        px_font_destroy(engine_font_ui);
		
		event_sys_deinit();

		px_rs_shutdown();
		px_ws_destroy(&engine_window_main);
		px_ws_shutdown();

		return ERR_FAILURE;
	}
    menu_evs_init(NULL);
	scene_context_panel_evs_init();
    // Project
    editor_new_project(&engine_3drenderer_main_scene, &engine_2drenderer_main_scene, "Untitled", passed_args.base_scene_type);
	PX_EditorState* editor_state = editor_get_state();

    // Load scenes
    enginef_init_3drenderer_main_scene();
	enginef_init_2drenderer_main_scene();

    // Configure Scene Cam
    px_rs_config_scene_cam_3d(-1.0f, engine_3drenderer_scene_cam_speed);
	px_rs_config_scene_cam_2d(engine_2drenderer_scene_cam_speed);

    // Frame stuff
    double last_time = enginef_core_get_time();
    double fps_timer = 0.0;
    int frames = 0;

    // Render
    engine_running = true;
    fprint("\n");
    while (engine_running) {
        double current_time = enginef_core_get_time();
        double delta_time = current_time - last_time;
        last_time = current_time;

        fps_timer += delta_time;
        frames++;

        if (fps_timer >= 0.1) {
            double fps = frames / fps_timer;

            fprint("\rFPS: %.2f", fps);
            sflush(s_stdout);

            frames = 0;
            fps_timer = 0.0;
        }

		if (engine_mouse_down) {
			switch (engine_mouse_down_keycode) {
				case EKeycode_MouseLButton: {
					enginef_event_mouse_down();
					break;
				}

				default: break;
			}
		}

        px_rs_frame_start();
        px_rs_frame_update();

        // Draw 3D
		if (editor_state->current_mode == PX_EDITOR_MODE_3D) {
			px_rs_draw_scene_3d(&engine_3drenderer_main_scene);
			px_rs_draw_editor_objects_3d(&engine_3drenderer_main_scene);
		}
        
        // Draw 2D
		if (editor_state->current_mode == PX_EDITOR_MODE_2D) {
			px_rs_draw_scene_2d(engine_anchor_scene_editor, &engine_2drenderer_main_scene);
			px_rs_draw_editor_objects_2d(engine_anchor_scene_editor, &engine_2drenderer_main_scene);
		}
        enginef_core_render();

        // Global Signals
        PX_Event_GSignal core_signal = {0};
        bool core_signal_active = false;
        event_handle_gsignals(&core_signal, &core_signal_active);
        // Global Core Signals
        enginef_core_handle_core_signals(&core_signal, core_signal_active);

        last_err = px_ws_poll(&engine_window_main);
        if (last_err != ERR_SUCCESS) {
            fprints(s_stderr, "Error: Failed to poll events! (%u)\n", last_err);
            return last_err; // Will cleanup
        }

        PX_WEvent ev;
		engine_mouse_last_x = engine_mouse_x;
		engine_mouse_last_y = engine_mouse_y;
        while (px_ws_pop_event(&engine_window_main, &ev)) {
            switch (ev.type) {
                case PX_WE_CLOSE: {
                    PX_Event_GSignal csignal = {
                        .core_quit = true,
                        .type = EVENT_GSIGNAL_CORE_QUIT,
                    };
                    event_send_gsignal(&csignal);
                    break; // Cleansup properly
				}
                case PX_WE_RESIZE: {
                    engine_window_main_w = ev.w;
                    engine_window_main_h = ev.h;
                    engine_window_main.width = ev.w;
                    engine_window_main.height = ev.h;
                    px_rs_2d_resize(engine_anchor_all);
                    px_rs_3d_resize(engine_anchor_scene_editor);
                    event_resize((PX_Scale2){ev.w, ev.h});
                    if (engine_mouse_locked) {
                        px_ws_set_mouse_pos(&engine_window_main, (PX_Vector2){.x=engine_mouse_saved_x,.y=engine_mouse_saved_y});
                        engine_mouse_ignore1 = true;
                    }
                    break;
				}
                case PX_WE_MOUSE_MOVE: {
                    event_mouse_move((PX_Vector2){ev.x, ev.y});
                    engine_mouse_x = ev.x;
                    engine_mouse_y = ev.y;
                    if (engine_mouse_ignore1) {
                        engine_mouse_ignore1 = false;
                        break;
                    }
                    if (!engine_mouse_locked) break;
                    PX_Vector2 mDelta = {.x=ev.x-engine_mouse_saved_x, .y=ev.y-engine_mouse_saved_y};

                    if (editor_state->current_mode == PX_EDITOR_MODE_3D) px_rs_update_scene_cam_3d(mDelta, EKeycode_Unknown);
					else if (editor_state->current_mode == PX_EDITOR_MODE_2D) px_rs_update_scene_cam_2d(mDelta, EKeycode_Unknown);

                    px_ws_set_mouse_pos(&engine_window_main, (PX_Vector2){.x=engine_mouse_saved_x,.y=engine_mouse_saved_y});
                    engine_mouse_ignore1 = true;
                    break;
				}
                case PX_WE_MOUSE_DOWN: {
					engine_mouse_down = true;
					engine_mouse_down_keycode = ev.keycode;

					event_key_update(ev.keycode, true);
                    switch (ev.keycode) {
                        case EKeycode_MouseLButton: {
                            enginef_event_mouse_click();
                            break;
                        }
                        case EKeycode_MouseRButton: {
							enginef_event_mouse_right_click();
                            break;
                        }
                        
						case EKeycode_MouseScrollUp:
						case EKeycode_MouseScrollDown: {
							if (editor_state->current_mode != PX_EDITOR_MODE_2D) break;
							px_rs_update_scene_cam_2d((PX_Vector2){ev.x, ev.y}, ev.keycode);
						}
						default: break;
                    }
                    break;
				}
                case PX_WE_MOUSE_UP: {
					engine_mouse_down = false;
					engine_mouse_down_keycode = EKeycode_Unknown;
					enginef_event_mouse_up(); // MOUSE_UP Event only sent once by window-sys

					event_key_update(ev.keycode, false);
                    switch (ev.keycode) {
                        case EKeycode_MouseRButton: {
                            if (engine_mouse_locked) {
                                engine_mouse_locked = false;
                                engine_mouse_saved_x = 0;
                                engine_mouse_saved_y = 0;
                                px_ws_set_mouse_locked(&engine_window_main, false);
                            }
							break;
                        }
						case EKeycode_MouseLButton: {
							if (engine_flag_panel_resize) engine_flag_panel_resize = false;
							break;
						}
                        
						case EKeycode_MouseScrollUp:
						case EKeycode_MouseScrollDown: {
							if (editor_state->current_mode != PX_EDITOR_MODE_2D) break;
							px_rs_update_scene_cam_2d((PX_Vector2){ev.x, ev.y}, ev.keycode);
						}
						default: break;
                    }
                    break;
				}
                case PX_WE_KEYDOWN: {
					if (event_key_update(ev.keycode, true)) break;
					editor_keypress_scene_panel(ev.keycode, px_util_convert_anchor_to_transform(engine_anchor_scene_panel));

                    switch (ev.keycode) {
                        case EKeycode_Escape: {
                            if (engine_mouse_locked) {
                                engine_mouse_locked = false;
                                engine_mouse_saved_x = 0;
                                engine_mouse_saved_y = 0;
                                px_ws_set_mouse_locked(&engine_window_main, false);
                            }
                            break;
                        }
                        case EKeycode_LShift: {
                            if (!is_mouse_on_anchor(engine_anchor_scene_editor)) break;
                            if (editor_state->current_mode == PX_EDITOR_MODE_3D) {
								px_rs_config_scene_cam_3d(-1.0f, engine_3drenderer_scene_cam_speed*2.0f);
								engine_3drenderer_scene_cam_speed_doubled = true;
							} else if (editor_state->current_mode == PX_EDITOR_MODE_2D) {
								px_rs_config_scene_cam_2d(engine_2drenderer_scene_cam_speed*2.0f);
								engine_2drenderer_scene_cam_speed_doubled = true;
							}
                            break;
                        }
                        default: {
                            if (editor_state->current_mode == PX_EDITOR_MODE_3D)
								px_rs_update_scene_cam_3d((PX_Vector2){ev.x, ev.y}, ev.keycode);
							else if (editor_state->current_mode == PX_EDITOR_MODE_2D)
								px_rs_update_scene_cam_2d((PX_Vector2){ev.x, ev.y}, ev.keycode);
                            break;
                        }
                    }
                    break;
				}
                case PX_WE_KEYUP: {
					if (event_key_update(ev.keycode, false)) break;

                    switch (ev.keycode) {
                        case EKeycode_LShift: {
                            if (editor_state->current_mode == PX_EDITOR_MODE_3D && engine_3drenderer_scene_cam_speed_doubled) {
								px_rs_config_scene_cam_3d(-1.0f, engine_3drenderer_scene_cam_speed);
								engine_3drenderer_scene_cam_speed_doubled = false;
							} else if (editor_state->current_mode == PX_EDITOR_MODE_2D && engine_2drenderer_scene_cam_speed_doubled) {
								px_rs_config_scene_cam_2d(engine_2drenderer_scene_cam_speed);
								engine_2drenderer_scene_cam_speed_doubled = false;
							}
                            break;
                        }
                        default: break;
                    }
                    break;
				}
                default: break;
            }
        }

        px_rs_frame_end();

		switch (editor_state->current_mode) {
			case PX_EDITOR_MODE_3D: {
				engine_picker_last_hover_id = px_rs_handle_mouse_move((PX_Vector2){engine_mouse_x, engine_mouse_y}, false);
				break;
			}
			case PX_EDITOR_MODE_2D: {
				engine_picker_last_hover_id = px_rs_handle_mouse_move((PX_Vector2){engine_mouse_x, engine_mouse_y}, true);
				break;
			}
			default: break;
		}

        px_ws_swap_buffers(&engine_window_main);
    }
    fprint("\n");

    if (engine_mouse_locked) {
        px_ws_set_mouse_locked(&engine_window_main, false);
        engine_mouse_locked = false;
    }

    return ERR_SUCCESS;
}
