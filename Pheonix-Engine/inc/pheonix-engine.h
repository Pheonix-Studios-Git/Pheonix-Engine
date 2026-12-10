#pragma once

#define __PHEONIX_ENGINE__APPLICATION_NAME__ "Pheonix Engine"
#define __PHEONIX_ENGINE__VERSION__ 0x0100

#ifdef _WIN32
	#include <windows.h>
	
	#define PX_OS_PATH_SLASH "\\"
	
	#ifdef __PEBUILD_CORE
		#ifndef __PFUNC_CORE
			#define __PFUNC_CORE __declspec(dllexport)
		#endif
	#else
		#ifndef __PFUNC_CORE
			#define __PFUNC_CORE __declspec(dllimport)
		#endif
	#endif

	__PFUNC_CORE extern HINSTANCE g_main_hinstance;
#else
	#define __PFUNC_CORE
	#define PX_OS_PATH_SLASH "/"
#endif

#define PX_OS_BASE_DIR ".." PX_OS_PATH_SLASH ".." PX_OS_PATH_SLASH ".."
#define PX_OS_BASE_DIR_LEN 8

#include <rendering-sys.h>
#include <window-sys.h>

__PFUNC_CORE extern const PX_Color4 engine_2d_theme_dark_text_color;
__PFUNC_CORE extern const PX_Color4 engine_2d_theme_dark_text_hover_color;
__PFUNC_CORE extern const PX_Color4 engine_2d_theme_dark_panel_color1;
__PFUNC_CORE extern const float engine_2d_theme_dark_cradius;
__PFUNC_CORE extern const float engine_2d_theme_dark_noise;

__PFUNC_CORE extern PX_Scene_3D engine_3drenderer_main_scene;
__PFUNC_CORE extern PX_Scene_2D engine_2drenderer_main_scene;
__PFUNC_CORE extern PX_Window engine_window_main;

__PFUNC_CORE extern char* engine_exec_path;

__PFUNC_CORE void enginef_deinit_3drenderer_main_scene(void);
__PFUNC_CORE void enginef_deinit_2drenderer_main_scene(void);
__PFUNC_CORE void enginef_init_3drenderer_main_scene(void);
__PFUNC_CORE void enginef_init_2drenderer_main_scene(void);