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
	void AddOpaqueShadingPass(RenderCore* render_core, PipelineLayout* layout, RenderFoundation::RenderGraph* graph,
		const ClusterLightResources& cluster_resources, const VBufferResources& vbuffer_resources);
}