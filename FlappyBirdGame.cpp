#include "FlappyBirdGame.h"
#include <math.h>

EGameId FFlappyBirdGame::GetId() const
{
	return EGameId::FlappyBird;
}

const char* FFlappyBirdGame::GetName() const
{
	return "Flappy";
}

void FFlappyBirdGame::OnEnter()
{
	bQuitToMenu = false;
	Reset();
}

void FFlappyBirdGame::OnExit()
{
}

void FFlappyBirdGame::Update(const FGameTick& Tick)
{
	if (Tick.Input->Left.bDown && Tick.Input->Right.bDown)
	{
		bQuitToMenu = true;
		return;
	}

	if (bDead)
	{
		DeadMs += Tick.DeltaMs;
		if (DeadMs >= 900)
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
			OnDeath();
			break;
		}

		UpdateScore();
	}
}

void FFlappyBirdGame::Render(U8G2& Display)
{
	Display.clearBuffer();

	RenderScene(Display);

	if (bDead)
	{
		RenderDeath(Display);
	}

	Display.sendBuffer();
}

bool FFlappyBirdGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FFlappyBirdGame::Reset()
{
	AccumMs = 0;

	bGameStarted = true;
	bDead = false;
	DeadMs = 0;

	Score = 0;

	BirdY = 14.0f;
	BirdVel = -0.30f;

	for (uint8_t i = 0; i < kMaxPipes; ++i)
	{
		Pipes[i].bActive = false;
		Pipes[i].bScored = false;
		Pipes[i].X = kSpawnX;
		Pipes[i].GapY = 18;
	}

	SpawnAccumMs = 0;
	SpawnIntervalMs = 980;
	bFirstPipeSpawned = false;

	SpawnPipe(true);
}

void FFlappyBirdGame::HandleInput(const FInputState& Input)
{
	if (Input.Right.bPressed || Input.Up.bPressed)
	{
		BirdVel = kFlapVel;
	}
}

void FFlappyBirdGame::StepWorld()
{
	UpdateBird();

	SpawnAccumMs += StepMs;
	if (SpawnAccumMs >= SpawnIntervalMs)
	{
		SpawnAccumMs = 0;
		SpawnPipe(false);

		if (SpawnIntervalMs > 740)
		{
			SpawnIntervalMs -= 8;
		}
	}

	UpdatePipes();
}

void FFlappyBirdGame::UpdateBird()
{
	BirdVel += kGravity;
	if (BirdVel > kMaxFallVel)
	{
		BirdVel = kMaxFallVel;
	}

	BirdY += BirdVel;

	if (BirdY < 0.0f)
	{
		BirdY = 0.0f;
		BirdVel = 0.0f;
	}

	if (BirdY > (float)(kGroundY - kBirdH))
	{
		BirdY = (float)(kGroundY - kBirdH);
	}
}

void FFlappyBirdGame::UpdatePipes()
{
	for (uint8_t i = 0; i < kMaxPipes; ++i)
	{
		if (!Pipes[i].bActive)
		{
			continue;
		}

		Pipes[i].X = (int16_t)(Pipes[i].X - kPipeSpeedPx);

		if (Pipes[i].X < -kPipeW)
		{
			Pipes[i].bActive = false;
		}
	}
}

void FFlappyBirdGame::SpawnPipe(bool bFirst)
{
	const int8_t Slot = FindFreePipeSlot();
	if (Slot < 0)
	{
		return;
	}

	Pipes[(uint8_t)Slot].bActive = true;
	Pipes[(uint8_t)Slot].bScored = false;
	Pipes[(uint8_t)Slot].GapY = RandomGapY();

	if (bFirst && !bFirstPipeSpawned)
	{
		Pipes[(uint8_t)Slot].X = kFirstSpawnX;
		bFirstPipeSpawned = true;
	}
	else
	{
		Pipes[(uint8_t)Slot].X = kSpawnX;
	}
}

int8_t FFlappyBirdGame::FindFreePipeSlot() const
{
	for (uint8_t i = 0; i < kMaxPipes; ++i)
	{
		if (!Pipes[i].bActive)
		{
			return (int8_t)i;
		}
	}

	int16_t OldestX = 32767;
	int8_t OldestIndex = 0;

	for (uint8_t i = 0; i < kMaxPipes; ++i)
	{
		if (Pipes[i].X < OldestX)
		{
			OldestX = Pipes[i].X;
			OldestIndex = (int8_t)i;
		}
	}

	return OldestIndex;
}

