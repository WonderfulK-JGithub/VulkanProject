#include "StateStack.h"

#include "magic_enum/magic_enum.hpp"

static Wonder::StateStack localStateStack;

Wonder::StateData& Wonder::StateStack::AccessStateData(StateID aId)
{
	return myStates[static_cast<int>(aId)];
}

void Wonder::StateStack::AddFunctionToAllStates(const GameLoop::GameLoopPhase aPhase, GameLoop::GameLoopSystem aFunction)
{
	for (auto& state : myStates)
	{
		state.AddFunction(aPhase,aFunction);
	}
}

void Wonder::StateStack::PushState(const StateID aId)
{
	myNextStack.push_back(aId);
}

void Wonder::StateStack::PhaseUpdate(GameLoop::GameLoopPhase aPhase)
{
	myPhaseLayer = 0;
	
	if (myStackOfStates.empty() == false)
	{
		StateData& topState = myStates[static_cast<int>(myStackOfStates.back())];

		for (auto& [updateFunction,disabled] : topState.systems[static_cast<int>(aPhase)])
		{
			if (disabled)
			{
				continue;
			}
			updateFunction();
			myExecutedSystems.insert(updateFunction);
		}
	}

	int currentIndex = static_cast<int>(myStackOfStates.size()) - 1;
	while (currentIndex > 0 && myStates[static_cast<int>(myStackOfStates[currentIndex])].letThroughFlags[static_cast<int>(aPhase)])
	{
		currentIndex--;

		StateData& currentState = myStates[static_cast<int>(myStackOfStates[currentIndex])];

		for (auto& [updateFunction, disabled] : currentState.systems[static_cast<int>(aPhase)])
		{
			if (disabled || myExecutedSystems.contains(updateFunction))
			{
				continue;
			}
			updateFunction();
			myExecutedSystems.insert(updateFunction);
		}
	}
	
	myExecutedSystems.clear();
}

void Wonder::StateStack::EnableSystem(StateID aId, GameLoop::GameLoopPhase aPhase, GameLoop::GameLoopSystem aSystem)
{
	auto& state = myStates[static_cast<int>(aId)];
	for (auto& systemData : state.systems[static_cast<int>(aPhase)])
	{
		if (systemData.system == aSystem)
		{
			systemData.disabled = false;
			break;
		}
	}
}

void Wonder::StateStack::DisableSystem(StateID aId, GameLoop::GameLoopPhase aPhase, GameLoop::GameLoopSystem aSystem)
{
	auto& state = myStates[static_cast<int>(aId)];
	for (auto& systemData : state.systems[static_cast<int>(aPhase)])
	{
		if (systemData.system == aSystem)
		{
			systemData.disabled = true;
			break;
		}
	}
}

void Wonder::StateStack::PopTopState()
{
	myNextStack.pop_back();
}

void Wonder::StateStack::PopUntilState(const StateID aId)
{
	while (myNextStack.empty() == false && myNextStack.back() != aId)
	{
		myNextStack.pop_back();
	}
}

void Wonder::StateStack::StackUpdate()
{
	myStackOfStates = myNextStack;
}

int& Wonder::StateStack::AccessPhaseLayer()
{
	return myPhaseLayer;
}

Wonder::StateStack& Wonder::StateStack::GetInstance()
{
	return localStateStack;
}

StateID Wonder::StateStack::GetTopStateID() const
{
	return myStackOfStates.back();
}

StateID Wonder::StateStack::GetSecondTopStateID() const
{
	if (myStackOfStates.size() < 2)
	{
		return StateID::Count;
	}
	
	return myStackOfStates[myStackOfStates.size() - 2];
}

bool Wonder::StateStack::TopStateHasPhysics() const
{
	switch (myStackOfStates.back())
	{
		default:
			return false;
		case StateID::Gameplay:
			return true;

	}
}

bool Wonder::StateStack::Empty() const
{
	return myStackOfStates.empty();
}

bool Wonder::StateStack::HasState(StateID aId) const
{
	for (auto& state : myStackOfStates)
	{
		if (state == aId)
		{
			return true;
		}
	}
	
	return false;
}
