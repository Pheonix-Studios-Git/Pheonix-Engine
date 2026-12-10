#pragma once

#include <pstdlib.h>

#include <rendering-sys.h>
#include <font.h>
#include <err-codes.h>

__PFUNC_RENDERING_SYS usize_t px_rs_loader_load_file(PX_Scene_3D* s, const char* path);
__PFUNC_RENDERING_SYS void px_rs_loader_destroy_load(PX_Scene_3D* s, PX_3D_Object* object);
__PFUNC_RENDERING_SYS t_err_codes px_rs_loader_export_load(PX_Scene_3D* s, PX_3D_Object* object, const char* out_path);