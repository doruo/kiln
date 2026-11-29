// Tween.h - value animations over time.
//
//   Transition  an easing function with a start value, a change and a
//               duration
//   Tween       plays a Transition when updated, after an optional delay,
//               possibly several times
//   TargetTween a Tween that pushes its value into an ITweenTarget
#pragma once

#include "engine/core/Disposable.h"

#include <functional>

namespace kiln {

    /// Easing: (time, begin, change, duration) -> value.
    using Easing = double (*)(double t, double b, double c, double d);

    namespace easing {
        double linear(double t, double b, double c, double d);
        double sineIn(double t, double b, double c, double d);
        double sineOut(double t, double b, double c, double d);
        double sineInOut(double t, double b, double c, double d);
        double quadIn(double t, double b, double c, double d);
        double quadOut(double t, double b, double c, double d);
        double quadInOut(double t, double b, double c, double d);
        double cubicIn(double t, double b, double c, double d);
        double cubicOut(double t, double b, double c, double d);
        double cubicInOut(double t, double b, double c, double d);
        double quartIn(double t, double b, double c, double d);
        double quartOut(double t, double b, double c, double d);
        double quartInOut(double t, double b, double c, double d);
        double quintIn(double t, double b, double c, double d);
        double quintOut(double t, double b, double c, double d);
        double quintInOut(double t, double b, double c, double d);
        double expoIn(double t, double b, double c, double d);
        double expoOut(double t, double b, double c, double d);
        double expoInOut(double t, double b, double c, double d);
        double backIn(double t, double b, double c, double d);
        double backOut(double t, double b, double c, double d);
        double backInOut(double t, double b, double c, double d);
        double bounceOut(double t, double b, double c, double d);
        double elasticIn(double t, double b, double c, double d);
        double elasticOut(double t, double b, double c, double d);
        double elasticInOut(double t, double b, double c, double d);
    } // namespace easing

    struct Transition {
        Transition() = default;

        /// `duration` in seconds. Times are kept in milliseconds like the original.
        Transition(Easing function, double from, double to, double duration)
            : easing(function), x0(from), dx(to - from), mscDuration(duration * 1000) {}

        Easing easing = easing::linear;
        double x0 = 0;
        double dx = 0;
        double mscDuration = 0;

        /// Value at `milliseconds`.
        [[nodiscard]] double valueAt(double milliseconds) const { return easing(milliseconds, x0, dx, mscDuration); }
    };

    class Tween : public UpdatableObject {
    public:
        Tween() = default;
        explicit Tween(Transition transition, double delayBeforeStart = 0, bool disposeAfterFinish = true,
                       int repeatCounter = 1) {
            init(transition, delayBeforeStart, disposeAfterFinish, repeatCounter);
        }

        kiln::Signal<Tween*> signalStart;
        kiln::Signal<Tween*> signalUpdate;
        kiln::Signal<Tween*> signalFinish;

        Tween& init(Transition transition, double delayBeforeStart = 0, bool disposeAfterFinish = true,
                    int repeatCounter = 1);
        /// Restarts with a repeat count, from `startTime` seconds.
        void restart(int repeatCounter, double startTime = 0);

        [[nodiscard]] double value() const { return value_; }
        [[nodiscard]] double elapsedMs() const { return elapsedMs_; }
        [[nodiscard]] bool finished() const { return finished_; }
        [[nodiscard]] bool running() const { return running_; }
        void setRunning(bool running) { running_ = running; }
        [[nodiscard]] int repeatCounter() const { return repeatCounter_; }
        [[nodiscard]] const Transition& transition() const { return transition_; }
        void setDelay(double seconds) { delay_ = seconds; }
        void setDisposeAfterFinish(bool value) { disposeAfterFinish_ = value; }

        void update(double timeElapsed) override;

    protected:
        void customDispose() override;
        virtual void startTween() {}
        virtual void processTween() { value_ = transition_.valueAt(elapsedMs_); }
        virtual void finishTween() { value_ = transition_.x0 + transition_.dx; }

        Transition transition_;
        double value_ = 0;
        double elapsedMs_ = 0;
        double delay_ = 0;
        bool finished_ = false;
        bool disposeAfterFinish_ = true;
        int repeatCounter_ = 1;
        bool running_ = true;
    };

    /// Something a TargetTween animates.
    class ITweenTarget {
    public:
        virtual ~ITweenTarget() = default;
        virtual void setTweenValue(double value) = 0;
        [[nodiscard]] virtual int tweenStart() const = 0;
        [[nodiscard]] virtual int tweenEnd() const = 0;
    };

    class TargetTween : public Tween {
    public:
        TargetTween() = default;
        TargetTween(ITweenTarget* target, double duration, int repeatCounter = -1, double delayBeforeStart = 0,
                    bool disposeAfterFinish = true) {
            init(target, duration, repeatCounter, delayBeforeStart, disposeAfterFinish);
        }

        TargetTween& init(ITweenTarget* target, double duration, int repeatCounter = -1, double delayBeforeStart = 0,
                          bool disposeAfterFinish = true);

    protected:
        void processTween() override;
        void finishTween() override;

    private:
        ITweenTarget* target_ = nullptr;
    };

} // namespace kiln
