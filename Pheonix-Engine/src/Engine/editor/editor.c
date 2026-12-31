#include <pstdlib.h>
#include <pio.h>

#include <Common/err-codes.h>

#include <Engine/pheonix-engine.h>
#include <Engine/editor.h>
#include <Engine/editor/themes.h>
#include <Engine/editor/themes/theme_dark.h>

#include <Systems/rendering-sys.h>
#include <Systems/font.h>
#include <Systems/event-sys.h>
#include <Systems/window-sys.h>
#include <Systems/utils.h>

struct PX_Event_TextField_WIdentifier {
	PX_Event_TextField text_field;
	usize_t identifier;

	PX_Property* link;

	// Special
	char display[30];
};

static PX_EditorState state_raw = {0};
static PX_EditorState* state = &state_raw;

PX_2D_Object* property_cur_2d_object = NULL;
PX_3D_Object* property_cur_3d_object = NULL;

struct PX_Event_TextField_WIdentifier property_text_fields[64]; // 64 fields
usize_t property_text_field_ptr;

static PX_EditorTheme editor_theme = {0};

static t_err_codes editor_init_state(char* proj_name, PX_EditorMode base_mode) {
	editor_theme = editor_theme_get_dark();

    state->editor_version = PX_EDITOR_CUR_VERSION;

	PX_2D_Object* root_obj2d = &engine_2drenderer_main_scene.objects[engine_2drenderer_main_scene.object_count++];
    if (!root_obj2d) return ERR_ALLOC_FAILED;

    PX_3D_Object* root_obj3d = &engine_3drenderer_main_scene.objects[engine_3drenderer_main_scene.object_count++];
    if (!root_obj3d) return ERR_ALLOC_FAILED;

    root_obj3d->active = true;
    root_obj3d->ex_data = NULL;
    root_obj3d->ex_data_type = PX_RS_OBJECT_3D_TYPE_EMPTY;
    root_obj3d->has_children = false;
	root_obj3d->children_count = 0;
    root_obj3d->name = "root";
	root_obj3d->name_allocated = false;
    root_obj3d->static_object = true;
    root_obj3d->type = PX_RS_OBJECT_3D_TYPE_EMPTY;
    root_obj3d->local_transform = (PX_Transform3){.rot.w=1,.scale=(PX_Scale3){1,1,1}};
    root_obj3d->world_transform = (PX_Transform3){.rot.w=1,.scale=(PX_Scale3){1,1,1}};

	root_obj2d->active = true;
    root_obj2d->ex_data = NULL;
    root_obj2d->ex_data_type = PX_RS_OBJECT_2D_TYPE_EMPTY;
    root_obj2d->has_children = false;
	root_obj2d->children_count = 0;
    root_obj2d->name = "root";
	root_obj2d->name_allocated = false;
    root_obj2d->static_object = true;
    root_obj2d->type = PX_RS_OBJECT_2D_TYPE_EMPTY;
    root_obj2d->local_transform = (PX_Transform2){.scale=(PX_Scale2){1,1}};
    root_obj2d->world_transform = (PX_Transform2){.scale=(PX_Scale2){1,1}};

    state->scene_3d = &engine_3drenderer_main_scene;
	state->scene_2d = &engine_2drenderer_main_scene;
    state->saved = false;
    state->project_dir = NULL;
    state->project_name = proj_name;
	state->current_mode = base_mode;

    state->initialized = true;

    return ERR_SUCCESS;
}

t_err_codes editor_new_project(PX_Scene_3D* cScene3D, PX_Scene_2D* cScene2D, char* proj_name, PX_EditorMode base_mode) {
	if (!cScene3D && base_mode == PX_EDITOR_MODE_3D) return editor_init_state(proj_name, base_mode);
	if (cScene3D) {
		cScene3D->active_object = NULL;
		cScene3D->bvh_node_count = 0;
		cScene3D->editor_object_count = 0;
		cScene3D->object_count = 0;
	}

	if (!cScene2D && base_mode == PX_EDITOR_MODE_2D) return editor_init_state(proj_name, base_mode);
	if (cScene2D) {
		cScene2D->active_object = NULL;
		cScene2D->bvh_node_count = 0;
		cScene2D->editor_object_count = 0;
		cScene2D->object_count = 0;
	}

	return editor_init_state(proj_name, base_mode);
}

