#include "FogVolumeComponent.h"
#include "Core/Math/MathUtil.h"
#include "Core/Math/MathF.h"

#include <entt/entt.hpp>
#include "Core/Reflection.h"


namespace
{

    using namespace Alpha;
    using namespace Alpha::RenderFoundation;

    const bool registered_fog_volume_component = []()
    {
        entt::meta_factory<EFogVolumeBlendMode>{}
        .type("EFogVolumeBlendMode")
            .data<EFogVolumeBlendMode::Add>("Add")
            .data<EFogVolumeBlendMode::Subtract>("Subtract")
            .data<EFogVolumeBlendMode::Override>("Override");

        entt::meta_factory<FogVolumeComponent>{}
        .type("FogVolumeComponent")
            .func<&AddComponent<FogVolumeComponent>>("AddComponent")

            .data<&FogVolumeComponent::SetSize, &FogVolumeComponent::GetSize>("Size")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::Input,
                }
            )

            .data<&FogVolumeComponent::SetColor, &FogVolumeComponent::GetColor>("Color")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::Color,
                }
            )

            .data<&FogVolumeComponent::SetDensity, &FogVolumeComponent::GetDensity>("Density")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::Drag,
                    .min = 0.0f,
                    .max = 2.0f,
                    .step = 0.001f,
                }
            )

            .data<&FogVolumeComponent::SetAnisotropy, &FogVolumeComponent::GetAnisotropy>("Anisotropy")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::SliderInput,
                    .min = -0.99f,
                    .max = 0.99f,
                    .step = 0.01f,
                }
            )

            .data<&FogVolumeComponent::SetAbsorption, &FogVolumeComponent::GetAbsorption>("Absorption")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::Drag,
                    .min = 0.0f,
                    .max = 5.0f,
                    .step = 0.01f,
                }
            )

            .data<&FogVolumeComponent::SetScattering, &FogVolumeComponent::GetScattering>("Scattering")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::Drag,
                    .min = 0.0f,
                    .max = 5.0f,
                    .step = 0.01f,
                }
            )

            .data<&FogVolumeComponent::SetBlendWeight, &FogVolumeComponent::GetBlendWeight>("BlendWeight")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::SliderInput,
                    .min = 0.0f,
                    .max = 1.0f,
                    .step = 0.01f,
                }
            )

            .data<&FogVolumeComponent::SetFalloff, &FogVolumeComponent::GetFalloff>("Falloff")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::SliderInput,
                    .min = 0.0f,
                    .max = 1.0f,
                    .step = 0.01f,
                }
            )

            .data<&FogVolumeComponent::SetBlendMode, &FogVolumeComponent::GetBlendMode>("BlendMode")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::Combo,
                }
            );

        return true;
    }();
}

namespace Alpha::RenderFoundation
{
	AxisAlignedBoundingBox FogVolumeComponent::GetAABB() const
	{
		Vector3 half_size = GetSize() * 0.5f;
		AxisAlignedBoundingBox aabb = {};
		aabb.min = Vector3::Zero - half_size;
		aabb.max = Vector3::Zero + half_size;

		return aabb;
	}

}