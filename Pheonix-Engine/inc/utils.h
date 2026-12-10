#pragma once

#ifdef _WIN32
	#ifdef __PEBUILD_UTILS
		#ifndef __PFUNC_UTILS
			#define __PFUNC_UTILS __declspec(dllexport)
		#endif
	#else
		#ifndef __PFUNC_UTILS
			#define __PFUNC_UTILS __declspec(dllimport)
		#endif
	#endif
#elif !defined(__PFUNC_UTILS)
	#define __PFUNC_UTILS
#endif

#include <rendering-sys.h>
#include <font.h>
#include <window-sys.h>

#include <event-sys/keycodes.h>

__PFUNC_UTILS char* px_util_strdup(const char* s);
__PFUNC_UTILS PX_Transform2 px_util_convert_anchor_to_transform(PX_AnchorRect r);
__PFUNC_UTILS PX_AnchorRect px_util_convert_transform_to_anchor(PX_Transform2 t, PX_Window* win);
__PFUNC_UTILS PX_DropdownNode* px_util_dropdown_node_create(const char* label, PX_DropdownNode* parent, usize_t iden, PX_Font* font, float font_size, void (*on_select)(PX_DropdownNode* node, void* identifier));
__PFUNC_UTILS void px_util_dropdown_node_destroy(PX_DropdownNode* node);
__PFUNC_UTILS void px_util_dropdown_destroy(PX_Dropdown* dd);
__PFUNC_UTILS PX_Property* px_util_property_add(const char* label, PX_PropertyType type, PX_Property* parent);
__PFUNC_UTILS void px_util_destroy_properties(PX_Property* start, PX_Property** field);
__PFUNC_UTILS char px_util_ekeycode_to_char(PX_EKeycodes key, bool caps, bool shift);
__PFUNC_UTILS char* px_util_get_exec_path(void);