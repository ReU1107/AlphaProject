#pragma once
#include <entt/entt.hpp>
#include "Scene/Scene.h"
#include "Scene/SceneObject.h"
#include "EditorCamera.h"

namespace Alpha::Renderer
{
	class RenderSystem;
}

namespace Alpha
{
	class Editor
	{
	public:
		SceneObject* m_selected_object{ nullptr };
		EditorCamera m_camera{};
		String m_selected_resource_name{ "LitSceneColor" };

	public:

		bool Initialize();
		void Finalize();

		void Update(Scene& scene);
		void Draw(Scene& scene, Renderer::RenderSystem& render_system);

		void DrawInspector(Scene& scene);

		void DrawHierarchy(SceneObject* object);
		void DrawHierarchy(Scene& scene);



		//void DrawViewport();


	};
}