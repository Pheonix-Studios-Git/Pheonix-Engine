#pragma once

#ifdef _WIN32
	#ifdef __PEBUILD_RENDERING_SYS
		#ifndef __PFUNC_RENDERING_SYS
			#define __PFUNC_RENDERING_SYS __declspec(dllexport)
		#endif
	#else
		#ifndef __PFUNC_RENDERING_SYS
			#define __PFUNC_RENDERING_SYS __declspec(dllimport)
		#endif
	#endif
#elif !defined(__PFUNC_RENDERING_SYS)
	#define __PFUNC_RENDERING_SYS
#endif

#include <pstdlib.h>

#include <err-codes.h>
#include <event-sys/keycodes.h>

#include <cglm/cglm.h>

#define PX_RS_MAX_DROPDOWN_ITEMS 16
#define PX_RS_MAX_DROPDOWN_OPTIONS 16

#define PX_RS_MAX_OBJECTS_PER_SCENE 4096

typedef u64 PX_GPU_Handle;
#define PX_RS_GPU_INVALID_HANDLE ((PX_GPU_Handle)0)

typedef enum {
	PX_RS_GPU_BACKEND_OPENGL,
	PX_RS_GPU_BACKEND_VULKAN
} PX_GPU_Backend;
#define __PHEONIX_ENGINE__RENDERING_SYS__DEFAULT_BACKEND__ PX_RS_GPU_BACKEND_OPENGL

struct PX_Font;

typedef struct {
    float m[16];
} PX_Mat4;

typedef struct {
    float r, g, b, a;
} PX_Color4;

typedef struct {
    float r, g, b;
} PX_Color3;

typedef struct {
    float x, y;
} PX_Vector2;

typedef struct {
    float x, y, z;
} PX_Vector3;

typedef struct {
    float w, h;
} PX_Scale2;

typedef struct {
    float w, h, l;
} PX_Scale3;

typedef struct {
    float x, y, z, w;
} PX_Orientation3;

typedef struct {
    PX_Vector3 pos;
    PX_Scale3 scale;
    PX_Orientation3 rot;
} PX_Transform3;

typedef struct {
    PX_Vector2 pos;
    PX_Scale2 scale;
	float rot;
} PX_Transform2;

