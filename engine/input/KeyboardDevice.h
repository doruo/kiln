// KeyboardDevice.h - polled keyboard state.
//
// Listens to key events on a display object and answers, during the frame
// after the event, "is this key down, was it just pressed or released?".
#pragma once

#include "engine/display/DisplayObject.h"

#include <map>
#include <set>

namespace kiln {

    class KeyboardDevice {
    public:
        explicit KeyboardDevice(DisplayObject* eventSource);
        ~KeyboardDevice();
        KeyboardDevice(const KeyboardDevice&) = delete;
        KeyboardDevice& operator=(const KeyboardDevice&) = delete;

        /// Call once per frame, after the events of the frame.
        void update();

        [[nodiscard]] bool isKeyDown(unsigned keyCode) const { return down_.contains(keyCode); }
        [[nodiscard]] bool wasKeyPressed(unsigned keyCode) const { return pressed_.contains(keyCode); }
        [[nodiscard]] bool wasKeyReleased(unsigned keyCode) const { return released_.contains(keyCode); }

    private:
        static constexpr int kCheckDelay = 1;

        void onKeyDown(KeyboardEvent& event);
        void onKeyUp(KeyboardEvent& event);

        std::weak_ptr<DisplayObject> source_;
        std::set<unsigned> down_;
        std::map<unsigned, int> pressed_;  ///< key -> frames left to report it
        std::map<unsigned, int> released_;
    };

} // namespace kiln
