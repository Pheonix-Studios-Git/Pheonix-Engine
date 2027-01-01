#pragma once
#include <Common/func-export.h>

#include <Systems/rendering-sys.h>
#include <Systems/font.h>
#include <Systems/window-sys.h>

#include <Common/event-sys/keycodes.h>

__PFUNC char* px_util_strdup(const char* s);
__PFUNC PX_Transform2 px_util_convert_anchor_to_transform(PX_AnchorRect r);
__PFUNC PX_AnchorRect px_util_convert_transform_to_anchor(PX_Transform2 t, PX_Window* win);
__PFUNC PX_Transform3 px_util_transform3_combine(PX_Transform3 parent, PX_Transform3 local);
__PFUNC PX_Transform2 px_util_transform2_combine(PX_Transform2 parent, PX_Transform2 local);
__PFUNC PX_Transform2 px_util_transform2_combine_as_container(PX_Transform2 parent, PX_Transform2 local);
__PFUNC PX_Transform2 px_util_transform2_rotated_aabb(PX_Transform2 t);
__PFUNC PX_DropdownNode* px_util_dropdown_node_create(const char* label, PX_DropdownNode* parent, usize_t iden, PX_Font* font, float font_size, void (*on_select)(PX_DropdownNode* node, void* identifier));
__PFUNC void px_util_dropdown_node_destroy(PX_DropdownNode* node);
__PFUNC void px_util_dropdown_destroy(PX_Dropdown* dd);
__PFUNC PX_Property* px_util_property_add(const char* label, PX_PropertyType type, PX_Property* parent);
__PFUNC void px_util_destroy_properties(PX_Property* start, PX_Property** field);
__PFUNC void px_util_destroy_2d_object(PX_2D_Object* obj);
__PFUNC void px_util_destroy_3d_object(PX_3D_Object* obj);
__PFUNC void px_util_remove_2d_object(PX_Scene_2D* scene, PX_2D_Object* obj);
__PFUNC void px_util_remove_3d_object(PX_Scene_3D* scene, PX_3D_Object* obj);
__PFUNC char px_util_ekeycode_to_char(PX_EKeycodes key, bool caps, bool shift);
__PFUNC char* px_util_get_exec_path(void);