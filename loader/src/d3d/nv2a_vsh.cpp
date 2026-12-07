#include "d3d/nv2a_vsh.h"

#include <cstdio>
#include <cstring>
#include <vector>

namespace xd3d {
namespace {

uint32_t field(const uint32_t *w, int dword, int pos, int size) { return (w[dword] >> pos) & ((1u << size) - 1); }

const char *kMacNames[] = {"nop", "mov", "mul", "add", "mad", "dp3", "dph", "dp4", "dst", "min", "max", "slt", "sge", "arl"};
const char *kIluNames[] = {"nop", "mov", "rcp", "rcc", "rsq", "expp", "logp", "lit"};
const char kComp[] = "xyzw";

std::string mask_str(uint8_t m)
{
    if (m == 0xF) return "";
    std::string s = ".";
    for (int i = 0; i < 4; i++)
        if (m & (8 >> i)) s += kComp[i];
    return s;
}

std::string swz_str(const VshSrc &s)
{
    if (s.swz[0] == 0 && s.swz[1] == 1 && s.swz[2] == 2 && s.swz[3] == 3) return "";
    std::string r = ".";
    for (int i = 0; i < 4; i++) r += kComp[s.swz[i]];
    if (s.swz[1] == s.swz[0] && s.swz[2] == s.swz[0] && s.swz[3] == s.swz[0]) r.resize(2);
    return r;
}

const char *out_name(uint8_t a)
{
    switch (a) {
    case VSH_OPOS: return "oPos";
    case VSH_OD0: return "oD0";
    case VSH_OD1: return "oD1";
    case VSH_OFOG: return "oFog";
    case VSH_OPTS: return "oPts";
    case VSH_OB0: return "oB0";
    case VSH_OB1: return "oB1";
    case 9: return "oT0";
    case 10: return "oT1";
    case 11: return "oT2";
    case 12: return "oT3";
    default: return "o?";
    }
}

std::string src_str(const VshInst &in, const VshSrc &s)
{
    char b[48];
    switch (s.mux) {
    case MUX_R: snprintf(b, sizeof b, "r%u", s.reg); break;
    case MUX_V: snprintf(b, sizeof b, "v%u", in.v); break;
    case MUX_C:
        if (in.a0x) snprintf(b, sizeof b, "c[a0.x%+d]", (int)in.cnst - 96);
        else snprintf(b, sizeof b, "c%d", (int)in.cnst - 96);
        break;
    default: snprintf(b, sizeof b, "?"); break;
    }
    return std::string(s.neg ? "-" : "") + b + swz_str(s);
}

} // namespace

void vsh_decode(const uint32_t *w, VshInst &o)
{
    o.ilu = (uint8_t)field(w, 1, 25, 3);
    o.mac = (uint8_t)field(w, 1, 21, 4);
    o.cnst = (uint8_t)field(w, 1, 13, 8);
    o.v = (uint8_t)field(w, 1, 9, 4);
    o.a.neg = (uint8_t)field(w, 1, 8, 1);
    o.a.swz[0] = (uint8_t)field(w, 1, 6, 2);
    o.a.swz[1] = (uint8_t)field(w, 1, 4, 2);
    o.a.swz[2] = (uint8_t)field(w, 1, 2, 2);
    o.a.swz[3] = (uint8_t)field(w, 1, 0, 2);
    o.a.reg = (uint8_t)field(w, 2, 28, 4);
    o.a.mux = (uint8_t)field(w, 2, 26, 2);
    o.b.neg = (uint8_t)field(w, 2, 25, 1);
    o.b.swz[0] = (uint8_t)field(w, 2, 23, 2);
    o.b.swz[1] = (uint8_t)field(w, 2, 21, 2);
    o.b.swz[2] = (uint8_t)field(w, 2, 19, 2);
    o.b.swz[3] = (uint8_t)field(w, 2, 17, 2);
    o.b.reg = (uint8_t)field(w, 2, 13, 4);
    o.b.mux = (uint8_t)field(w, 2, 11, 2);
    o.c.neg = (uint8_t)field(w, 2, 10, 1);
    o.c.swz[0] = (uint8_t)field(w, 2, 8, 2);
    o.c.swz[1] = (uint8_t)field(w, 2, 6, 2);
    o.c.swz[2] = (uint8_t)field(w, 2, 4, 2);
    o.c.swz[3] = (uint8_t)field(w, 2, 2, 2);
    o.c.reg = (uint8_t)((field(w, 2, 0, 2) << 2) | field(w, 3, 30, 2));
    o.c.mux = (uint8_t)field(w, 3, 28, 2);
    o.out_mac_mask = (uint8_t)field(w, 3, 24, 4);
    o.out_r = (uint8_t)field(w, 3, 20, 4);
    o.out_ilu_mask = (uint8_t)field(w, 3, 16, 4);
    o.out_o_mask = (uint8_t)field(w, 3, 12, 4);
    o.out_orb = (uint8_t)field(w, 3, 11, 1);
    o.out_address = (uint8_t)field(w, 3, 3, 8);
    o.out_mux = (uint8_t)field(w, 3, 2, 1);
    o.a0x = (uint8_t)field(w, 3, 1, 1);
    o.final = (uint8_t)field(w, 3, 0, 1);
}

std::string vsh_disasm(const uint32_t *program, uint32_t count)
{
    std::string out;
    for (uint32_t i = 0; i < count; i++) {
        VshInst in;
        vsh_decode(program + i * 4, in);
        char line[256];
        std::string parts;
        if (in.mac != MAC_NOP) {
            std::string dsts;
            if (in.out_mac_mask) dsts += "r" + std::to_string(in.out_r) + mask_str(in.out_mac_mask);
            if (in.out_o_mask && !in.out_mux) {
                if (!dsts.empty()) dsts += "+";
                dsts += in.out_orb ? std::string(out_name(in.out_address)) + mask_str(in.out_o_mask)
                                   : "c" + std::to_string((int)in.out_address - 96) + mask_str(in.out_o_mask);
            }
            if (in.mac == MAC_ARL) dsts = "a0.x";
            std::string srcs;
            switch (in.mac) {
            case MAC_MOV: case MAC_ARL: srcs = src_str(in, in.a); break;
            case MAC_ADD: srcs = src_str(in, in.a) + ", " + src_str(in, in.c); break;
            case MAC_MAD: srcs = src_str(in, in.a) + ", " + src_str(in, in.b) + ", " + src_str(in, in.c); break;
            default: srcs = src_str(in, in.a) + ", " + src_str(in, in.b); break;
            }
            parts += std::string(in.mac < 14 ? kMacNames[in.mac] : "mac?") + " " + dsts + ", " + srcs;
        }
        if (in.ilu != ILU_NOP) {
            std::string dsts;
            if (in.out_ilu_mask) dsts += "r" + std::to_string(in.mac != MAC_NOP ? 1 : in.out_r) + mask_str(in.out_ilu_mask);
            if (in.out_o_mask && in.out_mux) {
                if (!dsts.empty()) dsts += "+";
                dsts += in.out_orb ? std::string(out_name(in.out_address)) + mask_str(in.out_o_mask)
                                   : "c" + std::to_string((int)in.out_address - 96) + mask_str(in.out_o_mask);
            }
            if (!parts.empty()) parts += "  +  ";
            parts += std::string(kIluNames[in.ilu]) + " " + dsts + ", " + src_str(in, in.c);
        }
        if (parts.empty()) parts = "nop";
        snprintf(line, sizeof line, "  %3u: %s%s\n", i, parts.c_str(), in.final ? "   (final)" : "");
        out += line;
    }
    return out;
}

// ---- HLSL generation ----

namespace {

std::string hlsl_src(const VshInst &in, const VshSrc &s)
{
    char b[48];
    switch (s.mux) {
    case MUX_R:
        if (s.reg == 12) snprintf(b, sizeof b, "oPos"); // r12 is the position output
        else snprintf(b, sizeof b, "r%u", s.reg);
        break;
    case MUX_V: snprintf(b, sizeof b, "v%u", in.v); break;
    case MUX_C:
        if (in.a0x) snprintf(b, sizeof b, "c[a0+%u]", in.cnst);
        else snprintf(b, sizeof b, "c[%u]", in.cnst);
        break;
    default: snprintf(b, sizeof b, "float4(0,0,0,0)"); break;
    }
    std::string r = b;
    if (!(s.swz[0] == 0 && s.swz[1] == 1 && s.swz[2] == 2 && s.swz[3] == 3)) {
        r += '.';
        for (int i = 0; i < 4; i++) r += kComp[s.swz[i]];
    }
    return s.neg ? "(-" + r + ")" : r;
}

std::string hlsl_mask(uint8_t m)
{
    std::string s;
    for (int i = 0; i < 4; i++)
        if (m & (8 >> i)) s += kComp[i];
    return s;
}

const char *hlsl_out(uint8_t a)
{
    switch (a) {
    case VSH_OPOS: return "oPos";
    case VSH_OD0: return "oD0";
    case VSH_OD1: return "oD1";
    case VSH_OFOG: return "oFog";
    case VSH_OPTS: return "oPts";
    case VSH_OB0: return "oB0";
    case VSH_OB1: return "oB1";
    case 9: return "oT0";
    case 10: return "oT1";
    case 11: return "oT2";
    case 12: return "oT3";
    default: return nullptr;
    }
}

} // namespace

uint32_t vsh_w_tex_outputs(const uint32_t *program, uint32_t count, uint32_t inputs_with_w)
{
    uint32_t mask = 0;
    for (uint32_t i = 0; i < count; i++) {
        VshInst in;
        vsh_decode(program + i * 4, in);
        if ((in.out_o_mask & 1) && in.out_orb && in.out_address >= VSH_OT0 && in.out_address <= VSH_OT0 + 3) {
            const uint32_t bit = 1u << (in.out_address - VSH_OT0);
            const VshSrc &from = in.out_mux == 0 ? in.a : in.c;
            const bool copy = in.out_mux == 0 ? in.mac == MAC_MOV : in.ilu == ILU_MOV;
            const bool one = copy && from.mux == MUX_V && !from.neg && from.swz[3] == 3 && !(inputs_with_w >> in.v & 1);
            if (one) mask &= ~bit; // the last write counts
            else mask |= bit;
        }
        if (in.final) break;
    }
    return mask;
}

uint32_t vsh_divided_tex_outputs(const uint32_t *program, uint32_t count, int8_t *inst_stage)
{
    int rcp_of[16]; // register whose .w holds 1 / (register rcp_of).w, or -1
    for (int &r : rcp_of) r = -1;
    uint32_t mask = 0;
    for (uint32_t i = 0; i < count; i++) {
        VshInst in;
        vsh_decode(program + i * 4, in);
        if (inst_stage) inst_stage[i] = -1;
        auto ident = [](const VshSrc &s) { return !s.neg && s.swz[0] == 0 && s.swz[1] == 1 && s.swz[2] == 2 && s.swz[3] == 3; };
        bool wwww = !in.b.neg && in.b.swz[0] == 3 && in.b.swz[1] == 3 && in.b.swz[2] == 3 && in.b.swz[3] == 3;
        if (in.mac == MAC_MUL && in.out_o_mask && in.out_orb && in.out_mux == 0 && in.out_address >= VSH_OT0 &&
            in.out_address <= VSH_OT0 + 3 && (in.out_o_mask & 0xC) == 0xC && !(in.out_o_mask & 1) && in.a.mux == MUX_R &&
            ident(in.a) && in.b.mux == MUX_R && wwww && in.b.reg < 16 && rcp_of[in.b.reg] == in.a.reg) {
            mask |= 1u << (in.out_address - VSH_OT0);
            if (inst_stage) inst_stage[i] = (int8_t)(in.out_address - VSH_OT0);
        }
        // writes of this instruction: forget divisors they overwrite or whose source they change
        auto written = [&](int r) {
            if (r < 0 || r >= 16) return;
            rcp_of[r] = -1;
            for (int &x : rcp_of)
                if (x == r) x = -1;
        };
        if (in.mac != MAC_NOP && in.mac != MAC_ARL && in.out_mac_mask) written(in.out_r);
        int ilu_r = in.mac != MAC_NOP ? 1 : in.out_r;
        if (in.ilu != ILU_NOP && in.out_ilu_mask) {
            written(ilu_r);
            if (in.ilu == ILU_RCP && (in.out_ilu_mask & 1) && in.c.mux == MUX_R && !in.c.neg && in.c.swz[0] == 3 && in.c.reg < 16 &&
                in.c.reg != ilu_r)
                rcp_of[ilu_r] = in.c.reg;
        }
        if (in.final) break;
    }
    return mask;
}

std::string vsh_to_hlsl(const uint32_t *program, uint32_t count, uint32_t input_mask, uint32_t proj_stages)
{
    // Outputs the program divides by w itself and the pixel side divides instead (proj_stages): leave them undivided
    std::vector<int8_t> divide_at(count, -1);
    if (proj_stages) proj_stages &= vsh_divided_tex_outputs(program, count, divide_at.data());
    std::string s;
    s += "float4 c[192] : register(c0);\n"
         "float4 vpScale : register(c192);\n"
         "float4 vpOffset : register(c193);\n"
         "float4 texScale[4] : register(c194);\n" // 1/size for linear textures (NV2A uses texel coordinates)
         "float4 fogParams : register(c198);\n"   // the NV2A fog parameters 0, 1 (draw.cpp upload_vs_constants)
         "float4 fogMode : register(c199);\n"     // 1 in x / y / z: linear / exp / exp2
         "float4 vmScale : register(c200);\n"     // clip x/y factor: the first-person gun at the game's FOV (fov.cpp)
         "struct VSIn {\n";
    bool any_input = false;
    for (int i = 0; i < 16; i++)
        if (input_mask & (1u << i)) {
            s += "  float4 v" + std::to_string(i) + " : TEXCOORD" + std::to_string(i) + ";\n";
            any_input = true;
        }
    if (!any_input) s += "  float4 unused : TEXCOORD0;\n";
    s += "};\n"
         "struct VSOut {\n"
         "  float4 pos : POSITION; float4 d0 : COLOR0; float4 d1 : COLOR1;\n"
         "  float4 t0 : TEXCOORD0; float4 t1 : TEXCOORD1; float4 t2 : TEXCOORD2; float4 t3 : TEXCOORD3;\n"
         "  float4 t4 : TEXCOORD4; // interpolated NV2A fog factor (x), for a pixel shader that reads FOG\n"
         "  float4 t5 : TEXCOORD5; // clip z, w: the pixel's depth for a polygon offset done in the pixel shader (nv2a_psh.cpp)\n"
         "  float fog : FOG; float pts : PSIZE;\n"
         "};\n"
         "VSOut main(VSIn I) {\n";
    for (int i = 0; i < 16; i++) {
        if (input_mask & (1u << i)) s += "  float4 v" + std::to_string(i) + " = I.v" + std::to_string(i) + ";\n";
        else s += "  float4 v" + std::to_string(i) + " = float4(0,0,0,1);\n";
    }
    s += "  float4 r0=0,r1=0,r2=0,r3=0,r4=0,r5=0,r6=0,r7=0,r8=0,r9=0,r10=0,r11=0;\n"
         "  float4 oPos=float4(0,0,0,1), oD0=float4(1,1,1,1), oD1=0, oFog=0, oPts=1, oB0=0, oB1=0;\n"
         "  float4 oT0=0, oT1=0, oT2=0, oT3=0;\n"
         "  int a0 = 0;\n";
    bool const_write_noted = false, writes_fog = false;
    for (uint32_t i = 0; i < count; i++) {
        VshInst in;
        vsh_decode(program + i * 4, in);
        if (in.mac == MAC_NOP && in.ilu == ILU_NOP) {
            if (in.final) break;
            continue;
        }
        s += "  { // " + std::to_string(i) + "\n";
        s += "    float4 A = " + hlsl_src(in, in.a) + ";\n";
        s += "    float4 B = " + hlsl_src(in, in.b) + ";\n";
        s += "    float4 C = " + hlsl_src(in, in.c) + ";\n";
        if (in.mac != MAC_NOP) {
            std::string m;
            switch (in.mac) {
            case MAC_MOV: m = "A"; break;
            case MAC_MUL: m = "A * B"; break;
            case MAC_ADD: m = "A + C"; break;
            case MAC_MAD: m = "A * B + C"; break;
            case MAC_DP3: m = "dot(A.xyz, B.xyz).xxxx"; break;
            case MAC_DPH: m = "(dot(A.xyz, B.xyz) + B.w).xxxx"; break;
            case MAC_DP4: m = "dot(A, B).xxxx"; break;
            case MAC_DST: m = "float4(1.0, A.y * B.y, A.z, B.w)"; break;
            case MAC_MIN: m = "min(A, B)"; break;
            case MAC_MAX: m = "max(A, B)"; break;
            case MAC_SLT: m = "(float4)(A < B)"; break;
            case MAC_SGE: m = "(float4)(A >= B)"; break;
            case MAC_ARL: m = "A"; break;
            default: m = "float4(0,0,0,0)"; break;
            }
            s += "    float4 M = " + m + ";\n";
        }
        if (in.ilu != ILU_NOP) {
            std::string l;
            switch (in.ilu) {
            case ILU_MOV: l = "C"; break;
            case ILU_RCP: l = "(1.0 / C.x).xxxx"; break;
            case ILU_RCC:
                l = "((C.x < 0.0 ? -1.0 : 1.0) * clamp(1.0 / abs(C.x), 5.42101e-20, 1.884467e19)).xxxx";
                break;
            case ILU_RSQ: l = "rsqrt(abs(C.x)).xxxx"; break;
            case ILU_EXP: l = "float4(exp2(floor(C.x)), C.x - floor(C.x), exp2(C.x), 1.0)"; break;
            case ILU_LOG:
                l = "float4(floor(log2(abs(C.x))), abs(C.x) / exp2(floor(log2(abs(C.x)))), log2(abs(C.x)), 1.0)";
                break;
            case ILU_LIT:
                l = "float4(1.0, max(C.x, 0.0), (C.x > 0.0 && C.y > 0.0) ? pow(C.y, clamp(C.w, -127.9961, 127.9961)) : 0.0, 1.0)";
                break;
            default: l = "float4(0,0,0,0)"; break;
            }
            s += "    float4 L = " + l + ";\n";
        }
        // writes (after all reads: the two units run in parallel)
        if (in.mac == MAC_ARL) {
            s += "    a0 = (int)floor(M.x + 0.001);\n";
        } else if (in.mac != MAC_NOP && in.out_mac_mask) {
            std::string dst = in.out_r == 12 ? "oPos" : "r" + std::to_string(in.out_r);
            std::string mk = hlsl_mask(in.out_mac_mask);
            s += "    " + dst + "." + mk + " = M." + mk + ";\n";
        }
        if (in.ilu != ILU_NOP && in.out_ilu_mask) {
            uint8_t r = in.mac != MAC_NOP ? 1 : in.out_r; // a paired ILU writes r1
            std::string dst = r == 12 ? "oPos" : "r" + std::to_string(r);
            std::string mk = hlsl_mask(in.out_ilu_mask);
            s += "    " + dst + "." + mk + " = L." + mk + ";\n";
        }
        if (in.out_o_mask && divide_at[i] >= 0 && (proj_stages >> divide_at[i] & 1)) {
            // `mul oTn, S, 1/S.w`: hand on S itself, w included, for the pixel side to divide per pixel
            s += "    oT" + std::to_string(divide_at[i]) + " = A;\n";
        } else if (in.out_o_mask) {
            bool from_ilu = in.out_mux != 0;
            if ((from_ilu && in.ilu != ILU_NOP) || (!from_ilu && in.mac != MAC_NOP && in.mac != MAC_ARL)) {
                uint8_t om = in.out_o_mask;
                if (in.out_orb && in.out_address >= VSH_OT0 && in.out_address <= VSH_OT0 + 3 &&
                    (proj_stages >> (in.out_address - VSH_OT0) & 1))
                    om &= ~1; // the w of an undivided output stays the divisor
                std::string mk = hlsl_mask(om);
                if (mk.empty()) {
                } else if (in.out_orb) {
                    if (const char *o = hlsl_out(in.out_address)) {
                        s += std::string("    ") + o + "." + mk + " = " + (from_ilu ? "L." : "M.") + mk + ";\n";
                        if (!strcmp(o, "oFog")) writes_fog = true;
                    }
                } else if (!const_write_noted) {
                    s += "    // constant write not supported\n";
                    const_write_noted = true;
                }
            }
        }
        s += "  }\n";
        if (in.final) break;
    }
    // The NV2A rasterizes from these screen positions with 4 fractional bits, so vertices of separately
    // transformed pieces that meet (destructible walls are built from chunks, each with its own matrix) land
    // on the same point. The host's finer precision at a higher render size left hairline cracks that
    // flickered along such seams: snap to a sub-pixel grid of the Xbox screen space. 1/16 (the NV2A's own)
    // still left some at 3-4x the render size; 1/8 closes gaps twice as wide (0.4 host pixels a step at 3.45x).
    // BLACK only since 2.0.3 (main.cpp; cfg:vsnap:0/1 at run time): only this path moved its vertices, the fixed-function
    // one (the host's) did not, so a surface drawn first by one and again by the other no longer met itself in depth
    // on sloped ground: Ryu's shadow pass flickered (chapter 1, outside the gate), which the pull below had to cover
    // and at 4 steps it laid a second shadow behind Murai (the user, 2026-11-01: snap off "much better").
    s += "  if (vmScale.z > 0.5) oPos.xy = floor(oPos.xy * 8.0 + 0.5) * 0.125;\n"; // c200.z: cfg:vsnap
    // The NV2A expects screen-space positions; undo the viewport transform to get D3D clip space.
    // The NV2A does not divide by w (x/y/z are already screen coordinates; w only feeds perspective-
    // correct interpolation), so 2D shaders often leave w = 0: treat 0 / non-finite w as 1.
    s += "  VSOut o;\n"
         "  float w = (oPos.w == 0.0 || !(abs(oPos.w) < 3.0e38)) ? 1.0 : oPos.w;\n"
         "  o.pos.w = w;\n"
         "  o.pos.xyz = (oPos.xyz - vpOffset.xyz) / vpScale.xyz * w;\n"
         "  o.pos.xy *= vmScale.xy;\n"
         "  o.t5 = float4(o.pos.z, o.pos.w, 0, 1);\n"
         "  o.d0 = oD0; o.d1 = oD1;\n"
         "  o.t0 = oT0 * float4(texScale[0].xy, 1, 1); o.t1 = oT1 * float4(texScale[1].xy, 1, 1);\n"
         "  o.t2 = oT2 * float4(texScale[2].xy, 1, 1); o.t3 = oT3 * float4(texScale[3].xy, 1, 1);\n"
         "  o.pts = oPts.x;\n";
    // The NV2A fog unit turns oFog.x into the factor with the library's parameters (xemu vsh.c, the hardware's
    // -1 / -1.5 bias): linear p0 + d p1 - 1, exp p0 + 2^(16 d p1) - 1.5, exp2 p0 + 2^(-32 d^2 p1^2) - 1.5. It is
    // interpolated unclamped and clamped to 0..1 per pixel (the final combiner's FOG; t4 for the game's pixel shaders);
    // an infinite distance or a NaN gives 1 (linear, exp) or 0 (exp2). D3D9's own fog (draws without a game pixel
    // shader) takes o.fog, clamped per vertex.
    if (writes_fog)
        s += "  float fdist = oFog.x;\n"
             "  float ff = fogMode.x > 0 ? fogParams.x + fdist * fogParams.y - 1.0\n"
             "           : fogMode.y > 0 ? fogParams.x + exp2(fdist * fogParams.y * 16.0) - 1.5\n"
             "           : fogParams.x + exp2(-fdist * fdist * fogParams.y * fogParams.y * 32.0) - 1.5;\n"
             "  float fbad = fogMode.z > 0 ? 0.0 : 1.0;\n"
             "  ff = isinf(fdist) || isnan(ff) ? fbad : clamp(ff, -3.402823e38, 3.402823e38);\n"
             "  o.fog = saturate(ff);\n"
             "  o.t4 = float4(ff, 0, 0, 1);\n";
    else
        s += "  o.fog = 1.0;\n"
             "  o.t4 = float4(1, 0, 0, 1);\n";
    s += "  return o;\n"
         "}\n";
    return s;
}

} // namespace xd3d
