#include <pstdlib.h>
#include <pio.h>

#include <Common/err-codes.h>

#include <Engine/pheonix-engine.h>
#include <Engine/editor.h>

#include <Systems/rendering-sys.h>
#include <Systems/font.h>
#include <Systems/event-sys.h>
#include <Systems/window-sys.h>
#include <Systems/utils.h>

struct PX_Event_TextField_WIdentifier {
	PX_Event_TextField text_field;
	usize_t identifier;

	PX_Property* link;
};

static PX_EditorState state_raw = {0};
static PX_EditorState* state = &state_raw;

PX_2D_Object* property_cur_2d_object = NULL;
PX_3D_Object* property_cur_3d_object = NULL;

struct PX_Event_TextField_WIdentifier property_text_fields[64]; // 64 fields
usize_t property_text_field_ptr;

static t_err_codes editor_init_state(char* proj_name, PX_EditorMode base_mode) {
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

static int editor_render_object_3d(PX_AnchorRect lv, PX_Vector2 mpos, PX_3D_Object* object, PX_Transform2 transform, PX_Color4 iline_color, PX_Color4 color, PX_Color4 Hcolor, PX_Font* font, float font_size, int xspacing, int yspacing, bool render_name, bool draw_vertical) {
    if (!object) return transform.pos.y;
    PX_3D_Object* obj = object;

    int x = transform.pos.x;
    int y = transform.pos.y;

    const int line_offset_x = 2;
    const int text_offset_x = 12;

    int branch_x = x - line_offset_x;

    if (draw_vertical) {
        px_rs_draw_line(
			lv,
            (PX_Vector2){branch_x, y - (yspacing / 2)},
            (PX_Vector2){branch_x, y + (yspacing / 2)},
            1.0f,
            iline_color
        );
    }

    px_rs_draw_line(
		lv,
        (PX_Vector2){branch_x, y},
        (PX_Vector2){x + 4, y},
        2.0f,
        iline_color
    );

    if (render_name) {
        PX_Vector2 box = {x + text_offset_x, y - (font_size * 0.35f)};
        int w = px_rs_text_width(font, object->name, font_size);

        PX_Color4 Xcolor = color;
        if (
            mpos.x >= box.x &&
            mpos.y >= box.y &&
            mpos.x <= box.x + w &&
            mpos.y <= (int)(box.y + font_size)
        ) {
            Xcolor = Hcolor;
        }

        px_rs_render_text(
            obj->name,
            font_size,
			lv,
            box,
            Xcolor,
            font
        );
    }

    int current_y = y;

    if (obj->has_children && obj->children_count > 0) {
        int child_start_y = current_y + yspacing;
        int child_end_y = child_start_y;

        for (usize_t i = 0; i < obj->children_count; i++) {
            PX_3D_Object* child = obj->children[i];

            if (!child) continue;

            PX_Transform2 child_transform = {
                .pos = {
                    x + xspacing,
                    child_end_y
                },
                .scale = transform.scale
            };

            child_end_y = editor_render_object_3d(
				lv,
                mpos,
                child,
                child_transform,
                iline_color,
                color,
                Hcolor,
                font,
                font_size,
                xspacing,
                yspacing,
                true,
                true
            );

            child_end_y += yspacing;
        }

        px_rs_draw_line(
			lv,
            (PX_Vector2){branch_x, child_start_y},
            (PX_Vector2){branch_x, child_end_y - yspacing},
            2.0f,
            iline_color
        );

        current_y = child_end_y - yspacing;
    }

    return current_y;
}

static int editor_render_object_2d(PX_AnchorRect lv, PX_Vector2 mpos, PX_2D_Object* object, PX_Transform2 transform, PX_Color4 iline_color, PX_Color4 color, PX_Color4 Hcolor, PX_Font* font, float font_size, int xspacing, int yspacing, bool render_name, bool draw_vertical) {
    if (!object) return transform.pos.y;
    PX_2D_Object* obj = object;

    int x = transform.pos.x;
    int y = transform.pos.y;

    const int line_offset_x = 8;
    const int text_offset_x = 12;

    int branch_x = x - line_offset_x;

    if (draw_vertical) {
        px_rs_draw_line(
			lv,
            (PX_Vector2){branch_x, y - (yspacing / 2)},
            (PX_Vector2){branch_x, y + (yspacing / 2)},
            1.0f,
            iline_color
        );
    }

    px_rs_draw_line(
		lv,
        (PX_Vector2){branch_x, y},
        (PX_Vector2){x + 4, y},
        1.0f,
        iline_color
    );

    if (render_name) {
        PX_Vector2 box = {x + text_offset_x, y - (font_size * 0.35f)};
        int w = px_rs_text_width(font, object->name, font_size);

        PX_Color4 Xcolor = color;
        if (
            mpos.x >= box.x &&
            mpos.y >= box.y &&
            mpos.x <= box.x + w &&
            mpos.y <= (int)(box.y + font_size)
        ) {
            Xcolor = Hcolor;
        }

        px_rs_render_text(
            obj->name,
            font_size,
			lv,
            box,
            Xcolor,
            font
        );
    }

    int current_y = y;

    if (obj->has_children && obj->children_count > 0) {
        int child_start_y = current_y + yspacing;
        int child_end_y = child_start_y;

        for (usize_t i = 0; i < obj->children_count; i++) {
            PX_2D_Object* child = obj->children[i];

            if (!child) continue;

            PX_Transform2 child_transform = {
                .pos = {
                    x + xspacing,
                    child_end_y
                },
                .scale = transform.scale
            };

            child_end_y = editor_render_object_2d(
				lv,
                mpos,
                child,
                child_transform,
                iline_color,
                color,
                Hcolor,
                font,
                font_size,
                xspacing,
                yspacing,
                true,
                true
            );

            child_end_y += yspacing;
        }

        px_rs_draw_line(
			lv,
            (PX_Vector2){branch_x, child_start_y},
            (PX_Vector2){branch_x, child_end_y - yspacing},
            2.0f,
            iline_color
        );

        current_y = child_end_y - yspacing;
    }

    return current_y;
}

static int editor_click_object_3d(PX_Scene_3D* scene, PX_Vector2 mpos, PX_3D_Object* object, PX_Transform2 transform, PX_Font* font, float font_size, int xspacing, int yspacing, bool render_name) {
    if (!object) return transform.pos.y;
    PX_3D_Object* obj = object;

    int x = transform.pos.x;
    int y = transform.pos.y;

    const int text_offset_x = 12;

    if (render_name) {
        PX_Vector2 box = {x + text_offset_x, y - (font_size * 0.35f)};

        int w = px_rs_text_width(font, object->name, font_size);
        if (
            mpos.x >= box.x &&
            mpos.y >= box.y &&
            mpos.x <= box.x + w &&
            mpos.y <= (int)(box.y + font_size)
        ) {
            scene->active_object = obj;
            return y;
        }
    }

    int current_y = y;

    if (obj->has_children && obj->children_count > 0) {
        int child_start_y = current_y + yspacing;
        int child_end_y = child_start_y;

        for (usize_t i = 0; i < obj->children_count; i++) {
            PX_3D_Object* child = obj->children[i];

            if (!child) continue;

            PX_Transform2 child_transform = {
                .pos = {
                    x + xspacing,
                    child_end_y
                },
                .scale = transform.scale
            };

            child_end_y = editor_click_object_3d(
                scene,
                mpos,
                child,
                child_transform,
                font,
                font_size,
                xspacing,
                yspacing,
                true
            );

            child_end_y += yspacing;
        }

        current_y = child_end_y - yspacing;
    }

    return current_y;
}

static int editor_click_object_2d(PX_Scene_2D* scene, PX_Vector2 mpos, PX_2D_Object* object, PX_Transform2 transform, PX_Font* font, float font_size, int xspacing, int yspacing, bool render_name) {
    if (!object) return transform.pos.y;
    PX_2D_Object* obj = object;

    int x = transform.pos.x;
    int y = transform.pos.y;

    const int text_offset_x = 12;

    if (render_name) {
        PX_Vector2 box = {x + text_offset_x, y - (font_size * 0.35f)};

        int w = px_rs_text_width(font, object->name, font_size);
        if (
            mpos.x >= box.x &&
            mpos.y >= box.y &&
            mpos.x <= box.x + w &&
            mpos.y <= (int)(box.y + font_size)
        ) {
            scene->active_object = obj;
            return y;
        }
    }

    int current_y = y;

    if (obj->has_children && obj->children_count > 0) {
        int child_start_y = current_y + yspacing;
        int child_end_y = child_start_y;

        for (usize_t i = 0; i < obj->children_count; i++) {
            PX_2D_Object* child = obj->children[i];

            if (!child) continue;

            PX_Transform2 child_transform = {
                .pos = {
                    x + xspacing,
                    child_end_y
                },
                .scale = transform.scale
            };

            child_end_y = editor_click_object_2d(
                scene,
                mpos,
                child,
                child_transform,
                font,
                font_size,
                xspacing,
                yspacing,
                true
            );

            child_end_y += yspacing;
        }

        current_y = child_end_y - yspacing;
    }

    return current_y;
}

void editor_draw_scene_panel(PX_AnchorRect local_viewport, PX_Vector2 mpos, PX_Transform2 transform, PX_Color4 iline_color, PX_Color4 text_color, PX_Color4 color, PX_Color4 Hcolor, float noise, float cradius, PX_Font* font, float font_size, int xspacing, int yspacing) {
	PX_Panel panel = {
		.color = color,
		.noise = noise,
		.cradius = cradius,
		.glow_strength = 0.0f,
		.glow_radius = 0.0f,
		.blur = 0.0f,
		.texture = NULL
	};
	px_rs_draw_panel(local_viewport, transform, panel, true);

    int x = transform.pos.x + 16;
    int y = transform.pos.y + 24;

    PX_Transform2 tran = {
        .pos = {x, y},
        .scale = transform.scale
    };

	switch (state->current_mode) {
		case PX_EDITOR_MODE_3D: {
			for (usize_t i = 0; i < state->scene_3d->object_count; i++) {
				y = editor_render_object_3d(
					local_viewport,
					mpos,
					&state->scene_3d->objects[i],
					tran,
					iline_color,
					text_color,
					Hcolor,
					font,
					font_size,
					xspacing,
					yspacing,
					true,
					true
				);

				y += yspacing;

				tran.pos.y = y;
			}
			break;
		}

		case PX_EDITOR_MODE_2D: {
			for (usize_t i = 0; i < state->scene_2d->object_count; i++) {
				y = editor_render_object_2d(
					local_viewport,
					mpos,
					&state->scene_2d->objects[i],
					tran,
					iline_color,
					text_color,
					Hcolor,
					font,
					font_size,
					xspacing,
					yspacing,
					true,
					true
				);

				y += yspacing;

				tran.pos.y = y;
			}
			break;
		}
	
		default: break;
	}
}

void editor_click_scene_panel(PX_Vector2 mpos, PX_Transform2 transform, PX_Font* font, float font_size, int xspacing, int yspacing) {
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
					font,
					font_size,
					xspacing,
					yspacing,
					true
				);

				y += yspacing;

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
					font,
					font_size,
					xspacing,
					yspacing,
					true
				);

				y += yspacing;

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

