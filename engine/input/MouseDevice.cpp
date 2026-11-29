#include "engine/input/MouseDevice.h"

namespace kiln {

    MouseDevice::MouseDevice(DisplayObject* eventSource) : source_(eventSource->weak_from_this()) {
        eventSource->addEventListener(MouseEvent::MOUSE_DOWN, this, &MouseDevice::onMouseDown);
        eventSource->addEventListener(MouseEvent::MOUSE_UP, this, &MouseDevice::onMouseUp);
        eventSource->addEventListener(MouseEvent::MOUSE_MOVE, this, &MouseDevice::onMouseMove);
        eventSource->addEventListener(MouseEvent::CLICK, this, &MouseDevice::onClick);
        eventSource->addEventListener(MouseEvent::DOUBLE_CLICK, this, &MouseDevice::onDoubleClick);
    }

    MouseDevice::~MouseDevice() {
        auto source = source_.lock();

        if (!source)
            return;

        source->removeEventListener(MouseEvent::MOUSE_DOWN, this, &MouseDevice::onMouseDown);
        source->removeEventListener(MouseEvent::MOUSE_UP, this, &MouseDevice::onMouseUp);
        source->removeEventListener(MouseEvent::MOUSE_MOVE, this, &MouseDevice::onMouseMove);
        source->removeEventListener(MouseEvent::CLICK, this, &MouseDevice::onClick);
        source->removeEventListener(MouseEvent::DOUBLE_CLICK, this, &MouseDevice::onDoubleClick);
    }

    double MouseDevice::x() const {
        auto source = source_.lock();
        return source ? source->mouseX() : 0;
    }

    double MouseDevice::y() const {
        auto source = source_.lock();
        return source ? source->mouseY() : 0;
    }

    void MouseDevice::reset() {
        pressedCountdown_ = releasedCountdown_ = movedCountdown_ = clickedCountdown_ = doubleClickedCountdown_ = -1;
    }

    void MouseDevice::update() {
        for (int* countdown : {&pressedCountdown_, &releasedCountdown_, &movedCountdown_, &clickedCountdown_,
                               &doubleClickedCountdown_})
            --*countdown;
    }

    void MouseDevice::onMouseDown(MouseEvent&) {
        buttonDown_ = true;
        pressedCountdown_ = kCheckDelay;
    }

    void MouseDevice::onMouseUp(MouseEvent&) {
        buttonDown_ = false;
        releasedCountdown_ = kCheckDelay;
    }

} // namespace kiln
