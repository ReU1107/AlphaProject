#pragma once
#include "Core/Common.h"

namespace Alpha
{
	class RenderCore;

	class Buffer;
	class PipelineLayout;
	class CommandLayout;
	class ComputePipeline;
	class Shader;


}

namespace Alpha::RenderFoundation
{
	class RenderGraph;

}

namespace Alpha::Particle
{
	class ParticleSystem;
	//void AddParticlePreRenderPass(RenderCore* render_core, PipelineLayout* layout, ParticleSystem* system, RenderFoundation::RenderGraph* graph);

	//void AddParticleMeshRenderPass(RenderCore* render_core, PipelineLayout* layout, ParticleSystem* system, RenderFoundation::RenderGraph* graph);


	//void AddParticleRenderPass(RenderCore* render_core, PipelineLayout* layout, ParticleSystem* system, RenderFoundation::RenderGraph* graph);


}