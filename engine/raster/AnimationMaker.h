// AnimationMaker.h - renders library clips into bitmaps, frame by frame,
// and keeps them.
//
// Copying pre-rendered pictures is how the original keeps hundreds of
// animated soldiers fast. A clip is registered (prepare), then rendered a
// few frames at a time on ENTER_FRAME within a time budget, or all at once
// the first time someone asks for it (getCachedData).
#pragma once

#include "engine/core/Disposable.h"
#include "engine/core/Signal.h"

#include "engine/display/BitmapData.h"
#include "engine/display/MovieClip.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace kiln {
    class Sprite;
    class Event;
}

namespace kiln {

    /// The frames of a rendered clip.
    class CachedData : public Disposable {
    public:
        std::vector<std::shared_ptr<kiln::BitmapData>> bitmapData;
        double offsetX = 0; ///< Left of the clip's bounds, scaled.
        double offsetY = 0; ///< Top of the clip's bounds, scaled.
        double radius = 0;

    protected:
        void customDispose() override { bitmapData.clear(); }
    };

    class AnimationMaker : public UpdatableObject {
    public:
        /// Name of the invisible child giving a clip's size.
        static constexpr const char* BORDER_NAME = "border";

        /// `maxCacheTime`: milliseconds of rendering per frame.
        explicit AnimationMaker(double maxCacheTime = 1000);

        /// Off for reproducible runs, where the rendering must not depend on
        /// the speed of the machine.
        static inline bool timeLimited = true;

        /// Dispatched once everything registered is rendered.
        kiln::Signal<> signalFinish;

        /// Half the larger side of the clip's "border" child, or of the clip. Hides the border.
        static double radiusOf(kiln::MovieClip& movie);

        /// The frames of a clip, rendering it now if needed.
        std::shared_ptr<CachedData> getCachedData(const std::string& key);

        /// Registers a clip to render. Without
        /// `bounds`, the union of the bounds of all its frames is used.
        void prepare(const std::string& key, std::shared_ptr<kiln::MovieClip> movie,
                     std::optional<kiln::Rectangle> bounds = std::nullopt, double radius = 0);
        void prepareIfNew(const std::string& key, std::shared_ptr<kiln::MovieClip> movie);

        /// Frames rendered / frames registered.
        [[nodiscard]] double getProgress() const { return static_cast<double>(framesDone_) / framesTotal_; }

    protected:
        void customDispose() override;

    private:
        /// A clip being rendered.
        struct Pending {
            std::shared_ptr<kiln::MovieClip> movie;
            kiln::Rectangle bounds;
            std::vector<std::shared_ptr<kiln::BitmapData>> frames;
            double radius = 0;
            bool done = false;
        };

        struct Entry {
            std::unique_ptr<Pending> pending;
            std::shared_ptr<CachedData> cached;
        };

        void prepareClass(const std::string& key);

        /// Renders frames of a clip, at most `maxCacheTime` ms (-1: all).
        void cache(const std::string& key, double maxCacheTime = -1);

        /// Advances a clip and its sub-clips by one frame, the way the original
        /// emulates playback while rendering.
        void stepClip(kiln::MovieClip& movie);
        void gotoClipFrame(kiln::MovieClip& movie, int frame);
        void onEnterFrame(kiln::Event& event);

        std::map<std::string, Entry> entries_;
        double maxCacheTime_;
        std::shared_ptr<kiln::Sprite> ticker_; ///< Receives ENTER_FRAME.
        int framesDone_ = 1;
        int framesTotal_ = 1;
        double batchStart_ = 0;

        /// The frame counters the original stored on each clip (the `_frame`
        /// dynamic property), by clip.
        std::map<const kiln::MovieClip*, std::pair<std::weak_ptr<kiln::DisplayObject>, int>> clipFrames_;
    };

} // namespace kiln
