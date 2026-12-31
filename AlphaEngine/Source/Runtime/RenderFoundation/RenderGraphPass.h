#pragma once
#include "Core/Common.h"
#include "Definitions.h"

#include <functional>

namespace Alpha::RenderFoundation
{

	using PassExecuteFunc = std::function<void(RenderGraphContext&)>;

	struct RenderGraphPass
	{
		String name{};
		TArray<RGTextureUsage> textures{};
		TArray<RGBufferUsage> buffers{};
		RGPipelineUsage pipeline{};


		PassExecuteFunc execute{};
	};

}