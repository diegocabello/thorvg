/*
 * Copyright (c) 2021 - 2026 ThorVG project. All rights reserved.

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

#include <thorvg.h>
#include "config.h"
#include "testEngine.h"
#include "testGlEngine.h"
#include "testWgEngine.h"

using namespace tvg;
using namespace std;

#ifdef THORVG_CPU_ENGINE_SUPPORT

TEST_CASE("Basic draw", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888S) == Result::Success);

        engine::basic(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Image Draw", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        engine::image(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Filling Draw", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        engine::filling(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Image Rotation", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        const uint32_t cw = 960;
        const uint32_t ch = 960;
        vector<uint32_t> buffer(static_cast<size_t>(cw) * ch);
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer.data(), cw, ch, cw, ColorSpace::ARGB8888) == Result::Success);

        engine::imageRotation(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Intersection", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[200 * 200] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 200, 200, 200, ColorSpace::ARGB8888) == Result::Success);

        engine::intersection(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Scene Effects", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        engine::sceneEffects(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("Stroke Update", "[tvgSwEngine]")
{
    REQUIRE(Initializer::init() == Result::Success);
    {
        uint32_t buffer[100 * 100] = {};
        auto canvas = unique_ptr<SwCanvas>(SwCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(canvas->target(buffer, 100, 100, 100, ColorSpace::ARGB8888) == Result::Success);

        engine::stroke(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif

#if defined(THORVG_GL_TEST_SUPPORT) || defined(THORVG_WG_TEST_SUPPORT)

static void _drawBlendBackdrop(Canvas* canvas)
{
    auto strip = [](float x, float width, uint8_t gray, BlendMethod blend) {
        auto shape = Shape::gen();
        shape->appendRect(x, 0, width, 16);
        shape->fill(gray, gray, gray);
        shape->blend(blend);
        return shape;
    };

    REQUIRE(canvas->add(strip(0, 64, 128, BlendMethod::Normal)) == Result::Success);

    // Disjoint draws can share a backdrop, but an overlapping draw needs the new color.
    REQUIRE(canvas->add(strip(0, 8, 128, BlendMethod::Multiply)) == Result::Success);
    REQUIRE(canvas->add(strip(16, 8, 64, BlendMethod::Multiply)) == Result::Success);
    REQUIRE(canvas->add(strip(8, 8, 200, BlendMethod::Difference)) == Result::Success);
    REQUIRE(canvas->add(strip(0, 8, 255, BlendMethod::Difference)) == Result::Success);
    REQUIRE(canvas->add(strip(16, 8, 128, BlendMethod::Multiply)) == Result::Success);

    // Native blending also writes the backdrop.
    REQUIRE(canvas->add(strip(24, 8, 16, BlendMethod::Add)) == Result::Success);
    REQUIRE(canvas->add(strip(24, 8, 32, BlendMethod::Add)) == Result::Success);
    REQUIRE(canvas->add(strip(24, 8, 128, BlendMethod::Multiply)) == Result::Success);

    // These two scenes reuse a pooled target with different viewport sizes.
    auto first = Scene::gen();
    first->opacity(128);
    REQUIRE(first->add(strip(32, 15, 200, BlendMethod::Normal)) == Result::Success);
    REQUIRE(first->add(strip(32, 15, 255, BlendMethod::Difference)) == Result::Success);
    REQUIRE(canvas->add(first) == Result::Success);

    // The image stencil must be relative to the second scene's origin.
    static constexpr uint32_t white = 0xffffffff;
    auto image = Picture::gen();
    REQUIRE(image->load(&white, 1, 1, 1, ColorSpace::ABGR8888, true) == Result::Success);
    image->scale(9);
    image->translate(48, 4);
    image->blend(BlendMethod::Difference);
    auto second = Scene::gen();
    second->opacity(128);
    REQUIRE(second->add(strip(48, 9, 200, BlendMethod::Normal)) == Result::Success);
    REQUIRE(second->add(image) == Result::Success);
    REQUIRE(canvas->add(second) == Result::Success);
    REQUIRE(canvas->draw(true) == Result::Success);
    REQUIRE(canvas->sync() == Result::Success);
}

static void _checkBlendBackdrop(const uint8_t* row)
{
    // Opaque grayscale, independent of RGBA/BGRA readback order.
    const int expected[] = {191, 72, 16, 88, 91, 91, 91, 128};
    for (int i = 0; i < 8; ++i) {
        auto x = 8 * i + 4;
        CAPTURE(x);
        CHECK(abs(row[4 * x] - expected[i]) <= 1);
        CHECK(row[4 * x + 3] == 255);
    }
}

#endif

#if defined(THORVG_GL_TEST_SUPPORT)

TEST_CASE("GL Blend Backdrop", "[tvgGlEngine]")
{
    TestGLEngine engine(64, 16);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());
        _drawBlendBackdrop(canvas.get());

        uint8_t row[64 * 4] = {};
        glReadPixels(0, 8, 64, 1, GL_RGBA, GL_UNSIGNED_BYTE, row);
        _checkBlendBackdrop(row);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Basic draw", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::basic(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Image Draw", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::image(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Filling Draw", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::filling(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Image Rotation", "[tvgGlEngine]")
{
    TestGLEngine engine(960, 960);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::imageRotation(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Scene Effects", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::sceneEffects(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Intersection", "[tvgGlEngine]")
{
    TestGLEngine engine(200, 200);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::intersection(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Stroke Update", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        engine::stroke(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("GL Solid Batch", "[tvgGlEngine]")
{
    TestGLEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<GlCanvas>(GlCanvas::gen());
        REQUIRE(canvas);
        engine.target(canvas.get());

        for (uint32_t i = 0; i < 4; ++i) {
            auto shape = Shape::gen();
            shape->appendRect(-98.56f, -98.56f, 200, 200, 0.15f, 0.15f);
            shape->fill(127, 255, 255);
            shape->strokeFill(0, 0, 255);
            shape->strokeWidth(0.045f);
            canvas->add(shape);
        }

        REQUIRE(canvas->draw() == Result::Success);
        REQUIRE(canvas->sync() == Result::Success);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif

#if defined(THORVG_WG_TEST_SUPPORT)

TEST_CASE("WG Blend Backdrop", "[tvgWgEngine]")
{
    TestWgEngine engine(64, 16);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);
        _drawBlendBackdrop(canvas.get());

        uint8_t row[64 * 4] = {};
        REQUIRE(engine.readRow(8, row));
        _checkBlendBackdrop(row);
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Basic draw", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::basic(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Image Draw", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::image(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Filling Draw", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::filling(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Image Rotation", "[tvgWgEngine]")
{
    TestWgEngine engine(960, 960);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::imageRotation(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Scene Effects", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::sceneEffects(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Intersection", "[tvgWgEngine]")
{
    TestWgEngine engine(200, 200);

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::intersection(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

TEST_CASE("WG Stroke Update", "[tvgWgEngine]")
{
    TestWgEngine engine;

    REQUIRE(Initializer::init() == Result::Success);
    {
        auto canvas = unique_ptr<WgCanvas>(WgCanvas::gen());
        REQUIRE(canvas);
        REQUIRE(engine.target(canvas.get()) == Result::Success);

        engine::stroke(canvas.get());
    }
    REQUIRE(Initializer::term() == Result::Success);
}

#endif
