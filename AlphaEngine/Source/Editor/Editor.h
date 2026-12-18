#pragma once
#include <entt/entt.hpp>
#include "Scene/Scene.h"
#include "Scene/SceneObject.h"

namespace Alpha
{
	class Editor
	{
	private:
		SceneObject* m_selected_object{ nullptr };


	public:

		void DrawInspector(Scene& scene);

		void DrawHierarchy(SceneObject* object);
		void DrawHierarchy(Scene& scene);



		//void DrawViewport();


	};
}