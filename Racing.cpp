#include "Racing.h"

EGameId FRacingGame::GetId() const
{
	return EGameId::Racing;
}

const char* FRacingGame::GetName() const
{
	return "Racing";
}

void FRacingGame::OnEnter()
{
	bQuitToMenu = false;
	Reset();
}

void FRacingGame::OnExit()
{
}

void FRacingGame::Update(const FGameTick& Tick)
{
	if (Tick.Input->Left.bDown && Tick.Input->Right.bDown)
	{
		bQuitToMenu = true;
		return;
	}

	if (bCrashed)
	{
		CrashMs += Tick.DeltaMs;
		if (CrashMs >= 900)
		{
			Reset();
		}
		return;
	}

	HandleInput(*Tick.Input);

	AccumMs += Tick.DeltaMs;
	while (AccumMs >= StepMs)
	{
		AccumMs -= StepMs;
		StepWorld();

		if (CheckCollision())
		{
			bCrashed = true;
			CrashMs = 0;
			break;
		}
	}
}

void FRacingGame::Render(U8G2& Display)
{
	Display.clearBuffer();

	DrawRoad(Display);
	DrawEnemies(Display);
	DrawPlayer(Display);
	DrawHud(Display);

	if (bCrashed)
	{
		DrawCrash(Display);
	}

	Display.sendBuffer();
}

bool FRacingGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FRacingGame::Reset()
{
	AccumMs = 0;
	SpawnAccumMs = 0;

	bCrashed = false;
	CrashMs = 0;

	PlayerLane = 1;
	Speed = 2;

	Score = 0;
	Scroll = 0;

	for (uint8_t i = 0; i < MaxEnemies; ++i)
	{
		Enemies[i].bActive = false;
	}
}

void FRacingGame::HandleInput(const FInputState& Input)
{
	if (Input.Left.bPressed)
	{
		if (PlayerLane > 0)
		{
			--PlayerLane;
		}
	}

	if (Input.Right.bPressed)
	{
		if (PlayerLane + 1 < LaneCount)
		{
			++PlayerLane;
		}
	}

	if (Input.Up.bPressed)
	{
		if (Speed < 4)
		{
			++Speed;
		}
	}

	if (Input.Down.bPressed)
	{
		if (Speed > 1)
		{
			--Speed;
		}
	}
}

void FRacingGame::StepWorld()
{
	Score += (int32_t)Speed;

	Scroll += (int16_t)Speed;
	while (Scroll >= 6)
	{
		Scroll -= 6;
	}

	uint32_t SpawnIntervalMs = 520;
	if (Speed == 1) { SpawnIntervalMs = 620; }
	if (Speed == 2) { SpawnIntervalMs = 520; }
	if (Speed == 3) { SpawnIntervalMs = 440; }
	if (Speed >= 4) { SpawnIntervalMs = 380; }

	SpawnAccumMs += StepMs;
	if (SpawnAccumMs >= SpawnIntervalMs)
	{
		SpawnAccumMs = 0;
		SpawnEnemy();
	}

	for (uint8_t i = 0; i < MaxEnemies; ++i)
	{
		if (!Enemies[i].bActive)
		{
			continue;
		}

		Enemies[i].Y = (int16_t)(Enemies[i].Y + (int16_t)Speed);

		if (Enemies[i].Y > EnemyDespawnY)
		{
			Enemies[i].bActive = false;
		}
	}
}

void FRacingGame::SpawnEnemy()
{
	int8_t Slot = -1;
	for (uint8_t i = 0; i < MaxEnemies; ++i)
	{
		if (!Enemies[i].bActive)
		{
			Slot = (int8_t)i;
			break;
		}
	}

	if (Slot < 0)
	{
		return;
	}

	uint8_t Lane = (uint8_t)random(0, LaneCount);

	for (uint8_t Attempts = 0; Attempts < 3; ++Attempts)
	{
		if (IsLaneSpawnSafe(Lane))
		{
			Enemies[(uint8_t)Slot].bActive = true;
			Enemies[(uint8_t)Slot].Lane = Lane;
			Enemies[(uint8_t)Slot].Y = EnemySpawnY;
			return;
		}

		Lane = (uint8_t)((Lane + 1) % LaneCount);
	}
}

