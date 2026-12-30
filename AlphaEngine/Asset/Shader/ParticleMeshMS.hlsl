struct ASPayload
{
    uint particle_index;
};

struct VertexOut
{
    float4 Position : SV_Position;
    float4 Color : COLOR;
    float3 Normal : NORMAL;
    float2 TexCoord : TEXCOORD;
    nointerpolation uint MaterialTableID : MATERIAL_TABLE_ID;
    nointerpolation uint MaterialID : MATERIAL_ID;

};

float4 UnpackUnorm4x8(uint packedVal)
{
    uint4 u;
    u.x = packedVal & 0xFFu;
    u.y = (packedVal >> 8) & 0xFFu;
    u.z = (packedVal >> 16) & 0xFFu;
    u.w = (packedVal >> 24) & 0xFFu;

    return float4(u) / 255.0;
}

#include "Resource.hlsli"
#include "Particle.hlsli"

[NumThreads(128, 1, 1)]
[OutputTopology("triangle")]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    in payload ASPayload payload,
    out vertices VertexOut outputs[MAX_VERTICES],
    out indices uint3 triangles[MAX_PRIMITIVES]
)
{
    StructuredBuffer<float3> position_buffer = ResourceDescriptorHeap[render_buffers.position];
    ByteAddressBuffer attribute_buffer = ResourceDescriptorHeap[render_buffers.attribute];
    
    StructuredBuffer<MeshData> mesh_buffer = ResourceDescriptorHeap[render_buffers.mesh];
    
    StructuredBuffer<Meshlet> meshlet_buffer = ResourceDescriptorHeap[render_buffers.meshlet];
    
    StructuredBuffer<uint> vertex_indices_buffer = ResourceDescriptorHeap[render_buffers.vertex_indices];
    StructuredBuffer<uint> triangle_indices_buffer = ResourceDescriptorHeap[render_buffers.triangle_indices];
       
    StructuredBuffer<ParticleData> particle_buffer = ResourceDescriptorHeap[particle_buffers.render_particle];
    
    ParticleData particle = particle_buffer[payload.particle_index];
    
    uint local_meshlet_id = gid;
        
    MeshData mesh = mesh_buffer[particle.render_mesh_index];

    uint meshlet_id = mesh.meshlet_element_offset + local_meshlet_id;
    
    Meshlet meshlet = meshlet_buffer[meshlet_id];
    
    SetMeshOutputCounts(meshlet.vertex_count, meshlet.triangle_count);

    uint vertex_index_offset = mesh.vertex_element_offset + meshlet.vertex_element_offset;
    
    float t = saturate(particle.age / particle.lifetime);
    
    float3 start_size = particle.start_size;
    float3 end_size = particle.end_size;
   
    float3 size = lerp(start_size, end_size, t);
    
    float4x4 world_matrix = float4x4(
        float4(size.x, 0.0f, 0.0f, particle.position.x),
        float4(0.0f, size.y, 0.0f, particle.position.y),
        float4(0.0f, 0.0f, size.z, particle.position.z),
        float4(0.0f, 0.0f, 0.0f, 1.0f)
    );
    
    float4x4 mat = mul(render_frame.view_proj, world_matrix);
    
    float4 start_color = UnpackUnorm4x8(particle.packed_start_color);
    float4 end_color = UnpackUnorm4x8(particle.packed_end_color);
    
    float4 color = lerp(start_color, end_color, t);
    
    if (gtid < meshlet.vertex_count)
    {
        uint vertex_index = vertex_indices_buffer[vertex_index_offset + gtid];
                
        float3 position = position_buffer[mesh.vertex_position_element_offset + vertex_index];

        uint base_offset = mesh.vertex_attribute_byte_offset + (vertex_index * mesh.vertex_stride);

        uint normal_offset = 0;
        uint bone_offset = normal_offset + ((mesh.attribute_flags & VERTEX_ATTR_NORMALS) ? 12 : 0);
        uint uv_offset = bone_offset + ((mesh.attribute_flags & VERTEX_ATTR_BONE_WEIGHTS) ? 32 : 0);

        float3 normal = float3(0.0f, 1.0f, 0.0f);
        float2 uv = float2(0.0f, 0.0f);

        if (mesh.attribute_flags & VERTEX_ATTR_NORMALS)
        {
            uint addr = base_offset + normal_offset;
            normal = asfloat(attribute_buffer.Load3(addr));

        }
        if (mesh.attribute_flags & VERTEX_ATTR_TEXCOORDS0)
        {
            uint addr = base_offset + uv_offset;
            uv = asfloat(attribute_buffer.Load2(addr));

        }
        
        outputs[gtid].Position = mul(mat, float4(position, 1.0f));
        
        outputs[gtid].Color = color;
        outputs[gtid].TexCoord = uv;
        outputs[gtid].Normal = normal;
        outputs[gtid].MaterialTableID = mesh.material_table_index;
        outputs[gtid].MaterialID = meshlet.material_index;
    }

    uint triangle_index_offset = mesh.triangle_element_offset + meshlet.triangle_element_offset;
    
    if (gtid < meshlet.triangle_count)
    {
        // パックされたUInt32データを1つ取得
        uint packedTriangle = triangle_indices_buffer[triangle_index_offset + gtid];
        
        // ビットシフトとマスク演算で、1つのUInt32から3つのローカル頂点IDを切り出す
        uint idx0 = (packedTriangle >> 0) & 0xFFu;
        uint idx1 = (packedTriangle >> 8) & 0xFFu;
        uint idx2 = (packedTriangle >> 16) & 0xFFu;

        // 出力インデックス配列（uint3型）に格納
        triangles[gtid] = uint3(idx0, idx1, idx2);
    }
}
