// pixel_perfect.h - pixel-exact drawing helpers for 1:1 UI remakes in Dear ImGui.
//
// Verified (MSVC /W4 /permissive-, C++17 and C++20) against:
//   - Dear ImGui 1.93.1 WIP (19301): 1.93 stroke-position rules, ImDrawFlags_Round*, AA-fill flag merge.
//   - Dear ImGui 1.93.0 WIP (19297): pre-stroke-flags, 1.92.8 AddRect/PathStroke argument order.
// Requires 1.92.0+ (ImFontBaked / dynamic fonts). The pre-1.92.8 PathStroke argument order is compiled through ImGui's
// own redirect overloads in the self-test (PP_IMGUI_THICKNESS_BEFORE_FLAGS=0), so every version path is exercised.
//
// Everything here takes SCREEN pixels. Convert design units with pp::Scale first, then draw.
// Colors are raw ImU32 (no style.Alpha). Wrap with ImGui::GetColorU32(ImVec4) when fades/BeginDisabled must apply.
#pragma once

#include "imgui.h"
#include "imgui_internal.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>

#if IMGUI_VERSION_NUM < 19198
#error "pixel_perfect.h needs Dear ImGui 1.92.0+ (ImFontBaked). Port Metrics()/Advance() to ImFont::FontSize/Ascent for older versions."
#endif
// 1: never use ImGui's baked round-corner textures; every rounded fill goes through pp's exact-arc mesh with
// area-coverage AA. Matches browser/Figma corners closer (baked textures deviate up to ~80/255 on single AA pixels).
#ifndef PP_PREFER_EXACT_ARCS
#define PP_PREFER_EXACT_ARCS 0
#endif

#ifndef PP_IMGUI_THICKNESS_BEFORE_FLAGS
#if IMGUI_VERSION_NUM >= 19280
#define PP_IMGUI_THICKNESS_BEFORE_FLAGS 1   // 1.92.8: AddRect(..., rounding, thickness, flags), PathStroke(col, thickness, flags)
#else
#define PP_IMGUI_THICKNESS_BEFORE_FLAGS 0
#endif
#endif
#ifndef PP_IMGUI_STROKE_POS
#if IMGUI_VERSION_NUM >= 19300
#define PP_IMGUI_STROKE_POS 1   // 1.93.0: ImDrawFlags_Stroke*, AddRect defaults to Inside, AddLine lost its +0.5 offset
#else
#define PP_IMGUI_STROKE_POS 0
#endif
#endif

