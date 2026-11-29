// RasterObject.h - a picture copied into a bitmap at a position.
//
// The battlefield is not made of display objects: every frame, each visible
// thing copies its current picture into the 800x600 battlefield bitmap
// (see RasterGraphicLayer). A RasterObject is the simplest such thing: one
// BitmapData with an anchor point.
#pragma once

#include "engine/core/Disposable.h"

#include "engine/display/BitmapData.h"

#include <memory>
#include <optional>

namespace kiln {
    class DisplayObject;
}

namespace kiln {

    /// Something that paints itself into a bitmap.
    class IRasterDrawable {
    public:
        virtual ~IRasterDrawable() = default;

        /// Copies the picture into `place`, offset by (x, y). The y position is
        /// multiplied by `yScale` (the battlefield is stored twice as tall as
        /// it is shown). A color transform tints the copy.
        virtual void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                            const kiln::ColorTransform* color = nullptr) = 0;
    };

    class RasterObject : public Disposable, public IRasterDrawable {
    public:
        /// `anchorX/Y`: the pixel of the bitmap placed at (x, y).
        RasterObject(std::shared_ptr<kiln::BitmapData> bitmap, double x, double y, double anchorX = 0, double anchorY = 0,
                     std::optional<kiln::PixelBox> subImage = std::nullopt);

        /// Renders a display object into a new RasterObject placed at (x, y).
        static std::shared_ptr<RasterObject> fromDisplayObject(kiln::DisplayObject& source, double x, double y);

        [[nodiscard]] const kiln::PixelBox& subImage() const { return subImage_; }
        [[nodiscard]] const std::shared_ptr<kiln::BitmapData>& bitmapData() const { return bitmap_; }
        void setBitmapData(std::shared_ptr<kiln::BitmapData> bitmap) { bitmap_ = std::move(bitmap); }
        [[nodiscard]] double anchorX() const { return anchorX_; }
        [[nodiscard]] double anchorY() const { return anchorY_; }
        void setAnchorX(double value) { anchorX_ = value; }
        void setAnchorY(double value) { anchorY_ = value; }

        double x = 0;
        double y = 0;

        void drawTo(kiln::BitmapData& place, double offsetX = 0, double offsetY = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;
        /// Is there a non-black pixel at (px, py)?.
        [[nodiscard]] bool hitTest(double px, double py) const;
        [[nodiscard]] std::shared_ptr<RasterObject> clone() const;

    protected:
        void customDispose() override { bitmap_.reset(); }

    private:
        kiln::PixelBox subImage_;
        std::shared_ptr<kiln::BitmapData> bitmap_;
        double anchorX_ = 0;
        double anchorY_ = 0;
    };

} // namespace kiln
