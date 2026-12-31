#pragma once
#include "Core/Common.h"
#include "RenderFoundation/CameraComponent.h"
#include "Spatial/TransformComponent.h"

namespace Alpha
{

    class EditorCamera
    {
    public:
        float m_yaw{ 0.0f };
        float m_pitch{ 0.0f };

        float m_move_speed{ 10.0f };
        float m_rotation_speed{ 2.5f };
		TransformComponent m_transform{};
        RenderFoundation::CameraComponent m_component{};

    public:
        void Update(float dt);

        Matrix4x4 GetViewMatrix() const;
        Matrix4x4 GetProjectionMatrix() const;
    };
}