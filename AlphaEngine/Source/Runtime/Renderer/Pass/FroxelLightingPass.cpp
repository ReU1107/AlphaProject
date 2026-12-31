#include "FroxelLightingPass.h"
#include "RenderCore/Module.h"
#include "RenderFoundation/Module.h"
#include "../RenderSettings.h"

#include "Core/Math/MathUtil.h"
using namespace Alpha::RenderFoundation;

namespace Alpha::Renderer
{
	struct FroxelLightingPassConstants
	{
		uint3 grid_dimension;
		uint cluster;
		uint light_cluster;
		uint light_indices;
		uint froxel_radiance;
		uint froxel_scattering;
		uint froxel_absorption;
	};

	FroxelLightingResources AddFroxelLightingPass(RenderCore* render_core, PipelineLayout* layout, RenderGraph* graph, const FroxelLightingSettings& froxel_settings, const ClusterLightResources& cluster_resources)
	{
		auto shader = RenderCore::Get().CreateShader("Asset/Shader/FroxelLightingCS.hlsl", ERHIShaderType::Compute);

		ComputePipeline* pipeline = RenderCore::Get().CreateComputePipeline({
			.pipeline_layout = layout,
			.compute_shader = shader
			}
		);

		UInt32 dimension_x = froxel_settings.grid_dimensions.X();
		UInt32 dimension_y = froxel_settings.grid_dimensions.Y();
		UInt32 dimension_z = froxel_settings.grid_dimensions.Z();

		auto froxel_radiance = graph->CreateTexture("FroxelRadiance",
			{
				dimension_x, dimension_y, dimension_z,
				ERHIResourceDimension::Tex3D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::UnorderedAccess,
				ERHIResourceFormat::RGBAFloat
			}
		);
		auto froxel_scattering = graph->CreateTexture("FroxelScattering",
			{
				dimension_x, dimension_y, dimension_z,
				ERHIResourceDimension::Tex3D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::UnorderedAccess,
				ERHIResourceFormat::RGBAFloat
			}
		);
		auto froxel_absorption = graph->CreateTexture("FroxelAbsorption",
			{
				dimension_x, dimension_y, dimension_z,
				ERHIResourceDimension::Tex3D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::UnorderedAccess,
				ERHIResourceFormat::RGBAFloat
			}
		);

		auto cluster = cluster_resources.cluster_texture;

		auto light_cluster = cluster_resources.cluster_buffer;

		auto light_indices = cluster_resources.light_indices;

		graph->AddPass("FroxelLighting",
			[=](RenderGraphBuilder& builder)
			{
				builder.WriteTexture(froxel_radiance, ERHIResourceState::UnorderedAccess);
				builder.WriteTexture(froxel_scattering, ERHIResourceState::UnorderedAccess);
				builder.WriteTexture(froxel_absorption, ERHIResourceState::UnorderedAccess);

				builder.ReadTexture(cluster, ERHIResourceState::AllShaderResource);
				builder.ReadBuffer(light_cluster, ERHIResourceState::AllShaderResource);
				builder.ReadBuffer(light_indices, ERHIResourceState::AllShaderResource);

				builder.UsePipeline(pipeline, ERHIPipelineType::Compute);
			},
			[=](RenderGraphContext& ctx)
			{
				auto* command_list = ctx.kit.command_list;

				auto* froxel_radiance_tex = ctx.graph->GetTexture(froxel_radiance);
				auto* froxel_scattering_tex = ctx.graph->GetTexture(froxel_scattering);
				auto* froxel_absorption_tex = ctx.graph->GetTexture(froxel_absorption);

				auto* cluster_tex = ctx.graph->GetTexture(cluster);
				auto* light_cluster_buffer = ctx.graph->GetBuffer(light_cluster);
				auto* light_indices_buffer = ctx.graph->GetBuffer(light_indices);

				FroxelLightingPassConstants constants = {};
				constants.grid_dimension = froxel_settings.grid_dimensions;
				constants.froxel_radiance = froxel_radiance_tex->GetUAVHandle().index;
				constants.froxel_scattering = froxel_scattering_tex->GetUAVHandle().index;
				constants.froxel_absorption = froxel_absorption_tex->GetUAVHandle().index;

				constants.cluster = cluster_tex->GetSRVHandle().index;
				constants.light_cluster = light_cluster_buffer->GetSRVHandle().index;
				constants.light_indices = light_indices_buffer->GetSRVHandle().index;

				auto offset = RenderCore::Get().GetTransientAllocator()->WriteData(&constants);
				command_list->SetComputeCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 2);

				UInt32 group_x = RoundUp(dimension_x, 8);
				UInt32 group_y = RoundUp(dimension_y, 8);
				UInt32 group_z = RoundUp(dimension_z, 4);
				command_list->Dispatch(group_x, group_y, group_z);
			}
		);

		return FroxelLightingResources{ froxel_radiance, froxel_scattering, froxel_absorption };
	}

}