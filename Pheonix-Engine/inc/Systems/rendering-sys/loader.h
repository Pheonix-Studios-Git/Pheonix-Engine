#pragma once
#include <Common/func-export.h>

#include <pstdlib.h>

#include <Systems/rendering-sys.h>
#include <Common/err-codes.h>

__PFUNC usize_t px_rs_loader_load_file(PX_Scene_3D* s, const char* path);
__PFUNC void px_rs_loader_destroy_load(PX_3D_Object* object);
__PFUNC t_err_codes px_rs_loader_export_load(PX_Scene_3D* s, PX_3D_Object* object, const char* out_path);