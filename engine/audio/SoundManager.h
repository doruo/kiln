// SoundManager.h - plays library sounds by class name, with one volume per
// sound and one music track at a time.
#pragma once

#include "engine/audio/Sound.h"
#include "engine/core/Disposable.h"

#include <map>
#include <memory>
#include <set>
#include <string>

namespace kiln {

    /// All the channels of one library sound, sharing a volume.
    class SoundObject {
    public:
        explicit SoundObject(kiln::Sound* sound) : sound_(sound) {}

        [[nodiscard]] int playingCount() const { return static_cast<int>(channels_.size()); }
        [[nodiscard]] double volume() const { return transform_.volume; }

        std::shared_ptr<kiln::SoundChannel> play(double startTime = 0, int loops = 0);
        void setVolume(double volume);
        void setTransform(const kiln::SoundTransform& t);
        void stop();

    private:
        void onSoundComplete(kiln::Event& event);

        kiln::Sound* sound_;
        kiln::SoundTransform transform_;
        std::set<std::shared_ptr<kiln::SoundChannel>> channels_;
    };

    class SoundManager : public Disposable {
    public:
        SoundManager() = default;

        /// Volume applied on top of each sound's own.
        [[nodiscard]] double masterVolume() const { return masterVolume_; }
        void setMasterVolume(double value);

        [[nodiscard]] bool enabled() const { return enabled_; }
        void setEnabled(bool value);

        void setVolume(const std::string& soundClass, double volume);
        void setTransform(const std::string& soundClass, const kiln::SoundTransform& t);
        std::shared_ptr<kiln::SoundChannel> play(const std::string& soundClass, double startTime = 0,
                                                   int loops = 0);
        /// Starts a looping music, stopping the previous one.
        std::shared_ptr<kiln::SoundChannel> playMusic(const std::string& soundClass);
        void stopMusic();
        void stopSounds(); ///< Every sound but the music.

    protected:
        void customDispose() override;

    private:
        SoundObject* objectFor(const std::string& soundClass);

        std::map<std::string, std::unique_ptr<SoundObject>> sounds_;
        std::shared_ptr<kiln::SoundChannel> musicChannel_;
        SoundObject* music_ = nullptr;
        double masterVolume_ = 1;
        bool enabled_ = true;
    };

} // namespace kiln
