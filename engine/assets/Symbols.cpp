#include "engine/assets/Symbols.h"

#include "engine/platform/Application.h"

#include <stdexcept>
#include <string>

namespace kiln::symbols {

    namespace {
        std::function<bool(std::string_view)> isStillClass;
    } // namespace

    void setStillClasses(std::function<bool(std::string_view className)> isStill) { isStillClass = std::move(isStill); }

    bool exists(std::string_view className) {
        return Application::instance().library().findClass(std::string(className)).has_value();
    }

    std::shared_ptr<MovieClip> create(std::string_view className) {
        Library& library = Application::instance().library();
        const auto id = library.findClass(std::string(className));
        if (!id)
            throw std::runtime_error("no library symbol named " + std::string(className));

        auto clip = std::dynamic_pointer_cast<MovieClip>(createDisplayObject(library, *id));
        if (!clip)
            throw std::runtime_error(std::string(className) + " is not a sprite symbol");

        if (isStillClass && isStillClass(className))
            clip->stop();

        return clip;
    }

    bool isInstance(const DisplayObject& object, std::string_view className) {
        const auto* clip = dynamic_cast<const MovieClip*>(&object);
        if (clip == nullptr)
            return false;

        const auto id = Application::instance().library().findClass(std::string(className));
        return id && *id == clip->spriteId();
    }

    void setHtmlText(const DisplayObject& parent, std::string_view path, const std::string& html) {
        if (auto* field = find<TextField>(parent, path))
            field->setHtmlText(html);
    }

} // namespace kiln::symbols
