#pragma once

#ifdef _WIN32
	#ifdef __PEBUILD_WINDOW_SYS
		#ifndef __PFUNC_WINDOW_SYS
			#define __PFUNC_WINDOW_SYS __declspec(dllexport)
		#endif
	#else
		#ifndef __PFUNC_WINDOW_SYS
			#define __PFUNC_WINDOW_SYS __declspec(dllimport)
		#endif
	#endif
#elif !defined(__PFUNC_WINDOW_SYS)
	#define __PFUNC_WINDOW_SYS
#endif

#include <pstdlib.h>

#include <err-codes.h>
#include <rendering-sys.h>
#include <font.h>

#define PX_WS_MAX_WINDOWS 10
#define PX_WE_QUEUE_SIZE 64

typedef enum {
    PX_WE_NONE = 0,
    PX_WE_CLOSE,
    PX_WE_RESIZE,
    PX_WE_KEYDOWN,
    PX_WE_KEYUP,
    PX_WE_MOUSE_DOWN,
    PX_WE_MOUSE_UP,
    PX_WE_MOUSE_MOVE
} PX_WE_Type;

typedef struct {
    PX_WE_Type type;
    int keycode; // Mapped using event-sys keys
    int x, y;
    int w, h;
} PX_WEvent;

typedef struct {
    PX_WEvent events[PX_WE_QUEUE_SIZE];
    int head;
    int tail;
} PX_WE_Queue;

typedef struct {
    u32 width;
    u32 height;

    const char* title;
    u32 flags;
    i64 handle;

    PX_WE_Queue queue;

	PX_GPU_Backend gpu_backend_api;
	u64 ctx_handle;
    bool vsync_off;
} PX_Window;

typedef struct {
    u32 bg_color;
    u32 fg_color;
    int border_radius;
    int border_thickness;
    u32 border_color;
    int title_bar_height;
    u32 title_bar_color;
    u32 title_text_color;
} PX_WindowDesign;

typedef enum {
    PX_DOCK_NODE_SPLIT,
    PX_DOCK_NODE_TABS
} PX_DockNodeType;

typedef enum {
    PX_DOCK_SPLIT_HORIZONTAL,
    PX_DOCK_SPLIT_VERTICAL
} PX_DockSplitDirection;

__PFUNC_WINDOW_SYS t_err_codes px_ws_init(void);
__PFUNC_WINDOW_SYS void px_ws_shutdown(void);

__PFUNC_WINDOW_SYS t_err_codes px_ws_create(PX_Window* win, PX_GPU_Backend gpu_backend_api);
__PFUNC_WINDOW_SYS t_err_codes px_ws_show(PX_Window* win);
__PFUNC_WINDOW_SYS t_err_codes px_ws_hide(PX_Window* win);
__PFUNC_WINDOW_SYS void px_ws_destroy(PX_Window* win);

__PFUNC_WINDOW_SYS t_err_codes px_ws_poll(PX_Window* win);
__PFUNC_WINDOW_SYS bool px_ws_pop_event(PX_Window* win, PX_WEvent* out);

__PFUNC_WINDOW_SYS t_err_codes px_ws_show_splash(void);
__PFUNC_WINDOW_SYS t_err_codes px_ws_window_design(PX_Window* win, PX_WindowDesign* design);

__PFUNC_WINDOW_SYS t_err_codes px_ws_create_ctx(PX_Window* win);
__PFUNC_WINDOW_SYS t_err_codes px_ws_get_ctx(PX_Window* win, PX_WContext* out);
__PFUNC_WINDOW_SYS t_err_codes px_ws_swap_buffers(PX_Window* win);

__PFUNC_WINDOW_SYS char* px_ws_open_file_selector_dialog(void);

__PFUNC_WINDOW_SYS t_err_codes px_ws_set_mouse_locked(PX_Window* win, bool locked);
__PFUNC_WINDOW_SYS t_err_codes px_ws_set_mouse_pos(PX_Window* win, PX_Vector2 pos);

__PFUNC_WINDOW_SYS t_err_codes px_ws_set_fullscreen(PX_Window* win, bool enabled);

#ifdef __PHEONIX_ENGINE__WINDOW_SYS__VULKAN_SPECIFIC_INC__
#include <rendering-sys/vulkan.h>

__PFUNC_WINDOW_SYS t_err_codes px_ws_vk_finish_ctx(PX_WContext* ctx, VkInstance instance, PFN_vkGetInstanceProcAddr GetInstanceProcAddr);
#endif