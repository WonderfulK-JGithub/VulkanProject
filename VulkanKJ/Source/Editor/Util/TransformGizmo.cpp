#include "TransformGizmo.h"

#include <IconFontHeaders/IconsLucide.h>
#include <imgui/imgui.h>
#include <imguizmo/ImGuizmo.h>
#include <Input/KeyboardInput.h>
#include <Input/MouseInput.h>
#include <Util/Logging/Logging.h>
#include <Vulkan/VkInit/Swapchain.h>

bool Wonder::TransformGizmo::DrawAndApply(const Vulkan::CameraData& aCamera, const glm::mat4x4& aReferenceTransform,
	glm::mat4x4& aTransformationOutput, const glm::vec2 aViewportPos, const glm::vec2 aViewportSize, const bool aOrthographic, const bool aDisplay) 
{
	ImGuizmo::SetID(ImGui::GetID(&aTransformationOutput));

	ImGui::SetItemDefaultFocus();
	
	const glm::mat4x4 view                 = aCamera.view;
	const glm::mat4x4 proj          = aCamera.projection;

	float left   = static_cast<float>(aViewportPos.x);
	float top    = static_cast<float>(aViewportPos.y);
	float width  = static_cast<float>(aViewportSize.x);
	float height = static_cast<float>(aViewportSize.y);

	ImGuizmo::SetRect(left, top, width, height);

	ImGuizmo::SetOrthographic(aOrthographic);
	ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());

	glm::mat4x4 transformBefore = aReferenceTransform;

	float snap[3] = {0.f};
	
	bool useSnap = ImGui::GetIO().KeyCtrl;
	if (useSnap)
	{
		if (myCurrentOperation == ImGuizmo::SCALE)
		{
			snap[0] = 1.f;
			snap[1] = 1.f;
			snap[2] = 1.f;
		}
		else if (myCurrentOperation == ImGuizmo::ROTATE)
		{
			snap[0] = 90.f;
			snap[1] = 90.f;
			snap[2] = 90.f;
		}
		else
		{
			snap[0] = 1.f;
			snap[1] = 1.f;
			snap[2] = 1.f;
		}
	}

	glm::mat4x4 transformAfter = transformBefore;

	ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());

	bool manipulated = Manipulate(&view[0].x, &proj[0].x, myCurrentOperation, myCurrentMode, &transformAfter[0].x,
	                              nullptr, snap, nullptr, nullptr, aDisplay);
	
	aTransformationOutput = glm::identity<glm::mat4x4>();
	
	if (myCurrentOperation == ImGuizmo::TRANSLATE)
	{
		aTransformationOutput[3][0] = transformAfter[3][0] - transformBefore[3][0];
		aTransformationOutput[3][1] = transformAfter[3][1] - transformBefore[3][1];
		aTransformationOutput[3][2] = transformAfter[3][2] - transformBefore[3][2];
	}
	else if (myCurrentOperation == ImGuizmo::ROTATE)
	{
		transformBefore[3] = glm::vec4(0.f,0.f,0.f,1.f);
		transformAfter[3] = glm::vec4(0.f,0.f,0.f,1.f);
		aTransformationOutput = transformAfter * glm::inverse(transformBefore);
	}
	else
	{
		aTransformationOutput = transformAfter * glm::inverse(transformBefore);
	}
	
	

	myReferenceOutput *= aTransformationOutput;
	
	myIsVisible = true;

	return manipulated;
}

bool Wonder::TransformGizmo::DrawAndApplyTranslation(const Vulkan::CameraData& aCamera, const glm::vec3& aReferencePosition,
	glm::vec3& aTranslationOutput, const glm::vec2 aViewportPos, const glm::vec2 aViewportSize, const bool aOrthographic, const bool aDisplay)
{
	const glm::mat4x4 referenceTransform = glm::translate(glm::mat4x4(1.f),aReferencePosition);
	glm::mat4x4 outPut;
	ImGuizmo::OPERATION savedOperation = myCurrentOperation;
	myCurrentOperation                 = ImGuizmo::TRANSLATE;
	bool result                        = DrawAndApply(aCamera, referenceTransform, outPut, aViewportPos, aViewportSize, aOrthographic, aDisplay);
	myCurrentOperation                 = savedOperation;

	aTranslationOutput = outPut[3];
	myIsVisible = true;
	return result;
}

