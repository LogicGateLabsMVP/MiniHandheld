#pragma once

#include "Game.h"

class FBreakoutGame final : public FGame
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
	static constexpr int16_t kW = 72;
	static constexpr int16_t kH = 40;

	static constexpr uint32_t StepMs = 16;

	static constexpr int16_t kPaddleW = 14;
	static constexpr int16_t kPaddleH = 2;
	static constexpr int16_t kPaddleY = 37;

	static constexpr int16_t kBallSize = 2;

	static constexpr int16_t kBricksCols = 8;
	static constexpr int16_t kBricksRows = 4;

	static constexpr int16_t kBrickW = 8;
	static constexpr int16_t kBrickH = 3;

	static constexpr int16_t kBricksX0 = 4;
	static constexpr int16_t kBricksY0 = 4;

	static constexpr int16_t kWallLeft = 0;
	static constexpr int16_t kWallRight = 71;
	static constexpr int16_t kWallTop = 0;

	static constexpr float kBaseBallSpeed = 0.45f;

	bool bQuitToMenu = false;

	uint32_t AccumMs = 0;

	bool bStarted = false;
	bool bLost = false;
	bool bWon = false;
	uint32_t EndMs = 0;

	int32_t Score = 0;

	int16_t PaddleX = 29;

	float BallX = 36.0f;
	float BallY = 28.0f;
	float BallVx = 1.0f;
	float BallVy = -1.0f;

	uint8_t Bricks[kBricksRows][kBricksCols];

	void Reset();
	void ResetBallOnPaddle();

	void HandleInput(const FInputState& Input);
	void StepWorld();

	void SpawnBricks();
	bool AreBricksCleared() const;

	void UpdateBall();
	void CollideWalls();
	void CollidePaddle();
	void CollideBricks();

	bool HitBrickAt(int16_t Px, int16_t Py, int16_t& OutRow, int16_t& OutCol) const;
	void DestroyBrick(int16_t Row, int16_t Col);

	void Lose();
	void Win();

	void RenderTitle(U8G2& Display) const;
	void RenderHud(U8G2& Display) const;
	void RenderScene(U8G2& Display) const;
	void RenderBricks(U8G2& Display) const;
	void RenderPaddle(U8G2& Display) const;
	void RenderBall(U8G2& Display) const;
	void RenderEnd(U8G2& Display) const;

	int16_t ClampPaddleX(int16_t X) const;
	float Signf(float V) const;
};
