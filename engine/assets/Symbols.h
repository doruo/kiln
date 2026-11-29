// Symbols.h - library symbols by linkage class name, and named children.
//
// In AS3, `new scrTitleClass()` instantiates a symbol exported from the
// Flash library, and `screen.butStart` (or `screen["butStart"]`) reaches a
// child placed on its timeline with that instance name. The same in C++
//
//     auto screen = symbols::create("scrTitleClass");
//     auto* start = symbols::child<MovieClip>(*screen, "butStart");
//     auto* label = symbols::find<TextField>(*screen, "mcMessage.txtName");
#pragma once

#include "engine/display/MovieClip.h"
#include "engine/display/TextField.h"

#include <functional>
#include <memory>
#include <string_view>

namespace kiln::symbols {

    /// Instantiates a library symbol by class name. Throws if it doesn't exist.
    /// Still classes (see setStillClasses) are stopped on their first frame.
    std::shared_ptr<MovieClip> create(std::string_view className);

    /// True if the library exports this class name.
    bool exists(std::string_view className);

    /// A direct child by instance name, of the requested type (nullptr if
    /// missing or of another type).
    template <typename T = MovieClip>
    T* child(const DisplayObject* parent, std::string_view name) {
        const auto* container = dynamic_cast<const DisplayObjectContainer*>(parent);
        return container ? dynamic_cast<T*>(container->getChildByName(name)) : nullptr;
    }

    template <typename T = MovieClip>
    T* child(const DisplayObject& parent, std::string_view name) {
        return child<T>(&parent, name);
    }

    /// A descendant by dotted path ("mcMessage.icon").
    template <typename T = MovieClip>
    T* find(const DisplayObject* parent, std::string_view path) {
        const DisplayObject* current = parent;
        while (current != nullptr) {
            const std::size_t dot = path.find('.');
            if (dot == std::string_view::npos)
                return child<T>(current, path);

            current = child<DisplayObject>(current, path.substr(0, dot));
            path.remove_prefix(dot + 1);
        }

        return nullptr;
    }

    template <typename T = MovieClip>
    T* find(const DisplayObject& parent, std::string_view path) {
        return find<T>(&parent, path);
    }

    /// AS3 `object is ClassName` for library classes. True when `object` was
    /// created from that library symbol.
    bool isInstance(const DisplayObject& object, std::string_view className);

    /// Sets the htmlText of a text field found by path, if it exists.
    void setHtmlText(const DisplayObject& parent, std::string_view path, const std::string& html);

    /// Tells which classes only ever show their first frame. In AS3 they
    /// extend Sprite rather than MovieClip, which the SWF does not record.
    void setStillClasses(std::function<bool(std::string_view className)> isStill);

} // namespace kiln::symbols
