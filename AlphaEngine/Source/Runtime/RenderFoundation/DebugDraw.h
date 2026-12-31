#pragma once
#pragma once
#include "Core/Common.h"
#include "Core/Subsystem.h"
#include "Core/Math/Frustum.h"
#include "Core/Math/AxisAlignedBoundingBox.h"

namespace Alpha::RenderFoundation
{
	struct RenderContext;
	class RenderGraph;

	struct LineVertex
	{
		float3 position{ float3::Zero };
		color4 color{ color4::White };
	};

	class DebugDraw : public Subsystem<DebugDraw>
	{
		struct DebugLine
		{
			Vector3 start;
			Vector3 end;
			Color4 color;
			float thickness;	// 線の太さ
		};
	private:
		TArray<DebugLine> m_lines{};

	public:
		struct Args
		{
			UInt32 max_line_num{ 4096 };

		};
		bool Initialize(const Args& args);
		void Finalize();

		void DrawLine(const Vector3& start, const Vector3& end, const Color4& color, float thickness = 1.0f);
		void DrawGizmo(const Vector3& position, const Vector3& dir, const Color4& color, float thickness = 1.0f);
		void DrawGizmo(const Vector3& position, const Vector3& dir, float thickness = 1.0f);
		void DrawSphere(const Vector3& center, float radius, const Color4& color, float thickness = 1.0f);
		void DrawBox(const Vector3& center, const Vector3& extents, const Color4& color, float thickness = 1.0f);
		void DrawBox(const AxisAlignedBoundingBox& aabb, const Matrix4x4& world_matrix, const Color4& color, float thickness = 1.0f);
		void DrawBox(const OrientedBoundingBox& obb, const Color4& color, float thickness = 1.0f);
		void DrawPlane(const Plane& plane, const Color4& color, float thickness = 1.0f);
		void DrawFrustum(const Frustum& frustum, const Color4& color, float thickness = 1.0f);


		TArray<DebugLine>& GetLines() { return m_lines; }
	};



	inline void DrawLine(
		const Vector3& start,
		const Vector3& end,
		const Color4& color,
		float thickness = 1.0f)
	{
		DebugDraw::Get().DrawLine(start, end, color, thickness);
	}
}
