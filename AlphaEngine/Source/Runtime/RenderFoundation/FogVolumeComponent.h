#pragma once
#include "Core/Common.h"
#include "Core/Math/AxisAlignedBoundingBox.h"

namespace Alpha::RenderFoundation
{
    enum class EFogVolumeBlendMode : UInt32
    {
        Add,
        Subtract,
        Override
    };

    struct FogVolumeComponent
    {
    private:
        float3 m_color{ 0.85f, 0.90f, 0.95f };
        float3 m_volume_size{ 60.0f, 45.0f, 50.0f };

        float m_density{ 0.12f };
        float m_anisotropy{ 0.0f };
        float m_absorption{ 0.0f };
        float m_scattering{ 1.0f };

        float m_blend_weight{ 1.0f };
        float m_falloff{ 0.0f };

        EFogVolumeBlendMode m_blend_mode{ EFogVolumeBlendMode::Add };

    public:
        void SetColor(const float3& color) { m_color = color; }
        float3 GetColor() const { return m_color; }

        void SetSize(const float3& size) { m_volume_size = size; }
        const float3& GetSize() const { return m_volume_size; }

        void SetDensity(float density) { m_density = density; }
        float GetDensity() const { return m_density; }

        void SetAnisotropy(float anisotropy) { m_anisotropy = anisotropy; }
        float GetAnisotropy() const { return m_anisotropy; }

        void SetAbsorption(float absorption) { m_absorption = absorption; }
        float GetAbsorption() const { return m_absorption; }

        void SetScattering(float scattering) { m_scattering = scattering; }
        float GetScattering() const { return m_scattering; }

        void SetBlendWeight(float weight) { m_blend_weight = weight; }
        float GetBlendWeight() const { return m_blend_weight; }

        void SetFalloff(float falloff) { m_falloff = falloff; }
        float GetFalloff() const { return m_falloff; }

        void SetBlendMode(EFogVolumeBlendMode mode) { m_blend_mode = mode; }
        EFogVolumeBlendMode GetBlendMode() const { return m_blend_mode; }

        AxisAlignedBoundingBox GetAABB() const;
    };

}