PX_EditorState* editor_get_state(void) {
    return state;
}

static int editor_render_object_3d(PX_AnchorRect lv, PX_Vector2 mpos, PX_3D_Object* object, PX_Transform2 transform, int rows_used, int* out_rows_used, bool render_name, bool draw_vertical) {
    if (!object || !rows_used) return transform.pos.y;
    PX_3D_Object* obj = object;

    int x = transform.pos.x;
    int y = transform.pos.y;

	PX_Panel line_visual = (PX_Panel){0};
	line_visual.color = editor_theme.scene_tree_line_color;

    const int line_offset_x = 8;
    const int text_offset_x = 12;

	const float row_padding = editor_theme.scene_tree_row_padding + editor_theme.font_size;

	const int child_x = x + editor_theme.scene_tree_indent;
    const int branch_x = x - line_offset_x;

    if (draw_vertical) {
        px_rs_draw_line(lv, (PX_Vector2){branch_x-line_offset_x, y-((row_padding*rows_used)/2)}, (PX_Vector2){branch_x-line_offset_x, y + (row_padding / 2)}, 1.0f, line_visual, true);
    }
    px_rs_draw_line(lv, (PX_Vector2){branch_x, y}, (PX_Vector2){x+8, y}, 1.0f, line_visual, true);

    if (render_name) {
        PX_Vector2 box = (PX_Vector2){.x=x+text_offset_x, .y=y-(editor_theme.font_size * 0.35f)};
        int w = px_rs_text_width(editor_theme.font, object->name, editor_theme.font_size);

        PX_Color4 Xcolor = editor_theme.gcolor_text;
        if (
            mpos.x >= box.x &&
            mpos.y >= box.y &&
            mpos.x <= box.x + w &&
            mpos.y <= (int)(box.y + editor_theme.font_size)
        ) Xcolor = editor_theme.gcolor_dim_text;
        px_rs_render_text(obj->name, editor_theme.font_size, lv, box, Xcolor, editor_theme.font);
    }

	*out_rows_used = 1;

    int child_end_y = y;
    if (obj->has_children && obj->children_count > 0 && obj->children) {
		int child_rows_used = 1;
	    child_end_y = y + row_padding;

        for (usize_t i = 0; i < obj->children_count; i++) {
            PX_3D_Object* child = obj->children[i];
            if (!child) {continue;}

			int current_rows_used = 1;

            PX_Transform2 child_transform = {.pos=(PX_Vector2){.x=child_x, .y=child_end_y}, .scale=transform.scale, .rot=0.0f};
            child_end_y = editor_render_object_3d(lv, mpos, child, child_transform, child_rows_used, &current_rows_used, true, true);
            child_end_y += row_padding;

			child_rows_used = current_rows_used;
			*out_rows_used += current_rows_used;
        }
    }

    return child_end_y;
}

