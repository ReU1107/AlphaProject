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
	VolumetricResources AddVolumetricPass(RenderCore* render_core, PipelineLayout* layout, RenderFoundation::RenderGraph* graph,
		const VBufferResources& vbuffer_resources, const FroxelLightingResources& froxel_resources);

}