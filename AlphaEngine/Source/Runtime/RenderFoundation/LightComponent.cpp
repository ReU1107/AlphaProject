#include "LightComponent.h"
#include "Core/Math/MathUtil.h"

#include <entt/entt.hpp>
#include "Core/Reflection.h"


namespace
{

	using namespace Alpha;
	using namespace Alpha::RenderFoundation;

    const bool registered_light_component = []()
    {
        entt::meta_factory<ELightType>{}
        .type("ELightType")
            .data<ELightType::Point>("Point")
            .data<ELightType::Spot>("Spot")
            .data<ELightType::Directional>("Directional");

        entt::meta_factory<LightComponent>{}
        .type("LightComponent")
            .func<&AddComponent<LightComponent>>("AddComponent")

            .data<&LightComponent::SetColor,&LightComponent::GetColor>("Color")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::Color,
                }
            )
            .data<&LightComponent::type>("Type")

            .data<&LightComponent::SetIntensity,&LightComponent::GetIntensity>("Intensity")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::SliderInput,
					.min = 0.0f,
					.max = 100.0f,
                    .step = 1.0f,
                }
            )

            .data<&LightComponent::SetRadius, &LightComponent::GetRadius>("Radius")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::SliderInput,
                    .min = 0.0f,
                    .max = 1000.0f,
                    .step = 1.0f,
                }
            )

            .data<&LightComponent::SetInnerConeDegree, &LightComponent::GetInnerConeDegree>("InnerConeAngle")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::SliderInput,
                    .min = 0.0f,
                    .max = 180.0f,
                    .step = 1.0f,
                }
            )

            .data<&LightComponent::SetOuterConeDegree, &LightComponent::GetOuterConeDegree>("OuterConeAngle")
            .custom<PropertyMetadata>(
                PropertyMetadata{
                    .widget = EPropertyWidget::SliderInput,
                    .min = 0.0f,
                    .max = 180.0f,
                    .step = 1.0f,
                }
            );
        return true;
    }();
}

namespace Alpha::RenderFoundation
{
    void LightComponent::SetSpotAngleDegree(float inner_cone, float outer_cone)
    {
		SetSpotAngleRadian(ConvertDegreeToRadian(inner_cone), ConvertDegreeToRadian(outer_cone));
    }

    void LightComponent::SetInnerConeDegree(float degree)
    {
        const float outer = GetOuterConeDegree();

        degree = std::clamp(degree, 0.0f, outer);

        SetSpotAngleDegree(degree, outer);
    }

    void LightComponent::SetOuterConeDegree(float degree)
    {
        const float inner = GetInnerConeDegree();

        degree = std::clamp(degree, inner, 180.0f);

        SetSpotAngleDegree(inner, degree);
    }

    void LightComponent::SetSpotAngleRadian(float inner_cone, float outer_cone)
    {
        m_inner_cone = Cos(inner_cone * 0.5f);
        m_outer_cone = Cos(outer_cone * 0.5f);
    }

    float LightComponent::GetInnerConeDegree() const
    {
        float half_angle_radian = ACos(m_inner_cone);
        float full_angle_radian = half_angle_radian * 2.0f;
        return ConvertRadianToDegree(full_angle_radian);
    }

    float LightComponent::GetOuterConeDegree() const
    {
        float half_angle_radian = ACos(m_outer_cone);
        float full_angle_radian = half_angle_radian * 2.0f;
        return ConvertRadianToDegree(full_angle_radian);
    }
}