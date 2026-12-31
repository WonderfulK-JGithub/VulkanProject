#include "EditorWindows.h"

#include <imgui.h>
#include <Physics/Layers/PhysicsLayers.h>
#include <Util/Flags.h>
#include <Util/ImGuiUtil.h>
#include <Util/StringRegistry.h>

namespace Wonder
{
    static Flags<EditorWindowType> localOpenWindows;
}

static void DisplayPhysicsLayersWindow();

void Wonder::DisplayOpenWindows()
{
    if (localOpenWindows & EditorWindowType_PhysicsLayers)
    {
        DisplayPhysicsLayersWindow();
    }
}

void Wonder::OpenWindow(const EditorWindowType aWindowType)
{
    localOpenWindows |= aWindowType;
}


void DisplayPhysicsLayersWindow()
{
    bool open = true;

	constexpr float valueOffset = 30.f;

	using namespace Wonder::PhysicsLayers;
	//ImGui::SetNextWindowSize({ 500.f,500.f });
	
	if (ImGui::Begin("Engine Layers", &open, 0))
	{
		if (ImGui::BeginTabBar("Physics"))
		{
			auto& layerNames = AccessLayerNames();
			if (ImGui::BeginTabItem("Physics layers"))
			{
				for (PhysicsLayer i = 0; i < MAX_NUMBER_OF_PHYSICS_LAYERS; ++i)
				{
					Wonder::ImGuiUtil::IdScope idScope{i};

					char stringBuffer[256]{};

					if (layerNames[i].IsEmpty() == false)
					{
						strncpy_s(stringBuffer, layerNames[i].GetString(), std::strlen(layerNames[i].GetString()));
					}

					if (i < NUM_DEFAULT_LAYERS)
					{
						ImGui::TextDisabled(std::string("[" + std::to_string(i) + "]").c_str());
						ImGui::SameLine(valueOffset);
						ImGui::TextDisabled(layerNames[i].GetString());
					}
					else
					{
						ImGui::TextUnformatted(std::string("[" + std::to_string(i) + "]").c_str());
						ImGui::SameLine(valueOffset);

						ImGui::InputText("##layerName", stringBuffer, sizeof(stringBuffer));

						if (ImGui::IsItemDeactivatedAfterEdit())
						{
							layerNames[i] = Tga::StringRegistry::RegisterOrGetString(stringBuffer);
						}

						ImGui::SameLine();

						ImGui::Checkbox("##IsStatic", &AccessIsStaticInfos()[i]);
					}
				}
				
				ImGui::EndTabItem();
			}
			
			if (ImGui::BeginTabItem("Collision Matrix"))
			{
				const PhysicsLayer matrixSideLength = GetLastLayer() + 1;
				constexpr uint32_t columnOffset = 1;
				const uint32_t tableSideLength = matrixSideLength + columnOffset;

				if (ImGui::BeginTable("Collision Matrix", matrixSideLength + columnOffset, ImGuiTableFlags_BordersH | ImGuiTableFlags_Resizable))
				{
					ImGui::TableNextRow();
					for (PhysicsLayer columnLayer = 0; columnLayer < matrixSideLength; ++columnLayer)
					{
						ImGui::TableSetColumnIndex(columnLayer + columnOffset);
						ImGui::TextUnformatted(layerNames[matrixSideLength - columnLayer - 1].GetString());
					}
				
					for (PhysicsLayer rowLayer = 0; rowLayer < matrixSideLength; ++rowLayer)
					{
						ImGui::TableNextRow();
						Wonder::ImGuiUtil::IdScope rowIdScope{rowLayer};
						for (uint32_t columnIndex = 0; columnIndex < tableSideLength - rowLayer; ++columnIndex)
						{
							ImGui::TableSetColumnIndex(columnIndex);
							if (columnIndex == 0)
							{
								ImGui::TextUnformatted(layerNames[rowLayer].GetString());
							}
							else
							{
								Wonder::ImGuiUtil::IdScope columnIdScope{columnIndex};
							
								PhysicsLayer columnLayer = matrixSideLength - columnIndex;

								bool allowCollision = DoLayersCollide(rowLayer,columnLayer);
								if ((Wonder::ImGuiUtil::DisplayBoolCheckbox("##CheckBox",&allowCollision) & Wonder::InfoFlag_ChangedValue) !=
									0)
								{
									SetLayerCollision(rowLayer, columnLayer,allowCollision);
								}
							}
						}
					}


					ImGui::EndTable();
				}
				
				ImGui::EndTabItem();
			}
			
			ImGui::EndTabBar();
		}
	}
	ImGui::End();

	if (open == false)
	{
		Wonder::localOpenWindows &= ~Flags<Wonder::EditorWindowType>(Wonder::EditorWindowType_PhysicsLayers);
		SaveLayers();
	}
}