static int editor_render_object_2d(PX_AnchorRect lv, PX_Vector2 mpos, PX_2D_Object* object, PX_Transform2 transform, int rows_used, int* out_rows_used, bool render_name, bool draw_vertical) {
    if (!object || !out_rows_used) return transform.pos.y;
    PX_2D_Object* obj = object;

    int x = transform.pos.x;
    int y = transform.pos.y;

	PX_Panel line_visual = (PX_Panel){0};
	line_visual.color = editor_theme.scene_tree_line_color;

    const int line_offset_x = 8;
    const int text_offset_x = 12;

	const float row_padding = editor_theme.scene_tree_row_padding + editor_theme.font_size;

	const int child_x = x + editor_theme.scene_tree_indent;
    const int branch_x = x - line_offset_x;
	
    if (draw_vertical) {
        px_rs_draw_line(lv, (PX_Vector2){branch_x-line_offset_x, y-((row_padding*rows_used)/2)}, (PX_Vector2){branch_x-line_offset_x, y + (row_padding / 2)}, 1.0f, line_visual, true);
    }
    px_rs_draw_line(lv, (PX_Vector2){branch_x, y}, (PX_Vector2){x+8, y}, 1.0f, line_visual, true);

    if (render_name) {
        PX_Vector2 box = (PX_Vector2){.x=x+text_offset_x, .y=y-(editor_theme.font_size * 0.35f)};
        int w = px_rs_text_width(editor_theme.font, object->name, editor_theme.font_size);

        PX_Color4 Xcolor = editor_theme.gcolor_text;
        if (
            mpos.x >= box.x &&
            mpos.y >= box.y &&
            mpos.x <= box.x + w &&
            mpos.y <= (int)(box.y + editor_theme.font_size)
        ) Xcolor = editor_theme.gcolor_dim_text;
        px_rs_render_text(obj->name, editor_theme.font_size, lv, box, Xcolor, editor_theme.font);
    }

	*out_rows_used = 1;

    int child_end_y = y;
    if (obj->has_children && obj->children_count > 0 && obj->children) {
		int child_rows_used = 1;
	    child_end_y = y + row_padding;

        for (usize_t i = 0; i < obj->children_count; i++) {
            PX_2D_Object* child = obj->children[i];
            if (!child) {continue;}

			int current_rows_used = 1;

            PX_Transform2 child_transform = {.pos=(PX_Vector2){.x=child_x, .y=child_end_y}, .scale=transform.scale, .rot=0.0f};
            child_end_y = editor_render_object_2d(lv, mpos, child, child_transform, child_rows_used, &current_rows_used, true, true);
            child_end_y += row_padding;

			child_rows_used = current_rows_used;
			*out_rows_used += current_rows_used;
        }
    }

    return child_end_y;
}

static int editor_click_object_3d(PX_Scene_3D* scene, PX_Vector2 mpos, PX_3D_Object* object, PX_Transform2 transform, bool render_name) {
   	if (!object) return transform.pos.y;
    PX_3D_Object* obj = object;

    int x = transform.pos.x;
    int y = transform.pos.y;

	const float row_padding = editor_theme.scene_tree_row_padding + editor_theme.font_size;
    const int text_offset_x = 12;
	const int child_x = x + editor_theme.scene_tree_indent;

    if (render_name) {
        PX_Vector2 box = (PX_Vector2){.x=x+text_offset_x, .y=y-(editor_theme.font_size * 0.35f)};
        int w = px_rs_text_width(editor_theme.font, object->name, editor_theme.font_size);

        if (
            mpos.x >= box.x &&
            mpos.y >= box.y &&
            mpos.x <= box.x + w &&
            mpos.y <= (int)(box.y + editor_theme.font_size)
        ) {
			scene->active_object = obj;
			return y;
		}
    }

    int current_y = y;
    if (obj->has_children && obj->children_count > 0 && obj->children) {
        int child_start_y = current_y + row_padding;
        int child_end_y = child_start_y;

        for (usize_t i = 0; i < obj->children_count; i++) {
            PX_3D_Object* child = obj->children[i];
            if (!child) continue;

            PX_Transform2 child_transform = {.pos=(PX_Vector2){.x=child_x, .y=child_end_y}, .scale=transform.scale, .rot=0.0f};
            child_end_y = editor_click_object_3d(scene, mpos, child, child_transform, true);
            child_end_y += row_padding;
        }

        current_y = child_end_y - row_padding;
    }

    return current_y;
}

static int editor_click_object_2d(PX_Scene_2D* scene, PX_Vector2 mpos, PX_2D_Object* object, PX_Transform2 transform, bool render_name) {
    if (!object) return transform.pos.y;
    PX_2D_Object* obj = object;

    int x = transform.pos.x;
    int y = transform.pos.y;

	const float row_padding = editor_theme.scene_tree_row_padding + editor_theme.font_size;
    const int text_offset_x = 12;
	const int child_x = x + editor_theme.scene_tree_indent;

    if (render_name) {
        PX_Vector2 box = (PX_Vector2){.x=x+text_offset_x, .y=y-(editor_theme.font_size * 0.35f)};
        int w = px_rs_text_width(editor_theme.font, object->name, editor_theme.font_size);

        if (
            mpos.x >= box.x &&
            mpos.y >= box.y &&
            mpos.x <= box.x + w &&
            mpos.y <= (int)(box.y + editor_theme.font_size)
        ) {
			scene->active_object = obj;
			return y;
		}
    }

    int current_y = y;
    if (obj->has_children && obj->children_count > 0 && obj->children) {
        int child_start_y = current_y + row_padding;
        int child_end_y = child_start_y;

        for (usize_t i = 0; i < obj->children_count; i++) {
            PX_2D_Object* child = obj->children[i];
            if (!child) continue;

            PX_Transform2 child_transform = {.pos=(PX_Vector2){.x=child_x, .y=child_end_y}, .scale=transform.scale, .rot=0.0f};
            child_end_y = editor_click_object_2d(scene, mpos, child, child_transform, true);
            child_end_y += row_padding;
        }

        current_y = child_end_y - row_padding;
    }

    return current_y;
}

