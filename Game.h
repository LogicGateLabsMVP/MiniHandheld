#pragma once

#include "CommonSettings.h"

class FGame
{
public:
	virtual ~FGame() {}

	virtual EGameId GetId() const = 0;
	virtual const char* GetName() const = 0;

	virtual void OnEnter() = 0;
	virtual void OnExit() = 0;

	virtual void Update(const FGameTick& Tick) = 0;
	virtual void Render(U8G2& Display) = 0;

	virtual bool WantsToQuitToMenu() const = 0;
};