namespace pp {

// ---------------------------------------------------------------------------------------------------------------------
// Colors
// ---------------------------------------------------------------------------------------------------------------------

// 0xRRGGBB (as written in Figma/CSS) -> ImU32 (0xAABBGGRR). Never write raw 0xRRGGBBAA literals as ImU32.
constexpr ImU32 Hex(std::uint32_t rgb, float alpha = 1.0f)
{
    const float a = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
    return IM_COL32((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, static_cast<int>(a * 255.0f + 0.5f));
}

// 0xRRGGBBAA (CSS #rrggbbaa) -> ImU32.
constexpr ImU32 HexA(std::uint32_t rgba)
{
    return IM_COL32((rgba >> 24) & 0xFF, (rgba >> 16) & 0xFF, (rgba >> 8) & 0xFF, rgba & 0xFF);
}

inline ImU32 WithAlpha(ImU32 col, float alpha_mul)
{
    const float a = static_cast<float>((col >> IM_COL32_A_SHIFT) & 0xFF) * std::clamp(alpha_mul, 0.0f, 1.0f);
    return (col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(a + 0.5f) << IM_COL32_A_SHIFT);
}

// Straight-alpha color composited over an opaque background: what a screenshot shows for a translucent fill.
// Use it to turn "rgba(255,255,255,0.06) on #141414" into the opaque value you will read with pp_measure.py.
inline ImU32 Over(ImU32 top, ImU32 opaque_bg)
{
    const float a = static_cast<float>((top >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f;
    auto ch = [&](int shift) {
        const float t = static_cast<float>((top >> shift) & 0xFF);
        const float b = static_cast<float>((opaque_bg >> shift) & 0xFF);
        return static_cast<ImU32>(b + (t - b) * a + 0.5f);
    };
    return (ch(IM_COL32_R_SHIFT) << IM_COL32_R_SHIFT) | (ch(IM_COL32_G_SHIFT) << IM_COL32_G_SHIFT) | (ch(IM_COL32_B_SHIFT) << IM_COL32_B_SHIFT) | IM_COL32_A_MASK;
}

// ---------------------------------------------------------------------------------------------------------------------
// Design space -> device pixels. Browsers/Figma snap EDGES, not sizes: x0 = round(x), x1 = round(x + w).
// Snapping position and size separately makes neighbours overlap or leave 1 px gaps at fractional scales.
// ---------------------------------------------------------------------------------------------------------------------

struct Scale
{
    float s = 1.0f;          // device px per design px (DPI scale * zoom)
    ImVec2 origin{0, 0};     // screen position of design (0,0), e.g. ImGui::GetWindowPos()

    float Px(float v) const { return v * s; }
    float Snap(float v) const { return std::floor(v * s + 0.5f); }   // a length/offset that must land on whole pixels
    float X(float x) const { return std::floor(origin.x + x * s + 0.5f); }
    float Y(float y) const { return std::floor(origin.y + y * s + 0.5f); }
    ImVec2 P(float x, float y) const { return ImVec2(X(x), Y(y)); }

    // Design rect (x, y, w, h) -> device rect with independently snapped edges.
    ImRect R(float x, float y, float w, float h) const { return ImRect(X(x), Y(y), X(x + w), Y(y + h)); }

    // CSS Values 4 "snap as a border width": 0 < w < 1 device px -> 1, otherwise floor to whole device pixels.
    float Border(float w) const
    {
        const float d = w * s;
        if (d <= 0.0f) return 0.0f;
        return d < 1.0f ? 1.0f : std::floor(d + 1e-4f);
    }
    // Corner radii stay fractional in browsers, but 1.93 only uses baked (fast, identical) corners for integer radii.
    float Radius(float r) const { return std::floor(r * s + 0.5f); }
    // Font sizes are NOT snapped (fractional sizes are fine with dynamic fonts).
    float Font(float size) const { return size * s; }
};

// ---------------------------------------------------------------------------------------------------------------------
// Corner selection independent of the ImGui version (ImDrawFlags_RoundCorners* was renamed to ImDrawFlags_Round* in 1.93).
// ---------------------------------------------------------------------------------------------------------------------

enum Corners : int
{
    Corner_None = 0,
    Corner_TL = 1 << 0,
    Corner_TR = 1 << 1,
    Corner_BR = 1 << 2,
    Corner_BL = 1 << 3,
    Corner_Top = Corner_TL | Corner_TR,
    Corner_Bottom = Corner_BL | Corner_BR,
    Corner_Left = Corner_TL | Corner_BL,
    Corner_Right = Corner_TR | Corner_BR,
    Corner_All = 15,
};

inline ImDrawFlags ToDrawFlags(int corners)
{
#if PP_IMGUI_STROKE_POS
    ImDrawFlags f = 0;
    if (corners & Corner_TL) f |= ImDrawFlags_RoundTopLeft;
    if (corners & Corner_TR) f |= ImDrawFlags_RoundTopRight;
    if (corners & Corner_BR) f |= ImDrawFlags_RoundBottomRight;
    if (corners & Corner_BL) f |= ImDrawFlags_RoundBottomLeft;
    return f == 0 ? ImDrawFlags_RoundNone : f;
#else
    ImDrawFlags f = 0;
    if (corners & Corner_TL) f |= ImDrawFlags_RoundCornersTopLeft;
    if (corners & Corner_TR) f |= ImDrawFlags_RoundCornersTopRight;
    if (corners & Corner_BR) f |= ImDrawFlags_RoundCornersBottomRight;
    if (corners & Corner_BL) f |= ImDrawFlags_RoundCornersBottomLeft;
    return f == 0 ? ImDrawFlags_RoundCornersNone : f;
#endif
}

struct Radii
{
    float tl = 0, tr = 0, br = 0, bl = 0;
    static Radii Uniform(float r, int corners = Corner_All)
    {
        return Radii{(corners & Corner_TL) ? r : 0.0f, (corners & Corner_TR) ? r : 0.0f, (corners & Corner_BR) ? r : 0.0f, (corners & Corner_BL) ? r : 0.0f};
    }
    float Max() const { return std::max(std::max(tl, tr), std::max(br, bl)); }
};

// CSS "corner overlap" rule: if adjacent radii exceed a side, scale ALL radii by the smallest ratio.
// ImGui's own clamp is min(r, side * 0.5 - 1) per corner: a "pill" (r >= h/2) comes out 1 px flatter than in a browser.
inline Radii CssClampRadii(const ImRect& r, Radii rd)
{
    rd.tl = std::max(0.0f, rd.tl); rd.tr = std::max(0.0f, rd.tr); rd.br = std::max(0.0f, rd.br); rd.bl = std::max(0.0f, rd.bl);
    const float w = r.GetWidth(), h = r.GetHeight();
    float f = 1.0f;
    auto lim = [&f](float side, float a, float b) { if (a + b > side && a + b > 0.0f) f = std::min(f, side / (a + b)); };
    lim(w, rd.tl, rd.tr); lim(w, rd.bl, rd.br); lim(h, rd.tl, rd.bl); lim(h, rd.tr, rd.br);
    if (f < 1.0f) { rd.tl *= f; rd.tr *= f; rd.br *= f; rd.bl *= f; }
    return rd;
}

// CSS box-shadow spread changes the corner radius: r' = r + s * k, k = (r < s) ? 1 + (r/s - 1)^3 : 1 (only when growing).
inline float SpreadRadius(float r, float spread)
{
    if (r <= 0.0f) return 0.0f;
    if (spread <= 0.0f) return std::max(0.0f, r + spread);
    if (r >= spread) return r + spread;
    const float q = r / spread - 1.0f;
    return r + spread * (1.0f + q * q * q);
}

namespace detail {

struct Scratch
{
    ImVector<ImVec2> base, outline, inner, outer, clip_a, clip_b;
    ImVector<float> stop_pos;
    ImVector<ImU32> stop_col;
};
inline Scratch& S()
{
    static thread_local Scratch s;
    return s;
}

inline ImVec2 Add(ImVec2 a, ImVec2 b) { return ImVec2(a.x + b.x, a.y + b.y); }
inline ImVec2 Sub(ImVec2 a, ImVec2 b) { return ImVec2(a.x - b.x, a.y - b.y); }
inline ImVec2 Mul(ImVec2 a, float k) { return ImVec2(a.x * k, a.y * k); }
inline float Dot(ImVec2 a, ImVec2 b) { return a.x * b.x + a.y * b.y; }

inline bool IsInt(float v) { return v == std::floor(v); }

inline bool ImGuiWouldClamp(const ImRect& r, const Radii& rd)
{
    const float lim = std::min(r.GetWidth(), r.GetHeight()) * 0.5f - 1.0f;
    return rd.Max() > lim;
}
// True when 1.93+ would draw this rounded rect with its baked AA corner textures (exact arcs, like a browser).
// Anything else ImGui tessellates with style.CircleTessellationMaxError (0.30 px inward bias), so we emit our own outline.
inline bool BakedCorners(const ImRect& r, float u, float t /* 0 = fill */)
{
#if PP_PREFER_EXACT_ARCS
    (void)r; (void)u; (void)t;
    return false;
#elif PP_IMGUI_STROKE_POS && defined(IM_DRAWLIST_TEX_CORNERS_ROUNDING_MAX) && defined(IM_DRAWLIST_TEX_CORNERS_THICKNESS_MAX)
    if (!IsInt(r.Min.x) || !IsInt(r.Min.y) || !IsInt(r.Max.x) || !IsInt(r.Max.y) || !IsInt(u)) return false;
    if (u < 1.0f || u > static_cast<float>(IM_DRAWLIST_TEX_CORNERS_ROUNDING_MAX)) return false;
    if (t > 0.0f) return IsInt(t) && t < static_cast<float>(IM_DRAWLIST_TEX_CORNERS_THICKNESS_MAX);
    return (u + 1.0f) * 2.0f < std::min(r.GetWidth(), r.GetHeight());
#else
    (void)r; (void)u; (void)t;
    return false;
#endif
}

inline bool IsUniform(const Radii& rd, float& r, int& corners)
{
    r = rd.Max();
    corners = 0;
    const float v[4] = {rd.tl, rd.tr, rd.br, rd.bl};
    const int bits[4] = {Corner_TL, Corner_TR, Corner_BR, Corner_BL};
    for (int i = 0; i < 4; ++i)
    {
        if (v[i] == r && r > 0.0f) corners |= bits[i];
        else if (v[i] != 0.0f) return false;
    }
    return true;
}

// Fixed-count outline, clockwise on screen (TL, TR, BR, BL): K+1 points per corner, then sub_x-1 / sub_y-1 extra
// points on each straight edge. Counts do not depend on the radii, so concentric rings can be stitched with quads.
inline void RoundedOutline(ImVector<ImVec2>& out, ImVec2 a, ImVec2 b, const Radii& rd, int K, int sub_x = 1, int sub_y = 1)
{
    out.resize(0);
    const float hw = (b.x - a.x) * 0.5f, hh = (b.y - a.y) * 0.5f;
    const float lim = std::max(0.0f, std::min(hw, hh));
    const float r[4] = {std::min(rd.tl, lim), std::min(rd.tr, lim), std::min(rd.br, lim), std::min(rd.bl, lim)};
    const ImVec2 c[4] = {ImVec2(a.x + r[0], a.y + r[0]), ImVec2(b.x - r[1], a.y + r[1]), ImVec2(b.x - r[2], b.y - r[2]), ImVec2(a.x + r[3], b.y - r[3])};
    const float start[4] = {IM_PI, IM_PI * 1.5f, 0.0f, IM_PI * 0.5f};
    const int sub[4] = {sub_x, sub_y, sub_x, sub_y};   // edge after TL = top, after TR = right, after BR = bottom, after BL = left
    for (int ci = 0; ci < 4; ++ci)
    {
        for (int k = 0; k <= K; ++k)
        {
            const float t = start[ci] + (IM_PI * 0.5f) * static_cast<float>(k) / static_cast<float>(K);
            out.push_back(ImVec2(c[ci].x + std::cos(t) * r[ci], c[ci].y + std::sin(t) * r[ci]));
        }
        const ImVec2 e0 = out.back();
        const int nci = (ci + 1) & 3;
        const ImVec2 e1(c[nci].x + std::cos(start[nci]) * r[nci], c[nci].y + std::sin(start[nci]) * r[nci]);
        for (int i = 1; i < sub[ci]; ++i)
        {
            const float f = static_cast<float>(i) / static_cast<float>(sub[ci]);
            out.push_back(ImVec2(e0.x + (e1.x - e0.x) * f, e0.y + (e1.y - e0.y) * f));
        }
    }
}

// Segments per 90-degree corner so the chord sagitta stays <= max_err px. Browsers/Figma rasterize exact arcs; ImGui's
// own CircleTessellationMaxError (0.30 px) leaves arcs up to 0.3 px INSIDE the true circle, which shows as a lighter,
// thinner AA rim in a pixel diff (measured: r=8 corner, 0.27 px). 0.05 px is visually exact.
inline int SegmentsPerCorner(const ImDrawList* dl, float r, float max_err = 0.05f)
{
    if (r <= 0.0f) return 1;
    const float e = std::min(max_err * dl->_FringeScale, r);
    const float seg = 2.0f * std::acos(1.0f - e / r);   // angle covered by one segment
    return std::clamp(static_cast<int>(std::ceil((IM_PI * 0.5f) / std::max(seg, 1e-3f))), 2, 64);
}

inline bool AAFill(const ImDrawList* dl)
{
#if PP_IMGUI_STROKE_POS
    return (dl->Flags & ImDrawFlags_AAFill) != 0;
#else
    return (dl->Flags & ImDrawListFlags_AntiAliasedFill) != 0;
#endif
}

inline void PathStrokeClosed(ImDrawList* dl, ImU32 col, float thickness)
{
#if PP_IMGUI_STROKE_POS
    dl->PathStroke(col, thickness, ImDrawFlags_Closed | ImDrawFlags_StrokeCenter);
#elif PP_IMGUI_THICKNESS_BEFORE_FLAGS
    dl->PathStroke(col, thickness, ImDrawFlags_Closed);
#else
    dl->PathStroke(col, ImDrawFlags_Closed, thickness);
#endif
}

} // namespace detail

// ---------------------------------------------------------------------------------------------------------------------
// Rectangles and lines. Pass whole-pixel rects (pp::Scale::R) and integer thickness for crisp output on every version.
// ---------------------------------------------------------------------------------------------------------------------

// Axis-aligned bar: exact on every ImGui version (1.93 skips AA for integer coords, older never AA'd unrounded fills).
inline void FillRect(ImDrawList* dl, const ImRect& r, ImU32 col)
{
    if (r.Min.x >= r.Max.x || r.Min.y >= r.Max.y || (col & IM_COL32_A_MASK) == 0) return;
    dl->AddRectFilled(r.Min, r.Max, col, 0.0f);
}

struct GradientStop
{
    float pos;   // 0..1 along the gradient line (CSS percentage / 100)
    ImU32 col;
};
inline void FillGradient(ImDrawList* dl, const ImRect& r, Radii rd, float angle_deg, const GradientStop* stops, int stop_count, float alpha_mul = 1.0f);

inline void FillRoundRect(ImDrawList* dl, const ImRect& r, Radii rd, ImU32 col)
{
    if (r.Min.x >= r.Max.x || r.Min.y >= r.Max.y || (col & IM_COL32_A_MASK) == 0) return;
    rd = CssClampRadii(r, rd);
    float u = 0.0f;
    int corners = 0;
    if (detail::IsUniform(rd, u, corners) && !detail::ImGuiWouldClamp(r, rd) && (u <= 0.0f || detail::BakedCorners(r, u, 0.0f)))
    {
        dl->AddRectFilled(r.Min, r.Max, col, u, u > 0.0f ? ToDrawFlags(corners) : ToDrawFlags(Corner_None));
        return;
    }
    // Mixed radii, true pills, big/fractional radii, pre-1.93: our own exact outline (<= 0.05 px from the true arc)
    // with area-coverage AA, through the gradient mesh with a single stop.
    const GradientStop one[1] = {{0.0f, col}};
    FillGradient(dl, r, rd, 180.0f, one, 1);
}

inline void FillRoundRect(ImDrawList* dl, const ImRect& r, float rounding, ImU32 col, int corners = Corner_All)
{
    FillRoundRect(dl, r, Radii::Uniform(rounding, corners), col);
}

enum class Stroke
{
    Inside,         // CSS border, Figma "Inside" (default)
    Center,         // Figma/SVG/canvas "Center": straddles the outline -> odd widths at integer coords are blurry there too
    CenterBiased,   // centred but floor(t/2) outside, rest inside: always crisp (not what Figma renders for odd widths)
    Outside,        // Figma "Outside", CSS outline
};

// Border of thickness t aligned to the outline r.
inline void StrokeRoundRect(ImDrawList* dl, const ImRect& r, Radii rd, ImU32 col, float t, Stroke align = Stroke::Inside)
{
    if (t <= 0.0f || (col & IM_COL32_A_MASK) == 0 || r.Min.x >= r.Max.x || r.Min.y >= r.Max.y) return;
    rd = CssClampRadii(r, rd);

    // Outward extent of the stroke from the outline, and its centre-line offset (positive = inwards).
    const float out_ext = (align == Stroke::Inside) ? 0.0f : (align == Stroke::Outside ? t : (align == Stroke::Center ? t * 0.5f : std::floor(t * 0.5f)));
    const float c = t * 0.5f - out_ext;

    // Unrounded + whole-pixel extents: four bars are exact everywhere and never blur, whatever the ImGui version.
    if (rd.Max() <= 0.0f && detail::IsInt(t) && detail::IsInt(out_ext) && detail::IsInt(r.Min.x) && detail::IsInt(r.Min.y) && detail::IsInt(r.Max.x) && detail::IsInt(r.Max.y))
    {
        const float o = out_ext;
        const ImRect b(r.Min.x - o, r.Min.y - o, r.Max.x + o, r.Max.y + o);
        if (b.GetWidth() <= 2.0f * t || b.GetHeight() <= 2.0f * t) { FillRect(dl, b, col); return; }
        FillRect(dl, ImRect(b.Min.x, b.Min.y, b.Max.x, b.Min.y + t), col);
        FillRect(dl, ImRect(b.Min.x, b.Max.y - t, b.Max.x, b.Max.y), col);
        FillRect(dl, ImRect(b.Min.x, b.Min.y + t, b.Min.x + t, b.Max.y - t), col);
        FillRect(dl, ImRect(b.Max.x - t, b.Min.y + t, b.Max.x, b.Max.y - t), col);
        return;
    }

    float u = 0.0f;
    int corners = 0;
    const bool uniform = detail::IsUniform(rd, u, corners);

#if PP_IMGUI_STROKE_POS
    if (uniform && !detail::ImGuiWouldClamp(r, rd) && (u <= 0.0f || detail::BakedCorners(r, u, t)))
    {
        const ImDrawFlags pos = align == Stroke::Inside ? ImDrawFlags_StrokeInside
                              : align == Stroke::Outside ? ImDrawFlags_StrokeOutside
                              : align == Stroke::Center ? ImDrawFlags_StrokeCenter : ImDrawFlags_StrokeCenterBiased;
        dl->AddRect(r.Min, r.Max, col, u, t, pos | (u > 0.0f ? ToDrawFlags(corners) : ToDrawFlags(Corner_None)));
        return;
    }
#else
    (void)uniform;
#endif
    // Generic: build the centre-line path ourselves (mixed radii, pills, non-baked radii, pre-1.93) and stroke it centred.
    detail::Scratch& s = detail::S();
    const Radii pr{std::max(0.0f, rd.tl - c), std::max(0.0f, rd.tr - c), std::max(0.0f, rd.br - c), std::max(0.0f, rd.bl - c)};
    detail::RoundedOutline(s.outline, ImVec2(r.Min.x + c, r.Min.y + c), ImVec2(r.Max.x - c, r.Max.y - c), pr, detail::SegmentsPerCorner(dl, pr.Max()));
    dl->_Path.resize(0);
    for (const ImVec2& p : s.outline) dl->_Path.push_back(p);
    detail::PathStrokeClosed(dl, col, t);
}

inline void StrokeRoundRect(ImDrawList* dl, const ImRect& r, float rounding, ImU32 col, float t, Stroke align = Stroke::Inside, int corners = Corner_All)
{
    StrokeRoundRect(dl, r, Radii::Uniform(rounding, corners), col, t, align);
}

inline ImRect Inset(const ImRect& r, float t) { return ImRect(r.Min.x + t, r.Min.y + t, r.Max.x - t, r.Max.y - t); }
inline Radii Inset(const Radii& rd, float t)
{
    return Radii{std::max(0.0f, rd.tl - t), std::max(0.0f, rd.tr - t), std::max(0.0f, rd.br - t), std::max(0.0f, rd.bl - t)};
}

// CSS and Figma paint background + inside border as ONE antialiased silhouette. FillRoundRect followed by
// StrokeRoundRect(Inside) on the same outline stacks two AA ramps on the outer rim (and a third with child fills):
// measured 2-3x too much coverage on rounded corners against a transparent/shadowed background.
// For opaque boxes with an opaque border: outer silhouette in the border colour, interior inset by t.
// Children that must reach the border (header/footer bands) should be drawn on Inset(r, t) with Inset(radii, t).
// Warning: a translucent border would show the fill through it here; use FillRoundRect + StrokeRoundRect for that.
inline void FillBorderedRoundRect(ImDrawList* dl, const ImRect& r, Radii rd, ImU32 fill, ImU32 border, float t)
{
    rd = CssClampRadii(r, rd);
    FillRoundRect(dl, r, rd, border);
    if (t > 0.0f) FillRoundRect(dl, Inset(r, t), Inset(rd, t), fill);
}

// Horizontal / vertical hairlines (dividers): thickness grows down / right of the given coordinate, like CSS borders.
inline void HLine(ImDrawList* dl, float x0, float x1, float y, ImU32 col, float t = 1.0f) { FillRect(dl, ImRect(x0, y, x1, y + t), col); }
inline void VLine(ImDrawList* dl, float x, float y0, float y1, ImU32 col, float t = 1.0f) { FillRect(dl, ImRect(x, y0, x + t, y1), col); }

// Circle defined like a CSS element: by its box. Odd/even diameters both stay centred on the box.
inline void FillCircleBox(ImDrawList* dl, const ImRect& box, ImU32 col)
{
    const float d = std::min(box.GetWidth(), box.GetHeight());
    if (d <= 0.0f) return;
    dl->AddCircleFilled(box.GetCenter(), d * 0.5f, col, 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// Text. ImGui snaps the text ORIGIN with trunc() (not round) and has no kerning, no letter-spacing, no line-height.
// These helpers place text by its baseline, round instead of truncating, and add tracking + optional kerning.
// ---------------------------------------------------------------------------------------------------------------------

struct FontMetrics
{
    float size = 0;       // ImGui font size (== line height ImGui uses)
    float ascent = 0;     // baked ascent (stb_truetype: ceil, FreeType: rounded to density)
    float descent = 0;    // negative
    float baseline = 0;   // baseline offset from the text origin (ascent rounded + GlyphOffset.y)
    float cap_top = 0;    // top of 'H' ink from the text origin (0 if the font has no 'H')
    float x_top = 0;      // top of 'x' ink from the text origin
    float CapHeight() const { return baseline - cap_top; }
    float XHeight() const { return baseline - x_top; }
};

inline FontMetrics Metrics(ImFont* font, float size)
{
    FontMetrics m;
    if (!font) return m;
    m.size = size;
    ImFontBaked* baked = font->GetFontBaked(size);
    const float scale = size / baked->Size;
    m.ascent = baked->Ascent * scale;
    m.descent = baked->Descent * scale;
    float glyph_off_y = 0.0f;
    if (font->Sources.Size > 0 && font->Sources[0]->SizePixels > 0.0f)
        glyph_off_y = std::floor(font->Sources[0]->GlyphOffset.y * (baked->Size / font->Sources[0]->SizePixels) + 0.5f);
    const ImFontGlyph* H = baked->FindGlyphNoFallback(static_cast<ImWchar>('H'));
    const ImFontGlyph* x = baked->FindGlyphNoFallback(static_cast<ImWchar>('x'));
    m.baseline = std::floor(m.ascent + 0.5f) + glyph_off_y;
    m.cap_top = (H && H->Visible) ? H->Y0 * scale : m.baseline - m.ascent;
    m.x_top = (x && x->Visible) ? x->Y0 * scale : m.cap_top;
    return m;
}

// Kerning hook: return extra advance in px between prev and cur at this size (negative tightens). See pp_kerning.h.
struct KernFn
{
    float (*fn)(const void* user, ImWchar prev, ImWchar cur, float size) = nullptr;
    const void* user = nullptr;
    float operator()(ImWchar a, ImWchar b, float size) const { return fn ? fn(user, a, b, size) : 0.0f; }
};

struct TextStyle
{
    ImFont* font = nullptr;   // nullptr = current font
    float size = 0.0f;        // 0 = current size
    ImU32 col = IM_COL32_WHITE;
    float tracking = 0.0f;    // CSS letter-spacing in px (Figma: percent * size / 100), added between glyphs
    bool tracking_trailing = false;   // true for browser references: Chrome also adds letter-spacing after the LAST glyph
                                      // (shifts centred text left by tracking/2). Figma ignores the trailing one.
    KernFn kern;              // optional pair kerning (browsers and Figma kern by default; ImGui never does)
    bool snap_x = true;       // false = keep a fractional start x (Chrome/DirectWrite and Figma position glyphs at
                              // sub-pixel x; ImGui truncates the origin). Use false for browser/Figma references.
};

namespace detail {
inline ImFont* FontOr(ImFont* f) { return f ? f : ImGui::GetFont(); }
inline float SizeOr(float s) { return s > 0.0f ? s : ImGui::GetFontSize(); }
inline float Advance(ImFont* font, float size, ImWchar c)
{
    ImFontBaked* b = font->GetFontBaked(size);
    return b->GetCharAdvance(c) * (size / b->Size);
}
inline bool Simple(const TextStyle& st) { return st.tracking == 0.0f && st.kern.fn == nullptr; }   // ImGui's own fast path
} // namespace detail

// Width of one line of text as it will be drawn (tracking and kerning included, trailing tracking excluded).
inline float TextWidth(const TextStyle& st, const char* text, const char* end = nullptr)
{
    ImFont* font = detail::FontOr(st.font);
    const float size = detail::SizeOr(st.size);
    if (!end) end = text + std::strlen(text);
    if (detail::Simple(st)) return font->CalcTextSizeA(size, FLT_MAX, 0.0f, text, end).x;
    float w = 0.0f;
    ImWchar prev = 0;
    int n = 0;
    for (const char* s = text; s < end;)
    {
        unsigned int c = 0;
        const int len = ImTextCharFromUtf8(&c, s, end);
        s += len > 0 ? len : 1;
        if (c == '\n' || c == '\r') continue;
        if (prev) w += st.kern(prev, static_cast<ImWchar>(c), size);
        w += detail::Advance(font, size, static_cast<ImWchar>(c));
        prev = static_cast<ImWchar>(c);
        ++n;
    }
    const int gaps = st.tracking_trailing ? n : n - 1;
    return gaps > 0 ? w + st.tracking * static_cast<float>(gaps) : w;
}

// Draw one line with its baseline at baseline_y (screen px). Returns the pen x after the text.
inline float TextAtBaseline(ImDrawList* dl, const TextStyle& st, float x, float baseline_y, const char* text, const char* end = nullptr)
{
    ImFont* font = detail::FontOr(st.font);
    const float size = detail::SizeOr(st.size);
    if (!end) end = text + std::strlen(text);
    const FontMetrics m = Metrics(font, size);
    const float ox = st.snap_x ? std::floor(x + 0.5f) : x;
    const float oy = std::floor(baseline_y + 0.5f) - m.baseline;
    if (detail::Simple(st) && st.snap_x)
    {
        dl->AddText(font, size, ImVec2(ox, oy), st.col, text, end);
        return ox + font->CalcTextSizeA(size, FLT_MAX, 0.0f, text, end).x;
    }
    // Per-glyph placement keeps sub-pixel pen positions (as one RenderText run would): disable origin snapping meanwhile.
    const auto saved = dl->Flags;
#if PP_IMGUI_STROKE_POS
    dl->Flags |= ImDrawFlags_TextNoPixelSnap;
#else
    dl->Flags |= ImDrawListFlags_TextNoPixelSnap;
#endif
    float pen = ox;
    ImWchar prev = 0;
    for (const char* s = text; s < end;)
    {
        unsigned int c = 0;
        const int len = ImTextCharFromUtf8(&c, s, end);
        const char* next = s + (len > 0 ? len : 1);
        if (c != '\n' && c != '\r')
        {
            if (prev) pen += st.kern(prev, static_cast<ImWchar>(c), size) + st.tracking;
            dl->AddText(font, size, ImVec2(pen, oy), st.col, s, next);
            pen += detail::Advance(font, size, static_cast<ImWchar>(c));
            prev = static_cast<ImWchar>(c);
        }
        s = next;
    }
    dl->Flags = saved;
    return pen;
}

enum class VAlign
{
    LineBox,     // ImGui/CSS line box: top = box.y + (box.h - size) / 2 (what align-items:center does with line-height = font-size)
    CapCenter,   // optical: centre of the capital height on the box centre (most icon+label rows in Figma look like this)
    XCenter,     // centre of the x-height on the box centre (lowercase-only labels)
};

// Text aligned inside a box. align_x: 0 left, 0.5 centre, 1 right. Rounds (browsers) instead of truncating (ImGui).
inline void TextInBox(ImDrawList* dl, const TextStyle& st, const ImRect& box, const char* text, float align_x = 0.0f, VAlign v = VAlign::LineBox, const char* end = nullptr)
{
    ImFont* font = detail::FontOr(st.font);
    const float size = detail::SizeOr(st.size);
    const FontMetrics m = Metrics(font, size);
    const float w = TextWidth(st, text, end);
    const float x = box.Min.x + (box.GetWidth() - w) * align_x;
    float baseline = 0.0f;
    switch (v)
    {
    case VAlign::LineBox: baseline = std::floor(box.Min.y + (box.GetHeight() - size) * 0.5f + 0.5f) + m.baseline; break;
    case VAlign::CapCenter: baseline = box.GetCenter().y + m.CapHeight() * 0.5f; break;
    case VAlign::XCenter: baseline = box.GetCenter().y + m.XHeight() * 0.5f; break;
    }
    TextAtBaseline(dl, st, x, baseline, text, end);
}

// CSS line-height model for multi-line blocks: baseline of line i = top + i*lh + (lh - size)/2 + baseline offset.
// Figma differs: it adds the whole leading ABOVE every line after the first. Measure from the reference to decide.
inline float CssBaseline(const FontMetrics& m, float block_top, float line_height, int line_index)
{
    return block_top + line_height * static_cast<float>(line_index) + (line_height - m.size) * 0.5f + m.baseline;
}

// ---------------------------------------------------------------------------------------------------------------------
// Gradients. CSS linear-gradient semantics: angle 0deg = to top, 90deg = to right, 180deg = to bottom (default).
// Gradient line length = |w sin a| + |h cos a| through the centre. Colours before the first / after the last stop clamp.
// Interpolation is premultiplied (like browsers), so "red -> transparent" does not turn grey in the middle.
// Works on any rounded rect, any number of stops, with ImGui-style 1 px AA fringe on the outline.
// ---------------------------------------------------------------------------------------------------------------------

namespace detail {

inline ImU32 LerpPremul(ImU32 a, ImU32 b, float t)
{
    const ImVec4 A = ImGui::ColorConvertU32ToFloat4(a), B = ImGui::ColorConvertU32ToFloat4(b);
    const float al = A.w + (B.w - A.w) * t;
    if (al <= 1e-6f) return 0;
    const float r = (A.x * A.w + (B.x * B.w - A.x * A.w) * t) / al;
    const float g = (A.y * A.w + (B.y * B.w - A.y * A.w) * t) / al;
    const float bl = (A.z * A.w + (B.z * B.w - A.z * A.w) * t) / al;
    return ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, bl, al));
}

inline ImU32 LerpU32(ImU32 a, ImU32 b, float t)
{
    auto ch = [&](int sh) {
        const float x = static_cast<float>((a >> sh) & 0xFF), y = static_cast<float>((b >> sh) & 0xFF);
        return static_cast<ImU32>(x + (y - x) * t + 0.5f) << sh;
    };
    return ch(IM_COL32_R_SHIFT) | ch(IM_COL32_G_SHIFT) | ch(IM_COL32_B_SHIFT) | ch(IM_COL32_A_SHIFT);
}

struct GradientEval
{
    const float* pos;
    const ImU32* col;
    int n;
    ImVec2 c, u;
    float inv_len;

    float T(ImVec2 p) const { return Dot(Sub(p, c), u) * inv_len + 0.5f; }
    ImU32 At(float t) const
    {
        if (t <= pos[0]) return col[0];
        if (t >= pos[n - 1]) return col[n - 1];
        int i = 1;
        while (i < n - 1 && t > pos[i]) ++i;
        const float span = pos[i] - pos[i - 1];
        return span <= 1e-6f ? col[i] : LerpU32(col[i - 1], col[i], (t - pos[i - 1]) / span);
    }
};

// Clip a convex polygon to { p : sign * (T(p) - t0) >= 0 }.
inline void ClipHalf(const GradientEval& ev, const ImVector<ImVec2>& in, ImVector<ImVec2>& out, float t0, float sign)
{
    out.resize(0);
    const int n = in.Size;
    for (int i = 0; i < n; ++i)
    {
        const ImVec2 a = in[i], b = in[(i + 1) % n];
        const float fa = sign * (ev.T(a) - t0), fb = sign * (ev.T(b) - t0);
        if (fa >= 0.0f) out.push_back(a);
        if ((fa >= 0.0f) != (fb >= 0.0f))
        {
            const float k = fa / (fa - fb);
            out.push_back(ImVec2(a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k));
        }
    }
}

} // namespace detail

inline void FillGradient(ImDrawList* dl, const ImRect& r, Radii rd, float angle_deg, const GradientStop* stops, int stop_count, float alpha_mul)
{
    if (!dl || stop_count <= 0 || r.Min.x >= r.Max.x || r.Min.y >= r.Max.y) return;
    detail::Scratch& s = detail::S();
    rd = CssClampRadii(r, rd);

    // 1. Expand stops: sort, clamp, insert premultiplied sub-stops where alpha changes.
    s.stop_pos.resize(0);
    s.stop_col.resize(0);
    {
        GradientStop tmp[64];
        const int n = std::min(stop_count, 64);
        for (int i = 0; i < n; ++i) tmp[i] = stops[i];
        std::stable_sort(tmp, tmp + n, [](const GradientStop& a, const GradientStop& b) { return a.pos < b.pos; });
        for (int i = 0; i < n; ++i)
        {
            const ImU32 ci = WithAlpha(tmp[i].col, alpha_mul);
            if (i > 0)
            {
                const ImU32 cp = WithAlpha(tmp[i - 1].col, alpha_mul);
                if (((cp ^ ci) & IM_COL32_A_MASK) != 0 && tmp[i].pos > tmp[i - 1].pos)
                    for (int k = 1; k < 8; ++k)
                    {
                        const float t = static_cast<float>(k) / 8.0f;
                        s.stop_pos.push_back(tmp[i - 1].pos + (tmp[i].pos - tmp[i - 1].pos) * t);
                        s.stop_col.push_back(detail::LerpPremul(cp, ci, t));
                    }
            }
            s.stop_pos.push_back(tmp[i].pos);
            s.stop_col.push_back(ci);
        }
    }

    const float a = angle_deg * (IM_PI / 180.0f);
    const float w = r.GetWidth(), h = r.GetHeight();
    detail::GradientEval ev{s.stop_pos.Data, s.stop_col.Data, s.stop_pos.Size, r.GetCenter(), ImVec2(std::sin(a), -std::cos(a)), 0.0f};
    const float len = std::fabs(w * std::sin(a)) + std::fabs(h * std::cos(a));
    ev.inv_len = len > 1e-6f ? 1.0f / len : 0.0f;

    // 2. Outline with extra vertices where stops cross it (keeps the AA fringe colour exact along long edges).
    detail::RoundedOutline(s.base, r.Min, r.Max, rd, detail::SegmentsPerCorner(dl, rd.Max()));
    s.outline.resize(0);
    for (int i = 0; i < s.base.Size; ++i)
    {
        const ImVec2 p0 = s.base[i], p1 = s.base[(i + 1) % s.base.Size];
        if (std::fabs(p0.x - p1.x) < 1e-4f && std::fabs(p0.y - p1.y) < 1e-4f) continue;   // drop zero-radius duplicates
        s.outline.push_back(p0);
        const float t0 = ev.T(p0), t1 = ev.T(p1);
        for (int k = 0; k < ev.n; ++k)
        {
            const float sp = (t0 < t1) ? ev.pos[k] : ev.pos[ev.n - 1 - k];
            if ((sp > t0 && sp < t1) || (sp < t0 && sp > t1))
            {
                const float f = (sp - t0) / (t1 - t0);
                s.outline.push_back(ImVec2(p0.x + (p1.x - p0.x) * f, p0.y + (p1.y - p0.y) * f));
            }
        }
    }
    const int N = s.outline.Size;
    if (N < 3) return;

    // 3. Inner/outer fringe polygons with area-coverage AA (what browsers/Skia/Figma approximate): a pixel square
    //    projects to (|nx| + |ny|) px on an edge normal, so each EDGE gets a ramp of that width (1 px axis-aligned,
    //    1.41 px at 45 degrees). ImGui's fixed 1 px ramp under-covers curves: light, thin rims on rounded corners.
    //    Each vertex moves to the intersection of its two offset edge lines, so straight edges keep exact offsets.
    const bool aa = detail::AAFill(dl);
    const float half = aa ? dl->_FringeScale * 0.5f : 0.0f;
    s.inner.resize(N);
    s.outer.resize(N);
    for (int i = 0; i < N; ++i)
    {
        const ImVec2 prev = s.outline[(i + N - 1) % N], cur = s.outline[i], next = s.outline[(i + 1) % N];
        ImVec2 e0 = detail::Sub(cur, prev), e1 = detail::Sub(next, cur);
        const float l0 = std::sqrt(detail::Dot(e0, e0)), l1 = std::sqrt(detail::Dot(e1, e1));
        if (l0 <= 1e-6f) e0 = e1; else e0 = detail::Mul(e0, 1.0f / l0);
        if (l1 <= 1e-6f) e1 = e0; else e1 = detail::Mul(e1, 1.0f / l1);
        const ImVec2 n0(e0.y, -e0.x), n1(e1.y, -e1.x);   // outward for clockwise-on-screen outlines
        const float h0 = half * (std::fabs(n0.x) + std::fabs(n0.y));
        const float h1 = half * (std::fabs(n1.x) + std::fabs(n1.y));
        // Solve v.n0 = h0, v.n1 = h1 (offset of the vertex that keeps both edges at their own distance).
        const float det = n0.x * n1.y - n0.y * n1.x;
        ImVec2 v;
        if (std::fabs(det) < 1e-4f)
            v = detail::Mul(detail::Add(n0, n1), 0.25f * (h0 + h1));   // (nearly) collinear edges
        else
            v = ImVec2((h0 * n1.y - h1 * n0.y) / det, (n0.x * h1 - n1.x * h0) / det);
        const float vl2 = detail::Dot(v, v), cap = 4.0f * half * 1.5f;
        if (vl2 > cap * cap) v = detail::Mul(v, cap / std::sqrt(vl2));   // very sharp corner: bevel-like clamp
        s.inner[i] = ImVec2(cur.x - v.x, cur.y - v.y);
        s.outer[i] = ImVec2(cur.x + v.x, cur.y + v.y);
    }

    // 4. Fill: one convex band per stop interval; colour is affine inside a band, so per-vertex colours are exact.
    const ImVec2 uv = dl->_Data->TexUvWhitePixel;
    for (int band = 0; band <= ev.n; ++band)
    {
        const float lo = band == 0 ? -FLT_MAX : ev.pos[band - 1];
        const float hi = band == ev.n ? FLT_MAX : ev.pos[band];
        if (hi < lo) continue;
        const ImVector<ImVec2>* poly = &s.inner;
        if (lo != -FLT_MAX) { detail::ClipHalf(ev, *poly, s.clip_a, lo, 1.0f); poly = &s.clip_a; }
        if (hi != FLT_MAX) { detail::ClipHalf(ev, *poly, s.clip_b, hi, -1.0f); poly = &s.clip_b; }
        const int m = poly->Size;
        if (m < 3) continue;
        dl->PrimReserve((m - 2) * 3, m);
        const unsigned int base_idx = dl->_VtxCurrentIdx;
        for (int i = 0; i < m; ++i) dl->PrimWriteVtx((*poly)[i], uv, ev.At(ev.T((*poly)[i])));
        for (int i = 2; i < m; ++i)
        {
            dl->PrimWriteIdx(static_cast<ImDrawIdx>(base_idx));
            dl->PrimWriteIdx(static_cast<ImDrawIdx>(base_idx + i - 1));
            dl->PrimWriteIdx(static_cast<ImDrawIdx>(base_idx + i));
        }
    }

    // 5. AA fringe ring.
    if (!aa) return;
    dl->PrimReserve(N * 6, N * 2);
    const unsigned int base_idx = dl->_VtxCurrentIdx;
    for (int i = 0; i < N; ++i)
    {
        // Colour of the position itself: pixel centres on the inner edge must get the same value the fill would give.
        dl->PrimWriteVtx(s.inner[i], uv, ev.At(ev.T(s.inner[i])));
        dl->PrimWriteVtx(s.outer[i], uv, ev.At(ev.T(s.outer[i])) & ~IM_COL32_A_MASK);
    }
    for (int i = 0; i < N; ++i)
    {
        const unsigned int j = static_cast<unsigned int>((i + 1) % N);
        const unsigned int i0 = base_idx + static_cast<unsigned int>(i) * 2, j0 = base_idx + j * 2;
        dl->PrimWriteIdx(static_cast<ImDrawIdx>(i0)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(j0)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(j0 + 1));
        dl->PrimWriteIdx(static_cast<ImDrawIdx>(i0)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(j0 + 1)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(i0 + 1));
    }
}

inline void FillGradient(ImDrawList* dl, const ImRect& r, float rounding, float angle_deg, ImU32 from, ImU32 to, int corners = Corner_All)
{
    const GradientStop st[2] = {{0.0f, from}, {1.0f, to}};
    FillGradient(dl, r, Radii::Uniform(rounding, corners), angle_deg, st, 2);
}

// Image clipped to a rounded rect with exact arcs + area-coverage AA (ImDrawList::AddImageRounded tessellates the
// corners with CircleTessellationMaxError, 0.3 px inside the true arc). Same mesh as FillRoundRect's exact path,
// UVs mapped linearly from r (clamped, so the AA fringe samples the edge texels). tint as AddImage's col.
inline void ImageRounded(ImDrawList* dl, ImTextureRef tex, const ImRect& r, ImVec2 uv0, ImVec2 uv1, Radii rd, ImU32 tint = IM_COL32_WHITE)
{
    if (r.Min.x >= r.Max.x || r.Min.y >= r.Max.y || (tint & IM_COL32_A_MASK) == 0) return;
    dl->PushTexture(tex);
    const int v0 = dl->VtxBuffer.Size;
    const GradientStop one[1] = {{0.0f, tint}};
    FillGradient(dl, r, rd, 180.0f, one, 1);
    ImGui::ShadeVertsLinearUV(dl, v0, dl->VtxBuffer.Size, r.Min, r.Max, uv0, uv1, true);
    dl->PopTexture();
}

// ---------------------------------------------------------------------------------------------------------------------
// CSS box-shadow / Figma drop & inner shadow. sigma = blur / 2 (CSS spec). Mask per vertex from Evan Wallace's
// rounded-box Gaussian integral (exact for straight edges, close at corners), evaluated on rings that follow the
// element outline, so the knockout (no shadow under the element, CSS + Figma default) is exact even with offsets.
// ---------------------------------------------------------------------------------------------------------------------

struct Shadow
{
    ImVec2 offset{0, 0};
    float blur = 0.0f;     // CSS blur radius / Figma "Blur"
    float spread = 0.0f;   // CSS spread / Figma "Spread"
    ImU32 col = IM_COL32(0, 0, 0, 64);
    bool inset = false;    // CSS inset / Figma Inner shadow
    bool knockout = true;  // outer only: false = also draw under the element (Figma "Show behind transparent areas")
};

namespace detail {

inline float ShadowMaskX(float x, float y, float sigma, float corner, ImVec2 half)
{
    const float delta = std::min(half.y - corner - std::fabs(y), 0.0f);
    const float curved = half.x - corner + std::sqrt(std::max(0.0f, corner * corner - delta * delta));
    const float k = 0.70710678f / sigma;
    return 0.5f * (std::erf((x + curved) * k) - std::erf((x - curved) * k));
}

// Fraction of a Gaussian-blurred rounded box covering point p (0..1).
inline float ShadowMask(const ImRect& box, float corner, float sigma, ImVec2 p)
{
    const ImVec2 half(box.GetWidth() * 0.5f, box.GetHeight() * 0.5f);
    if (half.x <= 0.0f || half.y <= 0.0f) return 0.0f;
    corner = std::min(corner, std::min(half.x, half.y));
    const ImVec2 c = box.GetCenter();
    const float px = p.x - c.x, py = p.y - c.y;
    const float start = std::clamp(-3.0f * sigma, py - half.y, py + half.y);
    const float end = std::clamp(3.0f * sigma, py - half.y, py + half.y);
    constexpr int kSamples = 12;
    const float step = (end - start) / static_cast<float>(kSamples);
    if (step <= 0.0f) return 0.0f;
    const float norm = 1.0f / (std::sqrt(2.0f * IM_PI) * sigma);
    float y = start + step * 0.5f, v = 0.0f;
    for (int i = 0; i < kSamples; ++i, y += step)
        v += ShadowMaskX(px, py - y, sigma, corner, half) * std::exp(-(y * y) / (2.0f * sigma * sigma)) * norm * step;
    return std::clamp(v, 0.0f, 1.0f);
}

// Rings at signed distances d[i] from the element outline (negative = inside). force_zero[i]: alpha 0 on that ring.
inline void EmitShadowRings(ImDrawList* dl, const ImRect& el, const Radii& rd, const float* d, const bool* force_zero, int rings, bool fill_core,
                            const ImRect& shadow_box, float shadow_r, float sigma, bool invert, ImU32 col, float edge_step)
{
    if (rings < 1) return;
    const float rmax = rd.Max() + std::max(0.0f, d[rings - 1]);
    const int K = SegmentsPerCorner(dl, std::max(rmax, 1.0f), 0.25f);
    // The mask varies ALONG straight edges too (within ~3 sigma of a corner): subdivide every edge at <= edge_step px.
    const float grow = std::max(0.0f, d[rings - 1]) * 2.0f;
    const int sub_x = std::clamp(static_cast<int>(std::ceil((el.GetWidth() + grow) / edge_step)), 1, 96);
    const int sub_y = std::clamp(static_cast<int>(std::ceil((el.GetHeight() + grow) / edge_step)), 1, 96);
    const int N = 4 * (K + 1) + 2 * (sub_x - 1) + 2 * (sub_y - 1);
    const float a0 = static_cast<float>((col >> IM_COL32_A_SHIFT) & 0xFF);
    const ImU32 rgb = col & ~IM_COL32_A_MASK;
    const ImVec2 uv = dl->_Data->TexUvWhitePixel;
    Scratch& s = S();

    const int vtx = rings * N + (fill_core ? 1 : 0);
    const int idx = (rings - 1) * N * 6 + (fill_core ? N * 3 : 0);
    dl->PrimReserve(idx, vtx);
    const unsigned int base = dl->_VtxCurrentIdx;
    for (int ri = 0; ri < rings; ++ri)
    {
        const float o = d[ri];
        const Radii rr{std::max(0.0f, rd.tl + o), std::max(0.0f, rd.tr + o), std::max(0.0f, rd.br + o), std::max(0.0f, rd.bl + o)};
        RoundedOutline(s.outline, ImVec2(el.Min.x - o, el.Min.y - o), ImVec2(el.Max.x + o, el.Max.y + o), rr, K, sub_x, sub_y);
        for (int i = 0; i < N; ++i)
        {
            float m = force_zero[ri] ? 0.0f : ShadowMask(shadow_box, shadow_r, sigma, s.outline[i]);
            if (invert && !force_zero[ri]) m = 1.0f - m;
            dl->PrimWriteVtx(s.outline[i], uv, rgb | (static_cast<ImU32>(a0 * m + 0.5f) << IM_COL32_A_SHIFT));
        }
    }
    if (fill_core)
    {
        float m = ShadowMask(shadow_box, shadow_r, sigma, el.GetCenter());
        if (invert) m = 1.0f - m;
        dl->PrimWriteVtx(el.GetCenter(), uv, rgb | (static_cast<ImU32>(a0 * m + 0.5f) << IM_COL32_A_SHIFT));
    }
    for (int ri = 0; ri + 1 < rings; ++ri)
        for (int i = 0; i < N; ++i)
        {
            const unsigned int j = static_cast<unsigned int>((i + 1) % N);
            const unsigned int a = base + static_cast<unsigned int>(ri * N + i), b = base + static_cast<unsigned int>(ri * N) + j;
            const unsigned int c = b + static_cast<unsigned int>(N), e = a + static_cast<unsigned int>(N);
            dl->PrimWriteIdx(static_cast<ImDrawIdx>(a)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(c));
            dl->PrimWriteIdx(static_cast<ImDrawIdx>(a)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(c)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(e));
        }
    if (fill_core)
    {
        const unsigned int center = base + static_cast<unsigned int>(rings * N);
        for (int i = 0; i < N; ++i)
        {
            dl->PrimWriteIdx(static_cast<ImDrawIdx>(center));
            dl->PrimWriteIdx(static_cast<ImDrawIdx>(base + static_cast<unsigned int>(i)));
            dl->PrimWriteIdx(static_cast<ImDrawIdx>(base + static_cast<unsigned int>((i + 1) % N)));
        }
    }
}

} // namespace detail

// Draw BEFORE the element's fill (outer) or AFTER it (inset), exactly like CSS paint order.
// Warning: cost is ~ rings x (perimeter / step) vertices (a 300x200 card, blur 24: ~1.5k vertices, ~1 us/vertex on CPU).
// Fine for tens of shadows per frame; for hundreds, render once into a texture (pp::dx11::Headless) and AddImage it.
inline void BoxShadow(ImDrawList* dl, const ImRect& el, Radii rd, const Shadow& sh)
{
    if (!dl || (sh.col & IM_COL32_A_MASK) == 0 || el.Min.x >= el.Max.x || el.Min.y >= el.Max.y) return;
    rd = CssClampRadii(el, rd);
    // blur 0 -> tiny sigma: a hard edge. Rings sit on pixel centres (0.5 + k px), so integer edges stay crisp and
    // fractional ones get 1 px linear AA from the ring interpolation, exactly like a filled shape.
    const float sigma = std::max(sh.blur * 0.5f, 0.05f);
    const float reach = std::max(std::fabs(sh.offset.x), std::fabs(sh.offset.y)) + std::fabs(sh.spread) + 3.0f * sigma + 1.0f;
    const float step = std::clamp(sigma * 0.5f, 1.0f, 8.0f);
    float d[256];
    bool z[256];
    int n = 0;
    const float half_min = std::min(el.GetWidth(), el.GetHeight()) * 0.5f;

    if (!sh.inset)
    {
        const ImRect box(el.Min.x + sh.offset.x - sh.spread, el.Min.y + sh.offset.y - sh.spread, el.Max.x + sh.offset.x + sh.spread, el.Max.y + sh.offset.y + sh.spread);
        if (box.Min.x >= box.Max.x || box.Min.y >= box.Max.y) return;
        const float sr = SpreadRadius(rd.Max(), sh.spread);
        bool core = false;
        if (sh.knockout)
        {
            d[n] = -0.5f; z[n++] = true;   // AA edge against the element
        }
        else
        {
            for (float o = -(half_min - 0.5f); o < 0.5f && n < 128; o += step) { d[n] = o; z[n++] = false; }
            core = true;
        }
        for (float o = 0.5f; n < 255; o += step)
        {
            d[n] = std::min(o, reach); z[n++] = false;
            if (o >= reach) break;
        }
        // Rings are ordered inner -> outer; the optional core fan attaches to ring 0.
        detail::EmitShadowRings(dl, el, rd, d, z, n, core, box, sr, sigma, false, sh.col, step);
    }
    else
    {
        // Inset: everything outside the shrunken, offset box, blurred, visible only inside the element.
        const ImRect box(el.Min.x + sh.offset.x + sh.spread, el.Min.y + sh.offset.y + sh.spread, el.Max.x + sh.offset.x - sh.spread, el.Max.y + sh.offset.y - sh.spread);
        const float sr = std::max(0.0f, rd.Max() - sh.spread);
        const float depth = std::min(reach, half_min - 0.5f);
        // Build inner -> outer: deepest ring first so the optional core fan attaches to ring 0.
        const bool core = reach >= half_min - 0.5f;
        int count = 0;
        float tmp[256];
        for (float o = 0.5f; count < 250; o += step)
        {
            tmp[count++] = std::min(o, depth);
            if (o >= depth) break;
        }
        for (int i = count - 1; i >= 0; --i) { d[n] = -tmp[i]; z[n++] = false; }
        d[n] = 0.5f; z[n++] = true;   // AA fringe outside the element edge
        if (box.Min.x >= box.Max.x || box.Min.y >= box.Max.y)
        {
            // Spread swallowed the whole element: solid colour inside.
            FillRoundRect(dl, el, rd, sh.col);
            return;
        }
        detail::EmitShadowRings(dl, el, rd, d, z, n, core, box, sr, sigma, true, sh.col, step);
    }
}

inline void BoxShadow(ImDrawList* dl, const ImRect& el, float rounding, const Shadow& sh, int corners = Corner_All)
{
    BoxShadow(dl, el, Radii::Uniform(rounding, corners), sh);
}

// ---------------------------------------------------------------------------------------------------------------------
// Debug overlays for the compare loop.
// ---------------------------------------------------------------------------------------------------------------------

// 1 px grid every `step` px plus a stronger line every 10 steps, clipped to r. Use on the foreground draw list.
inline void DebugGrid(ImDrawList* dl, const ImRect& r, float step = 1.0f, ImU32 minor = IM_COL32(255, 0, 255, 40), ImU32 major = IM_COL32(255, 0, 255, 110))
{
    if (step < 1.0f) return;
    dl->PushClipRect(r.Min, r.Max, true);
    int i = 0;
    for (float x = std::floor(r.Min.x); x <= r.Max.x; x += step, ++i) VLine(dl, x, r.Min.y, r.Max.y, (i % 10) ? minor : major);
    i = 0;
    for (float y = std::floor(r.Min.y); y <= r.Max.y; y += step, ++i) HLine(dl, r.Min.x, r.Max.x, y, (i % 10) ? minor : major);
    dl->PopClipRect();
}

// Outline of a rect drawn OUTSIDE it (does not cover the pixels being checked) + baseline marker for text.
inline void DebugBox(ImDrawList* dl, const ImRect& r, ImU32 col = IM_COL32(0, 255, 255, 200), float baseline_y = -1.0f)
{
    StrokeRoundRect(dl, r, 0.0f, col, 1.0f, Stroke::Outside);
    if (baseline_y >= 0.0f) HLine(dl, r.Min.x - 4.0f, r.Max.x + 4.0f, std::floor(baseline_y), IM_COL32(255, 64, 64, 200));
}

} // namespace pp
