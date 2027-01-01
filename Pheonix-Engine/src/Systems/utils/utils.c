#include <pstdlib.h>
#include <pio.h>

#include <Common/event-sys/keycodes.h>

#include <Systems/rendering-sys.h>
#include <Systems/rendering-sys/loader.h>
#include <Systems/font.h>
#include <Systems/window-sys.h>
#include <Systems/utils.h>

#include <cglm/cglm.h>

#ifdef _WIN32
	#include <windows.h>
#endif

__PFUNC char* px_util_strdup(const char* s) {
	if (!s) return NULL;

	usize_t len = strlen(s);

    char* out = (char*)alloc(len + 1);
    if (!out) return NULL;

    copybuf(out, s, len);
	out[len] = '\0';
    return out;
}

__PFUNC PX_Transform2 px_util_convert_anchor_to_transform(PX_AnchorRect r) {
	if (!r.window) return (PX_Transform2){0}; // If Scale is 0, it can't be used!

	PX_Window* win = (PX_Window*)r.window;
    return (PX_Transform2){
        .pos = {
            .x = r.x * win->width,
            .y = r.y * win->height
        },
        .scale = {
            .w = r.w * win->width,
            .h = r.h * win->height
        },
		.rot = 0
    };
}

__PFUNC PX_AnchorRect px_util_convert_transform_to_anchor(PX_Transform2 t, PX_Window* win) {
	if (!win) return (PX_AnchorRect){0}; // If Scale is 0, it can't be used!

    return (PX_AnchorRect){
        .x = (float)t.pos.x / (float)win->width,
		.y = (float)t.pos.y / (float)win->height,
		.w = (float)t.scale.w / (float)win->width,
		.h = (float)t.scale.h / (float)win->height,
		.window = win
    };
}

__PFUNC PX_Transform3 px_util_transform3_combine(PX_Transform3 parent, PX_Transform3 local) {
    PX_Transform3 out = {0};

    out.scale.w = parent.scale.w * local.scale.w;
    out.scale.h = parent.scale.h * local.scale.h;
    out.scale.l = parent.scale.l * local.scale.l;

    versor p = {
        parent.rot.x,
        parent.rot.y,
        parent.rot.z,
        parent.rot.w
    };

    versor l = {
        local.rot.x,
        local.rot.y,
        local.rot.z,
        local.rot.w
    };

    versor r;
    glm_quat_mul(p, l, r);

    out.rot.x = r[0];
    out.rot.y = r[1];
    out.rot.z = r[2];
    out.rot.w = r[3];

    vec3 lp = {
        local.pos.x,
        local.pos.y,
        local.pos.z
    };

    lp[0] *= parent.scale.w;
    lp[1] *= parent.scale.h;
    lp[2] *= parent.scale.l;

    glm_quat_rotatev(p, lp, lp);

    out.pos.x = parent.pos.x + lp[0];
    out.pos.y = parent.pos.y + lp[1];
    out.pos.z = parent.pos.z + lp[2];

    return out;
}

__PFUNC PX_Transform2 px_util_transform2_combine(PX_Transform2 parent, PX_Transform2 local) {
    PX_Transform2 out = {0};

    out.scale.w = parent.scale.w * local.scale.w;
    out.scale.h = parent.scale.h * local.scale.h;

    out.rot = parent.rot + local.rot;

    float x = local.pos.x * (float)parent.scale.w;
    float y = local.pos.y * (float)parent.scale.h;

    float c = (float)cos((double)parent.rot);
    float s = (float)sin((double)parent.rot);

    float rotated_x = x * c - y * s;
    float rotated_y = x * s + y * c;

    out.pos.x = parent.pos.x + (int)round((double)rotated_x);
    out.pos.y = parent.pos.y + (int)round((double)rotated_y);

    return out;
}

__PFUNC PX_Transform2 px_util_transform2_combine_as_container(PX_Transform2 parent, PX_Transform2 local) {
    PX_Transform2 out = {0};

    out.scale.w = local.scale.w;
    out.scale.h = local.scale.h;
	out.rot = parent.rot + local.rot;

	float c = (float)cos((double)parent.rot);
    float s = (float)sin((double)parent.rot);

	float rotated_x = local.pos.x * c - local.pos.y * s;
    float rotated_y = local.pos.x * s + local.pos.y * c;

    out.pos.x = parent.pos.x + rotated_x;
    out.pos.y = parent.pos.y + rotated_y;
    return out;
}