typedef enum {
	// Red Channel
	PX_RS_TEXTURE_FORMAT_R8UNORM, // Red Channel only Normalized Unsigned Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_R8SNORM, // Red Channel only Normalized Signed Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_R8U, // Red Channel only Unsigned Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_R8I, // Red Channel only Signed Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_R16UNORM, // Red Channel only Normalized Unsigned Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_R16SNORM, // Red Channel only Normalized Signed Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_R16U, // Red Channel only Unsigned Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_R16I, // Red Channel only Signed Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_R16F, // Red Channel only Floating Point (16-bit)
	PX_RS_TEXTURE_FORMAT_R32U, // Red Channel only Unsigned Integer (32-bit)
	PX_RS_TEXTURE_FORMAT_R32I, // Red Channel only Signed Integer (32-bit)
	PX_RS_TEXTURE_FORMAT_R32F, // Red Channel only Floating Point (32-bit)

	// Red + Green Channel
	PX_RS_TEXTURE_FORMAT_RG8UNORM, // Red and Green Channel only Normalized Unsigned Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RG8SNORM, // Red and Green Channel only Normalized Signed Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RG8U, // Red and Green Channel only Unsigned Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RG8I, // Red and Green Channel only Signed Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RG16UNORM, // Red and Green Channel only Normalized Unsigned Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RG16SNORM, // Red and Green Channel only Normalized Signed Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RG16U, // Red and Green Channel only Unsigned Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RG16I, // Red and Green Channel only Signed Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RG16F, // Red and Green Channel only Floating Point (16-bit)
	PX_RS_TEXTURE_FORMAT_RG32U, // Red and Green Channel only Unsigned Integer (32-bit)
	PX_RS_TEXTURE_FORMAT_RG32I, // Red and Green Channel only Signed Integer (32-bit)
	PX_RS_TEXTURE_FORMAT_RG32F, // Red and Green Channel only Floating Point (32-bit)
	
	// Red + Green + Blue Channel
	PX_RS_TEXTURE_FORMAT_RGB8UNORM, // Red, Green and Blue Channel only Normalized Unsigned Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RGB8SNORM, // Red, Green and Blue Channel only Normalized Signed Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RGB8U, // Red, Green and Blue Channel only Unsigned Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RGB8I, // Red, Green and Blue Channel only Signed Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RGB8sRGB, // Red, Green and Blue Channel only sRGB Encoded (8-bit)
	PX_RS_TEXTURE_FORMAT_RGB16UNORM, // Red, Green and Blue Channel only Normalized Unsigned Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RGB16SNORM, // Red, Green and Blue Channel only Normalized Signed Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RGB16U, // Red, Green and Blue Channel only Unsigned Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RGB16I, // Red, Green and Blue Channel only Signed Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RGB16F, // Red, Green and Blue Channel only Floating Point (16-bit)
	PX_RS_TEXTURE_FORMAT_RGB32U, // Red, Green and Blue Channel only Unsigned Integer (32-bit)
	PX_RS_TEXTURE_FORMAT_RGB32I, // Red, Green and Blue Channel only Signed Integer (32-bit)
	PX_RS_TEXTURE_FORMAT_RGB32F, // Red, Green and Blue Channel only Floating Point (32-bit)

	// Red + Green + Blue + Alpha Channel
	PX_RS_TEXTURE_FORMAT_RGBA8UNORM, // Red, Green, Blue and Alpha Channel only Normalized Unsigned Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RGBA8SNORM, // Red, Green, Blue and Alpha Channel only Normalized Signed Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RGBA8U, // Red, Green, Blue and Alpha Channel only Unsigned Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RGBA8I, // Red, Green, Blue and Alpha Channel only Signed Integer (8-bit)
	PX_RS_TEXTURE_FORMAT_RGBA8sRGB, // Red, Green, Blue and Alpha Channel only sRGB Encoded (8-bit)
	PX_RS_TEXTURE_FORMAT_RGBA16UNORM, // Red, Green, Blue and Alpha Channel only Normalized Unsigned Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RGBA16SNORM, // Red, Green, Blue and Alpha Channel only Normalized Signed Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RGBA16U, // Red, Green, Blue and Alpha Channel only Unsigned Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RGBA16I, // Red, Green, Blue and Alpha Channel only Signed Integer (16-bit)
	PX_RS_TEXTURE_FORMAT_RGBA16F, // Red, Green, Blue and Alpha Channel only Floating Point (16-bit)
	PX_RS_TEXTURE_FORMAT_RGBA32U, // Red, Green, Blue and Alpha Channel only Unsigned Integer (32-bit)
	PX_RS_TEXTURE_FORMAT_RGBA32I, // Red, Green, Blue and Alpha Channel only Signed Integer (32-bit)
	PX_RS_TEXTURE_FORMAT_RGBA32F, // Red, Green, Blue and Alpha Channel only Floating Point (32-bit)
} PX_TextureFormat;

typedef enum {
	PX_RS_TEXTURE_TYPE_1D = 0x0, // 1 Dimensional (W)
	PX_RS_TEXTURE_TYPE_1DA, // 1 Dimensional Array (W * Layers)

	PX_RS_TEXTURE_TYPE_2D, // 2 Dimensional (W*H)
	PX_RS_TEXTURE_TYPE_2DA, // 2 Dimensional Array (W*H * Layers)
	PX_RS_TEXTURE_TYPE_2DMS, // 2 Dimensional Multisample (W*H * Samples)
	PX_RS_TEXTURE_TYPE_2DMSA, // 2 Dimensional Multisamle Array (W*H * Samples*Layers)

	PX_RS_TEXTURE_TYPE_3D, // 3 Dimensional (W*H*D)
	PX_RS_TEXTURE_TYPE_3DCUBE, // 3 Dimensional Cube (W*H * 6)
	PX_RS_TEXTURE_TYPE_3DACUBE, // 3 Dimensional Cube Array (W*H * 6*Layers)
} PX_TextureType;

