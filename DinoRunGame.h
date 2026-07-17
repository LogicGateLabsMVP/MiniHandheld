#pragma once

#include "Game.h"

class FDinoRunGame final : public FGame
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
	struct FObstacle
	{
		int16_t X = 0;
		uint8_t Type = 0;
		bool bActive = false;
		bool bScored = false;
	};

	static constexpr int16_t kW = 72;
	static constexpr int16_t kH = 40;

	static constexpr uint32_t StepMs = 20;

	static constexpr int16_t kGroundY = 32;
	static constexpr int16_t kGroundThickness = 2;

	static constexpr int16_t kDinoX = 10;
	static constexpr int16_t kDinoW = 6;
	static constexpr int16_t kDinoH = 8;

	static constexpr int16_t kDuckH = 5;

	static constexpr float kGravity = 0.42f;
	static constexpr float kJumpVel = -4.2f;
	static constexpr float kMaxFallVel = 5.2f;

	static constexpr uint8_t kMaxObstacles = 5;

	static constexpr int16_t kSpawnX = 80;

	static constexpr int16_t kCactusW = 4;
	static constexpr int16_t kCactusH = 7;

	static constexpr int16_t kBirdW = 6;
	static constexpr int16_t kBirdH = 3;

	static constexpr uint32_t kMinSpawnMs = 420;
	static constexpr uint32_t kMaxSpawnMs = 980;

	bool bQuitToMenu = false;

	uint32_t AccumMs = 0;

	bool bStarted = false;
	bool bDead = false;
	uint32_t DeadMs = 0;

	int32_t Score = 0;
	uint32_t SpeedAccum = 0;

	float DinoY = (float)(kGroundY - kDinoH);
	float DinoVel = 0.0f;

	bool bOnGround = true;
	bool bDucking = false;

	FObstacle Obstacles[kMaxObstacles];

	uint32_t SpawnAccumMs = 0;
	uint32_t NextSpawnMs = 700;

	int16_t Scroll = 0;

	uint8_t SpeedPx = 1;

	void Reset();
	void StartIfNeeded(const FInputState& Input);

	void HandleInput(const FInputState& Input);
	void StepWorld();

	void UpdateDino();
	void UpdateObstacles();

	void SpawnObstacle();
	int8_t FindFreeObstacleSlot() const;

	bool CheckCollision() const;
	void OnDeath();

	void UpdateScore();

	int16_t GetDinoH() const;

	int16_t ObstacleW(uint8_t Type) const;
	int16_t ObstacleH(uint8_t Type) const;
	int16_t ObstacleY(uint8_t Type) const;

	void RenderTitle(U8G2& Display) const;
	void RenderScene(U8G2& Display) const;
	void RenderDino(U8G2& Display) const;
	void RenderObstacles(U8G2& Display) const;
	void RenderGround(U8G2& Display) const;
	void RenderHud(U8G2& Display) const;
	void RenderDeath(U8G2& Display) const;

	void RenderCactus(U8G2& Display, int16_t X) const;
	void RenderBird(U8G2& Display, int16_t X, int16_t Y) const;
};