__PFUNC PX_Transform2 px_util_transform2_rotated_aabb(PX_Transform2 t) {
    float c = (float)fabs(cos((double)t.rot)), s = (float)fabs(sin((double)t.rot));

    float hw = t.scale.w * 0.5f, hh = t.scale.h * 0.5f;
    float ex = hw * c + hh * s;
    float ey = hw * s + hh * c;

    PX_Transform2 o = {0};
    o.pos.x = t.pos.x + hw - ex;
    o.pos.y = t.pos.y + hh - ey;
    o.scale.w = ex * 2.0f;
    o.scale.h = ey * 2.0f;
    return o;
}

// Auto sets callback data as identifier
__PFUNC PX_DropdownNode* px_util_dropdown_node_create(const char* label, PX_DropdownNode* parent, usize_t iden, PX_Font* font, float font_size, void (*on_select)(PX_DropdownNode* node, void* identifier)) {
	PX_DropdownNode raw_node = (PX_DropdownNode){
        .label = label ? px_util_strdup(label) : NULL,
		.identifier = iden,
        .on_select = on_select,
        .callback_data = NULL,
        .parent = parent,
        .next = NULL,
        .children = NULL,
        .children_count = 0,
        .open = false,
        .hovered = false,
		.vertical = true,
        .scale = label ? (PX_Scale2){px_rs_text_width(font, label, font_size) + 5, font_size + 5} : (PX_Scale2){0},
        .rot = 0.0f
    };
	if (label && !raw_node.label) return NULL;
	
    PX_DropdownNode* node = alloc(sizeof(*node));
    if (!node) return NULL;

    *node = raw_node;
	if (node->label) linkalloc((void*)node->label, node);

	node->callback_data = (void*)&node->identifier;
	if (!parent) return node;

	linkalloc(node, parent);

	PX_DropdownNode** children = rzalloc(parent->children, sizeof(PX_DropdownNode*)*(parent->children_count + 1));
    if (!children) {
		dealloc(node);
		return NULL;
	}

    parent->children = children;
    parent->children[parent->children_count++] = node;
    if (parent->children_count > 1) {
        PX_DropdownNode* previous = parent->children[parent->children_count - 2];
        previous->next = node;
    }

    return node;
}

__PFUNC void px_util_dropdown_node_destroy(PX_DropdownNode* node) {
    if (!node) return;
	dealloc(node); // Should deallocate everything since everything is linked
}

__PFUNC void px_util_dropdown_destroy(PX_Dropdown* dd) {
	if (!dd) return;
	px_util_dropdown_node_destroy(dd->root);
	dd->root = NULL;
}

__PFUNC PX_Property* px_util_property_add(const char* label, PX_PropertyType type, PX_Property* parent) {
	char* pnode_label = label ? px_util_strdup(label) : NULL;
	if (label && !pnode_label) return NULL;

	PX_Property* pnode = (PX_Property*)alloc(sizeof(PX_Property));
	if (!pnode) return NULL;
	*pnode = (PX_Property){0};

	pnode->label = pnode_label;
	pnode->type = type;
	pnode->data_not_owned = false;
	pnode->data_allocated = false;

	if (pnode_label) linkalloc(pnode_label, pnode);

	if (!parent) return pnode;
	parent->next = pnode;
	pnode->parent = parent;

	linkalloc(pnode, parent);
	return pnode;
}

__PFUNC void px_util_destroy_properties(PX_Property* start, PX_Property** field) {
	if (start) dealloc(start); // Since everything is linked, this should deallocate everything
	if (field) *field = NULL;
}

__PFUNC void px_util_destroy_2d_object(PX_2D_Object* obj) {
	if (!obj) return;

	if (obj->has_children && obj->children_count > 0 && obj->children) {
		for (usize_t i = 0; i < obj->children_count; i++) {
			px_util_destroy_2d_object(obj->children[i]);
		}

		obj->has_children = false;
		obj->children_count = 0;
	}

	if (obj->properties) px_util_destroy_properties(obj->properties, &obj->properties);
	if (obj->ex_data) {
		switch (obj->ex_data_type) {
			case PX_RS_OBJECT_2D_TYPE_PANEL: {
				dealloc(obj->ex_data);
				break;
			}
			default: break;
		}
	}

	if (obj->name && obj->name_allocated) dealloc(obj->name);
	obj->name = NULL;
}

