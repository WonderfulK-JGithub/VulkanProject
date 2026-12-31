#pragma once
#include "StateData.h"

#include <unordered_set>

namespace Wonder
{
	class StateStack
	{
	public:
		
		StateData& AccessStateData(StateID aId);
		void AddFunctionToAllStates(const GameLoop::GameLoopPhase aPhase, GameLoop::GameLoopSystem aFunction);

		void PushState(StateID aId);

		void PhaseUpdate(GameLoop::GameLoopPhase aPhase);

		void EnableSystem(StateID aId, GameLoop::GameLoopPhase aPhase, GameLoop::GameLoopSystem aSystem);
		void DisableSystem(StateID aId, GameLoop::GameLoopPhase aPhase, GameLoop::GameLoopSystem aSystem);

		void PopTopState();
		void PopUntilState(StateID aId);

		void StackUpdate();

		int& AccessPhaseLayer();

		static StateStack& GetInstance();

		StateID GetTopStateID() const;
		StateID GetSecondTopStateID() const;
		
		bool TopStateHasPhysics() const;
		bool Empty() const;
		bool HasState(StateID aId) const;
	private:
		int myPhaseLayer{};
		
		std::unordered_set<GameLoop::GameLoopSystem> myExecutedSystems;

		std::array<StateData, static_cast<int>(StateID::Count)> myStates;
		
		std::vector<StateID> myStackOfStates;
		std::vector<StateID> myNextStack;
	};
}