bool FRacingGame::IsLaneSpawnSafe(uint8_t Lane) const
{
	for (uint8_t i = 0; i < MaxEnemies; ++i)
	{
		if (!Enemies[i].bActive)
		{
			continue;
		}

		if (Enemies[i].Lane != Lane)
		{
			continue;
		}

		if (Enemies[i].Y < 10)
		{
			return false;
		}
	}

	return true;
}

bool FRacingGame::CheckCollision() const
{
	for (uint8_t i = 0; i < MaxEnemies; ++i)
	{
		if (!Enemies[i].bActive)
		{
			continue;
		}

		if (Enemies[i].Lane != PlayerLane)
		{
			continue;
		}

		const int16_t Dy = (int16_t)abs((int32_t)Enemies[i].Y - (int32_t)(PlayerY - (CarH / 2)));
		if (Dy <= (CarH - 2))
		{
			return true;
		}
	}

	return false;
}

int16_t FRacingGame::GetLaneCenterX(uint8_t Lane) const
{
	if (Lane == 0) { return LaneCenterX0; }
	if (Lane == 1) { return LaneCenterX1; }
	return LaneCenterX2;
}

void FRacingGame::DrawRoad(U8G2& Display) const
{
	DrawDashColumn(Display, RoadLeftX);
	DrawDashColumn(Display, RoadRightX);
	DrawDashColumn(Display, RoadMidX);

	Display.drawVLine(28, 0, 40);
	Display.drawVLine(44, 0, 40);
}

void FRacingGame::DrawDashColumn(U8G2& Display, int16_t X) const
{
	int16_t Y = (int16_t)(-Scroll);

	while (Y < 40)
	{
		int16_t Y0 = Y;
		int16_t Y1 = (int16_t)(Y + 2);

		if (Y1 >= 0 && Y0 <= 39)
		{
			if (Y0 < 0) { Y0 = 0; }
			if (Y1 > 39) { Y1 = 39; }

			const int16_t Len = (int16_t)(Y1 - Y0 + 1);
			Display.drawVLine(X, Y0, Len);
		}

		Y = (int16_t)(Y + 6);
	}
}

void FRacingGame::DrawPlayer(U8G2& Display) const
{
	const int16_t Cx = GetLaneCenterX(PlayerLane);
	const int16_t X = (int16_t)(Cx - (CarW / 2));
	const int16_t Y = (int16_t)(PlayerY - (CarH / 2));

	Display.drawBox(X, Y, CarW, CarH);
	Display.drawPixel((int16_t)(Cx - 1), (int16_t)(Y + 1));
	Display.drawPixel((int16_t)(Cx + 1), (int16_t)(Y + 1));
}

void FRacingGame::DrawEnemies(U8G2& Display) const
{
	for (uint8_t i = 0; i < MaxEnemies; ++i)
	{
		if (!Enemies[i].bActive)
		{
			continue;
		}

		const int16_t Cx = GetLaneCenterX(Enemies[i].Lane);
		const int16_t X = (int16_t)(Cx - (CarW / 2));
		const int16_t Y = Enemies[i].Y;

		Display.drawFrame(X, Y, CarW, CarH);
		Display.drawPixel((int16_t)(Cx - 1), (int16_t)(Y + 1));
		Display.drawPixel((int16_t)(Cx + 1), (int16_t)(Y + 1));
	}
}

void FRacingGame::DrawHud(U8G2& Display) const
{
	Display.setFont(u8g2_font_5x7_tr);

	Display.setCursor(1, 8);
	Display.print("D:");
	Display.print((int32_t)(Score / 10));

	Display.setCursor(46, 8);
	Display.print("V:");
	Display.print((int32_t)Speed);
}

void FRacingGame::DrawCrash(U8G2& Display) const
{
	Display.drawBox(10, 14, 52, 12);
	Display.setDrawColor(0);
	Display.setFont(u8g2_font_6x10_tr);
	Display.drawStr(16, 24, "CRASH");
	Display.setDrawColor(1);
}