void editor_draw_scene_panel(PX_AnchorRect local_viewport, PX_Vector2 mpos, PX_Transform2 transform) {
	px_rs_draw_panel(local_viewport, transform, editor_theme.scene_panel, true);

    int x = transform.pos.x + 16;
    int y = transform.pos.y + 24;

    PX_Transform2 tran = {
        .pos = {x, y},
        .scale = transform.scale
    };

	switch (state->current_mode) {
		case PX_EDITOR_MODE_3D: {
			int rows_used = 0;
			for (usize_t i = 0; i < state->scene_3d->object_count; i++) {
				y = editor_render_object_3d(local_viewport, mpos, &state->scene_3d->objects[i], tran, rows_used, &rows_used, true, !(i == 0));
				y += (editor_theme.scene_tree_row_padding+editor_theme.font_size);
				tran.pos.y = y;
			}
			break;
		}

		case PX_EDITOR_MODE_2D: {
			int rows_used = 0;
			for (usize_t i = 0; i < state->scene_2d->object_count; i++) {
				y = editor_render_object_2d(local_viewport, mpos, &state->scene_2d->objects[i], tran, rows_used, &rows_used, true, !(i == 0));
				y += (editor_theme.scene_tree_row_padding+editor_theme.font_size);
				tran.pos.y = y;
			}
			break;
		}
	
		default: break;
	}
}

void editor_click_scene_panel(PX_Vector2 mpos, PX_Transform2 transform) {
    int x = transform.pos.x + 16;
    int y = transform.pos.y + 24;

    PX_Transform2 tran = {
        .pos = {x, y},
        .scale = transform.scale
    };

	switch (state->current_mode) {
		case PX_EDITOR_MODE_3D: {
			for (usize_t i = 0; i < state->scene_3d->object_count; i++) {
				y = editor_click_object_3d(
					state->scene_3d,
					mpos,
					&state->scene_3d->objects[i],
					tran,
					true
				);

				y += (editor_theme.scene_tree_row_padding+editor_theme.font_size);
				tran.pos.y = y;
			}
			break;
		}
		case PX_EDITOR_MODE_2D: {
			for (usize_t i = 0; i < state->scene_2d->object_count; i++) {
				y = editor_click_object_2d(
					state->scene_2d,
					mpos,
					&state->scene_2d->objects[i],
					tran,
					true
				);

				y += (editor_theme.scene_tree_row_padding+editor_theme.font_size);
				tran.pos.y = y;
			}
			break;
		}

		default: break;
	}
}

void editor_keypress_scene_panel(PX_EKeycodes key, PX_Transform2 transform) {
	if (!is_mouse_on(transform)) return;

	switch (key) {
		case EKeycode_Delete: {
			if (state->current_mode == PX_EDITOR_MODE_3D) {
				if (!state->scene_3d->active_object) break;

				PX_3D_Object* obj = state->scene_3d->active_object;
				px_util_remove_3d_object(state->scene_3d, obj);

				state->scene_3d->active_object = NULL;
			} else {
				if (!state->scene_2d->active_object) break;

				PX_2D_Object* obj = state->scene_2d->active_object;
				px_util_remove_2d_object(state->scene_2d, obj);

				state->scene_2d->active_object = NULL;
			}
			break;
		}

		default: break;
	}
}

static struct PX_Event_TextField_WIdentifier* editor_find_text_field(PX_Property* p) {
	for (usize_t i = 0; i < sizeof(property_text_fields)/sizeof(struct PX_Event_TextField_WIdentifier); i++) {
		struct PX_Event_TextField_WIdentifier* tfield = &property_text_fields[i];
		if (tfield->link == p) return tfield;
	}

