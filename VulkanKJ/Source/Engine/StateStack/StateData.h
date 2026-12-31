#pragma once
#include "GameLoop.h"

#include <array>
#include <vector>

enum class StateID
{
	Gameplay,
	Count,
};

namespace Wonder
{
	struct SystemData
	{
		GameLoop::GameLoopSystem system;
		bool disabled = false;
	};

	struct StateData
	{
		std::array<std::vector<SystemData>, static_cast<int>(GameLoop::GameLoopPhase::Count)> systems;

		std::array<bool, static_cast<int>(GameLoop::GameLoopPhase::Count)> letThroughFlags{};

		void AddFunction(const GameLoop::GameLoopPhase aPhase, GameLoop::GameLoopSystem aFunction,bool aStartDisabled = false)
		{
			systems[static_cast<int>(aPhase)].emplace_back(aFunction, aStartDisabled);
		}
	};
}