typedef enum {
	PX_RS_TEXTURE_FILTER_NEAREST, // Nearest-neighbor filtering
	PX_RS_TEXTURE_FILTER_NEAREST_MIPMAP_NEAREST, // Nearest filtering with nearest mipmap level
	PX_RS_TEXTURE_FILTER_NEAREST_MIPMAP_LINEAR, // Nearest filtering with linear interpolation between mipmap levels

	PX_RS_TEXTURE_FILTER_LINEAR, // Linear filtering
	PX_RS_TEXTURE_FILTER_LINEAR_MIPMAP_NEAREST, // Linear filtering with nearest mipmap level
	PX_RS_TEXTURE_FILTER_LINEAR_MIPMAP_LINEAR, // Linear filtering with linear interpolation between mipmap levels
} PX_TextureFilter;

typedef enum {
	PX_RS_TEXTURE_ADDRESS_REPEAT, // Repeat texture when coordinates are outside [0,1]
	PX_RS_TEXTURE_ADDRESS_MIRRORED_REPEAT, // Mirror texture when coordinates are outside [0,1]
	PX_RS_TEXTURE_ADDRESS_CLAMP_TO_EDGE, // Clamp coordinates to the edge of the texture
	PX_RS_TEXTURE_ADDRESS_CLAMP_TO_BORDER, // Use border color when coordinates are outside [0,1]
} PX_TextureAddressMode;

typedef struct {
	PX_GPU_Handle handle;
	PX_GPU_Handle sampler_handle;

	PX_TextureFormat format;
	PX_TextureType type;

	u32 width;
    u32 height;
    u32 depth;

    u32 layers;
    u32 mip_levels;
    u32 samples;
} PX_Texture;

typedef struct {
	PX_GPU_Handle handle;

	PX_TextureFilter min_filter;
	PX_TextureFilter mag_filter;

	PX_TextureAddressMode address_u;
	PX_TextureAddressMode address_v;
	PX_TextureAddressMode address_w;
} PX_Sampler;

typedef enum {
    PX_RS_PROPERTY_BOOL,
    PX_RS_PROPERTY_INT,
    PX_RS_PROPERTY_UINT,
    PX_RS_PROPERTY_FLOAT,
    PX_RS_PROPERTY_VEC2,
    PX_RS_PROPERTY_VEC3,
	PX_RS_PROPERTY_QUAT,
	PX_RS_PROPERTY_COLOR3,
    PX_RS_PROPERTY_COLOR4,
    PX_RS_PROPERTY_STRING,
    PX_RS_PROPERTY_ENUM,
    PX_RS_PROPERTY_TEXTURE,
    PX_RS_PROPERTY_MESH,
	PX_RS_PROPERTY_SPECIAL_LINEBREAK,
} PX_PropertyType;

typedef struct PX_Property {
    const char* label;
    PX_PropertyType type;

    void* data;
	usize_t size;
	bool data_not_owned; // When true, it specifies data if allocated is not owned by the object/property

    float min;
    float max;
    float step;

	struct PX_Property* next;
	struct PX_Property* parent;
} PX_Property;

typedef struct PX_DropdownNode {
	const char* label;
	usize_t identifier;

	void (*on_select)(struct PX_DropdownNode* node, void* callback_data);
	void* callback_data;

	struct PX_DropdownNode* parent;
	struct PX_DropdownNode* next;
	struct PX_DropdownNode** children;
	usize_t children_count;

	bool open;
	bool hovered;
	bool vertical;

	PX_Scale2 scale;
	float rot;

	PX_Transform2 rendered_transform;
} PX_DropdownNode;

typedef struct {
	PX_Transform2 transform;
	PX_Vector2 text_start_offset;
	float node_spacing;

	struct PX_Font* font;
	float font_size;

	PX_Color4 panel_color;
	PX_Color4 subpanel_color;
	PX_Color4 text_hover_color;
	PX_Color4 text_color;

	float noise;
	float cradius;

	PX_Texture* texture;
	PX_Scale2 texel_size;

	PX_DropdownNode* root;

	i64 hover_index;
	bool visible;
	bool screen_pos_fixed;
} PX_Dropdown;

