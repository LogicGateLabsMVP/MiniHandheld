#include "DinoRunGame.h"
#include <math.h>

EGameId FDinoRunGame::GetId() const
{
	return EGameId::DinoRun;
}

const char* FDinoRunGame::GetName() const
{
	return "Dino";
}

void FDinoRunGame::OnEnter()
{
	bQuitToMenu = false;
	Reset();
}

void FDinoRunGame::OnExit()
{
}

void FDinoRunGame::Update(const FGameTick& Tick)
{
	if (Tick.Input->Left.bDown && Tick.Input->Right.bDown)
	{
		bQuitToMenu = true;
		return;
	}

	if (!bStarted)
	{
		StartIfNeeded(*Tick.Input);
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

void FDinoRunGame::Render(U8G2& Display)
{
	Display.clearBuffer();

	if (!bStarted)
	{
		RenderTitle(Display);
		Display.sendBuffer();
		return;
	}

	RenderScene(Display);

	if (bDead)
	{
		RenderDeath(Display);
	}

	Display.sendBuffer();
}

bool FDinoRunGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FDinoRunGame::Reset()
{
	AccumMs = 0;

	bStarted = false;
	bDead = false;
	DeadMs = 0;

	Score = 0;
	SpeedAccum = 0;

	DinoY = (float)(kGroundY - kDinoH);
	DinoVel = 0.0f;
	bOnGround = true;
	bDucking = false;

	for (uint8_t i = 0; i < kMaxObstacles; ++i)
	{
		Obstacles[i].bActive = false;
		Obstacles[i].bScored = false;
		Obstacles[i].X = kSpawnX;
		Obstacles[i].Type = 0;
	}

	SpawnAccumMs = 0;
	NextSpawnMs = 700;

	Scroll = 0;
	SpeedPx = 2;
}

void FDinoRunGame::StartIfNeeded(const FInputState& Input)
{
	if (Input.Up.bPressed || Input.Right.bPressed || Input.Down.bPressed)
	{
		bStarted = true;
		SpawnObstacle();
		SpawnAccumMs = 0;
	}
}

void FDinoRunGame::HandleInput(const FInputState& Input)
{
	bDucking = Input.Down.bDown;

	const bool bJumpPressed = (Input.Up.bPressed || Input.Right.bPressed);

	if (bJumpPressed && bOnGround && !bDucking)
	{
		DinoVel = kJumpVel;
		bOnGround = false;
	}
}

void FDinoRunGame::StepWorld()
{
	SpeedAccum += StepMs;
	if (SpeedAccum >= 1200)
	{
		SpeedAccum = 0;
		if (SpeedPx < 4)
		{
			++SpeedPx;
		}
	}

	Scroll = (int16_t)(Scroll + SpeedPx);
	while (Scroll >= 8)
	{
		Scroll = (int16_t)(Scroll - 8);
	}

	UpdateDino();

	SpawnAccumMs += StepMs;
	if (SpawnAccumMs >= NextSpawnMs)
	{
		SpawnAccumMs = 0;
		SpawnObstacle();

		const uint32_t Range = (uint32_t)(kMaxSpawnMs - kMinSpawnMs);
		NextSpawnMs = (uint32_t)(kMinSpawnMs + (uint32_t)random(0, (int32_t)Range + 1));
	}

	UpdateObstacles();
}

void FDinoRunGame::UpdateDino()
{
	if (bOnGround)
	{
		DinoY = (float)(kGroundY - GetDinoH());
		DinoVel = 0.0f;
		return;
	}

	DinoVel += kGravity;
	if (DinoVel > kMaxFallVel)
	{
		DinoVel = kMaxFallVel;
	}

	DinoY += DinoVel;

	const float GroundY = (float)(kGroundY - GetDinoH());
	if (DinoY >= GroundY)
	{
		DinoY = GroundY;
		DinoVel = 0.0f;
		bOnGround = true;
	}
}

void FDinoRunGame::UpdateObstacles()
{
	for (uint8_t i = 0; i < kMaxObstacles; ++i)
	{
		if (!Obstacles[i].bActive)
		{
			continue;
		}

		Obstacles[i].X = (int16_t)(Obstacles[i].X - (int16_t)SpeedPx);

		const int16_t W = ObstacleW(Obstacles[i].Type);
		if (Obstacles[i].X < -W)
		{
			Obstacles[i].bActive = false;
		}
	}
}

void FDinoRunGame::SpawnObstacle()
{
	const int8_t Slot = FindFreeObstacleSlot();
	if (Slot < 0)
	{
		return;
	}

	uint8_t Type = 0;

	if (Score > 20)
	{
		const uint8_t R = (uint8_t)random(0, 100);
		if (R < 25)
		{
			Type = 1;
		}
	}

	Obstacles[(uint8_t)Slot].bActive = true;
	Obstacles[(uint8_t)Slot].bScored = false;
	Obstacles[(uint8_t)Slot].Type = Type;
	Obstacles[(uint8_t)Slot].X = kSpawnX;
}

int8_t FDinoRunGame::FindFreeObstacleSlot() const
{
	for (uint8_t i = 0; i < kMaxObstacles; ++i)
	{
		if (!Obstacles[i].bActive)
		{
			return (int8_t)i;
		}
	}

	int16_t OldestX = 32767;
	int8_t OldestIndex = 0;

	for (uint8_t i = 0; i < kMaxObstacles; ++i)
	{
		if (Obstacles[i].X < OldestX)
		{
			OldestX = Obstacles[i].X;
			OldestIndex = (int8_t)i;
		}
	}

	return OldestIndex;
}

int16_t FDinoRunGame::GetDinoH() const
{
	return bDucking ? kDuckH : kDinoH;
}

int16_t FDinoRunGame::ObstacleW(uint8_t Type) const
{
	return (Type == 0) ? kCactusW : kBirdW;
}

int16_t FDinoRunGame::ObstacleH(uint8_t Type) const
{
	return (Type == 0) ? kCactusH : kBirdH;
}

int16_t FDinoRunGame::ObstacleY(uint8_t Type) const
{
	if (Type == 0)
	{
		return (int16_t)(kGroundY - kCactusH);
	}

	const int16_t Y0 = (int16_t)(kGroundY - 8);
	const int16_t Y1 = (int16_t)(kGroundY - 14);
	return (random(0, 2) == 0) ? Y0 : Y1;
}

bool FDinoRunGame::CheckCollision() const
{
	const int16_t DinoX0 = kDinoX;
	const int16_t DinoY0 = (int16_t)DinoY;
	const int16_t DinoX1 = (int16_t)(DinoX0 + kDinoW - 1);
	const int16_t DinoY1 = (int16_t)(DinoY0 + GetDinoH() - 1);

	if (DinoY1 >= (kGroundY + kGroundThickness))
	{
		return true;
	}

	for (uint8_t i = 0; i < kMaxObstacles; ++i)
	{
		if (!Obstacles[i].bActive)
		{
			continue;
		}

		const uint8_t Type = Obstacles[i].Type;
		const int16_t X0 = Obstacles[i].X;
		const int16_t W = ObstacleW(Type);
		const int16_t H = ObstacleH(Type);

		const int16_t Y0 = (Type == 0) ? (int16_t)(kGroundY - H) : ObstacleY(Type);

		const int16_t X1 = (int16_t)(X0 + W - 1);
		const int16_t Y1 = (int16_t)(Y0 + H - 1);

		if (DinoX1 < X0 || DinoX0 > X1)
		{
			continue;
		}

		if (DinoY1 < Y0 || DinoY0 > Y1)
		{
			continue;
		}

		return true;
	}

	return false;
}

void FDinoRunGame::UpdateScore()
{
	for (uint8_t i = 0; i < kMaxObstacles; ++i)
	{
		if (!Obstacles[i].bActive || Obstacles[i].bScored)
		{
			continue;
		}

		const int16_t W = ObstacleW(Obstacles[i].Type);
		const int16_t Right = (int16_t)(Obstacles[i].X + W);

		if (Right < kDinoX)
		{
			Obstacles[i].bScored = true;
			++Score;
		}
	}
}

void FDinoRunGame::OnDeath()
{
	bDead = true;
	DeadMs = 0;
}

void FDinoRunGame::RenderTitle(U8G2& Display) const
{
	Display.drawFrame(0, 0, 72, 40);

	Display.setFont(u8g2_font_6x10_tr);
	Display.drawStr(12, 14, "DINO RUN");

	Display.setFont(u8g2_font_5x7_tr);
	Display.drawStr(6, 28, "UP jump, DOWN");

	Display.setCursor(6, 36);
	Display.print("duck, X menu");
}

void FDinoRunGame::RenderScene(U8G2& Display) const
{
	RenderGround(Display);
	RenderObstacles(Display);
	RenderDino(Display);
	RenderHud(Display);
}

void FDinoRunGame::RenderGround(U8G2& Display) const
{
	Display.drawHLine(0, kGroundY, kW);

	int16_t X = (int16_t)(-Scroll);
	while (X < kW)
	{
		Display.drawPixel(X, (int16_t)(kGroundY + 1));
		Display.drawPixel((int16_t)(X + 3), (int16_t)(kGroundY + 1));
		X = (int16_t)(X + 8);
	}
}

void FDinoRunGame::RenderDino(U8G2& Display) const
{
	const int16_t Y = (int16_t)DinoY;
	const int16_t H = GetDinoH();

	Display.drawBox(kDinoX, Y, kDinoW, H);

	if (bDucking)
	{
		Display.drawHLine((int16_t)(kDinoX + 1), (int16_t)(Y + H - 1), (uint8_t)(kDinoW - 2));
	}
	else
	{
		Display.drawPixel((int16_t)(kDinoX + 4), (int16_t)(Y + 2));
	}
}

void FDinoRunGame::RenderObstacles(U8G2& Display) const
{
	for (uint8_t i = 0; i < kMaxObstacles; ++i)
	{
		if (!Obstacles[i].bActive)
		{
			continue;
		}

		const uint8_t Type = Obstacles[i].Type;

		if (Type == 0)
		{
			RenderCactus(Display, Obstacles[i].X);
		}
		else
		{
			const int16_t Y = ObstacleY(Type);
			RenderBird(Display, Obstacles[i].X, Y);
		}
	}
}

void FDinoRunGame::RenderCactus(U8G2& Display, int16_t X) const
{
	const int16_t Y = (int16_t)(kGroundY - kCactusH);

	Display.drawFrame(X, Y, kCactusW, kCactusH);
	Display.drawVLine((int16_t)(X + 1), (int16_t)(Y + 1), (uint8_t)(kCactusH - 2));
	Display.drawVLine((int16_t)(X + 2), (int16_t)(Y + 2), (uint8_t)(kCactusH - 3));
}

void FDinoRunGame::RenderBird(U8G2& Display, int16_t X, int16_t Y) const
{
	Display.drawFrame(X, Y, kBirdW, kBirdH);
	Display.drawPixel((int16_t)(X + 1), (int16_t)(Y + 1));
	Display.drawPixel((int16_t)(X + 4), (int16_t)(Y + 1));
}

void FDinoRunGame::RenderHud(U8G2& Display) const
{
	Display.setFont(u8g2_font_5x7_tr);

	Display.setCursor(2, 8);
	Display.print("S:");
	Display.print(Score);

	Display.setCursor(42, 8);
	Display.print("V:");
	Display.print((int32_t)SpeedPx);
}

void FDinoRunGame::RenderDeath(U8G2& Display) const
{
	Display.drawBox(10, 14, 52, 12);
	Display.setDrawColor(0);

	Display.setFont(u8g2_font_6x10_tr);
	Display.drawStr(18, 24, "DEAD");

	Display.setDrawColor(1);
}
