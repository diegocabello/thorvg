/*
 * Copyright (c) 2020 - 2026 ThorVG project. All rights reserved.

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "tvgMath.h"
#include "tvgSwCommon.h"

/************************************************************************/
/* External Class Implementation                                        */
/************************************************************************/

void utilExport(SwOutline* outline, const Matrix& transform, BBox& bbox)
{
    // the range in which rle neither overflows nor exceeds its subdivision stacks
#ifdef THORVG_64BIT_SUPPORT
    // int64: 15 (SHRT_MAX) - 8 (fraction) + 31 (curve splits) - 1 (point difference) - 2 (curve speed) - 1 (hypot) = 34 bits
    // curve speed: 3 in B'(t) = 3 * ((1 - t)^2 * (P1 - P0) + 2t(1 - t) * (P2 - P1) + t^2 * (P3 - P2))
    // hypot: 1.375 in HYPOT() = max + 3/8 * min
    constexpr auto LIMIT = static_cast<float>(1LL << 34);
#else
    // int32: 31 - 8 (fraction) - 1 (point difference) = 22 bits
    constexpr auto LIMIT = static_cast<float>((1 << 22) - 1);
#endif

    outline->out.reserve(outline->path->pts.count);

    bbox = {{FLT_MAX, FLT_MAX}, {-FLT_MAX, -FLT_MAX}};

    for (auto& pt : outline->path->pts) {
        auto t = tvg::min({LIMIT, LIMIT}, tvg::max({-LIMIT, -LIMIT}, pt * transform));
        if (bbox.min.x > t.x) bbox.min.x = t.x;
        if (bbox.max.x < t.x) bbox.max.x = t.x;
        if (bbox.min.y > t.y) bbox.min.y = t.y;
        if (bbox.max.y < t.y) bbox.max.y = t.y;
        outline->out.push({static_cast<int_t>(t.x * 64.0f), static_cast<int_t>(t.y * 64.0f)});
    }
}

bool utilBBox(const BBox& box, const RenderRegion& clipBox, RenderRegion& renderBox, bool fastTrack)
{
#ifdef THORVG_64BIT_SUPPORT
    // the 64-bit coordinates may exceed the int32_t range of the region,
    // 2^31 - 1 rounds up to 2^31 in float and overflows the cast, so use 2^30
    constexpr auto LIMIT = static_cast<float>(1 << 30);
    BBox bbox = {tvg::min({LIMIT, LIMIT}, tvg::max({-LIMIT, -LIMIT}, box.min)), tvg::min({LIMIT, LIMIT}, tvg::max({-LIMIT, -LIMIT}, box.max))};
#else
    auto& bbox = box;
#endif

    if (fastTrack) {
        renderBox.xMin = (int32_t)round(bbox.min.x);
        renderBox.yMin = (int32_t)round(bbox.min.y);
        renderBox.xMax = (int32_t)round(bbox.max.x);
        renderBox.yMax = (int32_t)round(bbox.max.y);
    } else {
        renderBox.xMin = (int32_t)floorf(bbox.min.x);
        renderBox.yMin = (int32_t)floorf(bbox.min.y);
        renderBox.xMax = (int32_t)ceilf(bbox.max.x);
        renderBox.yMax = (int32_t)ceilf(bbox.max.y);
    }
    renderBox.intersect(clipBox);
    return renderBox.valid();
}