typedef struct {
	PX_Color4 color;
	PX_Color4 glow_color;

	float blur; // NOTE: Unsupported as of now
	float noise;
	float cradius;
	float glow_strength;
	float glow_radius;

	PX_Texture* texture;
	PX_Scale2 texel_size;
} PX_Panel;

typedef struct {
	PX_Color4 color;
	PX_Color4 glow_color;

	float blur; // NOTE: Unsupported as of now
	float noise;
	float glow_strength;
	float glow_radius;

	PX_Texture* texture;
	PX_Scale2 texel_size;
} PX_Circle;

typedef enum {
    PX_RS_OBJECT_3D_TYPE_MESH,
	PX_RS_OBJECT_3D_TYPE_LOADED_MESH, // Same as PX_RS_OBJECT_3D_TYPE_MESH but with a flag specifying loaded via mesh loader
    PX_RS_OBJECT_3D_TYPE_LIGHT,
    PX_RS_OBJECT_3D_TYPE_CAMERA,
    PX_RS_OBJECT_3D_TYPE_EMPTY
} PX_3D_Object_Type;

typedef enum {
    PX_RS_OBJECT_2D_TYPE_PANEL,
	PX_RS_OBJECT_2D_TYPE_CIRCLE,
	PX_RS_OBJECT_2D_TYPE_LIGHT,
	PX_RS_OBJECT_2D_TYPE_CAMERA,
	PX_RS_OBJECT_2D_TYPE_EMPTY,
	PX_RS_OBJECT_2D_TYPE_SPRITE
} PX_2D_Object_Type;

/*
ExData field

1. Type - Mesh -> Batch_3D structure
*/
typedef struct PX_3D_Object {
    char* name;
    bool active;
    PX_3D_Object_Type type;

	PX_Property* properties;

    bool static_object;

    PX_Transform3 world_transform;
    PX_Transform3 local_transform;

    struct PX_3D_Object* children[10]; // 10 MAX Children for now
    bool has_children;

    void* ex_data; // for meshes, its batch_3d struct
    PX_3D_Object_Type ex_data_type;
} PX_3D_Object;

/*
ExData field

1. Type - Sprite -> Batch_UI structure
2. Type - Panel -> PX_Panel structure
3. Type - Circle -> PX_Circle structure
*/
typedef struct PX_2D_Object {
    char* name;
    bool active;
    PX_2D_Object_Type type;

	PX_Property* properties;

    bool static_object;

    PX_Transform2 world_transform;
    PX_Transform2 local_transform;

    struct PX_2D_Object* children[10]; // 10 MAX Children for now
    bool has_children;

	bool screen_pos_fixed;

    void* ex_data;
    PX_2D_Object_Type ex_data_type;
} PX_2D_Object;

typedef enum {
    PX_RS_OBJECT_3D_EDITOR_GRID,
    PX_RS_OBJECT_3D_EDITOR_GIZMO
} PX_3D_Editor_Object_Type;

typedef enum {
    PX_RS_OBJECT_2D_EDITOR_GRID,
    PX_RS_OBJECT_2D_EDITOR_GIZMO
} PX_2D_Editor_Object_Type;

/*
ExData field

1. Type - Grid -> PX_EditorGrid_3D structure
2. Type - Gizmo -> bool pointer to define hover
*/
typedef struct PX_3D_Editor_Object {
    char* name;
    bool active;
    PX_3D_Editor_Object_Type type;
    u16 id;

    bool static_object;

    PX_Transform3 world_transform;
    PX_Transform3 local_transform;

    struct PX_3D_Editor_Object* children[10];
    bool has_children;

    void* ex_data;
    PX_3D_Editor_Object_Type ex_data_type;
} PX_3D_Editor_Object;

