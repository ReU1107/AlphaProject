#include "ViewportPanel.h"

#include "EditorCamera.h"

#include "Scene/Scene.h"
#include "Scene/SceneObject.h"

#include "Runtime/Spatial/TransformComponent.h"

#include "Core/Math/MathF.h"


#include <imgui/imgui.h>
#include <imguizmo/ImGuizmo.h>

namespace Alpha
{
    void ViewportPanel::Draw(Scene& scene, SceneObject* selected_object, const EditorCamera& camera)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("ViewportPanel", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        {
            ImVec2 viewport_size = ImGui::GetContentRegionAvail();

            ImGui::Image(m_display_texture, viewport_size);


#if _DEBUG

            if (selected_object)
            {
                auto& registry = scene.GetRegistry();

                entt::entity entity = selected_object->GetEntity();

                auto& transform = registry.get<TransformComponent>(entity);

                const ImVec2 min = ImGui::GetItemRectMin();
                const ImVec2 max = ImGui::GetItemRectMax();

                ImGuizmo::SetDrawlist();
                ImGuizmo::SetOrthographic(false);

                ImGuizmo::SetRect(
                    min.x,
                    min.y,
                    max.x - min.x,
                    max.y - min.y
                );

                float4x4 view_matrix = camera.GetViewMatrix();
                float4x4 projection_matrix = camera.GetProjectionMatrix();

				static ImGuizmo::OPERATION operation = ImGuizmo::ROTATE;

                float4x4 world_matrix = scene.GetWorldMatrix(selected_object);
                if (GetKeyState('T') & 0x8000) { operation = ImGuizmo::TRANSLATE; }
                if (GetKeyState('R') & 0x8000) { operation = ImGuizmo::ROTATE; }
                if (GetKeyState('E') & 0x8000) { operation = ImGuizmo::SCALE; }

                float4x4 view_proj = MatrixMultiply(view_matrix, projection_matrix);

                float4 world_pos = world_matrix._4();
                // 画面外は消す
                float4 clip_pos = VectorMultiply(world_pos, view_proj);
                if (IsInsideClipSpace(clip_pos))
                {
                    if (ImGuizmo::Manipulate(
                        view_matrix.data(),
                        projection_matrix.data(),
                        operation,
                        ImGuizmo::LOCAL,
                        world_matrix.data()
                        ))
                    {
                        float4x4 local_matrix = world_matrix;

                        // 親のワールド行列を取得してローカル行列に変換
                        if (auto* parent = selected_object->GetParent())
                        {
                            float4x4 parent_world = scene.GetWorldMatrix(parent);
                            float4x4 inv_parent = Matrix4x4Inverse(parent_world);

                            local_matrix = MatrixMultiply(world_matrix, inv_parent);
                        }

                        float3 scale = float3::One;
                        float3 position = local_matrix._4();
                        Quaternion rotation = Quaternion::Identity;

                        MatrixDecompose(local_matrix, &scale, &rotation, &position);

                        transform.SetLocalPosition(position);
                        transform.SetLocalRotation(rotation);
                        transform.SetLocalScale(scale);
                    }
                }
            }
#endif
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

}