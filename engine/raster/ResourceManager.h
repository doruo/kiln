// ResourceManager.h - the battle's picture library.
//
// It hands out the pre-rendered frames of library clips (getCachedData,
// through the AnimationMaker), their animation ranges (animTransitions: one
// Transition per labelled part of the clip), still pictures for the
// battlefield (createRasterObject) and small animated display objects for
// the HUD (createAnimation).
#pragma once

#include "engine/raster/AnimationMaker.h"
#include "engine/raster/RasterObject.h"
#include "engine/core/Tween.h"

#include "engine/display/DisplayObjectContainer.h"
#include "engine/display/Shape.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace kiln {

    class SpriteAnimation;

    /// A clip to load: its library class, the name it is known by (the class
    /// name if empty) and its scale.
    struct ClipDef {
        std::string libName;
        std::string id;
        double scale = 1;
        [[nodiscard]] const std::string& key() const { return id.empty() ? libName : id; }
    };

    /// A display object wrapped for the animation classes.
    class ImageView : public Disposable {
    public:
        /// Wraps `sprite`. The base radius defaults to its larger side.
        explicit ImageView(std::shared_ptr<kiln::Sprite> sprite = std::make_shared<kiln::Sprite>(), double baseRadius = 0);

        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& sprite() const { return sprite_; }
        [[nodiscard]] ImageView* parent() const { return parent_; }
        [[nodiscard]] double getX() const { return sprite_->x(); }
        [[nodiscard]] double getY() const { return sprite_->y(); }
        void setX(double x) { sprite_->setX(x); }
        void setY(double y) { sprite_->setY(y); }
        [[nodiscard]] bool isVisible() const { return sprite_->visible(); }
        void setVisible(bool visible) { sprite_->setVisible(visible); }
        [[nodiscard]] double baseRadius() const { return baseRadius_; }
        [[nodiscard]] double radius() const { return radius_; }
        /// Scales the sprite so that its base radius becomes `radius`.
        void setRadius(double radius);

        void addImage(ImageView& image);
        void addImage(SpriteAnimation& animation);
        void removeImage(ImageView& image);
        void removeImage(SpriteAnimation& animation);

    protected:
        void customDispose() override;

        std::shared_ptr<kiln::Sprite> sprite_;
        ImageView* parent_ = nullptr;
        double baseRadius_ = 0;
        double radius_ = 0;
    };

    /// An empty sprite to put images in.
    class View : public ImageView {};

    /// Shows the cached frames of a clip in a Bitmap.
    class CachedClipTarget : public ImageView, public ITweenTarget {
    public:
        CachedClipTarget(std::vector<std::shared_ptr<kiln::BitmapData>> frames, double dx, double dy, double baseRadius = 0);

        [[nodiscard]] kiln::Bitmap& bitmap() { return *bitmap_; }
        void setTweenValue(double frame) override; ///< 1-based frame
        [[nodiscard]] int tweenStart() const override { return 1; }
        [[nodiscard]] int tweenEnd() const override { return static_cast<int>(frames_.size()); }

    private:
        std::shared_ptr<kiln::Bitmap> bitmap_;
        std::vector<std::shared_ptr<kiln::BitmapData>> frames_;
        int frame_ = 1;
        int shownFrame_ = -1;
    };

    /// Plays a library clip directly.
    class MovieClipTarget : public ImageView, public ITweenTarget {
    public:
        MovieClipTarget(std::shared_ptr<kiln::MovieClip> movie, double baseRadius = 0);
        void setTweenValue(double frame) override;
        [[nodiscard]] int tweenStart() const override { return 1; }
        [[nodiscard]] int tweenEnd() const override;

    private:
        std::shared_ptr<kiln::MovieClip> movie_;
    };

    /// An animated display object: a frame tween on an ImageView.
    class SpriteAnimation : public TargetTween {
    public:
        template <typename Target>
        SpriteAnimation(std::shared_ptr<Target> target, double duration, int repeatCounter = -1, double delayBeforeStart = 0,
                        bool disposeAfterFinish = false)
            : image_(target) {
            TargetTween::init(target.get(), duration, repeatCounter, delayBeforeStart, disposeAfterFinish);
        }

        [[nodiscard]] ImageView& image() { return *image_; }               ///< image,
        void restartAt(int repeatCount = -1, double timePosition = 0) { restart(repeatCount, timePosition); }
        void play() { setRunning(true); }
        void stop() { setRunning(false); }
        [[nodiscard]] double duration() const { return transition_.mscDuration / 1000; }
        void setDuration(double seconds) { transition_.mscDuration = seconds * 1000; }

    protected:
        void customDispose() override;

    private:
        std::shared_ptr<ImageView> image_;
    };

    class ResourceManager : public UpdatableObject {
    public:
        explicit ResourceManager(int fps = 30);

        /// One Transition per labelled section of a clip. The last one runs to
        /// the end.
        static std::vector<Transition> transitionsOf(kiln::MovieClip& movie, int fps);

        [[nodiscard]] AnimationMaker& maker() { return *maker_; }
        std::shared_ptr<CachedData> getCachedData(const std::string& key) { return maker_->getCachedData(key); }
        /// The animation ranges of a clip registered with registerTransitions.
        [[nodiscard]] const std::vector<Transition>& animTransitions(const std::string& key);
        [[nodiscard]] bool hasTransitions(const std::string& key) const { return transitions_.contains(key); }

        /// Registers clips to render, with their scale and radius.
        void prepareClips(const std::vector<ClipDef>& clips);

        /// Computes the animation ranges of clips.
        void registerTransitions(const std::vector<ClipDef>& clips);

        /// Starts rendering. The signal fires when done.
        virtual kiln::Signal<>& startLoadRes() { return maker_->signalFinish; }

        /// A still picture of a clip, from its cached frames if any.
        std::shared_ptr<RasterObject> createRasterObject(const std::string& imageId, double x = 0, double y = 0,
                                                         int animFrameNum = 0);
        /// An animated display object playing a clip.
        std::shared_ptr<SpriteAnimation> createAnimation(const std::string& key);

        void update(double timeElapsed) override;

    protected:
        void customDispose() override;

        /// Registers a clip and its ranges.
        void registerClip(const std::string& key, std::shared_ptr<kiln::MovieClip> movie);

        std::unique_ptr<AnimationMaker> maker_;
        int fps_;
        std::map<std::string, std::vector<Transition>> transitions_;
        std::map<std::string, std::vector<Transition>> clips_;
    };

} // namespace kiln