/*
ExData field

1. Type - Grid -> PX_EditorGrid_2D structure
2. Type - Gizmo -> bool pointer to define hover
*/
typedef struct PX_2D_Editor_Object {
    char* name;
    bool active;
    PX_2D_Editor_Object_Type type;
    u16 id;

    bool static_object;

    PX_Transform2 world_transform;
    PX_Transform2 local_transform;

    struct PX_2D_Editor_Object* children[10];
    bool has_children;

    void* ex_data;
    PX_2D_Editor_Object_Type ex_data_type;
} PX_2D_Editor_Object;

typedef struct PX_BVHNode {
    PX_Vector3 min;
    PX_Vector3 max;

    struct PX_BVHNode* left;
    struct PX_BVHNode* right;

    u32 first;
    u32 count;
} PX_BVHNode;

typedef struct {
    PX_3D_Object objects[PX_RS_MAX_OBJECTS_PER_SCENE];
    PX_3D_Object* active_object;
    usize_t object_count;

    PX_BVHNode bvh_nodes[PX_RS_MAX_OBJECTS_PER_SCENE];
    usize_t bvh_node_count;

    PX_3D_Editor_Object editor_objects[PX_RS_MAX_OBJECTS_PER_SCENE];
    usize_t editor_object_count;
} PX_Scene_3D;

typedef struct {
    PX_2D_Object objects[PX_RS_MAX_OBJECTS_PER_SCENE];
    PX_2D_Object* active_object;
    usize_t object_count;

    PX_BVHNode bvh_nodes[PX_RS_MAX_OBJECTS_PER_SCENE];
    usize_t bvh_node_count;

    PX_2D_Editor_Object editor_objects[PX_RS_MAX_OBJECTS_PER_SCENE];
    usize_t editor_object_count;
} PX_Scene_2D;

typedef struct {
    bool visible;

    float half_size;
    float spacing;

    PX_Color4 color;
} PX_EditorGrid_3D;

typedef struct {
    bool visible;

    float half_size;
    float spacing;

    PX_Color4 color;
} PX_EditorGrid_2D;

typedef struct {
    float x;
    float y;
    float w;
    float h;

	void* window; // PX_Window*
} PX_AnchorRect;

// Window Structures related to Rendering
typedef struct {
	void* ictx;
} PX_WOpenGLContext;

typedef struct {
	const char** required_extensions;
	usize_t required_extension_count;

	PX_GPU_Handle surfaceKHR;
} PX_WVulkanContext;

typedef struct {
	PX_GPU_Backend backend;
	void* iwin;

	union {
		PX_WOpenGLContext opengl;
		PX_WVulkanContext vulkan;
	};
} PX_WContext;

