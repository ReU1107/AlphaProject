#include "Editor.h"
#include <imgui/imgui.h>
#include "Core/Reflection.h"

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

