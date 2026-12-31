#include "Resource.hlsli"

ConstantBuffer<RenderBufferIndices> render_buffers : register(b0);
ConstantBuffer<FrameRenderConstants> render_frame : register(b1);
