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
	class RenderScene;
	class RenderGraph;
}

namespace Alpha::Renderer
{

	void AddVBufferPrePass(RenderCore* render_core, PipelineLayout* layout, RenderFoundation::RGBufferHandle instance_counter, RenderFoundation::RenderGraph* graph);

	VBufferResources AddVBufferPass(RenderCore* render_core, PipelineLayout* layout, RenderFoundation::RenderGraph* graph);

}