	return NULL;
}

static struct PX_Event_TextField_WIdentifier* editor_get_field(PX_Property* p, PX_AnchorRect lvt, PX_Transform2 transform, PX_Font* font, float font_size, int type, void (*on_enter)(PX_Event_TextField*, char*, void*), const char* placeholder){
    struct PX_Event_TextField_WIdentifier* w = editor_find_text_field(p);
    if (w) return w;

    if (property_text_field_ptr >= (sizeof(property_text_fields)/sizeof(property_text_fields[0]))) return NULL;
    w = &property_text_fields[property_text_field_ptr++];

    w->text_field = (PX_Event_TextField){
		.type = type,
		.on_enter = on_enter,
		.fixed_on_screen = true,

		.placeholder_text = placeholder,
		.placeholder_color = editor_theme.gcolor_dim_text,

		.text = NULL,
		.text_size = 0,
		.text_cap = 0,
		.text_color = editor_theme.gcolor_text,
		.base_color = editor_theme.gcolor_text,
		.pixel_height = font_size,
		.font = font,

		.callback_data = p,
		.panel = (PX_Panel){
			.blur = 0.0f,
			.glow_strength = 0.0f,
			.glow_radius = 0.0f,
			.color = editor_theme.gcolor_input_field_bg,
			.cradius = 5.0f,
			.noise = 0.0f,
			.texture = NULL
		}
	};

    PX_Event_Widget widget = (PX_Event_Widget){
		.type = PX_EVENT_WIDGET_TYPE_TEXT_FIELD,
        .text_field = {
			.lvt = lvt,
			.transform = transform,
			.tfield = &w->text_field
		}
	};

    w->identifier = event_register_widget(&widget);
    w->link = p;
    return w;
}

static void editor_onclick_string_property(PX_Event_TextField* self, char* text, void* callback_data) {
	if (!self || !text || !callback_data) return;

	PX_Property* p = (PX_Property*)callback_data;
	if (p->size != sizeof(char*)) return;
	if (!p->data) return;

	char* pdata = *(char**)p->data;
	if (pdata && pdata != text) {
		ulen_t tlen = strlen(text);
		if (tlen < 1) return; // Don't Save, keep old copy. Empty strings not allowed

		if (p->data_allocated) {
			usize_t dlen = strlen(pdata);
			if (dlen < tlen) {
				char* nptr = (char*)exalloc(tlen+1, ALLOC_MEMTYPE_READ | ALLOC_MEMTYPE_WRITE, p, true);
				if (!nptr) return;
				if (!copybuf(nptr, pdata, dlen)) { dealloc(nptr); return; }

				dealloc(pdata);
				*(char**)p->data = nptr;
				pdata = nptr;
			}

			goto copy_data_over;
		}

		char* nptr = (char*)exalloc(tlen+1, ALLOC_MEMTYPE_READ | ALLOC_MEMTYPE_WRITE, p, true);
		if (!nptr) return;

		*(char**)p->data = nptr;
		pdata = nptr;
		p->data_allocated = true;

		copy_data_over: {
			copybuf(pdata, text, tlen);
			(pdata)[tlen] = '\0';
		}
	}
}

static void editor_onclick_float_property(PX_Event_TextField* self, char* text, void* callback_data) {
	if (!self || !text || !callback_data) return;

	PX_Property* p = (PX_Property*)callback_data;
	if (p->size != sizeof(float)) return;

	*(float*)p->data = str_to_float(text, NULL);
}

