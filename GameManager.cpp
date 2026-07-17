#include "GameManager.h"

void FGameManager::Init(FGame** InGames, uint8_t InGameCount)
{
	Games = InGames;
	GameCount = InGameCount;

	SelectedIndex = 0;
	ScrollIndex = 0;

	ActiveGame = nullptr;
}

void FGameManager::UpdateAndRender(const FGameTick& Tick, U8G2& Display)
{
	if (ActiveGame == nullptr)
	{
		UpdateMenu(Tick);
		RenderMenu(Display);
		return;
	}

	ActiveGame->Update(Tick);
	ActiveGame->Render(Display);

	if (ActiveGame->WantsToQuitToMenu())
	{
		StopActiveGame();
	}
}

void FGameManager::UpdateMenu(const FGameTick& Tick)
{
	if (GameCount == 0)
	{
		return;
	}

	if (Tick.Input->Up.bPressed)
	{
		SelectedIndex = PrevIndex(SelectedIndex);
	}

	if (Tick.Input->Down.bPressed)
	{
		SelectedIndex = NextIndex(SelectedIndex);
	}

	ScrollIndex = ClampScrollForSelected(SelectedIndex, ScrollIndex);

	if (Tick.Input->Right.bPressed)
	{
		StartSelectedGame();
	}
}

void FGameManager::RenderMenu(U8G2& Display)
{
	Display.clearBuffer();

	Display.drawFrame(0, 0, 72, 40);

	Display.setFont(u8g2_font_6x10_tr);
	Display.drawStr(10, 12, "Games");

	Display.setFont(u8g2_font_5x7_tr);

	const int16_t VisibleCount = GetMaxVisibleItems();
	const int16_t First = ScrollIndex;
	const int16_t LastExclusive = (int16_t)min((int32_t)GameCount, (int32_t)(First + VisibleCount));

	const int16_t BaseY = 22;
	const int16_t StepY = 8;

	for (int16_t i = First; i < LastExclusive; ++i)
	{
		const int16_t Local = (int16_t)(i - First);
		const int16_t Y = (int16_t)(BaseY + Local * StepY);

		const bool bSelected = (i == SelectedIndex);

		if (bSelected)
		{
			Display.drawBox(2, Y - 7, 68, 9);
			Display.setDrawColor(0);
			Display.setCursor(6, Y);
			Display.print(">");
			Display.print(Games[i]->GetName());
			Display.setDrawColor(1);
		}
		else
		{
			Display.setCursor(6, Y);
			Display.print(" ");
			Display.print(Games[i]->GetName());
		}
	}

	const bool bHasMoreAbove = (ScrollIndex > 0);
	const bool bHasMoreBelow = ((ScrollIndex + VisibleCount) < (int16_t)GameCount);

	if (bHasMoreAbove)
	{
		Display.drawTriangle(67, 14, 71, 14, 69, 11);
	}

	if (bHasMoreBelow)
	{
		Display.drawTriangle(67, 39, 71, 39, 69, 36);
	}

	Display.sendBuffer();
}

void FGameManager::StartSelectedGame()
{
	if (GameCount == 0)
	{
		return;
	}

	ActiveGame = Games[SelectedIndex];
	if (ActiveGame != nullptr)
	{
		ActiveGame->OnEnter();
	}
}

void FGameManager::StopActiveGame()
{
	if (ActiveGame != nullptr)
	{
		ActiveGame->OnExit();
		ActiveGame = nullptr;
	}
}

int16_t FGameManager::NextIndex(int16_t Index) const
{
	if (GameCount == 0)
	{
		return 0;
	}

	Index = (int16_t)(Index + 1);
	if (Index >= (int16_t)GameCount)
	{
		Index = 0;
	}

	return Index;
}

int16_t FGameManager::PrevIndex(int16_t Index) const
{
	if (GameCount == 0)
	{
		return 0;
	}

	Index = (int16_t)(Index - 1);
	if (Index < 0)
	{
		Index = (int16_t)(GameCount - 1);
	}

	return Index;
}

int16_t FGameManager::GetMaxVisibleItems() const
{
	return 3;
}

int16_t FGameManager::ClampScrollForSelected(int16_t InSelected, int16_t InScroll) const
{
	const int16_t VisibleCount = GetMaxVisibleItems();

	if (InSelected < InScroll)
	{
		InScroll = InSelected;
	}

	const int16_t LastVisible = (int16_t)(InScroll + VisibleCount - 1);
	if (InSelected > LastVisible)
	{
		InScroll = (int16_t)(InSelected - (VisibleCount - 1));
	}

	int32_t MaxScroll32 = (int32_t)GameCount - (int32_t)VisibleCount;
	if (MaxScroll32 < 0)
	{
		MaxScroll32 = 0;
	}

	if (InScroll > (int16_t)MaxScroll32)
	{
		InScroll = (int16_t)MaxScroll32;
	}

	if (InScroll < 0)
	{
		InScroll = 0;
	}

	return InScroll;
}