__PFUNC void px_util_destroy_3d_object(PX_3D_Object* obj) {
	if (!obj) return;

	if (obj->has_children && obj->children_count > 0 && obj->children) {
		for (usize_t i = 0; i < obj->children_count; i++) {
			px_util_destroy_3d_object(obj->children[i]);
		}

		obj->has_children = false;
		obj->children_count = 0;
	}

	if (obj->properties) px_util_destroy_properties(obj->properties, &obj->properties);
	if (obj->ex_data) {
		switch (obj->ex_data_type) {
			case PX_RS_OBJECT_2D_TYPE_PANEL: {
				dealloc(obj->ex_data);
				break;
			}
			default: break;
		}
	}

	if (obj->name && obj->name_allocated) dealloc(obj->name);
	obj->name = NULL;
}

__PFUNC void px_util_remove_2d_object(PX_Scene_2D* scene, PX_2D_Object* obj) {
	if (!obj || !scene) return;
	
	if (obj->parent && obj->parent->has_children && obj->parent->children && obj->parent->children_count > 0 && obj->parent->children_capacity > 0) {
		bool shift_left = false;
		for (u32 i = 0; i < obj->parent->children_count; i++) {
			PX_2D_Object* c = obj->parent->children[i];
			
			if (c == obj) {
				obj->parent->children[i] = NULL;
				shift_left = true;
				continue;
			} else if (shift_left) {
				obj->parent->children[i-1] = c;
				obj->parent->children[i] = NULL;
			}
		}
		if (shift_left) obj->parent->children_count--;

		px_util_destroy_2d_object(obj);
		return;
	}

	px_util_destroy_2d_object(obj);

    bool found = false;
    for (u32 i = 0; i < scene->object_count; i++) {
        if (&scene->objects[i] == obj) {
            found = true;
		} else if (found) {
            scene->objects[i-1] = scene->objects[i];
        }
    }
	if (found && scene->object_count > 0) scene->object_count--;
}

__PFUNC void px_util_remove_3d_object(PX_Scene_3D* scene, PX_3D_Object* obj) {
	if (!obj || !scene) return;

	if (obj->parent && obj->parent->has_children && obj->parent->children && obj->parent->children_count > 0 && obj->parent->children_capacity > 0) {
		bool shift_left = false;
		for (u32 i = 0; i < obj->parent->children_count; i++) {
			PX_3D_Object* c = obj->parent->children[i];
			
			if (c == obj) {
				obj->parent->children[i] = NULL;
				shift_left = true;
				continue;
			} else if (shift_left) {
				obj->parent->children[i-1] = c;
				obj->parent->children[i] = NULL;
			}
		}
		if (shift_left) obj->parent->children_count--;

		px_util_destroy_3d_object(obj);
		return;
	}

	px_util_destroy_3d_object(obj);

    bool found = false;
    for (u32 i = 0; i < scene->object_count; i++) {
        if (&scene->objects[i] == obj) {
            found = true;
        } else if (found) {
            scene->objects[i-1] = scene->objects[i];
        }
    }
	if (found && scene->object_count > 0) scene->object_count--;
}