static void editor_draw_properties(PX_Property* p, PX_AnchorRect lvt, PX_Transform2 container, PX_Vector2 cpos) {
	if (!p || !editor_theme.font || editor_theme.font_size < 1.0f) return;

    const float right = container.pos.x + container.scale.w - editor_theme.properties_padding;
    const float vx = container.pos.x + container.scale.w * editor_theme.properties_label_fraction;
	
	for (; p; p = p->next) {
		// Special Cases
		switch (p->type) {
			case PX_RS_PROPERTY_SPECIAL_LINEBREAK: {
				PX_Panel line_visual = (PX_Panel){0};
				line_visual.color = editor_theme.gcolor_seperator;

				const float y = cpos.y + 4;
				px_rs_draw_line(lvt, (PX_Vector2){.x=container.pos.x+editor_theme.properties_padding, .y=y}, (PX_Vector2){.x=right, .y=y}, 1.0f, line_visual, true);
				
				cpos.y += 9;
				continue;
			}

			default: break;
		}

		if (cpos.y + editor_theme.properties_row_height > container.pos.y + container.scale.h) break;
		if (p->label) px_rs_render_text(p->label, editor_theme.font_size, lvt, (PX_Vector2){.x=container.pos.x+editor_theme.properties_padding, .y=cpos.y+(editor_theme.properties_row_height-editor_theme.font_size)*0.5f}, editor_theme.gcolor_text, editor_theme.font);

		if (p->data) {
			PX_Transform2 ftrans = {.pos=(PX_Vector2){.x=vx, .y=cpos.y+1}, .scale=(PX_Scale2){.w=right-vx, .h=editor_theme.properties_row_height-2}, .rot=0.0f};
            struct PX_Event_TextField_WIdentifier* w = NULL;

			switch (p->type) {
				case PX_RS_PROPERTY_STRING: {
					if (p->size != sizeof(char*)) break;
					
					w = editor_get_field(p, lvt, ftrans, editor_theme.font, editor_theme.font_size, PX_EVENT_TEXTFIELD_TYPE_NORMAL, editor_onclick_string_property, "None");
					if (w && !w->text_field.is_typing) w->text_field.base_text = *(const char**)p->data;
                    break;
				}

				case PX_RS_PROPERTY_FLOAT: {
					if (p->size != sizeof(float)) break;
					
					w = editor_get_field(p, lvt, ftrans, editor_theme.font, editor_theme.font_size, PX_EVENT_TEXTFIELD_TYPE_FLOATING, editor_onclick_float_property, "0");
					if (w && !w->text_field.is_typing) {
                        fmsprint(w->display, sizeof(w->display), "%f", *(float*)p->data);
                        w->text_field.base_text = w->display;
                    }
                    break;
				}

				default: break;
			}

			if (w) {
                PX_Event_TextField* tf = &w->text_field;
                event_text_input(lvt, tf, ftrans);
            }
		}

		cpos.y += editor_theme.properties_row_height + editor_theme.properties_row_gap;
	}
}

void editor_draw_properties_panel(PX_AnchorRect local_viewport, PX_Transform2 transform) {
	px_rs_draw_panel(local_viewport, transform, editor_theme.properties_panel, true);

	switch (state->current_mode) {
		case PX_EDITOR_MODE_3D: {
			PX_3D_Object* obj = state->scene_3d->active_object;
			if (!obj) return;
			if (!obj->properties) return;

			if (property_cur_3d_object != obj || property_cur_2d_object) {
				for (usize_t i = 0; i < sizeof(property_text_fields)/sizeof(struct PX_Event_TextField_WIdentifier); i++) {
					if (property_text_fields[i].identifier > 0) event_unregister_widget(property_text_fields[i].identifier);
				}
				
				fillbuf(property_text_fields, 0, sizeof(property_text_fields));
				property_text_field_ptr = 0;

				property_cur_2d_object = NULL;
				property_cur_3d_object = obj;
			}

			editor_draw_properties(obj->properties, local_viewport, transform, (PX_Vector2){transform.pos.x+6, transform.pos.y+2});
			break;
		}
		case PX_EDITOR_MODE_2D: {
			PX_2D_Object* obj = state->scene_2d->active_object;
			if (!obj) return;
			if (!obj->properties) return;

			if (property_cur_2d_object != obj || property_cur_3d_object) {
				for (usize_t i = 0; i < sizeof(property_text_fields)/sizeof(struct PX_Event_TextField_WIdentifier); i++) {
					if (property_text_fields[i].identifier > 0) event_unregister_widget(property_text_fields[i].identifier);
				}
				
				fillbuf(property_text_fields, 0, sizeof(property_text_fields));
				property_text_field_ptr = 0;

				property_cur_3d_object = NULL;
				property_cur_2d_object = obj;
			}

			editor_draw_properties(obj->properties, local_viewport, transform, (PX_Vector2){transform.pos.x+6, transform.pos.y+2});
			break;
		}
		default: break;
	}
}