// Core
__PFUNC_RENDERING_SYS t_err_codes px_rs_init(PX_WContext* ctx); // Initialize Base Rendering Engine
__PFUNC_RENDERING_SYS t_err_codes px_rs_init_3d(PX_AnchorRect viewport); // Initialize 3D Rendering Engine
__PFUNC_RENDERING_SYS t_err_codes px_rs_init_2d(PX_AnchorRect viewport); // Initialize UI Rendering Engine
__PFUNC_RENDERING_SYS void px_rs_shutdown_2d(void); // Shutdown UI Rendering Engine
__PFUNC_RENDERING_SYS void px_rs_shutdown_3d(void); // Shutdown 3D Rendering Engine
__PFUNC_RENDERING_SYS void px_rs_shutdown(void); // Shutdown All Rendering Engines
__PFUNC_RENDERING_SYS void px_rs_frame_start(void);// Start Frame
__PFUNC_RENDERING_SYS void px_rs_frame_end(void); // End Frame
__PFUNC_RENDERING_SYS void px_rs_2d_frame_update(void); // Update Frame for UI Rendering Engine
__PFUNC_RENDERING_SYS void px_rs_3d_frame_update(void); // Update Frame for 3D Rendering Engine
__PFUNC_RENDERING_SYS void px_rs_frame_update(void); // Update Frame for All Rendering Engines
__PFUNC_RENDERING_SYS void px_rs_2d_resize(PX_AnchorRect viewport); // Resize Viewport for UI Rendering Engine
__PFUNC_RENDERING_SYS void px_rs_3d_resize(PX_AnchorRect viewport); // Resize Viewport for 3D Rendering Engine
__PFUNC_RENDERING_SYS void px_rs_update_scene_cam_3d(PX_Vector2 mdelta, PX_EKeycodes key); // Updates the 3D Scene Camera
__PFUNC_RENDERING_SYS void px_rs_update_scene_cam_2d(PX_Vector2 mdelta, PX_EKeycodes key); // Update the 2D Scene Camera
__PFUNC_RENDERING_SYS void px_rs_config_scene_cam_3d(float mouse_sensitivity, float speed); // Configurate 3D Scene Camera
__PFUNC_RENDERING_SYS void px_rs_config_scene_cam_2d(float speed); // Configurate 2D Scene Camera
__PFUNC_RENDERING_SYS t_err_codes px_rs_draw_panel(PX_AnchorRect local_viewport, PX_Transform2 transform, PX_Panel panel, bool fixed_on_screen); // Draw a UI Panel
__PFUNC_RENDERING_SYS t_err_codes px_rs_draw_circle(PX_AnchorRect local_viewport, PX_Transform2 transform, PX_Circle circle, bool fixed_on_screen); // Draw a UI Circle (If the scale w/h differ, circle+rectangle shapes will be allowed to form)
__PFUNC_RENDERING_SYS int px_rs_text_width(struct PX_Font* font, const char* text, float pixel_height); // Get Final Width of UI Text on Screen without Drawing it
__PFUNC_RENDERING_SYS t_err_codes px_rs_render_text(const char* text, float pixel_height, PX_AnchorRect local_viewport, PX_Vector2 pos, PX_Color4 color, struct PX_Font* font); // Render UI Text on Screen
__PFUNC_RENDERING_SYS t_err_codes px_rs_draw_line(PX_AnchorRect local_viewport, PX_Vector2 start, PX_Vector2 end, float thickness, PX_Color4 color); // Draw a UI Line on Screen
__PFUNC_RENDERING_SYS t_err_codes px_rs_draw_dropdown(PX_AnchorRect local_viewport, PX_Dropdown* dd); // Draw a UI Dropdown on Screen
__PFUNC_RENDERING_SYS t_err_codes px_rs_draw_editor_objects_3d(PX_Scene_3D* scene); // Draw 3D Editor Objects in Viewport
__PFUNC_RENDERING_SYS t_err_codes px_rs_draw_scene_3d(PX_Scene_3D* scene); // Draw all 3D Objects in Viewport
__PFUNC_RENDERING_SYS t_err_codes px_rs_draw_editor_objects_2d(PX_AnchorRect local_viewport, PX_Scene_2D* scene); // Draw 2D Editor Objects on Screen
__PFUNC_RENDERING_SYS t_err_codes px_rs_draw_scene_2d(PX_AnchorRect local_viewport, PX_Scene_2D* scene); // Draw all 2D Objects on Screen
__PFUNC_RENDERING_SYS void px_rs_handle_mouse_move(PX_Vector2 mpos, bool _2d); // Handle Mouse Movement for Events and more
__PFUNC_RENDERING_SYS t_err_codes px_rs_change_backend(PX_GPU_Backend new_backend); // Change GPU API Backend

// Extra
__PFUNC_RENDERING_SYS t_err_codes px_rs_create_texture(PX_Texture* texture); // Create the desired texture
__PFUNC_RENDERING_SYS t_err_codes px_rs_upload_texture(PX_Texture* texture, PX_TextureFormat source_format, u32 mip_level, const void* data); // Upload data to a created texture
__PFUNC_RENDERING_SYS t_err_codes px_rs_set_sampler(PX_Texture* texture, PX_Sampler* sampler); // Sets the desired sampler state for a texture
__PFUNC_RENDERING_SYS void px_rs_destroy_texture(PX_Texture* texture); // Destroys a created texture
__PFUNC_RENDERING_SYS void px_rs_destroy_sampler(PX_Sampler* sampler); // Destroys a created sampler