ImGuizmo::OPERATION& Wonder::TransformGizmo::AccessCurrentOperation()
{
	return myCurrentOperation;
}

ImGuizmo::MODE& Wonder::TransformGizmo::AccessCurrentMode()
{
	return myCurrentMode;
}

Flags<Wonder::GizmoAllowFlag>& Wonder::TransformGizmo::AccessAllowFlags()
{
	return myAllowFlags;
}

void Wonder::TransformGizmo::DisplaySettingsEdit()
{
	ImVec2 size{20.f,20.f};
	
	if (myAllowFlags & GizmoAllowFlag_Translation)
	{
		bool selected = myCurrentOperation == ImGuizmo::TRANSLATE;
		if (ImGui::Selectable(ICON_LC_AXIS_3D,selected,0,size))
		{
			myCurrentOperation = ImGuizmo::TRANSLATE;
		}
	}
	if (myAllowFlags & GizmoAllowFlag_Rotation)
	{
		ImGui::SameLine();
		bool selected = myCurrentOperation == ImGuizmo::ROTATE;
		if (ImGui::Selectable(ICON_LC_ROTATE_3D,selected,0,size))
		{
			myCurrentOperation = ImGuizmo::ROTATE;
		}
	}
	if (myAllowFlags & GizmoAllowFlag_Scale)
	{
		ImGui::SameLine();
		bool selected = myCurrentOperation == ImGuizmo::SCALE;
		if (ImGui::Selectable(ICON_LC_SCALE_3D,selected,0,size))
		{
			myCurrentOperation = ImGuizmo::SCALE;
		}
	}
	if (myAllowFlags & GizmoAllowFlag_Local)
	{
		ImGui::SameLine();
		bool isLocal = myCurrentMode == ImGuizmo::MODE::LOCAL;
		if (ImGui::Selectable(isLocal ? ICON_LC_PERSON_STANDING : ICON_LC_GLOBE,false,0,size))
		{
			myCurrentMode = isLocal ? ImGuizmo::MODE::WORLD : ImGuizmo::MODE::LOCAL;
		}
	}
}

void Wonder::TransformGizmo::SettingsInputUpdate()
{
	if (MouseInput::IsButtonDown(MouseInput::MouseButton::Right))
	{
		return;
	}
	
	if (myAllowFlags & GizmoAllowFlag_Translation)
	{
		if (KeyboardInput::IsKeyPressed(KeyboardInput::Keycode::W))
		{
			myCurrentOperation = ImGuizmo::TRANSLATE;
		}
	}
	if (myAllowFlags & GizmoAllowFlag_Rotation)
	{
		if (KeyboardInput::IsKeyPressed(KeyboardInput::Keycode::E))
		{
			myCurrentOperation = ImGuizmo::ROTATE;
		}
	}
	if (myAllowFlags & GizmoAllowFlag_Scale)
	{
		if (KeyboardInput::IsKeyPressed(KeyboardInput::Keycode::R))
		{
			myCurrentOperation = ImGuizmo::SCALE;
		}
	}
}

bool Wonder::TransformGizmo::StartIfNotStarted()
{
	if (myHasStarted == false)
	{
		myHasStarted = true;
		return true;
	}
	return false;
}

glm::mat4x4 Wonder::TransformGizmo::StopAndGetReference()
{
	const glm::mat4x4 bruhCopy = myReferenceOutput;
	myReferenceOutput              = glm::identity<glm::mat4x4>();
	myHasStarted                   = false;

	return bruhCopy;
}

void Wonder::TransformGizmo::SetIsVisible(const bool aIsVisible)
{
	myIsVisible = aIsVisible;
}

bool Wonder::TransformGizmo::IsVisible() const
{
	return myIsVisible;
}

bool Wonder::TransformGizmo::IsHovered() const
{
	return ImGuizmo::IsOver() && myIsVisible;
}

bool Wonder::TransformGizmo::IsManipulating() const
{
	return myHasStarted;
}

bool Wonder::TransformGizmo::IsDone() const
{
	return ImGuizmo::IsUsing() == false && myHasStarted;
}
