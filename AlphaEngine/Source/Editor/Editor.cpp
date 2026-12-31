#include "Editor.h"
#include <imgui/imgui.h>

#include "ViewportPanel.h"
#include "Core/Reflection.h"

#include "RenderFoundation/Module.h"
#include "Renderer/RenderSystem.h"

namespace Alpha
{

    EPropertyWidget ResolveWidget(entt::meta_type type)
    {
        if (type == entt::resolve<bool>())
        {
            return EPropertyWidget::Checkbox;
        }

        if (type == entt::resolve<float>())
        {
            return EPropertyWidget::Drag;
        }

        if (type == entt::resolve<float3>())
        {
            return EPropertyWidget::Drag;
        }
        if (type == entt::resolve<float4x4>())
        {
            return EPropertyWidget::Input;
        }
        if (type.is_enum())
        {
            return EPropertyWidget::Combo;
        }


        return EPropertyWidget::Slider;
    }

	void DrawMetaInspector(entt::meta_any& instance)
    {
        const auto type = instance.type();

        // 登録されているプロパティを列挙
        for (auto&& [id, data] : type.data())
        {
            const String name{ data.name() };

            if (name.empty())
                continue;

            entt::meta_any value = data.get(instance);

            if (!value)
                continue;

            ImGui::PushID(static_cast<int>(id));

            const auto* metadata = static_cast<const PropertyMetadata*>(data.custom());

            entt::meta_type value_type = data.type();

            EPropertyWidget widget = EPropertyWidget::Auto;
            EPropertyFlags flags = EPropertyFlags::None;

            float min = 0.0f;
            float max = 0.0f;
            float step = 0.1f;

            if (metadata)
            {
                widget = metadata->widget;
                flags = metadata->flags;
                min = metadata->min;
                max = metadata->max;
                step = metadata->step;
            }

            if (widget == EPropertyWidget::Auto)
            {
                widget = ResolveWidget(value_type);
            }

            bool is_read_only = data.is_const() || EnumHasFlag(flags, EPropertyFlags::ReadOnly);

            bool is_change = false;
            if (widget == EPropertyWidget::Input)
            {

                if (value_type == entt::resolve<float>())
                {
                    auto& v = value.cast<float&>();

                    is_change = ImGui::InputFloat(name.c_str(), &v, step, step * 10);
                }
                if (value_type == entt::resolve<float2>())
                {
                    auto& v = value.cast<float2&>();

                    is_change = ImGui::InputFloat2(name.c_str(), v.data());
                }
                if (value_type == entt::resolve<float3>())
                {
                    auto& v = value.cast<float3&>();

                    is_change = ImGui::InputFloat3(name.c_str(), v.data());
                }
                if (value_type == entt::resolve<float4>())
                {
                    auto& v = value.cast<float4&>();

                    is_change = ImGui::InputFloat4(name.c_str(), v.data());
                }
                if (value_type == entt::resolve<float4x4>())
                {
                    auto& v = value.cast<float4x4&>();

                    ImGui::PushID(name.c_str());

                    is_change |= ImGui::InputFloat4("Row 0", v._1().data());
                    is_change |= ImGui::InputFloat4("Row 1", v._2().data());
                    is_change |= ImGui::InputFloat4("Row 2", v._3().data());
                    is_change |= ImGui::InputFloat4("Row 3", v._4().data());

                    ImGui::PopID();
                }
            }
            if (widget == EPropertyWidget::SliderInput)
            {

                if (value_type == entt::resolve<float>())
                {
                    auto& v = value.cast<float&>();

                    is_change = ImGui::SliderFloat(name.c_str(), &v, min, max);
                }
                if (value_type == entt::resolve<float2>())
                {
                    auto& v = value.cast<float2&>();

                    is_change = ImGui::SliderFloat2(name.c_str(), v.data(), min, max);
                }
                if (value_type == entt::resolve<float3>())
                {
                    auto& v = value.cast<float3&>();

                    is_change = ImGui::SliderFloat3(name.c_str(), v.data(), min, max);
                }
                if (value_type == entt::resolve<float4>())
                {
                    auto& v = value.cast<float4&>();

                    is_change = ImGui::SliderFloat4(name.c_str(), v.data(), min, max);
                }
            }

            if (widget == EPropertyWidget::Drag)
            {
                if (value_type == entt::resolve<float>())
                {
                    auto& v = value.cast<float&>();

                    is_change = ImGui::DragFloat(name.c_str(), &v, step, min, max);
                }
                if (value_type == entt::resolve<float2>())
                {
                    auto& v = value.cast<float2&>();

                    is_change = ImGui::DragFloat2(name.c_str(), v.data(), step, min, max);
                }
                if (value_type == entt::resolve<float3>())
                {
                    auto& v = value.cast<float3&>();

                    is_change = ImGui::DragFloat3(name.c_str(), v.data(), step, min, max);
                }
                if (value_type == entt::resolve<float4>())
                {
                    auto& v = value.cast<float4&>();

                    is_change = ImGui::DragFloat4(name.c_str(), v.data(), step, min, max);
                }
            }
            if (widget == EPropertyWidget::Color)
            {
                if (value_type == entt::resolve<float3>())
                {
                    auto& v = value.cast<float3&>();

                    is_change = ImGui::ColorEdit3(name.c_str(), v.data());
                }
                if (value_type == entt::resolve<float4>())
                {
                    auto& v = value.cast<float4&>();

                    is_change = ImGui::ColorEdit4(name.c_str(), v.data());
                }

            }

            if (widget == EPropertyWidget::Checkbox)
            {
                if (value_type == entt::resolve<bool>())
                {
                    auto& v = value.cast<bool&>();

                    is_change = ImGui::Checkbox(name.c_str(), &v);
                }
            }

            if (widget == EPropertyWidget::Combo)
            {
                const char* preview = "Unknown";

                for (auto&& [id, enum_data] : value_type.data())
                {
                    if (enum_data.get({}) == value)
                    {
                        preview = enum_data.name();
                        break;
                    }
                }

                if (ImGui::BeginCombo(name.c_str(), preview))
                {
                    for (auto&& [id, enum_data] : value_type.data())
                    {
                        auto enum_value = enum_data.get({});

                        const bool is_selected = (enum_value == value);

                        if (ImGui::Selectable(enum_data.name(), is_selected))
                        {
                            value = enum_value;
                            is_change = true;
                        }

                        if (is_selected)
                        {
                            ImGui::SetItemDefaultFocus();
                        }
                    }

                    ImGui::EndCombo();
                }

            }

            if (is_change)
            {
                if (data.set(instance, value))
                {
                    auto updated = data.get(instance);

                }
            }

            ImGui::PopID();
        }
    }

