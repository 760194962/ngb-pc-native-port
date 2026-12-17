// HLE-side graphics state shared by the d3d_*.cpp files. Render and texture-stage states stay in the
// Xbox arrays (render_state()/texture_state()) because game code writes them directly; everything else
// the Xbox D3D keeps internally lives here.
#pragma once

#include "d3d/xd3d.h"

#include <d3d9.h>

namespace xd3d {

struct VertexElement {
    uint8_t stream, reg, xtype; // Xbox D3DVSDT_* type
    uint16_t offset;            // byte offset in the stream
};

// Vertex shader object handed to the game as (pointer | 1). FVF handles have bit 0 clear.
struct VertexShader {
    uint32_t magic; // 'XVSH'
    uint32_t usage;
    VertexElement elements[32];
    uint32_t num_elements;
    uint32_t stream_stride[16];   // implied by the declaration (when not given by SetStreamSource)
    uint32_t *program;            // NV2A microcode (4 dwords per instruction), copied
    uint32_t program_insts;
    uint32_t program_type;        // 0x2078 normal, 0x6378 read/write, 0x7778 state
    IDirect3DVertexShader9 *host_vs; // translated program, or null (not translated yet)
    bool translate_failed;
    bool tex_w_scanned;            // tex_w is valid
    uint32_t tex_w;                // texture outputs whose w can be other than 1 (vs_tex_w_stages)
    bool divided_scanned;          // divided_tex is valid
    uint32_t divided_tex;          // texture outputs the program divides by w itself (vsh_divided_tex_outputs)
    IDirect3DVertexShader9 *host_vs_undivided; // translated with those outputs left undivided (host_vs_undivided_stages)
    uint32_t host_vs_undivided_stages;
};
constexpr uint32_t VSH_MAGIC = 0x48535658;

inline bool vs_is_fvf(uint32_t handle) { return (handle & 1) == 0; }
inline VertexShader *vs_from_handle(uint32_t handle)
{
    auto *v = (VertexShader *)(uintptr_t)(handle & ~1u);
    return (v && v->magic == VSH_MAGIC) ? v : nullptr;
}

struct Stream {
    VertexBuffer *vb;
    uint32_t stride;
};

struct HleState {
    uint32_t vertex_shader = 0;       // handle as the game set it
    Stream streams[16] = {};
    Resource *textures[4] = {};
    Palette *palettes[4] = {};
    // Vertex shader constants, slots 0-191 (Xbox c-96..c95). Kept in the library's own shadow array
    // (g_layout.vs_constants, set at install_d3d_hooks), which SetVertexShaderConstant* fill (the register passed is
    // already the slot).
    float (*vs_constants)[4] = nullptr;
    float ps_constants[16][4] = {};
    uint32_t pixel_shader = 0;        // handle as the game set it
    D3DMATRIX transforms[10] = {};    // Xbox D3DTS_*: VIEW 0, PROJECTION 1, TEXTURE0-3 2-5, WORLD 6-9
    Viewport viewport = {0, 0, 640, 480, 0.0f, 1.0f};
    Surface *render_target = nullptr;
    Surface *depth_stencil = nullptr;
    uint32_t draws = 0, draws_skipped = 0;
};
extern HleState g_st;

// ---- conversions (Xbox/NV2A enum values -> D3D9) ----
D3DCMPFUNC conv_cmp(uint32_t v);
D3DBLEND conv_blend(uint32_t v);
D3DBLENDOP conv_blendop(uint32_t v);
D3DSTENCILOP conv_stencilop(uint32_t v);
D3DTEXTUREOP conv_texop(uint32_t v);
D3DTEXTUREADDRESS conv_address(uint32_t v);
DWORD conv_colorwrite(uint32_t v);

// ---- textures (texture.cpp) ----
IDirect3DBaseTexture9 *host_texture(Resource *r, Palette *pal); // upload/cached host copy
void texture_mark_dirty(const Resource *r);
void texture_forget(const Resource *r);
void texture_drop_device_copies();                                 // before a Reset: the DEFAULT copies (made again)
void texture_drop_all();                                           // a new device: both copies (made again from Xbox memory)
IDirect3DBaseTexture9 *texture_system_copy(IDirect3DBaseTexture9 *tex); // a game texture's lockable copy, or null
void texture_pool_start(IDirect3DDevice9 *dev);                    // device creation: the pool filled to its targets
void texture_pool_refill(IDirect3DDevice9 *dev, int64_t deadline); // the pacing wait: pairs made again while quiet
void texture_pool_report();
uint32_t texture_level_offset(const PixelContainer *pc, uint32_t face, uint32_t level, uint32_t *pitch, uint32_t *w,
                              uint32_t *h);
void pixel_container_dims(const PixelContainer *pc, uint32_t *w, uint32_t *h, uint32_t *d, uint32_t *levels);
bool is_volume(const Resource *r); // a volume texture (swizzled, with a depth)

// ---- the device's hold on what is bound (resources.cpp) ----
void device_hold(Resource *r);           // bound to a slot: textures, palettes, streams
void device_let_go(Resource *r);         // replaced in its slot: destroyed when nothing holds it any more
void device_hold_target(Surface *s);     // render target or depth buffer: a surface's parent held with it
void device_let_go_target(Surface *s);

// ---- draws (draw.cpp) ----
void init_default_states(); // what the original CreateDevice puts in the state arrays
bool debug_frame_active();  // --debug-frame N: true while frame N is being built

// ---- device (device.cpp) ----
void viewport_transform(float *scale, float *offset); // NV2A screen = clip / w * scale + offset
void host_viewport_transform(float *scale, float *offset); // the same for the host viewport (undoing screen space)
void update_viewport_constants();                     // c-38 / c-37 = viewport scale / offset

} // namespace xd3d
