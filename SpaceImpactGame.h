#pragma once

#include "Game.h"

class FSpaceImpactGame final : public FGame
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
	struct FAsteroid
	{
		int16_t X = 0;
		int16_t Y = 0;
		bool bActive = false;
	};

	struct FLaser
	{
		int16_t X = 0;
		int16_t Y = 0;
		bool bActive = false;
	};

	bool bQuitToMenu = false;

	static constexpr uint32_t StepMs = 50;
	static constexpr uint32_t ShipMoveIntervalMs = 120;

	uint32_t AccumMs = 0;
	uint32_t SpawnAccumMs = 0;
	uint32_t ShipMoveAccumMs = 0;

	int16_t ShipY = 20;
	static constexpr int16_t ShipX = 1;

	int32_t Score = 0;

	static constexpr int32_t kMaxAsteroids = 6;
	static constexpr int32_t kMaxLasers = 4;

	FAsteroid Asteroids[kMaxAsteroids];
	FLaser Lasers[kMaxLasers];

	void Reset();
	void DieAndRestart();

	void HandleInput(const FInputState& Input, uint32_t DeltaMs);

	void SpawnLaser();
	void SpawnAsteroid();

	void StepWorld();

	void RenderHud(U8G2& Display);
	void RenderWorld(U8G2& Display);
};
