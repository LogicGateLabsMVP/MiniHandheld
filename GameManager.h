#pragma once

#include "Game.h"

class FGameManager
{
public:
	void Init(FGame** InGames, uint8_t InGameCount);
	void UpdateAndRender(const FGameTick& Tick, U8G2& Display);

private:
	FGame** Games = nullptr;
	uint8_t GameCount = 0;

	int16_t SelectedIndex = 0;
	int16_t ScrollIndex = 0;

	FGame* ActiveGame = nullptr;

	void UpdateMenu(const FGameTick& Tick);
	void RenderMenu(U8G2& Display);

	void StartSelectedGame();
	void StopActiveGame();

	int16_t NextIndex(int16_t Index) const;
	int16_t PrevIndex(int16_t Index) const;

	int16_t ClampScrollForSelected(int16_t InSelected, int16_t InScroll) const;
	int16_t GetMaxVisibleItems() const;
};
