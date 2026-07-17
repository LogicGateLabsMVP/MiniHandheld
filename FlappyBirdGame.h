#pragma once

#include "Game.h"

class FFlappyBirdGame final : public FGame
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
	struct FPipe
	{
		int16_t X = 0;
		int16_t GapY = 18;
		bool bActive = false;
		bool bScored = false;
	};

	static constexpr int16_t kW = 72;
	static constexpr int16_t kH = 40;

	static constexpr uint32_t StepMs = 20;

	static constexpr int16_t kGroundY = 39;

	static constexpr int16_t kBirdX = 18;
	static constexpr int16_t kBirdW = 3;
	static constexpr int16_t kBirdH = 3;

	static constexpr int16_t kPipeW = 7;
	static constexpr int16_t kGapH = 18;

	static constexpr int16_t kMinGapY = 10;
	static constexpr int16_t kMaxGapY = 30;

	static constexpr int16_t kFirstSpawnX = 110;
	static constexpr int16_t kSpawnX = 88;

	static constexpr uint8_t kMaxPipes = 4;

	static constexpr float kGravity = 0.22f;
	static constexpr float kFlapVel = -2.25f;
	static constexpr float kMaxFallVel = 2.80f;

	static constexpr int16_t kPipeSpeedPx = 1;

	bool bQuitToMenu = false;

	uint32_t AccumMs = 0;

	bool bGameStarted = false;
	bool bDead = false;
	uint32_t DeadMs = 0;

	int32_t Score = 0;

	float BirdY = 16.0f;
	float BirdVel = -0.30f;

	FPipe Pipes[kMaxPipes];

	uint32_t SpawnAccumMs = 0;
	uint32_t SpawnIntervalMs = 980;

	bool bFirstPipeSpawned = false;

	void Reset();

	void HandleInput(const FInputState& Input);
	void StepWorld();

	void SpawnPipe(bool bFirst);
	int8_t FindFreePipeSlot() const;

	void UpdatePipes();
	void UpdateBird();

	bool CheckCollision() const;
	void OnDeath();

	void UpdateScore();

	void RenderScene(U8G2& Display) const;
	void RenderBird(U8G2& Display) const;
	void RenderPipes(U8G2& Display) const;
	void RenderHud(U8G2& Display) const;
	void RenderDeath(U8G2& Display) const;

	int16_t ClampGapY(int16_t InY) const;
	int16_t RandomGapY() const;
};
