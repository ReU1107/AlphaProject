#pragma once
#include "Core/Common.h"

namespace Alpha
{
    class Texture;
    class Scene;
    class SceneObject;
    class EditorCamera;

    class ViewportPanel
    {
    private:
        Texture* m_display_texture{ nullptr };

        UInt32 m_width{};
        UInt32 m_height{};

    public:
        void Draw(Scene& scene, SceneObject* selected_object, const EditorCamera& camera);

        void SetDisplayTexture(Texture* texture) { m_display_texture = texture; }


    };

}