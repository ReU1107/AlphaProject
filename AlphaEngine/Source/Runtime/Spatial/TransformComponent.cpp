#include "TransformComponent.h"
#include "Core/Math/MathF.h"

#include <entt/entt.hpp>
#include "Core/Reflection.h"


namespace
{

	using namespace Alpha;

	const bool registered_transform_component = []()
	{
		entt::meta_factory<TransformComponent>{}
		.type("TransformComponent")

			.data<&TransformComponent::SetLocalPosition, &TransformComponent::GetLocalPosition>("Location")
			.custom<PropertyMetadata>(
				PropertyMetadata{
					.widget = EPropertyWidget::Input,
				}
			)
			.data<&TransformComponent::SetLocalScale, &TransformComponent::GetLocalScale>("Scale")
			.custom<PropertyMetadata>(
				PropertyMetadata{
					.widget = EPropertyWidget::Input,
				}
			)

			.data<nullptr, &TransformComponent::GetWorldMatrix>("World");


		return true;
	}();
}


namespace Alpha
{
	void Alpha::TransformComponent::SetLocalPosition(const Vector3& pos)
	{
		m_position = pos;
		m_is_dirty = true;
	}

	void Alpha::TransformComponent::SetLocalScale(const Vector3& scale_)
	{
		m_scale = scale_;
		m_is_dirty = true;
	}

	void Alpha::TransformComponent::SetLocalRotation(const Vector3& euler)
	{
		m_rotation = QuaternionRollPitchYaw(euler);
		m_is_dirty = true;
	}

	void Alpha::TransformComponent::SetLocalRotation(const Quaternion& rotation)
	{
		m_rotation = rotation;
		m_is_dirty = true;
	}

	const Matrix4x4& TransformComponent::GetLocalMatrix() const
	{
		if (m_is_dirty)
		{
			m_local_matrix = MatrixMultiply(Matrix4x4Scaling(m_scale), Matrix4x4Rotation(m_rotation));

			m_local_matrix._4() = m_position;

			m_is_dirty = false;
		}

		return m_local_matrix;
	}

	void TransformComponent::LocalTranslate(const Vector3& displacement)
	{
		m_position += displacement;
		m_is_dirty = true;
	}

	void TransformComponent::LocalRotate(const Vector3& euler)
	{
		m_rotation *= QuaternionRollPitchYaw(euler);
		m_is_dirty = true;
	}

	void TransformComponent::LocalRotate(const Vector3& axis, float angle)
	{
		m_rotation *= QuaternionRotationAxis(axis, angle);
		m_is_dirty = true;
	}

	void TransformComponent::LocalRotate(const Quaternion& rotation)
	{
		m_rotation *= rotation;
		m_is_dirty = true;
	}

	void TransformComponent::LookAt(const Vector3& dir, const Vector3& up)
	{
		m_rotation = QuaternionRotationLookAt(dir, up);
		m_is_dirty = true;
	}

	void TransformComponent::RotateAround(const Vector3& point, const Vector3& axis, float radian)
	{
	}

	void TransformComponent::SetWorldMatrix(const Matrix4x4& mat)
	{
		m_world_matrix = mat;
		// 逆行列のセット

	}

	const Matrix4x4& TransformComponent::GetWorldMatrix() const
	{
		return m_world_matrix;
	}
}

