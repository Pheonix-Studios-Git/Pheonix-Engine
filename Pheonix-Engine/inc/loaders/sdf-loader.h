#pragma once

#ifdef _WIN32
	#ifdef __PEBUILD_LOADERS
		#ifndef __PFUNC_LOADERS
			#define __PFUNC_LOADERS __declspec(dllexport)
		#endif
	#else
		#ifndef __PFUNC_LOADERS
			#define __PFUNC_LOADERS __declspec(dllimport)
		#endif
	#endif
#elif !defined(__PFUNC_LOADERS)
	#define __PFUNC_LOADERS
#endif

#include <pstdlib.h>

#include <rendering-sys.h>
#include <font.h>

#include <err-codes.h>

#define PX_SDF_MAGIC 0x46534450 // PSDF
#define PX_SDF_CUR_VERSION 0x0100

struct px_sdf_header {
    u32 magic;
    u16 version;

    u16 glyph_count;
    u16 atlas_width;
    u16 atlas_height;
    
    float sdf_range;
    
    float ascent;
    float descent;
    float line_gap;
} __attribute__((packed));

struct px_sdf_glyph {
    u32 codepoint;

    float advance;
    float bearing_x;
    float bearing_y;
    
    float width;
    float height;
    
    float u0, v0;
    float u1, v1;
} __attribute__((packed));

struct px_sdf_font_data {
    PX_Texture texture;
	PX_Sampler sampler;
    struct px_sdf_glyph* glyphs;
    u16 glyph_count;

    float ascent;
    float descent;
    float line_gap;
    float sdf_range;
};

__PFUNC_LOADERS t_err_codes px_sdf_load(const char* path, struct px_sdf_font_data* out);
__PFUNC_LOADERS void px_sdf_free(struct px_sdf_font_data* data);
__PFUNC_LOADERS float px_sdf_ascent(const PX_Font* font);
__PFUNC_LOADERS float px_sdf_descent(const PX_Font* font);
__PFUNC_LOADERS float px_sdf_line_gap(const PX_Font* font);

__PFUNC_LOADERS float px_sdf_range(const PX_Font* font);
__PFUNC_LOADERS const struct px_sdf_glyph* px_sdf_find_glyph(const PX_Font* font, u32 cp);
__PFUNC_LOADERS PX_GPU_Handle px_sdf_get_texture(const PX_Font* font, PX_GPU_Handle* sampler_out);
