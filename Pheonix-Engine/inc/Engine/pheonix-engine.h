#pragma once

#ifndef __PX_APPLICATION_NAME
	#define __PX_APPLICATION_NAME "Pheonix Engine"
#endif

#ifndef __PX_APPLICATION_VERSION
	#define __PX_APPLICATION_VERSION 0x0100
#endif

#ifdef _WIN32
	#include <windows.h>
	extern HINSTANCE g_main_hinstance;
#else
	#define __PFUNC_CORE
#endif

#include <Systems/rendering-sys.h>
#include <Systems/window-sys.h>

extern PX_Font* engine_font_ui;
extern const PX_Color4 engine_2d_theme_dark_text_color;
extern const PX_Color4 engine_2d_theme_dark_text_hover_color;
extern const PX_Color4 engine_2d_theme_dark_panel_color1;
extern const float engine_2d_theme_dark_cradius;
extern const float engine_2d_theme_dark_noise;

extern PX_Scene_3D engine_3drenderer_main_scene;
extern PX_Scene_2D engine_2drenderer_main_scene;
extern PX_Window engine_window_main;

extern char* engine_exec_path;

void enginef_deinit_3drenderer_main_scene(void);
void enginef_deinit_2drenderer_main_scene(void);
void enginef_init_3drenderer_main_scene(void);
void enginef_init_2drenderer_main_scene(void);