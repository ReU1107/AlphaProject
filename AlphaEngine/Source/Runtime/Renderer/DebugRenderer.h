#pragma once
#include "Core/Common.h"


namespace Alpha
{
	class RenderCore;
	class TransientBufferAllocator;

}

namespace Alpha::RenderFoundation
{
	class RenderGraph;
}

namespace Alpha::Renderer
{
	class DebugRenderer
	{
	private:
		TUnique<TransientBufferAllocator> m_line_buffer{};

	public:
		struct Args
		{
			RenderCore* render_core{ nullptr };
			RenderFoundation::RenderGraph* graph{ nullptr };
		};
		bool Initialize(const Args& args);
		void Finalize();
	};
}