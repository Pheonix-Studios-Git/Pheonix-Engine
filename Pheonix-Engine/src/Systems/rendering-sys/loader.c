#include <pstdlib.h>
#include <pio.h>

#include <Systems/rendering-sys.h>
#include <Systems/font.h>
#include <Systems/rendering-sys/loader.h>
#include <Systems/rendering-sys/internal.h>
#include <Systems/external/stb_image.h>

__PFUNC usize_t px_rs_loader_load_file(PX_Scene_3D* s, const char* path) {
	(void)s;
	(void)path;
    return 0;
}

__PFUNC void px_rs_loader_destroy_load(PX_3D_Object* object) {
    if (!object) return;

    if (object->type == PX_RS_OBJECT_3D_TYPE_LOADED_MESH && object->ex_data && object->ex_data_type == PX_RS_OBJECT_3D_TYPE_LOADED_MESH) {
        struct batch_3d* b = (struct batch_3d*)object->ex_data;

        if (b->vertices) {
            dealloc(b->vertices);
            b->vertices = NULL;
        }

        if (b->indices) {
            dealloc(b->indices);
            b->indices = NULL;
        }

        dealloc(b);
        object->ex_data = NULL;
    }
}