static void editor_onclick_string_property(PX_Event_TextField* self, char* text, void* callback_data) {
	if (!self || !text || !callback_data) return;

	PX_Property* p = (PX_Property*)callback_data;
	if (p->size != sizeof(char*)) return;

	if (*(char**)p->data && *(char**)p->data != text) {
		if (p->data_allocated) dealloc(*(char**)p->data);
		
		p->data_not_owned = true; // Also useful in this case, where we don't know if text is allocated or not
		*(char**)p->data = text;
	}
}

static void editor_onclick_float_property(PX_Event_TextField* self, char* text, void* callback_data) {
	if (!self || !text || !callback_data) return;

	PX_Property* p = (PX_Property*)callback_data;
	if (p->size != sizeof(float)) return;

	*(float*)p->data = str_to_float(text, NULL);
}

static void editor_draw_properties(PX_Property* p, PX_AnchorRect lvt, PX_Transform2 container, PX_Vector2 mpos, PX_Vector2 cpos, PX_Font* font, float font_size, PX_Color4 text_color) {
	if (!p || !font || font_size < 1.0f) return;
	PX_Scale2 rendered_scale = (PX_Scale2){0};

	// Check Special Types
	switch (p->type) {
		case PX_RS_PROPERTY_SPECIAL_LINEBREAK: {
			px_rs_draw_line(lvt, cpos, (PX_Vector2){.x=container.scale.w, .y=cpos.y}, 2.0f, text_color);
			
			rendered_scale.w = container.scale.w;
			rendered_scale.h = 2;
			goto next_property;
		}

		default: break;
	}

	if (!p->label) goto next_property;
	int label_w = px_rs_text_width(font, p->label, font_size);
	
	rendered_scale = (PX_Scale2){.w=label_w + 110, .h=font_size + 16};
	if (cpos.x + rendered_scale.w > container.pos.x + container.scale.w || cpos.x < container.pos.x) goto next_property;
	if (cpos.y + rendered_scale.h > container.pos.y + container.scale.h || cpos.y < container.pos.y) goto next_property;

	PX_Vector2 rpos = (PX_Vector2){.x=cpos.x, .y=cpos.y + 8}; // Padding
	px_rs_render_text(p->label, font_size, lvt, rpos, text_color, font);

	if (!p->data) goto next_property;
	rpos.x += label_w + 10;

	switch (p->type) {
		case PX_RS_PROPERTY_STRING: {
			if (p->size != sizeof(char*)) break;

			PX_Transform2 tfield_trans = (PX_Transform2){.pos=rpos, .scale=(PX_Scale2){100, font_size + 6}, .rot=0.0f};
			
			struct PX_Event_TextField_WIdentifier* tfield_widen = editor_find_text_field(p);
			PX_Event_TextField* tfield = NULL;

			if (!tfield_widen) {
				if (property_text_field_ptr >= (sizeof(property_text_fields)/sizeof(struct PX_Event_TextField_WIdentifier))) break;
				tfield_widen = &property_text_fields[property_text_field_ptr++];

				tfield = &tfield_widen->text_field;
				*tfield = (PX_Event_TextField){
					.type = PX_EVENT_TEXTFIELD_TYPE_NORMAL,
					.on_enter = editor_onclick_string_property,
					.fixed_on_screen = true,
					.placeholder_text = "Name of Object",
					.placeholder_color = text_color,
					.base_text = *(const char**)p->data,
					.base_color = text_color,
					.pixel_height = font_size,
					.font = font,
					.text = NULL,
					.text_size = 0,
					.text_cap = 0,
					.text_color = text_color,
					.callback_data = p,
					.panel = (PX_Panel){
						.blur = 0.0f,
						.glow_strength = 0.0f,
						.glow_radius = 0.0f,
						.color = (PX_Color4){(float)0x0, (float)0x0, (float)0x0, (float)0xFF},
						.cradius = 5.0f,
						.noise = 0.0f,
						.texture = NULL
					}
				};
			
				PX_Event_Widget widget = {
					.type = PX_EVENT_WIDGET_TYPE_TEXT_FIELD,
					.text_field.lvt = lvt,
					.text_field.transform = tfield_trans,
					.text_field.tfield = tfield
				};

				tfield_widen->identifier = event_register_widget(&widget);
				tfield_widen->link = p;
			} else {
				tfield = &tfield_widen->text_field;
			}

			event_text_input(lvt, tfield, tfield_trans);
			break;
		}
		case PX_RS_PROPERTY_FLOAT: {
			if (p->size != sizeof(float)) break;

			PX_Transform2 tfield_trans = (PX_Transform2){.pos=rpos, .scale=(PX_Scale2){100, font_size + 6}, .rot=0.0f};
			
			struct PX_Event_TextField_WIdentifier* tfield_widen = editor_find_text_field(p);
			PX_Event_TextField* tfield = NULL;

			if (!tfield_widen) {
				if (property_text_field_ptr >= (sizeof(property_text_fields)/sizeof(struct PX_Event_TextField_WIdentifier))) break;
				tfield_widen = &property_text_fields[property_text_field_ptr++];

				tfield = &tfield_widen->text_field;
				*tfield = (PX_Event_TextField){
					.type = PX_EVENT_TEXTFIELD_TYPE_FLOATING,
					.on_enter = editor_onclick_float_property,
					.fixed_on_screen = true,
					.placeholder_text = "Floating Value",
					.placeholder_color = text_color,
					.base_text = NULL,
					.base_color = text_color,
					.pixel_height = font_size,
					.font = font,
					.text = NULL,
					.text_size = 0,
					.text_cap = 0,
					.text_color = text_color,
					.callback_data = p,
					.panel = (PX_Panel){
						.blur = 0.0f,
						.glow_strength = 0.0f,
						.glow_radius = 0.0f,
						.color = (PX_Color4){(float)0x0, (float)0x0, (float)0x0, (float)0xFF},
						.cradius = 5.0f,
						.noise = 0.0f,
						.texture = NULL
					}
				};
			
				PX_Event_Widget widget = {
					.type = PX_EVENT_WIDGET_TYPE_TEXT_FIELD,
					.text_field.lvt = lvt,
					.text_field.transform = tfield_trans,
					.text_field.tfield = tfield
				};

				tfield_widen->identifier = event_register_widget(&widget);
				tfield_widen->link = p;
			} else {
				tfield = &tfield_widen->text_field;
			}

			event_text_input(lvt, tfield, tfield_trans);
			break;
		}

		default: break;
	}

	next_property: {}
	cpos.y += rendered_scale.h;
	if (p->next) editor_draw_properties(p->next, lvt, container, mpos, cpos, font, font_size, text_color);
}

void editor_draw_properties_panel(PX_AnchorRect local_viewport, PX_Vector2 mpos, PX_Transform2 transform, PX_Color4 text_color, PX_Color4 color, PX_Color4 Hcolor, float noise, float cradius, PX_Font* font, float font_size) {
	(void)Hcolor;
	PX_Panel panel = {
		.color = color,
		.blur = 0.0f,
		.glow_strength = 0.0f,
		.glow_radius = 0.0f,
		.cradius = cradius,
		.noise = noise,
		.texture = NULL
	};
	px_rs_draw_panel(local_viewport, transform, panel, true);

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

			editor_draw_properties(obj->properties, local_viewport, transform, mpos, (PX_Vector2){transform.pos.x+6, transform.pos.y+2}, font, font_size, text_color);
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

			editor_draw_properties(obj->properties, local_viewport, transform, mpos, (PX_Vector2){transform.pos.x+6, transform.pos.y+2}, font, font_size, text_color);
			break;
		}
		default: break;
	}
}
