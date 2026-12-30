#pragma once
#include "Core/Common.h"
#include "RenderCore/Definitions.h"

namespace Alpha::Spatial
{

	SHARED_CONST uint BUFFER_INDICES_CBV_SLOT = 0;
	SHARED_CONST uint GRID_CONSTANTS_CBV_SLOT = BUFFER_INDICES_CBV_SLOT + 1;

	SHARED_CONST uint INJECTOR_CBV_BASE_SLOT = GRID_CONSTANTS_CBV_SLOT + 1;

	struct VectorFieldBufferIndices
	{
		uint read_force_field;
		uint write_force_field;

		uint read_velocity_field;
		uint write_velocity_field;

		uint read_acceleration_field;
		uint write_acceleration_field;
	};

	struct InjectConstants
	{
		uint buffer_index;
		uint count;
	};

	struct FieldContext
	{
		RenderKit kit{};
		float delta_time{ 0.0f };
	};
}