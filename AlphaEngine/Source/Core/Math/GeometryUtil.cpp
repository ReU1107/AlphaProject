#include "GeometryUtil.h"
#include "Core/Literal.h"
#include "MathUtil.h"
#include "MathF.h"

namespace Alpha
{
    void CreateUnitCube(TArray<Vector3>* positions, TArray<Vector3>* normals, TArray<Vector2>* texcoords, TArray<UInt32>* indices)
    {
        if (positions)
        {
            positions->clear();
            *positions = {
                // 前面 (Z+)
                {-0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f},
                // 背面 (Z-)
                { 0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f},
                // 上面 (Y+)
                {-0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f},
                // 下面 (Y-)
                {-0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f,  0.5f}, {-0.5f, -0.5f,  0.5f},
                // 右面 (X+)
                { 0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f,  0.5f},
                // 左面 (X-)
                {-1.0f * 0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f, -0.5f}
            };
        }

        if (normals)
        {
            normals->clear();
            *normals = {
                // 前面 (Z+)
                {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f},
                // 背面 (Z-)
                {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f, -1.0f},
                // 上面 (Y+)
                {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
                // 下面 (Y-)
                {0.0f, -1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.0f, -1.0f, 0.0f},
                // 右面 (X+)
                {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f},
                // 左面 (X-)
                {-1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}
            };
        }

        if (texcoords)
        {
            texcoords->clear();
            *texcoords = {
                // 前面 (Z+)
                {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f},
                // 背面 (Z-)
                {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f},
                // 上面 (Y+)
                {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f},
                // 下面 (Y-)
                {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f},
                // 右面 (X+)
                {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f},
                // 左面 (X-)
                {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}
            };
        }

        if (indices)
        {
            indices->clear();
            for (UInt32 i = 0; i < 6; ++i)
            {
                UInt32 offset = i * 4;

                indices->push_back(offset + 0);
                indices->push_back(offset + 2);
                indices->push_back(offset + 1);

                indices->push_back(offset + 0);
                indices->push_back(offset + 3);
                indices->push_back(offset + 2);
            }
        }
    }

    void CreateUnitSphere(UInt32 statck_count, UInt32 sector_count, TArray<Vector3>* positions, TArray<Vector3>* normals, TArray<Vector2>* texcoords, TArray<UInt32>* indices)
    {
        // 昔のコード引っ張ってきた
        const float radius = 1.0f;
        const float sector_step = PI2 / sector_count;
        const float stack_step = PI / statck_count;
        const float inverse_length = 1.0f / radius;

        for (UInt32 i = 0; i <= statck_count; ++i)
        {
            const float stackAngle = PIDiv2 - i * stack_step;

            for (UInt32 j = 0; j <= sector_count; ++j)
            {
                const float sectorAngle = j * sector_step;

                float x = radius * cosf(stackAngle);
                float y = radius * sinf(stackAngle);

                Vector3 position = Vector3::Zero;
                position.X() = x * sinf(sectorAngle);
                position.Y() = y;
                position.Z() = x * cosf(sectorAngle);

                Vector3 normal = Vector3::Zero;
                normal.X() = position.X() * inverse_length;
                normal.Y() = position.Y() * inverse_length;
                normal.Z() = position.Z() * inverse_length;

                Vector2 texcoord = Vector2::Zero;
                texcoord.X() = (float)j / sector_count;
                texcoord.Y() = (float)i / statck_count;

                if (positions)
                    positions->push_back(position);
                if (normals)
                    normals->push_back(normal);
                if (texcoords)
                    texcoords->push_back(texcoord);
            }

        }

        if (!indices)
            return;

        UInt32 k1 = 0;
        UInt32 k2 = 0;

        for (UInt32 i = 0; i < statck_count; ++i)
        {
            k1 = i * (sector_count + 1);
            k2 = k1 + sector_count + 1;

            for (UInt32 j = 0; j < sector_count; ++j, ++k1, ++k2)
            {
                if (i != 0)
                {
                    indices->push_back(k1);
                    indices->push_back(k2);
                    indices->push_back(k1 + 1);
                }

                if (i != (statck_count - 1))
                {
                    indices->push_back(k1 + 1);
                    indices->push_back(k2);
                    indices->push_back(k2 + 1);
                }
            }
        }
    }

    float SignedDistance(const Plane& plane, const Vector3& point)
    {
        return VectorDot(plane.normal, point) + plane.distance;
    }

    bool Intersect(const Frustum& frustum, const AxisAlignedBoundingBox& aabb)
    {
        const Vector3 center = aabb.GetCenter();
        const Vector3 extents = aabb.GetExtents();

        for (const Plane& plane : frustum.planes)
        {
            const Vector3 abs_normal = Vector3(
                Abs(plane.normal.X()),
                Abs(plane.normal.Y()),
                Abs(plane.normal.Z()));

            // AABBをPlaneの法線へ投影した半径
            const float radius = VectorDot(abs_normal, extents);

            const float distance = SignedDistance(plane, center);

            // AABB全体がPlaneの外側
            if (distance + radius < 0.0f)
            {
                return false;
            }
        }

        return true;
    }

    Plane NormalizePlane(Plane plane)
    {
        const float len = VectorLength(plane.normal);

        plane.normal /= len;
        plane.distance /= len;

        return plane;
    }

    Frustum CreateFrustum(Matrix4x4 view_proj)
    {
        const float _11 = view_proj._11(), _12 = view_proj._12(), _13 = view_proj._13(), _14 = view_proj._14();
        const float _21 = view_proj._21(), _22 = view_proj._22(), _23 = view_proj._23(), _24 = view_proj._24();
        const float _31 = view_proj._31(), _32 = view_proj._32(), _33 = view_proj._33(), _34 = view_proj._34();
        const float _41 = view_proj._41(), _42 = view_proj._42(), _43 = view_proj._43(), _44 = view_proj._44();


        Frustum result;

        result.planes[+EFrustumSide::Left].normal = float3(_11 + _14, _21 + _24, _31 + _34);
        result.planes[+EFrustumSide::Left].distance = _41 + _44;
		result.planes[+EFrustumSide::Left] = NormalizePlane(result.planes[+EFrustumSide::Left]);

        result.planes[+EFrustumSide::Right].normal = float3(_14 - _11, _24 - _21, _34 - _31);
        result.planes[+EFrustumSide::Right].distance = _44 - _41;
        result.planes[+EFrustumSide::Right] = NormalizePlane(result.planes[+EFrustumSide::Right]);

        result.planes[+EFrustumSide::Top].normal = float3(_14 - _12, _24 - _22, _34 - _32);
        result.planes[+EFrustumSide::Top].distance = _44 - _42;
        result.planes[+EFrustumSide::Top] = NormalizePlane(result.planes[+EFrustumSide::Top]);

        result.planes[+EFrustumSide::Bottom].normal = float3(_12 + _14, _22 + _24, _32 + _34);
        result.planes[+EFrustumSide::Bottom].distance = _42 + _44;
        result.planes[+EFrustumSide::Bottom] = NormalizePlane(result.planes[+EFrustumSide::Bottom]);

        result.planes[+EFrustumSide::Near].normal = float3(_13, _23, _33);
        result.planes[+EFrustumSide::Near].distance = _43;
        result.planes[+EFrustumSide::Near] = NormalizePlane(result.planes[+EFrustumSide::Near]);

        result.planes[+EFrustumSide::Far].normal = float3(_14 - _13, _24 - _23, _34 - _33);
        result.planes[+EFrustumSide::Far].distance = _44 - _43;
        result.planes[+EFrustumSide::Far] = NormalizePlane(result.planes[+EFrustumSide::Far]);

		return result;
    }

    Frustum CreateFrustum(const Matrix4x4& inv_view_proj, const float near_z, const float far_z)
    {
        const Vector3 nlt = Vector3UnprojectNDC(Vector3(-1.0f, 1.0f, near_z), inv_view_proj);
        const Vector3 nrt = Vector3UnprojectNDC(Vector3(1.0f, 1.0f, near_z), inv_view_proj);
        const Vector3 nlb = Vector3UnprojectNDC(Vector3(-1.0f, -1.0f, near_z), inv_view_proj);
        const Vector3 nrb = Vector3UnprojectNDC(Vector3(1.0f, -1.0f, near_z), inv_view_proj);

        const Vector3 flt = Vector3UnprojectNDC(Vector3(-1.0f, 1.0f, far_z), inv_view_proj);
        const Vector3 frt = Vector3UnprojectNDC(Vector3(1.0f, 1.0f, far_z), inv_view_proj);
        const Vector3 flb = Vector3UnprojectNDC(Vector3(-1.0f, -1.0f, far_z), inv_view_proj);
        const Vector3 frb = Vector3UnprojectNDC(Vector3(1.0f, -1.0f, far_z), inv_view_proj);

        // 判定用の中心点
        const Vector3 center = (nlt + nrt + nlb + nrb) * 0.25f;

        Frustum result;

        result.planes[+EFrustumSide::Left] = CreatePlane(nlt, nlb, flb, center);
        result.planes[+EFrustumSide::Right] = CreatePlane(nrb, nrt, frt, center);
        result.planes[+EFrustumSide::Top] = CreatePlane(nrt, nlt, flt, center);
        result.planes[+EFrustumSide::Bottom] = CreatePlane(nlb, nrb, frb, center);
        result.planes[+EFrustumSide::Near] = CreatePlane(nlt, nrt, nrb, center);
        result.planes[+EFrustumSide::Far] = CreatePlane(frt, flt, flb, center);

        return result;
    }

    // hlslで作ったやつ
    //Plane CreateFrustum(float3 p, float3 forward, float3 right, float3 up, float fov, float aspect_ratio, float near_z, float far_z)
    //{
    //    float3 near_center = p + (forward * near_z);
    //    float3 far_center = p + (forward * far_z);


    //    float near_half_h = tan(fov * 0.5f) * near_z;
    //    float near_half_w = near_half_h * aspect_ratio;

    //    float3 near_top_left = near_center + (up * near_half_h) - (right * near_half_w);
    //    float3 near_bottom_left = near_center + (up * -near_half_h) - (right * near_half_w);

    //    float3 near_top_right = near_center + (up * near_half_h) + (right * near_half_w);
    //    float3 near_bottom_right = near_center + (up * -near_half_h) + (right * near_half_w);


    //    Plane left_plane = CreatePlane(p, cross(normalize(near_top_left - p), normalize(near_bottom_left - p)));
    //    Plane right_plane = CreatePlane(p, cross(normalize(near_bottom_right - p), normalize(near_top_right - p)));

    //    Plane top_plane = CreatePlane(p, cross(normalize(near_top_right - p), normalize(near_top_left - p)));
    //    Plane bottom_plane = CreatePlane(p, cross(normalize(near_bottom_left - p), normalize(near_bottom_right - p)));


    //    Plane near_plane = CreatePlane(near_center, forward);
    //    Plane far_plane = CreatePlane(far_center, -forward);


    //    return plane;
    //}

    Plane CreatePlane(const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& inside_point)
    {
        Plane result;

        result.normal = VectorNormalize(Vector3Cross(b - a, c - a));

        result.distance = -VectorDot(result.normal, a);

        // 内側が負ならPlaneを反転
        if (SignedDistance(result, inside_point) < 0.0f)
        {
            result.normal = -result.normal;
            result.distance = -result.distance;
        }

        return result;
    }

    AxisAlignedBoundingBox TransformAABB(const AxisAlignedBoundingBox& local_aabb, const Matrix4x4& world)
    {
        const Vector3 corners[8] =
        {
            { local_aabb.min.X(), local_aabb.min.Y(), local_aabb.min.Z() },
            { local_aabb.max.X(), local_aabb.min.Y(), local_aabb.min.Z() },
            { local_aabb.min.X(), local_aabb.max.Y(), local_aabb.min.Z() },
            { local_aabb.max.X(), local_aabb.max.Y(), local_aabb.min.Z() },

            { local_aabb.min.X(), local_aabb.min.Y(), local_aabb.max.Z() },
            { local_aabb.max.X(), local_aabb.min.Y(), local_aabb.max.Z() },
            { local_aabb.min.X(), local_aabb.max.Y(), local_aabb.max.Z() },
            { local_aabb.max.X(), local_aabb.max.Y(), local_aabb.max.Z() },
        };

        AxisAlignedBoundingBox result;
        result.min = Vector3(FLT_MAX);
        result.max = Vector3(-FLT_MAX);

        for (const Vector3& corner : corners)
        {
            const Vector3 transformed = Vector3Transform(corner, world);

            result.min = VectorMin(result.min, transformed);
            result.max = VectorMax(result.max, transformed);
        }

        return result;
    }

}