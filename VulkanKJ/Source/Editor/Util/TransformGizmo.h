#pragma once
// ReSharper disable once CppUnusedIncludeDirective
#include <glm/mat4x4.hpp>
#include <imgui/imgui.h>
#include <imguizmo/ImGuizmo.h>
#include <Util/Flags.h>

namespace Vulkan
{
	struct CameraData;
}

class CameraController;


namespace Wonder
{
	enum GizmoAllowFlag
	{
		GizmoAllowFlag_Translation = BIT(0),
		GizmoAllowFlag_Rotation = BIT(1),
		GizmoAllowFlag_Scale = BIT(2),
		GizmoAllowFlag_Local = BIT(3),
	};
	
	class TransformGizmo
	{
	public:
		bool DrawAndApply(const Vulkan::CameraData& aCamera, const glm::mat4x4& aReferenceTransform, glm::mat4x4& aTransformationOutput,
			glm::vec2 aViewportPos, glm::vec2 aViewportSize, bool aOrthographic = false, bool aDisplay = true);

		bool DrawAndApplyTranslation(const Vulkan::CameraData& aCamera, const glm::vec3& aReferencePosition, glm::vec3& aTranslationOutput,
			glm::vec2 aViewportPos, glm::vec2 aViewportSize, bool aOrthographic = false, bool aDisplay = true);

		ImGuizmo::OPERATION& AccessCurrentOperation();
		ImGuizmo::MODE& AccessCurrentMode();
		Flags<GizmoAllowFlag>& AccessAllowFlags();
		
		void DisplaySettingsEdit();
		void SettingsInputUpdate();

		bool StartIfNotStarted();
		glm::mat4x4 StopAndGetReference();

		void SetIsVisible(bool aIsVisible);
		
		bool IsHovered() const;
		bool IsManipulating() const;
		bool IsDone() const;
		bool IsVisible() const;
	private:
		glm::mat4x4 myReferenceOutput;
		bool myHasStarted                      = false;
		bool myIsVisible{};
		ImGuizmo::OPERATION myCurrentOperation = ImGuizmo::TRANSLATE;
		ImGuizmo::MODE myCurrentMode           = ImGuizmo::WORLD;
		
		Flags<GizmoAllowFlag> myAllowFlags = Flags<GizmoAllowFlag>::All();
	};
}

