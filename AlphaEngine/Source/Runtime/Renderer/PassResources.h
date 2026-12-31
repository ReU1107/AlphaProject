#pragma once
#include "RenderFoundation/Definitions.h"

/*
* 別のいい方法あったらそっちにしたい
*/
namespace Alpha::Renderer
{

	struct ClusterLightResources
	{
		RenderFoundation::RGTextureHandle cluster_texture;
		RenderFoundation::RGBufferHandle cluster_buffer;
		RenderFoundation::RGBufferHandle light_indices;
	};

	struct FroxelLightingResources
	{
		RenderFoundation::RGTextureHandle froxel_radiance_texture;
		RenderFoundation::RGTextureHandle froxel_scattering_texture;
		RenderFoundation::RGTextureHandle froxel_absorption_texture;
	};

	struct VBufferResources
	{
		RenderFoundation::RGTextureHandle visibility_texture;
		RenderFoundation::RGTextureHandle depth_texture;
	};

	struct VolumetricResources
	{
		RenderFoundation::RGTextureHandle radiance_texture;
		RenderFoundation::RGTextureHandle transmittance_texture;
	};

	struct CompositeResources
	{
		RenderFoundation::RGTextureHandle result_texture;
	};

}