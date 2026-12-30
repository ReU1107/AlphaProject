#pragma once
#include "Core/Common.h"
#include "Core/Allocator/Allocator.h"
#include "RHI/Types.h"
#include "Types.h"

#include "RenderCore/GraphicsPipeline.h"
#include "RenderCore/ComputePipeline.h"
#include "RenderCore/RayTracePipeline.h"
#include "RenderCore/Types.h"

#include <variant>

namespace Alpha
{
	class Texture;
	class CommandList;
	class GraphicsPipeline;
	class ComputePipeline;
	class RayTracePipeline;

	class TransientBufferAllocator;

	class Texture;
	class GPUProfiler;
}

namespace Alpha::RenderFoundation
{
	/*
	* GPU側に贈る時のデータ構造
	* element_offset:要素単位
	* byte_offset:バイト単位
	*/

	struct MaterialProperties
	{
		float3 base_color{ 1.0f, 1.0f, 1.0f };		// 
		float  opacity{ 1.0f };						// 不透明度

		float  metallic{ 0.0f };					// 金属感 (0:絶縁体, 1:金属)
		float  roughness{ 0.5f };					// 粗さ (0:ツルツル, 1:ザラザラ)
		float  emissive_intensity{ 1.0f };			// 自発光の強さ
		float  occlusion{ 1.0f };					// アンビエントオクルージョン

		float3 emissive_color{ 1.0f, 1.0f, 1.0f };	// 自発光の色
		float  refraction_index{ 1.5f };			// 屈折率 (IOR)

		float3 specular_tint{ 1.0f, 1.0f, 1.0f };	// 鏡面反射の微調整用
	};

	struct TextureBindingData
	{
		uint texture_index{ 0xFFFFFFFF };
		uint sampler_index;
	};

	struct MaterialData
	{
		MaterialProperties props{};

		TextureBindingData base_color{};
		TextureBindingData normal{};
		TextureBindingData metallic_roughness{};
		TextureBindingData emissive{};
		TextureBindingData occlusion{};
	};

	struct Meshlet
	{
		uint vertex_element_offset{};
		uint triangle_element_offset{};
		uint vertex_count{};
		uint triangle_count{};

		uint material_index{};
	};

	struct Submesh
	{
		uint index_element_offset{ 0 };
		uint index_count{ 0 };
	};

	struct MeshData
	{
		uint vertex_position_element_offset{};
		uint vertex_attribute_byte_offset{};

		uint index_element_offset{};
		uint submesh_element_offset{};

		uint meshlet_element_offset{};
		uint meshlet_count{};

		uint vertex_element_offset{};
		uint triangle_element_offset{};

		uint material_table_element_offset{};

		uint attribute_flags{};	// このモデルが持つ頂点属性のフラグ
		uint vertex_stride{};	// 頂点属性のバイト数
		uint index_count{};
	};

	// ラスタライズ用
	struct InstanceData
	{
		float4x4 world_matrix{ float4x4::Identity };

		uint mesh_element_offset{};
		uint vertex_position_index{};
		uint vertex_element_offset{};
		uint override_material_element_offset{ 0xFFFFFFFF };	// 使わない場合は0xFFFFFFFF
		uint matrix_palette_offset{ 0xFFFFFFFF };
		uint visible{ 1 };
	};

	struct FogVolumeData
	{
		float3 center;
		float density;

		float3 axis_x;
		float anisotropy;	// 散乱の方向(-1～1)

		float3 axis_y;
		float absorption;	// 吸収係数

		float3 axis_z;
		float scattering;	// 散乱係数

		float3 extent;
		float blend_weight;	// (0～1)

		float3 color;
		float falloff;		// 境界からの減衰

		uint blend_mode;
	};

	struct LightData
	{
		float3 position{};
		float radius{ 1.0f };
		float3 color{};
		float intensity{ 1.0f };

		float3 direction{};
		uint type{ 0 };				// ライト種別 (0:Point, 1:Spot, 2:Directional)

		float inner_cone{ 1.0f };	// スポットライト内角のcos
		float outer_cone{ 0.7f };	// スポットライト外角のcos

	};


	struct Cluster
	{
		uint offset;
		uint count;
	};


	/*
	* ResourceManagerで管理するやつ
	*/

	struct Material
	{
		Allocation alloc{};
		MaterialData data{};
	};

	struct MaterialTable
	{
		Allocation alloc{};
		UInt32 material_indices[64]{};
		UInt32 material_num{ 0 };
	};

	struct TextureResource
	{
		TextureResource() = default;
		~TextureResource();

		TextureResource(TextureResource&&) noexcept;
		TextureResource& operator=(TextureResource&&) noexcept;

		TextureResource(const TextureResource&) = delete;
		TextureResource& operator=(const TextureResource&) = delete;

		TUnique<Texture> tex{ nullptr };
	};

	struct AccelerationStructure
	{
		Allocation source_alloc{};
		UInt64 size{ 0 };
		UInt64 scratch_size{ 0 };
	};

	struct Mesh
	{
		Allocation vertex_position_alloc{};
		Allocation vertex_attribute_alloc{};

		Allocation index_alloc{};
		Allocation submesh_alloc{};

		Allocation vertex_inidices_alloc{};
		Allocation triangle_indices_alloc{};
		Allocation meshlet_alloc{};

		Allocation data_alloc{};

		AccelerationStructure as{};

		TArray<Submesh> submeshes{};

		MeshData data{};
		
		UInt32 vertex_count{};
		UInt32 default_table_index{};
		EMeshType type{};

	};

	/*
	* 
	*/

