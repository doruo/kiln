// MouseDevice.h - polled mouse state.
//
// Listens to the mouse events reaching a display object (they bubble up
// from whatever is under the cursor) and answers, during the frame after
// the event, "was the button pressed, released or clicked, did it move?".
#pragma once

#include "engine/display/DisplayObject.h"

namespace kiln {

    class MouseDevice {
    public:
        explicit MouseDevice(DisplayObject* eventSource);
        ~MouseDevice();
        MouseDevice(const MouseDevice&) = delete;
        MouseDevice& operator=(const MouseDevice&) = delete;

        /// Mouse position in the source object's space.
        [[nodiscard]] double x() const;
        [[nodiscard]] double y() const;

        /// Forgets the events not reported yet.
        void reset();

        /// Call once per frame, after the events of the frame.
        void update();

        [[nodiscard]] bool buttonIsDown() const { return buttonDown_; }
        [[nodiscard]] bool buttonWasPressed() const { return pressedCountdown_ == 0; }
        [[nodiscard]] bool buttonWasReleased() const { return releasedCountdown_ == 0; }
        [[nodiscard]] bool wasMoved() const { return movedCountdown_ == 0; }
        [[nodiscard]] bool buttonWasClicked() const { return clickedCountdown_ == 0; }
        [[nodiscard]] bool buttonWasDoubleClicked() const { return doubleClickedCountdown_ == 0; }

    private:
        static constexpr int kCheckDelay = 1;

        void onMouseDown(MouseEvent&);
        void onMouseUp(MouseEvent&);
        void onMouseMove(MouseEvent&) { movedCountdown_ = kCheckDelay; }
        void onClick(MouseEvent&) { clickedCountdown_ = kCheckDelay; }
        void onDoubleClick(MouseEvent&) { doubleClickedCountdown_ = kCheckDelay; }

        std::weak_ptr<DisplayObject> source_;
        bool buttonDown_ = false;

        // Frames since the event, counted down from kCheckDelay. 0 means "this frame".
        int pressedCountdown_ = -1, releasedCountdown_ = -1, movedCountdown_ = -1, clickedCountdown_ = -1,
            doubleClickedCountdown_ = -1;
    };

} // namespace kiln
