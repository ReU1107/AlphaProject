#pragma once
#include "EnumClassUtil.h"
#include <entt/entt.hpp>

namespace Alpha
{
    enum class EPropertyWidget
    {
        Auto,
        Input,
        Drag,
        Slider,
        SliderInput,
        Color,
        Combo,
        Angle,
        Checkbox,
    };

    enum class EPropertyFlags
    {
        None        = 0,
        ReadOnly    = 1 << 0,
        Hidden      = 1 << 1,
        Advanced    = 1 << 2,
    };

    EnumClassFlags(EPropertyFlags);

    struct PropertyMetadata
    {
        EPropertyWidget widget{ EPropertyWidget::Auto };
        EPropertyFlags flags{ EPropertyFlags::None };

        float min{ 0.0f };
        float max{ 0.0f };
        float step{ 0.1f };
    };

    struct ComponentMetadata
    {
        bool removable = true;
        bool visible_in_editor = true;
        const char* category = "General";
    };

    template<typename T>
    bool AddComponent(entt::registry& registry, entt::entity entity)
    {
        if (!registry.valid(entity))
            return false;

        if (registry.all_of<T>(entity))
            return false;

        registry.emplace<T>(entity);

        return true;
    }

}