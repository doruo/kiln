// RasterAnimation.h - an animation made of pre-rendered frames.
//
// A RasterAnimation is a tween over frame numbers: its Transition says which
// frames to play (x0 .. x0+dx) and in how long. Each update moves to the
// current frame, and drawTo copies that frame into the battlefield.
#pragma once

#include "engine/raster/AnimationMaker.h"
#include "engine/raster/RasterObject.h"
#include "engine/core/Tween.h"

#include <memory>
#include <string>
#include <vector>

namespace kiln {

    class ResourceManager;

    class RasterAnimation : public TargetTween, public ITweenTarget, public IRasterDrawable {
    public:
        RasterAnimation(std::shared_ptr<CachedData> frames, const Transition& transition, double x = 0, double y = 0,
                        double delayBeforeStart = 0, int repeatCounter = -1);

        [[nodiscard]] int currentFrame() const { return frame_; }
        /// Switches to another frame range.
        void setTransition(const Transition& transition, int repeatCounter = -1, double startTime = 0);
        [[nodiscard]] RasterObject& rasterObject() { return *raster_; }
        [[nodiscard]] Transition& transition() { return transition_; } ///< , writable

        double getX() const { return raster_->x; }
        double getY() const { return raster_->y; }
        void setX(double x) { raster_->x = x; }
        void setY(double y) { raster_->y = y; }

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;

        // ITweenTarget
        void setTweenValue(double frame) override { frame_ = static_cast<int>(frame); }
        [[nodiscard]] int tweenStart() const override { return startFrame_; }
        [[nodiscard]] int tweenEnd() const override { return endFrame_; }

    protected:
        void customDispose() override;

        int startFrame_ = 0;
        int endFrame_ = 0;
        int frame_ = 0;
        std::shared_ptr<CachedData> frames_;
        std::shared_ptr<RasterObject> raster_;
    };

    /// Builds animation names from a base name and a number.
    class INameModifier {
    public:
        virtual ~INameModifier() = default;
        [[nodiscard]] virtual int count() const = 0;
        [[nodiscard]] virtual std::string name(const std::string& base, int index) const = 0;
    };

    /// The animations of one unit facing one direction: walk, die, attacks....
    class UnitAnimation : public Disposable {
    public:
        UnitAnimation(ResourceManager& resources, const std::string& animId, const INameModifier& names);

        [[nodiscard]] RasterAnimation& current() { return *animations_[static_cast<std::size_t>(current_)]; }
        [[nodiscard]] int count() const { return static_cast<int>(animations_.size()); }
        [[nodiscard]] int currentIndex() const { return current_; }
        void setCurrentIndex(int index) { current_ = index; }
        [[nodiscard]] RasterAnimation& animation(int index) { return *animations_[static_cast<std::size_t>(index)]; }
        [[nodiscard]] double speedFactor() const { return speed_; }
        /// Plays every animation faster or slower.
        void setSpeedFactor(double factor);

    protected:
        void customDispose() override;

    private:
        std::vector<std::shared_ptr<RasterAnimation>> animations_;
        std::vector<Transition> baseTransitions_;
        int current_ = 0;
        double speed_ = 1;
    };

} // namespace kiln