__PFUNC char px_util_ekeycode_to_char(PX_EKeycodes key, bool caps, bool shift) {
	switch (key) {
		case EKeycode_0: return shift ? ')' : '0';
		case EKeycode_1: return shift ? '!' : '1';
		case EKeycode_2: return shift ? '@' : '2';
		case EKeycode_3: return shift ? '#' : '3';
		case EKeycode_4: return shift ? '$' : '4';
		case EKeycode_5: return shift ? '%' : '5';
		case EKeycode_6: return shift ? '^' : '6';
		case EKeycode_7: return shift ? '&' : '7';
		case EKeycode_8: return shift ? '*' : '8';
		case EKeycode_9: return shift ? '(' : '9';

		case EKeycode_Q: return caps ^ shift ? 'Q' : 'q';
		case EKeycode_W: return caps ^ shift ? 'W' : 'w';
		case EKeycode_E: return caps ^ shift ? 'E' : 'e';
		case EKeycode_R: return caps ^ shift ? 'R' : 'r';
		case EKeycode_T: return caps ^ shift ? 'T' : 't';
		case EKeycode_Y: return caps ^ shift ? 'Y' : 'y';
		case EKeycode_U: return caps ^ shift ? 'U' : 'u';
		case EKeycode_I: return caps ^ shift ? 'I' : 'i';
		case EKeycode_O: return caps ^ shift ? 'O' : 'o';
		case EKeycode_P: return caps ^ shift ? 'P' : 'p';
		case EKeycode_A: return caps ^ shift ? 'A' : 'a';
		case EKeycode_S: return caps ^ shift ? 'S' : 's';
		case EKeycode_D: return caps ^ shift ? 'D' : 'd';
		case EKeycode_F: return caps ^ shift ? 'F' : 'f';
		case EKeycode_G: return caps ^ shift ? 'G' : 'g';
		case EKeycode_H: return caps ^ shift ? 'H' : 'h';
		case EKeycode_J: return caps ^ shift ? 'J' : 'j';
		case EKeycode_K: return caps ^ shift ? 'K' : 'k';
		case EKeycode_L: return caps ^ shift ? 'L' : 'l';
		case EKeycode_Z: return caps ^ shift ? 'Z' : 'z';
		case EKeycode_X: return caps ^ shift ? 'X' : 'x';
		case EKeycode_C: return caps ^ shift ? 'C' : 'c';
		case EKeycode_V: return caps ^ shift ? 'V' : 'v';
		case EKeycode_B: return caps ^ shift ? 'B' : 'b';
		case EKeycode_N: return caps ^ shift ? 'N' : 'n';
		case EKeycode_M: return caps ^ shift ? 'M' : 'm';

		case EKeycode_Space: return ' ';

		case EKeycode_Backtick: return shift ? '~' : '`';
		case EKeycode_Dash: return shift ? '_' : '-';
		case EKeycode_Equals: return shift ? '+' : '=';
		case EKeycode_SqBracketOpen: return shift ? '{' : '[';
		case EKeycode_SqBracketClose: return shift ? '}' : ']';
		case EKeycode_Backslash: return shift ? '|' : '\\';
		case EKeycode_Semicolon: return shift ? ':' : ';';
		case EKeycode_SingleQuotes: return shift ? '"' : '\'';
		case EKeycode_Comma: return shift ? '<' : ',';
		case EKeycode_Fullstop: return shift ? '>' : '.';
		case EKeycode_Slash: return shift ? '?' : '/';

		case EKeycode_Num0: return shift ? ')' : '0';
		case EKeycode_Num1: return shift ? '!' : '1';
		case EKeycode_Num2: return shift ? '@' : '2';
		case EKeycode_Num3: return shift ? '#' : '3';
		case EKeycode_Num4: return shift ? '$' : '4';
		case EKeycode_Num5: return shift ? '%' : '5';
		case EKeycode_Num6: return shift ? '^' : '6';
		case EKeycode_Num7: return shift ? '&' : '7';
		case EKeycode_Num8: return shift ? '*' : '8';
		case EKeycode_Num9: return shift ? '(' : '9';

		case EKeycode_NumPoint: return '.';
		case EKeycode_NumSlash: return '/';
		case EKeycode_NumAsterik: return '*';
		case EKeycode_NumDash: return '-';
		case EKeycode_NumPlus: return '+';

		default: return '\0';
	}
}

__PFUNC char* px_util_get_exec_path(void) {
	char* buf = (char*)zalloc(0x1000); // 4096 bytes
	if (!buf) return NULL;

	llong_t len = 0;

	#ifdef __linux__
		#if defined(__x86_64__) || defined(__amd64__)
			#define SYSCALL_READLINK 0x59
		#elif defined(__i386) || defined(__i386__)
			#define SYSCALL_READLINK 0x55
		#elif defined(__arm__) || defined(__ARM_ARCH)
			#define SYSCALL_READLINK 0x55
		#elif defined(__aarch64__)
			#define SYSCALL_READLINK_AT 0x4E
		#elif defined(__riscv)
			#define SYSCALL_READLINK 0x59
		#endif

		#ifdef SYSCALL_READLINK
			// readlink("/proc/self/exe", buf, 0x1000)
			len = __plib_syscall(SYSCALL_READLINK, (llong_t)(uintptr_t)"/proc/self/exe", (llong_t)(uintptr_t)buf, 0x1000);
			#undef SYSCALL_READLINK
		#else
			// readlink_at(AT_FDCWD, "/proc/self/exe", buf, 0x1000)
			len = __plib_syscall(SYSCALL_READLINK_AT, -100LL, (llong_t)(uintptr_t)"/proc/self/exe", (llong_t)(uintptr_t)buf, 0x1000);
			#undef SYSCALL_READLINK_AT
		#endif

		char* not_needed = (char*)strfindc(buf, '/', -1);
		if (not_needed) not_needed[0] = '\0';
	#elif _WIN32
		len = GetModuleFileNameA(NULL, (LPSTR)buf, 0x1000);

		char* not_needed = (char*)strfindc(buf, '\\', -1);
		if (not_needed) not_needed[0] = '\0';
	#endif

	if (len <= 0 || len >= 0x1000) {
		dealloc(buf);
		return NULL;
	}
	buf[len] = '\0';

	return buf;
}