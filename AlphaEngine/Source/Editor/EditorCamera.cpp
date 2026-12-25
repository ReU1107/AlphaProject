#include "EditorCamera.h"

#include "Core/Math/MathUtil.h"
#include "Core/Math/MathF.h"

namespace Alpha
{
    void EditorCamera::Update(float dt)
    {

        float move_speed = 10.0f;
        float rotation_speed = 2.5f;

        static float cam_yaw = 0.0f; // 左右回転（ヨー）
        static float cam_pitch = 0.0f; // 上下回転（ピッチ）

        if (GetKeyState(VK_RIGHT) & 0x8000) { cam_yaw += rotation_speed * dt; }
        if (GetKeyState(VK_LEFT) & 0x8000) { cam_yaw -= rotation_speed * dt; }
        if (GetKeyState(VK_UP) & 0x8000) { cam_pitch -= rotation_speed * dt; }
        if (GetKeyState(VK_DOWN) & 0x8000) { cam_pitch += rotation_speed * dt; }

        if (cam_pitch > 1.55f) cam_pitch = 1.55f;
        if (cam_pitch < -1.55f) cam_pitch = -1.55f;


        Quaternion new_rotation = QuaternionRollPitchYaw(0.0f, cam_pitch, cam_yaw);
        m_transform.SetLocalRotation(new_rotation);


        float3 move_dir(0.0f, 0.0f, 0.0f);
        float3 forward = Vector3TransformDir(Vector3::ZAxis, new_rotation);
        float3 right = Vector3TransformDir(Vector3::XAxis, new_rotation);


        if (GetKeyState('W') & 0x8000) { move_dir += forward; }
        if (GetKeyState('S') & 0x8000) { move_dir -= forward; }
        if (GetKeyState('A') & 0x8000) { move_dir -= right; }
        if (GetKeyState('D') & 0x8000) { move_dir += right; }
        if (GetKeyState('Z') & 0x8000) { move_dir += Vector3::YAxis; }
        if (GetKeyState('X') & 0x8000) { move_dir += -Vector3::YAxis; }

        if (VectorLength(move_dir) > 0.0f)
        {
            move_dir = VectorNormalize(move_dir);
            float3 displacement = move_dir * move_speed * dt;

            m_transform.LocalTranslate(displacement);
        }

		m_transform.SetWorldMatrix(m_transform.GetLocalMatrix());

        m_component.view_matrix = Matrix4x4Inverse(m_transform.GetWorldMatrix());

    }

    float4x4 EditorCamera::GetViewMatrix() const
    {
        return m_component.view_matrix;
    }

    float4x4 EditorCamera::GetProjectionMatrix() const
    {
		return m_component.GetProjectionMatrix();
    }

}


