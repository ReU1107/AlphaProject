#pragma once
#include "Core/Common.h"
#include "../PassResources.h"

namespace Alpha
{
	class RenderCore;
	class PipelineLayout;
}

namespace Alpha::RenderFoundation
{
	class RenderGraph;
}

namespace Alpha::Renderer
{
	struct FroxelLightingSettings;

	FroxelLightingResources AddFroxelLightingPass(RenderCore* render_core, PipelineLayout* layout, RenderFoundation::RenderGraph* graph, const FroxelLightingSettings& froxel_settings, const ClusterLightResources& cluster_resources);

}
