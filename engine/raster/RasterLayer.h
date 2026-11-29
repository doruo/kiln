// RasterLayer.h - the battlefield bitmap and the objects drawn into it.
//
// Every frame, RasterGraphicLayer sorts its objects by y (what is lower on
// screen is in front), clears its 800x600 bitmap and asks each object to
// draw itself, layer after layer: ground marks, corpses, paths, then units
// and buildings. An object leaves the layer by moving to DEAD_LINE_Y: it
// sorts last and is dropped during the next render.
#pragma once

#include "engine/core/Disposable.h"
#include "engine/raster/RasterObject.h"

#include <limits>
#include <memory>
#include <vector>

namespace kiln {

    /// An object of the battlefield layer.
    class ILayerObject : public IRasterDrawable {
    public:
        [[nodiscard]] virtual double getY() const = 0;
        virtual void setY(double y) = 0;

        /// Draws `drawable` with this object, in front or behind.
        virtual void attach(std::shared_ptr<IRasterDrawable> drawable, bool above = true) = 0;
        virtual void detach(const IRasterDrawable* drawable) = 0;
        [[nodiscard]] virtual bool isVisible() const = 0;
        virtual void setVisible(bool visible) = 0;

        /// Drawn tinted, under the mouse.
        [[nodiscard]] virtual bool isHighlighted() const = 0;
        virtual void setHighlighted(bool highlighted) = 0;

        /// Is (x, y) on a pixel of the object?.
        [[nodiscard]] virtual bool hitTest(double x, double y, double yScale = 1) const = 0;
    };

    /// The placeholder for removed objects.
    class DeadObject : public ILayerObject {
    public:
        static constexpr double DEAD_LINE_Y = std::numeric_limits<double>::max();

        /// Removes an object from its layer at the next render.
        static void kill(ILayerObject& object) { object.setY(DEAD_LINE_Y); }

        void drawTo(kiln::BitmapData&, double = 0, double = 0, double = 1, const kiln::ColorTransform* = nullptr) override {}
        [[nodiscard]] double getY() const override { return DEAD_LINE_Y; }
        void setY(double) override {}
        void attach(std::shared_ptr<IRasterDrawable>, bool = true) override {}
        void detach(const IRasterDrawable*) override {}
        [[nodiscard]] bool isVisible() const override { return false; }
        void setVisible(bool) override {}
        [[nodiscard]] bool isHighlighted() const override { return false; }
        void setHighlighted(bool) override {}
        [[nodiscard]] bool hitTest(double, double, double = 1) const override { return false; }
    };

    /// The objects of one layer. Removed
    /// slots are filled with a DeadObject.
    class RenderableObjectsArray {
    public:
        RenderableObjectsArray();
        [[nodiscard]] ILayerObject* getObject(int index) const { return objects_[static_cast<std::size_t>(index)].get(); }
        [[nodiscard]] int getObjectsCount() const { return count_; }
        void sortObjects();
        void addRGLObject(std::shared_ptr<ILayerObject> object);
        bool removeRGLObject(const ILayerObject* object);

        /// Drops the objects from `startIndex` on.
        void markObjectByNullFrom(int startIndex);

        /// The front-most object under (x, y).
        [[nodiscard]] ILayerObject* findFirstHitTest(double x, double y) const;
        void enableHighlightsForAll(bool enable);

    private:
        std::vector<std::shared_ptr<ILayerObject>> objects_;
        int count_ = 0;
        std::shared_ptr<DeadObject> dead_;
    };

    /// Drawables attached to an object, behind and in front of it.
    class RenderableObjectsContainer {
    public:
        void attach(std::shared_ptr<IRasterDrawable> drawable, bool above);
        void detach(const IRasterDrawable* drawable);
        void drawBelow(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform* color);
        void drawAbove(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform* color);
        void clear() { below_.clear(), above_.clear(); }

    private:
        static void drawAll(const std::vector<std::shared_ptr<IRasterDrawable>>& list, kiln::BitmapData& place, double x,
                            double y, double yScale, const kiln::ColorTransform* color);
        static void removeSwapLast(std::vector<std::shared_ptr<IRasterDrawable>>& list, std::size_t index);

        std::vector<std::shared_ptr<IRasterDrawable>> below_;
        std::vector<std::shared_ptr<IRasterDrawable>> above_;
    };

    /// A RasterObject on the battlefield, with attachments and highlight.
    class RasterSprite : public Disposable, public ILayerObject {
    public:
        /// The tint of highlighted objects.
        static const kiln::ColorTransform DEFAULT_SELECTED_COLOR;

        explicit RasterSprite(std::shared_ptr<RasterObject> rasterObject);

        /// Pixel hit test of a raster object.
        static bool hitTestRaster(const RasterObject& raster, double x, double y, double yScale = 1);

        [[nodiscard]] RasterObject& rasterObject() { return *raster_; }
        [[nodiscard]] const kiln::ColorTransform& selectedColor() const { return selectedColor_; }
        void setSelectedColor(const kiln::ColorTransform& color) { selectedColor_ = color; }

        [[nodiscard]] double getX() const { return raster_->x; }
        void setX(double x) { raster_->x = x; }

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;
        [[nodiscard]] double getY() const override { return raster_->y; }
        void setY(double y) override { raster_->y = y; }
        void attach(std::shared_ptr<IRasterDrawable> drawable, bool above = true) override { attached_.attach(std::move(drawable), above); }
        void detach(const IRasterDrawable* drawable) override { attached_.detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return visible_; }
        void setVisible(bool visible) override { visible_ = visible; }
        [[nodiscard]] bool isHighlighted() const override { return highlighted_; }
        void setHighlighted(bool highlighted) override { highlighted_ = highlighted; }
        [[nodiscard]] bool hitTest(double x, double y, double yScale = 1) const override {
            return hitTestRaster(*raster_, x, y, yScale);
        }

    protected:
        void customDispose() override;

    private:
        std::shared_ptr<RasterObject> raster_;
        kiln::ColorTransform selectedColor_;
        RenderableObjectsContainer attached_;
        bool visible_ = true;
        bool highlighted_ = false;
    };

    /// The battlefield bitmap, drawn layer by layer.
    class RasterGraphicLayer : public Disposable {
    public:
        static constexpr int LAYER_GROUND = 0;
        static constexpr int LAYER_CORPSE = 1;
        static constexpr int LAYER_PATH = 2;
        static constexpr int LAYER_UNIT = 3;
        static constexpr int LAYER_COUNT = 4;

        RasterGraphicLayer(int width, int height);

        [[nodiscard]] const std::shared_ptr<kiln::BitmapData>& bitmap() const { return bitmap_; }
        void addRGLObject(std::shared_ptr<ILayerObject> object, int layer);
        void removeRGLObject(const ILayerObject* object);

        /// Sorts, clears and redraws everything.
        void render();

        [[nodiscard]] ILayerObject* findFirstHitTest(double x, double y, int layer) const {
            return layers_[static_cast<std::size_t>(layer)].findFirstHitTest(x, y);
        }

        void allHighLightsOff(int layer) { layers_[static_cast<std::size_t>(layer)].enableHighlightsForAll(false); }

    protected:
        void customDispose() override;

    private:
        std::shared_ptr<kiln::BitmapData> bitmap_;
        std::vector<RenderableObjectsArray> layers_;
    };

} // namespace kiln
