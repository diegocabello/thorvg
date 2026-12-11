/*
 * Copyright (c) 2026 ThorVG project. All rights reserved.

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

#include <cmath>
#include "tvgWgBatcher.h"

static void _replaceTask(Array<WgRenderTask*>& list, WgRenderTask* oldTask, WgRenderTask* newTask)
{
    for (int32_t i = static_cast<int32_t>(list.count) - 1; i >= 0; --i) {
        if (list[i] == oldTask) {
            list[i] = newTask;
            return;
        }
    }
}

void WgBatcher::addShapeBatch(WgSceneTask* sceneTask, WgShape* rdata, const GpuBatchRequest& req, bool stencilBatch, Array<WgRenderTask*>& renderTaskList)
{
    auto match = mScheduler.schedule(sceneTask, reinterpret_cast<void* const*>(sceneTask->children.data), sceneTask->children.count, req);
    if (!match.task) {
        auto task = new WgPaintTask(rdata, BlendMethod::Normal);
        sceneTask->children.push(task);
        renderTaskList.push(task);
        mScheduler.bindTask(match, task);
        return;
    }

    if (match.promoted) {
        auto oldTask = static_cast<WgPaintTask*>(match.task);
        auto batchTask = new WgBatchTask(static_cast<WgShape*>(oldTask->renderPaint), rdata, stencilBatch);
        sceneTask->children[match.taskIndex] = batchTask;
        _replaceTask(renderTaskList, oldTask, batchTask);
        delete oldTask;
        mScheduler.bindTask(match, batchTask);
    } else {
        static_cast<WgBatchTask*>(match.task)->shapes.push(rdata);
    }
}

void WgBatcher::addShape(WgSceneTask* sceneTask, WgShape* rdata, BlendMethod blendMethod, Array<WgRenderTask*>& renderTaskList)
{
    RenderRegion bounds;
    GpuScheduleMatch match = {};
    if (rdata->clips.empty() && rdata->clippedBounds(bounds)) {
        auto ySorted = rdata->viewport.sh() > rdata->viewport.sw();
        auto noStroke = !rdata->stroke.setting.valid || rdata->stroke.mesh.ibuffer.empty();
        if (blendMethod == BlendMethod::Normal && rdata->shape.setting.valid && noStroke && !rdata->shape.mesh.vbuffer.empty() && !rdata->shape.mesh.ibuffer.empty()) {
            if (rdata->convex && rdata->shape.setting.fillType == WgRenderSettingsType::Solid) {
                GpuBatchRequest req = {{rdata->viewport, 0, GpuBatchKind::Solid, blendMethod, 0, 255}, bounds, rdata->shape.mesh.vbuffer.count, rdata->shape.mesh.ibuffer.count, false, ySorted};
                addShapeBatch(sceneTask, rdata, req, false, renderTaskList);
                return;
            }
            if (!rdata->convex && !rdata->bboxMesh.vbuffer.empty() && !rdata->bboxMesh.ibuffer.empty()) {
                GpuBatchRequest req = {{rdata->viewport, 0, GpuBatchKind::Stencil, blendMethod, static_cast<uint8_t>(rdata->fillRule), 255}, bounds, rdata->shape.mesh.vbuffer.count + rdata->bboxMesh.vbuffer.count, rdata->shape.mesh.ibuffer.count + rdata->bboxMesh.ibuffer.count, true, ySorted};
                addShapeBatch(sceneTask, rdata, req, true, renderTaskList);
                return;
            }
        }
        GpuBatchRequest req = {{rdata->viewport, 0, GpuBatchKind::Single, blendMethod, 0, 255}, bounds, 0, 0, false, ySorted};
        match = mScheduler.schedule(sceneTask, reinterpret_cast<void* const*>(sceneTask->children.data), sceneTask->children.count, req);
    }

    auto task = new WgPaintTask(rdata, blendMethod);
    sceneTask->children.push(task);
    renderTaskList.push(task);
    mScheduler.bindTask(match, task);
}

void WgBatcher::addImage(WgSceneTask* sceneTask, WgImage* rdata, BlendMethod blendMethod, Array<WgRenderTask*>& renderTaskList)
{
    RenderRegion bounds;
    GpuScheduleMatch match = {};
    if (rdata->clips.empty() && rdata->clippedBounds(bounds)) {
        auto ySorted = rdata->viewport.sh() > rdata->viewport.sw();
        if (blendMethod == BlendMethod::Normal && rdata->bindGroup && rdata->surface && !rdata->mesh.ibuffer.empty()) {
            auto opacity = static_cast<uint8_t>(std::lround(rdata->setting.settings.options.vec[3] * 255.0f));
            GpuBatchRequest req = {{rdata->viewport, reinterpret_cast<uintptr_t>(rdata->bindGroup), GpuBatchKind::Image, blendMethod, static_cast<uint8_t>(rdata->surface->cs), opacity}, bounds, rdata->mesh.vbuffer.count * 2, rdata->mesh.ibuffer.count, false, ySorted};
            match = mScheduler.schedule(sceneTask, reinterpret_cast<void* const*>(sceneTask->children.data), sceneTask->children.count, req);
            if (match.task) {
                if (match.promoted) {
                    auto oldTask = static_cast<WgPaintTask*>(match.task);
                    auto batchTask = new WgImageBatchTask(static_cast<WgImage*>(oldTask->renderPaint), rdata);
                    sceneTask->children[match.taskIndex] = batchTask;
                    _replaceTask(renderTaskList, oldTask, batchTask);
                    delete oldTask;
                    mScheduler.bindTask(match, batchTask);
                } else {
                    static_cast<WgImageBatchTask*>(match.task)->images.push(rdata);
                }
                return;
            }
        } else {
            GpuBatchRequest req = {{rdata->viewport, 0, GpuBatchKind::Single, blendMethod, 0, 255}, bounds, 0, 0, false, ySorted};
            match = mScheduler.schedule(sceneTask, reinterpret_cast<void* const*>(sceneTask->children.data), sceneTask->children.count, req);
        }
    }

    auto task = new WgPaintTask(rdata, blendMethod);
    sceneTask->children.push(task);
    renderTaskList.push(task);
    mScheduler.bindTask(match, task);
}
