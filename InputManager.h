#pragma once

#include "CommonSettings.h"

class FInputManager
{
public:
	void Init();
	void Tick(uint32_t NowMs);
	const FInputState& GetState() const;

private:
	static constexpr uint8_t kDebounceFrames = 2;

	FInputState GRaw;
	FInputState GStable;
	FInputState GState;

	uint8_t GCounterUp = 0;
	uint8_t GCounterDown = 0;
	uint8_t GCounterLeft = 0;
	uint8_t GCounterRight = 0;

	static void ClearEdges(FInputState& State);
	static bool IsPressedRaw(uint8_t Pin);
	void ReadRaw();

	static void UpdateDebounced(const FButtonState& Raw, FButtonState& Stable, uint8_t& Counter, FButtonState& Out);
};
