// Disposable.h - explicit end of life, and per-frame updates.
//
// In the original, dispose() releases what the object holds and announces
// it with a signal. The garbage collector frees the memory later. Here,
// dispose() does the same, and memory is freed when the last shared_ptr
// goes away, but never before the next frame: dispose() puts the object in
// the trash (Trash.h), because disposed objects are often still running.
#pragma once

#include "engine/core/Signal.h"

#include <memory>

namespace kiln {

    class Disposable : public std::enable_shared_from_this<Disposable> {
    public:
        Disposable() = default;
        virtual ~Disposable() = default;
        Disposable(const Disposable&) = delete;
        Disposable& operator=(const Disposable&) = delete;

        /// Runs preDispose(), marks the object, tells the listeners, then runs
        /// customDispose(). Calling it again does nothing.
        void dispose();

        [[nodiscard]] bool isDisposed() const { return disposed_; }
        /// Dispatched with the object being disposed.
        [[nodiscard]] kiln::Signal<Disposable*>& signalDisposed() { return signalDisposed_; }

    protected:
        virtual void preDispose() {}
        virtual void customDispose() {}

        bool disposed_ = false;

    private:
        kiln::Signal<Disposable*> signalDisposed_;
    };

    /// A Disposable that is updated every frame and can be paused. It counts
    /// the time it has been running.
    class UpdatableObject : public Disposable {
    public:
        [[nodiscard]] bool isPaused() const { return paused_; }
        [[nodiscard]] double lifetime() const { return lifetime_; }
        virtual void pause() { paused_ = true; }
        virtual void resume() { paused_ = false; }

        /// Override and call the base version: it does nothing while paused or
        /// disposed, else adds `timeElapsed` to the lifetime.
        virtual void update(double timeElapsed);

    protected:
        double lifetime_ = 0;
        bool paused_ = false;
    };

} // namespace kiln
