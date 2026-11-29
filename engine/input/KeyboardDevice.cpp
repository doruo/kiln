#include "engine/input/KeyboardDevice.h"

namespace kiln {

    KeyboardDevice::KeyboardDevice(DisplayObject* eventSource) : source_(eventSource->weak_from_this()) {
        eventSource->addEventListener(KeyboardEvent::KEY_DOWN, this, &KeyboardDevice::onKeyDown);
        eventSource->addEventListener(KeyboardEvent::KEY_UP, this, &KeyboardDevice::onKeyUp);
    }

    KeyboardDevice::~KeyboardDevice() {
        if (auto source = source_.lock()) {
            source->removeEventListener(KeyboardEvent::KEY_DOWN, this, &KeyboardDevice::onKeyDown);
            source->removeEventListener(KeyboardEvent::KEY_UP, this, &KeyboardDevice::onKeyUp);
        }
    }

    void KeyboardDevice::update() {
        // A press is reported for one frame after the event.
        for (auto* table : {&pressed_, &released_})
            for (auto it = table->begin(); it != table->end();)
                it = --it->second < 0 ? table->erase(it) : std::next(it);
    }

    void KeyboardDevice::onKeyDown(KeyboardEvent& event) {
        down_.insert(event.keyCode);
        pressed_[event.keyCode] = kCheckDelay;
    }

    void KeyboardDevice::onKeyUp(KeyboardEvent& event) {
        down_.erase(event.keyCode);
        released_[event.keyCode] = kCheckDelay;
    }

} // namespace kiln