    void DrawAddComponent(entt::registry& registry, entt::entity entity)
    {
        if (ImGui::Button("Add Component", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("AddComponentPopup");
        }

        if (ImGui::BeginPopup("AddComponentPopup"))
        {
            for (auto&& [id, type] : entt::resolve())
            {
                auto add_func = type.func(
                    entt::hashed_string::value("AddComponent")
                );

                if (!add_func)
                    continue;

                // 既に持っているコンポーネントは表示しない
                auto* storage = registry.storage(type.info().hash());

                if (storage && storage->contains(entity))
                    continue;

                String name{ type.name() };

                if (ImGui::Selectable(name.c_str()))
                {
                    auto result = add_func.invoke(
                        {},
                        entt::forward_as_meta(registry),
                        entity
                    );

                    if (result && result.cast<bool>())
                    {
                        ImGui::CloseCurrentPopup();
                    }
                }
            }

            ImGui::EndPopup();
        }
    }

    void DrawCreateObject(Scene& scene)
    {
        if (ImGui::Button("Create Object", ImVec2(-1, 0)))
        {
			scene.CreateObject("New Object");

        }
    }

    bool Editor::Initialize()
    {
        m_camera.m_transform.SetLocalPosition(Vector3(-10.0f, 5.f, -10.0f));

        
        return true;
    }

    void Editor::Finalize()
    {
    }

    void Editor::Update(Scene& scene)
    {
        float dt = 1.0f / 60;

        m_camera.Update(dt);
    }

   /* void DrawApplicationInfo()
    {
        ImGui::Begin("Application Info");

        const float fps = ImGui::GetIO().Framerate;
        const float frame_time = fps > 0.0f ? 1000.0f / fps : 0.0f;

        ImGui::Text("Application average: %.3f ms/frame (%.1f FPS)", frame_time, fps);

        ImGui::Separator();
        ImGui::Text("GPU Profile");

        auto* profiler = RenderCore::Get().GetGPUProfiler();
        auto& records = profiler->GetCollectedRecords();

        float gpu_frame_total_ms = 0.0f;
        for (auto& record : records)
        {
            gpu_frame_total_ms += record.elapsed_ms;
        }

        if (ImGui::BeginTable("GPU_Profile_Table", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
        {
            ImGui::TableSetupColumn("Pass", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 80.0f);
            ImGui::TableSetupColumn("Ratio", ImGuiTableColumnFlags_WidthFixed, 60.0f);
            ImGui::TableHeadersRow();

            for (auto& record : records)
            {
                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%s", record.name.c_str());

                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%.3f ms", record.elapsed_ms);

                ImGui::TableSetColumnIndex(2);
                float percentage = (gpu_frame_total_ms > 0.0f) ? (record.elapsed_ms / gpu_frame_total_ms) * 100.0f : 0.0f;
                ImGui::Text("%.1f%%", percentage);
            }

            ImGui::EndTable();
        }

        ImGui::Spacing();
        ImGui::Separator();

        ImGui::Text("GPU Frame:       %.3f ms", gpu_frame_total_ms);

        const float target_60hz_ms = 1000.0f / 60.0f;
        float headroom_ms = target_60hz_ms - gpu_frame_total_ms;

        if (headroom_ms < 0.0f)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "GPU Headroom:    %.3f ms @60Hz (Over BUDGET!)", headroom_ms);
        }
        else
        {
            ImGui::Text("GPU Headroom:     %.3f ms @60Hz", headroom_ms);
        }
        auto scene_stats = render_system.GetSceneStats();
        ImGui::Text("Instance Count: %u", scene_stats.instance_count);
        ImGui::Text("Light Count: %u", scene_stats.light_count);



        auto draw_allocator_stats = [](const char* table_name, const auto& stats)
        {
            if (ImGui::BeginTable(table_name, 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
            {
                ImGui::TableSetupColumn("Allocator", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Used", ImGuiTableColumnFlags_WidthFixed, 90.0f);
                ImGui::TableSetupColumn("Capacity", ImGuiTableColumnFlags_WidthFixed, 90.0f);
                ImGui::TableSetupColumn("Remaining", ImGuiTableColumnFlags_WidthFixed, 90.0f);
                ImGui::TableSetupColumn("Usage", ImGuiTableColumnFlags_WidthFixed, 80.0f);
                ImGui::TableHeadersRow();

                for (const auto& stat : stats)
                {
                    const float usage =
                        stat.capacity > 0
                        ? static_cast<float>(stat.used_size) / static_cast<float>(stat.capacity)
                        : 0.0f;

                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%s", stat.name.c_str());

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%.2f MiB", static_cast<double>(stat.used_size) / (1024.0 * 1024.0));

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%.2f MiB", static_cast<double>(stat.capacity) / (1024.0 * 1024.0));

                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("%.2f MiB", static_cast<double>(stat.remaining_size) / (1024.0 * 1024.0));

                    ImGui::TableSetColumnIndex(4);
                    ImGui::ProgressBar(usage, ImVec2(-FLT_MIN, 0.0f));
                }

                ImGui::EndTable();
            }
        };

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Resource Allocators");

        const auto resource_alloc_stats = render_system.GetResourceAllocatorStats();
        draw_allocator_stats("Resource_Allocator_Table", resource_alloc_stats);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Scene Allocators");

        const auto scene_alloc_stats = render_system.GetSceneAllocatorStats();
        draw_allocator_stats("Scene_Allocator_Table", scene_alloc_stats);

        ImGui::End();
    }*/

    void Editor::Draw(Scene& scene, Renderer::RenderSystem& render_system)
    {
        ImGui::DockSpaceOverViewport();

        if (ImGui::BeginMainMenuBar())
        {
            if (ImGui::BeginMenu("File")) { ImGui::EndMenu(); }
            if (ImGui::BeginMenu("Window")) { ImGui::EndMenu(); }
            ImGui::EndMainMenuBar();
        }



        DrawHierarchy(scene);
        DrawInspector(scene);

        auto* graph = render_system.GetGraph();

        ImGui::Begin("RenderGraph Resources");

        if (ImGui::BeginTable("Textures", 1, ImGuiTableFlags_RowBg))
        {
            graph->GetTextureResources().ForEach(
                [&](const RenderFoundation::RGTextureResource& resource)
            {
                if (!resource.target)
                    return;

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);

                bool selected =
                    m_selected_resource_name == resource.name;

                if (ImGui::Selectable(
                    resource.name.c_str(),
                    selected,
                    ImGuiSelectableFlags_SpanAllColumns
                    ))
                {
                    m_selected_resource_name = resource.name;
                }
            }
            );

            ImGui::EndTable();
        }

        ImGui::End();

        Texture* texture = graph->FindTexture(m_selected_resource_name);

        if (!texture)
        {
            texture = graph->FindTexture("LitSceneColor");
        }

        ViewportPanel viewport_panel;
        viewport_panel.SetDisplayTexture(texture);
		viewport_panel.Draw(scene, m_selected_object, m_camera);

    }

