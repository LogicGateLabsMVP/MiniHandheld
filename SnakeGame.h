#pragma once

#include "Game.h"

class FSnakeGame final : public FGame
{
public:
	virtual EGameId GetId() const override;
	virtual const char* GetName() const override;

	virtual void OnEnter() override;
	virtual void OnExit() override;

	virtual void Update(const FGameTick& Tick) override;
	virtual void Render(U8G2& Display) override;

	virtual bool WantsToQuitToMenu() const override;

private:
	struct FPoint
	{
		int8_t X;
		int8_t Y;
	};

	static constexpr int32_t kCellSize = 4;
	static constexpr int32_t kGridW = 18;
	static constexpr int32_t kGridH = 7;
	static constexpr int32_t kYOffset = 12;

	FPoint Snake[100];
	int32_t SnakeLen = 3;
	FPoint Food;

	int8_t DirX = 1;
	int8_t DirY = 0;

	int32_t Score = 0;

	bool bGameStarted = false;
	bool bQuitToMenu = false;

	uint32_t AccumMs = 0;
	static constexpr uint32_t StepMs = 110;

	void ResetGame();
	void SpawnFood();
	void HandleInput(const FInputState& Input);
	void Step();

	void DrawTitle(U8G2& Display);
	void DrawGame(U8G2& Display);
};
