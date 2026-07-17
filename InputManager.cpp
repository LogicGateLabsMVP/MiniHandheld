#include "InputManager.h"

void FInputManager::Init()
{
	pinMode(kBtnUpPin, INPUT_PULLUP);
	pinMode(kBtnDownPin, INPUT_PULLUP);
	pinMode(kBtnLeftPin, INPUT_PULLUP);
	pinMode(kBtnRightPin, INPUT_PULLUP);

	ReadRaw();
	GStable = GRaw;
}

void FInputManager::Tick(uint32_t NowMs)
{
	(void)NowMs;

	ClearEdges(GState);
	ReadRaw();

	UpdateDebounced(GRaw.Up, GStable.Up, GCounterUp, GState.Up);
	UpdateDebounced(GRaw.Down, GStable.Down, GCounterDown, GState.Down);
	UpdateDebounced(GRaw.Left, GStable.Left, GCounterLeft, GState.Left);
	UpdateDebounced(GRaw.Right, GStable.Right, GCounterRight, GState.Right);
}

const FInputState& FInputManager::GetState() const
{
	return GState;
}

void FInputManager::ClearEdges(FInputState& State)
{
	State.Up.bPressed = false;
	State.Up.bReleased = false;

	State.Down.bPressed = false;
	State.Down.bReleased = false;

	State.Left.bPressed = false;
	State.Left.bReleased = false;

	State.Right.bPressed = false;
	State.Right.bReleased = false;
}

bool FInputManager::IsPressedRaw(uint8_t Pin)
{
	return (digitalRead(Pin) == LOW);
}

void FInputManager::ReadRaw()
{
	GRaw.Up.bDown = IsPressedRaw(kBtnUpPin);
	GRaw.Down.bDown = IsPressedRaw(kBtnDownPin);
	GRaw.Left.bDown = IsPressedRaw(kBtnLeftPin);
	GRaw.Right.bDown = IsPressedRaw(kBtnRightPin);
}

void FInputManager::UpdateDebounced(const FButtonState& Raw, FButtonState& Stable, uint8_t& Counter, FButtonState& Out)
{
	if (Raw.bDown != Stable.bDown)
	{
		++Counter;

		if (Counter >= kDebounceFrames)
		{
			const bool bWasDown = Stable.bDown;
			Stable.bDown = Raw.bDown;

			Out.bPressed = (!bWasDown && Stable.bDown);
			Out.bReleased = (bWasDown && !Stable.bDown);
			Out.bDown = Stable.bDown;

			Counter = 0;
		}
	}
	else
	{
		Counter = 0;
		Out.bDown = Stable.bDown;
	}
}
