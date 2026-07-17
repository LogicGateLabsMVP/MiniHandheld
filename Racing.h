#pragma once

#include "Game.h"

class FRacingGame final : public FGame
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
	struct FEnemyCar
	{
		int16_t Y = 0;
		uint8_t Lane = 0;
		bool bActive = false;
	};

	static constexpr uint32_t StepMs = 50;

	static constexpr uint8_t LaneCount = 3;
	static constexpr int16_t LaneCenterX0 = 20;
	static constexpr int16_t LaneCenterX1 = 36;
	static constexpr int16_t LaneCenterX2 = 52;

	static constexpr int16_t RoadLeftX = 10;
	static constexpr int16_t RoadRightX = 62;
	static constexpr int16_t RoadMidX = 36;

	static constexpr int16_t PlayerY = 32;

	static constexpr int16_t CarW = 5;
	static constexpr int16_t CarH = 7;

	static constexpr int16_t EnemySpawnY = -10;
	static constexpr int16_t EnemyDespawnY = 48;

	static constexpr uint8_t MaxEnemies = 5;

	bool bQuitToMenu = false;

	uint32_t AccumMs = 0;
	uint32_t SpawnAccumMs = 0;

	uint32_t CrashMs = 0;
	bool bCrashed = false;

	uint8_t PlayerLane = 1;
	uint8_t Speed = 2;

	int32_t Score = 0;
	int16_t Scroll = 0;

	FEnemyCar Enemies[MaxEnemies];

	void Reset();

	void HandleInput(const FInputState& Input);
	void StepWorld();

	void SpawnEnemy();
	bool IsLaneSpawnSafe(uint8_t Lane) const;

	bool CheckCollision() const;

	int16_t GetLaneCenterX(uint8_t Lane) const;

	void DrawRoad(U8G2& Display) const;
	void DrawDashColumn(U8G2& Display, int16_t X) const;

	void DrawPlayer(U8G2& Display) const;
	void DrawEnemies(U8G2& Display) const;
	void DrawHud(U8G2& Display) const;
	void DrawCrash(U8G2& Display) const;
};