	// レイトレ用
	struct ASInstanceData
	{
		Matrix3x4 transform{ Matrix3x3::Identity };
		UInt32 instance_id : 24{ 0 };
		UInt32 instance_mask : 8{ 0xff };
		UInt32 hit_group_offset : 24{ 0 };
		UInt32 flags : 8{ 0 };
		UInt64 blas_gpu_address{ 0 };
	};

	struct StaticBufferIndices
	{
		UInt32 position{};
		UInt32 attribute{};
		UInt32 index{};
		UInt32 vertex_indices{};
		UInt32 triangle_indices{};
		UInt32 meshlet{};
		UInt32 mesh{};
		UInt32 submesh{};
		UInt32 material{};
		UInt32 material_table{};
	};

	struct DynamicBufferIndices
	{
		UInt32 instance{};
		UInt32 vertex_to_instance{};

		UInt32 position_srv{};      // 動的に動く頂点
		UInt32 position_uav{};      // 

		UInt32 matrix_palette{};

		UInt32 override_material{};

		UInt32 light{};
		UInt32 fog_volume{};

		UInt32 rt_structure{};		// TLASのSRV
	};

	struct SystemBufferIndices
	{
		StaticBufferIndices static_res{};
		DynamicBufferIndices dynamic_res{};

	};

	struct RGTextureDesc
	{
		UInt32 width{ 1 };
		UInt32 height{ 1 };
		UInt32 depth{ 1 };
		ERHIResourceDimension dimension{ ERHIResourceDimension::Tex2D };
		ERHIResourceBindFlags flags{ ERHIResourceBindFlags::ShaderResource };
		ERHIResourceFormat format{ ERHIResourceFormat::RGBAUnorm };

		bool operator==(const RGTextureDesc& other) const
		{
			return width == other.width &&
				height == other.height &&
				depth == other.depth &&
				dimension == other.dimension &&
				format == other.format &&
				flags == other.flags;
		}
	};

	struct RGBufferDesc
	{
		UInt32 stride{ sizeof(UInt32) };
		UInt64 size{ sizeof(UInt32) };
		EBufferPresetType type{ EBufferPresetType::RWStructured };

		bool operator==(const RGBufferDesc& other) const
		{
			return stride == other.stride &&
				size == other.size &&
				type == other.type;
		}
	};

	struct RGTextureResource
	{
		String name{};
		RGTextureDesc desc{};
		Texture* target{ nullptr };
		bool imported{ false };
		ERHIResourceState current_state{ ERHIResourceState::Common };
	};

	struct RGBufferResource
	{
		String name{};
		RGBufferDesc desc{};
		Buffer* target{ nullptr };
		bool imported{ false };
		ERHIResourceState current_state{ ERHIResourceState::Common };
	};

	struct RGTextureHandle
	{
		static constexpr UInt32 InvalidIndex = UINT32_MAX;

		UInt32 index{ InvalidIndex };

		bool IsValid() const
		{
			return index != InvalidIndex;
		}

		explicit operator bool() const
		{
			return IsValid();
		}
	};

	struct RGBufferHandle
	{
		static constexpr UInt32 InvalidIndex = UINT32_MAX;

		UInt32 index{ InvalidIndex };

		bool IsValid() const
		{
			return index != InvalidIndex;
		}

		explicit operator bool() const
		{
			return IsValid();
		}
	};

	class RenderGraph;

	struct RenderGraphContext
	{
		CommandList* command_list{ nullptr };
		Texture* current_back_buffer{ nullptr };

		UInt32 instance_count{ 0 };
		UInt32 current_frame_index{ 0 };
		// 一旦ね
		RenderGraph* graph{ nullptr };
	};

	struct RGTextureUsage
	{
		RGTextureHandle handle{};    // このテクスチャを
		ERHIResourceState state{};    // このステートで使用する
	};

	struct RGBufferUsage
	{
		RGBufferHandle handle{};
		ERHIResourceState state{};
	};

	using RGPipelineHandle = std::variant<
		std::monostate,
		GraphicsPipeline*,
		ComputePipeline*,
		RayTracePipeline*
	>;

	struct RGPipelineUsage
	{
		RGPipelineHandle handle;
		ERHIPipelineType type{};

	};

	struct RenderView
	{
		float4x4 view;
		float4x4 projection;

		float3 camera_pos;
		float3 camera_forward;
		float3 camera_right;
		float3 camera_up;

		float near_plane;
		float far_plane;
	};

	struct FrameRenderConstants
	{
		float4x4 view;
		float4x4 view_proj;
		float4x4 inv_view_proj;
		float4 camera_pos;
		float4 frustum_planes;

		float3 camera_up;
		uint instance_count;

		float3 camera_right;
		uint light_count;
		float3 camera_forward;
		uint main_light;
		uint fog_volume_count;

		uint debug_value{ 0 };
	};

	class RenderScene;

	struct RenderContext
	{
		CommandList* command_list{ nullptr };
		TransientBufferAllocator* transient_buffer{ nullptr };
		GPUProfiler* profiler{ nullptr };
		Texture* current_back_buffer{ nullptr };
		RenderScene* scene{ nullptr };

		UInt32 main_light_index{ 0 };
		UInt32 current_frame_index{ 0 };

		UInt32 instance_count{ 0 };

		UInt32 width{ 0 };
		UInt32 height{ 0 };

		UInt32 debug_value{ 0 };

	};

	struct RenderSceneStats
	{
		UInt32 instance_count{ 0 };
		UInt32 light_count{ 0 };
		UInt32 volume_count{ 0 };
		UInt32 procedural_primitive_count{ 0 };
	};

}