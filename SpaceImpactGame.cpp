#include "SpaceImpactGame.h"

EGameId FSpaceImpactGame::GetId() const
{
	return EGameId::SpaceImpact;
}

const char* FSpaceImpactGame::GetName() const
{
	return "Space";
}

void FSpaceImpactGame::OnEnter()
{
	bQuitToMenu = false;
	Reset();
}

void FSpaceImpactGame::OnExit()
{
}

void FSpaceImpactGame::Update(const FGameTick& Tick)
{
	if (Tick.Input->Left.bDown && Tick.Input->Right.bDown)
	{
		bQuitToMenu = true;
		return;
	}

	HandleInput(*Tick.Input, Tick.DeltaMs);

	AccumMs += Tick.DeltaMs;
	while (AccumMs >= StepMs)
	{
		AccumMs -= StepMs;
		StepWorld();
	}
}

void FSpaceImpactGame::Render(U8G2& Display)
{
	Display.clearBuffer();

	RenderHud(Display);
	RenderWorld(Display);

	Display.sendBuffer();
}

bool FSpaceImpactGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FSpaceImpactGame::Reset()
{
	ShipY = 20;
	Score = 0;

	for (int32_t i = 0; i < kMaxAsteroids; ++i)
	{
		Asteroids[i].bActive = false;
	}

	for (int32_t i = 0; i < kMaxLasers; ++i)
	{
		Lasers[i].bActive = false;
	}

	AccumMs = 0;
	SpawnAccumMs = 0;
	ShipMoveAccumMs = 0;
}

void FSpaceImpactGame::DieAndRestart()
{
	Reset();
}

void FSpaceImpactGame::HandleInput(const FInputState& Input, uint32_t DeltaMs)
{
	ShipMoveAccumMs += DeltaMs;

	if (ShipMoveAccumMs >= ShipMoveIntervalMs)
	{
		ShipMoveAccumMs = 0;

		if (Input.Up.bDown)
		{
			ShipY -= 1;
		}
		else if (Input.Down.bDown)
		{
			ShipY += 1;
		}

		if (ShipY < 0) { ShipY = 0; }
		if (ShipY > 39) { ShipY = 39; }
	}

	if (Input.Right.bPressed)
	{
		SpawnLaser();
	}
}

void FSpaceImpactGame::SpawnLaser()
{
	for (int32_t i = 0; i < kMaxLasers; ++i)
	{
		if (!Lasers[i].bActive)
		{
			Lasers[i].bActive = true;
			Lasers[i].X = ShipX + 6;
			Lasers[i].Y = ShipY;
			return;
		}
	}
}

void FSpaceImpactGame::SpawnAsteroid()
{
	for (int32_t i = 0; i < kMaxAsteroids; ++i)
	{
		if (!Asteroids[i].bActive)
		{
			Asteroids[i].bActive = true;
			Asteroids[i].X = 71;
			Asteroids[i].Y = (int16_t)random(2, 38);
			return;
		}
	}
}

void FSpaceImpactGame::StepWorld()
{
	SpawnAccumMs += StepMs;
	if (SpawnAccumMs >= 550)
	{
		SpawnAccumMs = 0;
		SpawnAsteroid();
	}

	for (int32_t i = 0; i < kMaxLasers; ++i)
	{
		if (!Lasers[i].bActive) { continue; }
		Lasers[i].X += 3;
		if (Lasers[i].X > 72) { Lasers[i].bActive = false; }
	}

	for (int32_t i = 0; i < kMaxAsteroids; ++i)
	{
		if (!Asteroids[i].bActive) { continue; }
		Asteroids[i].X -= 1;
		if (Asteroids[i].X < -3) { Asteroids[i].bActive = false; }
	}

	for (int32_t a = 0; a < kMaxAsteroids; ++a)
	{
		if (!Asteroids[a].bActive) { continue; }

		for (int32_t l = 0; l < kMaxLasers; ++l)
		{
			if (!Lasers[l].bActive) { continue; }

			if (abs(Lasers[l].X - Asteroids[a].X) <= 2 && abs(Lasers[l].Y - Asteroids[a].Y) <= 2)
			{
				Lasers[l].bActive = false;
				Asteroids[a].bActive = false;
				Score += 10;
				break;
			}
		}
	}

	for (int32_t a = 0; a < kMaxAsteroids; ++a)
	{
		if (!Asteroids[a].bActive) { continue; }

		if (abs(Asteroids[a].X - ShipX) <= 3 && abs(Asteroids[a].Y - ShipY) <= 3)
		{
			DieAndRestart();
			return;
		}
	}
}

void FSpaceImpactGame::RenderHud(U8G2& Display)
{
	Display.setFont(u8g2_font_5x7_tr);
	Display.setCursor(2, 8);
	Display.print("Score:");
	Display.print(Score);
}

void FSpaceImpactGame::RenderWorld(U8G2& Display)
{
	Display.drawBox(ShipX, ShipY - 1, 4, 3);
	Display.drawPixel(ShipX + 4, ShipY);

	for (int32_t i = 0; i < kMaxLasers; ++i)
	{
		if (!Lasers[i].bActive) { continue; }
		Display.drawHLine(Lasers[i].X, Lasers[i].Y, 4);
	}

	for (int32_t i = 0; i < kMaxAsteroids; ++i)
	{
		if (!Asteroids[i].bActive) { continue; }
		Display.drawFrame(Asteroids[i].X - 1, Asteroids[i].Y - 1, 3, 3);
	}
}
