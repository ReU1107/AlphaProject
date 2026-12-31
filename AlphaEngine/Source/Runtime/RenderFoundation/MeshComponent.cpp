#include "MeshComponent.h"

#include <entt/entt.hpp>
#include "Core/Reflection.h"


namespace
{
    using namespace Alpha;
    using namespace Alpha::RenderFoundation;

    const bool registered_mesh_component = []()
    {
        entt::meta_factory<MeshComponent>{}
        .type("MeshComponent")
            .func<&AddComponent<MeshComponent>>("AddComponent")

            .data<&MeshComponent::visible>("Visible")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::Checkbox,
                }
            );

        return true;
    }();
}
