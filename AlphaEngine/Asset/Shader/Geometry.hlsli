#ifndef ALPHA_GEOMETRY_HLSLI
#define ALPHA_GEOMETRY_HLSLI

struct Plane
{
    float3 normal;
    float distance; // 平面の方程式であるN・P+dのdの値
};

struct Frustum
{
    // 0: Near, 1: Far, 2: Left, 3: Right, 4: Top, 5: Bottom
    Plane planes[6];
};

Plane CreatePlane(float3 p, float3 n)
{
    Plane plane;
    plane.normal = normalize(n);
    plane.distance = -dot(plane.normal, p);

    return plane;
}

Plane CreatePlane(float3 p, float3 dir_a, float3 dir_b)
{
    float3 n = cross(dir_a, dir_b);
    
    Plane plane;
    plane.normal = normalize(n);
    plane.distance = -dot(plane.normal, p);

    return plane;
}

struct OrientedBox
{
    float3 center;

    float3 axis_x;
    float3 axis_y;
    float3 axis_z;
    
    float3 extent;
};

// 面と点の交差判定 p基準点 p0調べる対象の点
bool Intersect(float3 p, float3 n, float3 p0)
{
    return dot(n, p0 - p) >= 0.0f;
}

bool Intersect(Plane plane, float3 p0)
{
    return dot(plane.normal, p0) + plane.distance >= 0.0f;
}

// 面とobb 法線nを通る 基準点p
bool Intersect(float3 p, float3 n, OrientedBox box)
{
    // N・C + Dを求める
    float s = dot(n, box.center - p);
    
    // それぞれの軸方向が法線に対してどれだけ射影しているか
    float rx = abs(dot(n, box.axis_x)) * box.extent.x;
    float ry = abs(dot(n, box.axis_y)) * box.extent.y;
    float rz = abs(dot(n, box.axis_z)) * box.extent.z;

    float r = rx + ry + rz;
    
    return (s + r) >= 0.0f;
}

bool Intersect(Plane plane, OrientedBox box)
{
    float3 n = plane.normal;

    float s = dot(n, box.center) + plane.distance;

    // 法線方向に射影
    float rx = abs(dot(n, box.axis_x)) * box.extent.x;
    float ry = abs(dot(n, box.axis_y)) * box.extent.y;
    float rz = abs(dot(n, box.axis_z)) * box.extent.z;

    float r = rx + ry + rz;

    return (s + r) >= 0.0f;
}

bool Intersect(OrientedBox box, float3 p, out float boundary_ratio)
{
    float3 delta = p - box.center;

    // pに向かうベクトルをobbの空間に射影
    float3 local_position = float3(abs(dot(box.axis_x, delta)), abs(dot(box.axis_y, delta)), abs(dot(box.axis_z, delta)));

    // obbの端までの距離
    float3 distance_to_boundary = box.extent - local_position;
    
    // 端までの距離の割合
    float3 boundary_distance = distance_to_boundary / box.extent;

    boundary_ratio = min(min(boundary_distance.x, boundary_distance.y), boundary_distance.z);

    return boundary_ratio >= 0.0f;
}

bool Intersect(Frustum frustum, OrientedBox box)
{
    for (uint i = 0; i < 6; ++i)
    {
        if (!Intersect(frustum.planes[i], box))
            return false;
    }
    return true;
}

#endif