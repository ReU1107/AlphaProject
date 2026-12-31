#include "VolumetricPass.h"
#include "RenderCore/Module.h"
#include "RenderFoundation/Module.h"

using namespace Alpha::RenderFoundation;

namespace Alpha::Renderer
{

	struct VolumetricPassConstants
	{
		uint froxel_radiance;
		uint froxel_scattering;
		uint froxel_absorption;

		uint depth;
		uint radiance;
		uint transmittance;
	};

	VolumetricResources AddVolumetricPass(RenderCore* render_core, PipelineLayout* layout, RenderGraph* graph, const VBufferResources& vbuffer_resources, const FroxelLightingResources& froxel_resources)
	{
		TArray<String> entries = { "RayGenerate", "OpaqueHit", "Miss" };
		Shader* shader_library = render_core->CreateShaderLibrary("Asset/Shader/VolumetricRT.hlsl",
			{ {
					"RayGenerate",
					"OpaqueHit",/* "TranslucentHit", "VolumeHit",
					"OpaqueShadowHit" ,"TranslucentShadowHit","VolumeShadowHit",
					"VolumeIntersection",*/
					"Miss"
			} }
		);

		RayTracePipelineArgs pipeline_args = {};
		pipeline_args.pipeline_layout = layout;
		pipeline_args.libraries.push_back(shader_library);
		pipeline_args.ray_gen_entry_name = "RayGenerate";
		pipeline_args.miss_entry_names.push_back("Miss");

		RHIRayTraceHitGroupDesc hit_group = {
			.name = "Opaque",
			.type = ERHIHitGroupType::Triangles,
			.closest_hit_entry_name = "OpaqueHit"
		};
		pipeline_args.hit_groups.push_back(hit_group);

		pipeline_args.max_payload_size = 32;
		pipeline_args.max_attribute_size = 8;
		pipeline_args.max_recursion_depth = 1;

		RayTracePipeline* rtpso = render_core->CreateRayTracePipeline(pipeline_args);

		auto froxel_radiance = froxel_resources.froxel_radiance_texture;
		auto froxel_scattering = froxel_resources.froxel_scattering_texture;
		auto froxel_absorption = froxel_resources.froxel_absorption_texture;

		auto depth = vbuffer_resources.depth_texture;

		static const UInt32 width = 480;
		static const UInt32 height = 270;

		auto radiance = graph->CreateTexture("RadianceVolume",
			{
				width, height, 1,
				ERHIResourceDimension::Tex2D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::UnorderedAccess,
				ERHIResourceFormat::RGBAFloat
			}
		);

		auto transmittance = graph->CreateTexture("Transmittance",
			{
				width, height, 1,
				ERHIResourceDimension::Tex2D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::UnorderedAccess,
				ERHIResourceFormat::RGBAFloat
			}
		);

		graph->AddPass("VolumetricLighting",
			[=](RenderGraphBuilder& builder)
			{
				builder.ReadTexture(froxel_radiance, ERHIResourceState::AllShaderResource);
				builder.ReadTexture(froxel_scattering, ERHIResourceState::AllShaderResource);
				builder.ReadTexture(froxel_absorption, ERHIResourceState::AllShaderResource);

				builder.ReadTexture(depth, ERHIResourceState::AllShaderResource);

				builder.WriteTexture(radiance, ERHIResourceState::UnorderedAccess);
				builder.WriteTexture(transmittance, ERHIResourceState::UnorderedAccess);
				builder.UsePipeline(rtpso, ERHIPipelineType::RayTracing);
			},
			[=](RenderGraphContext& ctx)
			{
				auto* command_list = ctx.kit.command_list;

				auto* froxel_radiance_tex = ctx.graph->GetTexture(froxel_radiance);
				auto* froxel_scattering_tex = ctx.graph->GetTexture(froxel_scattering);
				auto* froxel_absorption_tex = ctx.graph->GetTexture(froxel_absorption);

				auto* depth_tex = ctx.graph->GetTexture(depth);
				auto* radiance_tex = ctx.graph->GetTexture(radiance);
				auto* transmittance_tex = ctx.graph->GetTexture(transmittance);

				VolumetricPassConstants constants = {};
				constants.froxel_radiance = froxel_radiance_tex->GetSRVHandle().index;
				constants.froxel_scattering = froxel_scattering_tex->GetSRVHandle().index;
				constants.froxel_absorption = froxel_absorption_tex->GetSRVHandle().index;


				constants.depth = depth_tex->GetSRVHandle().index;
				constants.radiance = radiance_tex->GetUAVHandle().index;
				constants.transmittance = transmittance_tex->GetUAVHandle().index;

				auto offset = RenderCore::Get().GetTransientAllocator()->WriteData(&constants);
				command_list->SetComputeCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 2);

				RayTraceDispatchArgs desc = {
					.pipeline = rtpso,
					.width = width,
					.height = height,
					.depth = 1,
				};

				command_list->DispatchRayTrace(desc);
			}
		);

		return VolumetricResources{ radiance, transmittance };
	}

	// バンディング直さないと
}