    void Editor::DrawInspector(Scene& scene)
    {
        ImGui::Begin("Inspector");

        if (!m_selected_object)
        {
            ImGui::TextDisabled("No Entity Selected");
            ImGui::End();
            return;
        }

        auto& registry = scene.GetRegistry();

        entt::entity entity = m_selected_object->GetEntity();

        if (!registry.valid(entity))
        {
            m_selected_object = nullptr;
            ImGui::End();
            return;
        }

        for (auto&& [id, storage] : registry.storage())
        {
            if (!storage.contains(entity))
            {
                continue;
            }

            // Entity 管理用ストレージを除外
            if (storage.info() == entt::type_id<entt::entity>())
            {
                continue;
            }

            // コンポーネントのリフレクション情報
            auto meta_type = entt::resolve(storage.info());

            if (!meta_type)
            {
                continue;
            }

            // コンポーネント本体へのポインタ
            void* component = storage.value(entity);

            if (!component)
            {
                continue;
            }

            // リフレクション用の参照を生成
            auto instance = meta_type.from_void(component);

            // コンポーネント名
            String component_name{ meta_type.name() };

            if (ImGui::CollapsingHeader(component_name.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
            {
                DrawMetaInspector(instance);
            }
        }

		DrawAddComponent(registry, entity);

        ImGui::End();
    }


	void Editor::DrawHierarchy(SceneObject* object)
	{
		if (!object)
			return;
        ImGuiTreeNodeFlags flags =
            ImGuiTreeNodeFlags_OpenOnArrow |
            ImGuiTreeNodeFlags_OpenOnDoubleClick |
            ImGuiTreeNodeFlags_SpanAvailWidth;

        if (object->GetChildren().empty())
        {
            flags |= ImGuiTreeNodeFlags_Leaf;
        }

        // 選択中ならハイライト
        if (m_selected_object == object)
        {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        bool node_open = ImGui::TreeNodeEx(
            object,
            flags,
            "%s",
            object->GetName().c_str()
        );

        // クリックで選択
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        {
            m_selected_object = object;
        }

        if (node_open)
        {
            for (auto child : object->GetChildren())
            {
                DrawHierarchy(child);
            }

            ImGui::TreePop();
        }
	}


	void Editor::DrawHierarchy(Scene& scene)
	{
        ImGui::Begin("Hierarchy");

        for (auto& object : scene.GetRootObjects())
        {
            DrawHierarchy(object);
        }

        DrawCreateObject(scene);

        ImGui::End();
	}

}