int16_t FFlappyBirdGame::ClampGapY(int16_t InY) const
{
	if (InY < kMinGapY) { return kMinGapY; }
	if (InY > kMaxGapY) { return kMaxGapY; }
	return InY;
}

int16_t FFlappyBirdGame::RandomGapY() const
{
	const int16_t Raw = (int16_t)random(kMinGapY, kMaxGapY + 1);
	return ClampGapY(Raw);
}

bool FFlappyBirdGame::CheckCollision() const
{
	const int16_t BirdX0 = kBirdX;
	const int16_t BirdY0 = (int16_t)BirdY;
	const int16_t BirdX1 = (int16_t)(BirdX0 + kBirdW - 1);
	const int16_t BirdY1 = (int16_t)(BirdY0 + kBirdH - 1);

	if (BirdY1 >= kGroundY)
	{
		return true;
	}

	for (uint8_t i = 0; i < kMaxPipes; ++i)
	{
		if (!Pipes[i].bActive)
		{
			continue;
		}

		const int16_t PipeX0 = Pipes[i].X;
		const int16_t PipeX1 = (int16_t)(PipeX0 + kPipeW - 1);

		if (BirdX1 < PipeX0 || BirdX0 > PipeX1)
		{
			continue;
		}

		const int16_t GapTop = (int16_t)(Pipes[i].GapY - (kGapH / 2));
		const int16_t GapBot = (int16_t)(GapTop + kGapH - 1);

		if (BirdY0 < GapTop || BirdY1 > GapBot)
		{
			return true;
		}
	}

	return false;
}

void FFlappyBirdGame::UpdateScore()
{
	for (uint8_t i = 0; i < kMaxPipes; ++i)
	{
		if (!Pipes[i].bActive || Pipes[i].bScored)
		{
			continue;
		}

		const int16_t PipeCenterX = (int16_t)(Pipes[i].X + (kPipeW / 2));
		if (PipeCenterX < kBirdX)
		{
			Pipes[i].bScored = true;
			++Score;
		}
	}
}

void FFlappyBirdGame::OnDeath()
{
	bDead = true;
	DeadMs = 0;
}

void FFlappyBirdGame::RenderScene(U8G2& Display) const
{
	RenderPipes(Display);
	RenderBird(Display);
	RenderHud(Display);

	Display.drawHLine(0, kGroundY, kW);
}

void FFlappyBirdGame::RenderBird(U8G2& Display) const
{
	const int16_t Y = (int16_t)BirdY;

	Display.drawBox(kBirdX, Y, kBirdW, kBirdH);
	Display.drawPixel((int16_t)(kBirdX + 2), (int16_t)(Y + 1));
}

void FFlappyBirdGame::RenderPipes(U8G2& Display) const
{
	for (uint8_t i = 0; i < kMaxPipes; ++i)
	{
		if (!Pipes[i].bActive)
		{
			continue;
		}

		const int16_t X = Pipes[i].X;

		const int16_t GapTop = (int16_t)(Pipes[i].GapY - (kGapH / 2));
		const int16_t GapBot = (int16_t)(GapTop + kGapH);

		if (GapTop > 0)
		{
			Display.drawBox(X, 0, kPipeW, GapTop);
			Display.drawFrame(X, 0, kPipeW, GapTop);
		}

		if (GapBot < kGroundY)
		{
			const int16_t H = (int16_t)(kGroundY - GapBot);
			Display.drawBox(X, GapBot, kPipeW, H);
			Display.drawFrame(X, GapBot, kPipeW, H);
		}

		Display.drawVLine((int16_t)(X + kPipeW), 0, kGroundY);
	}
}

void FFlappyBirdGame::RenderHud(U8G2& Display) const
{
	Display.setFont(u8g2_font_5x7_tr);

	Display.setCursor(2, 8);
	Display.print("S:");
	Display.print(Score);
}

void FFlappyBirdGame::RenderDeath(U8G2& Display) const
{
	Display.drawBox(10, 14, 52, 12);
	Display.setDrawColor(0);

	Display.setFont(u8g2_font_6x10_tr);
	Display.drawStr(16, 24, "DEAD");

	Display.setDrawColor(1);
}
