#pragma once

#include "Game.h"

class FLabyrinthGame final : public FGame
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
	struct FCell
	{
		uint8_t X = 0;
		uint8_t Y = 0;
	};

	static constexpr int16_t kScreenW = 72;
	static constexpr int16_t kScreenH = 40;

	static constexpr uint8_t kCellW = 8;
	static constexpr uint8_t kCellH = 6;

	static constexpr uint8_t kMapW = (uint8_t)(kCellW * 2 + 1);
	static constexpr uint8_t kMapH = (uint8_t)(kCellH * 2 + 1);

	static constexpr uint8_t kTileEmpty = 0;
	static constexpr uint8_t kTileWall = 1;
	static constexpr uint8_t kTileExit = 2;

	static constexpr uint32_t StepMs = 50;

	static constexpr float kFov = 1.04719755f;

	static constexpr float kMoveStep = 0.18f;
	static constexpr float kRotStep = 0.18f;

	bool bQuitToMenu = false;

	uint32_t AccumMs = 0;

	bool bWon = false;
	uint32_t WinMs = 0;

	uint8_t Map[kMapH][kMapW];

	float PlayerX = 1.5f;
	float PlayerY = 1.5f;
	float PlayerA = 0.0f;

	FCell ExitCell;

	void ResetLevel();
	void GenerateMaze();
	void ComputeExitCell();

	void ClearMap();
	void FillWalls();

	uint8_t GetTile(int16_t X, int16_t Y) const;
	void SetTile(int16_t X, int16_t Y, uint8_t V);

	void HandleInput(const FInputState& Input);
	void StepWorld();

	bool TryMove(float Dx, float Dy);
	bool IsBlocked(float X, float Y) const;

	void Win();

	void Render3D(U8G2& Display);
	void RenderHud(U8G2& Display);
	void RenderWin(U8G2& Display);

	uint8_t Raycast(float RayA, float& OutDist, uint8_t& OutSide) const;

	bool PatternA(int16_t X, int16_t Y, int32_t Fade) const;
	bool PatternB(int16_t X, int16_t Y, int32_t Fade) const;
	bool PatternExit(int16_t X, int16_t Y, int32_t Fade) const;
};
