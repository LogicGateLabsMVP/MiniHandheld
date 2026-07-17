#include "BreakoutGame.h"
#include <math.h>
#include <string.h>

EGameId FBreakoutGame::GetId() const
{
	return EGameId::Breakout;
}

const char* FBreakoutGame::GetName() const
{
	return "Breakout";
}

void FBreakoutGame::OnEnter()
{
	bQuitToMenu = false;
	Reset();
}

void FBreakoutGame::OnExit()
{
}

void FBreakoutGame::Update(const FGameTick& Tick)
{
	if (Tick.Input->Left.bDown && Tick.Input->Right.bDown)
	{
		bQuitToMenu = true;
		return;
	}

	if (!bStarted)
	{
		if (Tick.Input->Up.bPressed || Tick.Input->Right.bPressed || Tick.Input->Down.bPressed)
		{
			bStarted = true;
		}
	}

	if (bLost || bWon)
	{
		EndMs += Tick.DeltaMs;
		if (EndMs >= 900)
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
	}
}

void FBreakoutGame::Render(U8G2& Display)
{
	Display.clearBuffer();

	if (!bStarted)
	{
		RenderTitle(Display);
		Display.sendBuffer();
		return;
	}

	RenderScene(Display);

	if (bLost || bWon)
	{
		RenderEnd(Display);
	}

	Display.sendBuffer();
}

bool FBreakoutGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FBreakoutGame::Reset()
{
	AccumMs = 0;

	bStarted = false;
	bLost = false;
	bWon = false;
	EndMs = 0;

	Score = 0;

	PaddleX = 29;

	SpawnBricks();
	ResetBallOnPaddle();
}

void FBreakoutGame::ResetBallOnPaddle()
{
	BallX = (float)(PaddleX + (kPaddleW / 2));
	BallY = (float)(kPaddleY - 3);

	BallVx = 0.9f;
	BallVy = -1.1f;

	const float Len = sqrtf(BallVx * BallVx + BallVy * BallVy);
	if (Len > 0.0001f)
	{
		BallVx = (BallVx / Len) * kBaseBallSpeed;
		BallVy = (BallVy / Len) * kBaseBallSpeed;
	}
}

void FBreakoutGame::SpawnBricks()
{
	for (int16_t r = 0; r < kBricksRows; ++r)
	{
		for (int16_t c = 0; c < kBricksCols; ++c)
		{
			Bricks[r][c] = 1;
		}
	}
}

bool FBreakoutGame::AreBricksCleared() const
{
	for (int16_t r = 0; r < kBricksRows; ++r)
	{
		for (int16_t c = 0; c < kBricksCols; ++c)
		{
			if (Bricks[r][c] != 0)
			{
				return false;
			}
		}
	}

	return true;
}

void FBreakoutGame::HandleInput(const FInputState& Input)
{
	int16_t Move = 0;

	if (Input.Left.bDown && !Input.Right.bDown)
	{
		Move = -2;
	}
	else if (Input.Right.bDown && !Input.Left.bDown)
	{
		Move = 2;
	}

	if (Input.Down.bDown)
	{
		if (Move < 0) { Move = -3; }
		if (Move > 0) { Move = 3; }
	}

	PaddleX = ClampPaddleX((int16_t)(PaddleX + Move));
}

int16_t FBreakoutGame::ClampPaddleX(int16_t X) const
{
	const int16_t MinX = 0;
	const int16_t MaxX = (int16_t)(kW - kPaddleW);

	if (X < MinX) { return MinX; }
	if (X > MaxX) { return MaxX; }
	return X;
}

void FBreakoutGame::StepWorld()
{
	UpdateBall();
	CollideWalls();
	CollidePaddle();
	CollideBricks();

	if (BallY > (float)(kH + 4))
	{
		Lose();
		return;
	}

	if (AreBricksCleared())
	{
		Win();
	}
}

void FBreakoutGame::UpdateBall()
{
	BallX += BallVx;
	BallY += BallVy;
}

float FBreakoutGame::Signf(float V) const
{
	return (V < 0.0f) ? -1.0f : 1.0f;
}

void FBreakoutGame::CollideWalls()
{
	if (BallX < (float)kWallLeft)
	{
		BallX = (float)kWallLeft;
		BallVx = fabsf(BallVx);
	}

	if (BallX > (float)(kWallRight - (kBallSize - 1)))
	{
		BallX = (float)(kWallRight - (kBallSize - 1));
		BallVx = -fabsf(BallVx);
	}

	if (BallY < (float)kWallTop)
	{
		BallY = (float)kWallTop;
		BallVy = fabsf(BallVy);
	}
}

void FBreakoutGame::CollidePaddle()
{
	const int16_t Px0 = PaddleX;
	const int16_t Px1 = (int16_t)(PaddleX + kPaddleW - 1);

	const int16_t Py0 = kPaddleY;
	const int16_t Py1 = (int16_t)(kPaddleY + kPaddleH - 1);

	const int16_t Bx0 = (int16_t)BallX;
	const int16_t By0 = (int16_t)BallY;
	const int16_t Bx1 = (int16_t)(Bx0 + kBallSize - 1);
	const int16_t By1 = (int16_t)(By0 + kBallSize - 1);

	if (Bx1 < Px0 || Bx0 > Px1 || By1 < Py0 || By0 > Py1)
	{
		return;
	}

	BallY = (float)(Py0 - kBallSize);
	BallVy = -fabsf(BallVy);

	const float PaddleCenter = (float)(PaddleX + (kPaddleW / 2));
	const float BallCenter = (float)(BallX + 0.5f);
	float T = (BallCenter - PaddleCenter) / (float)(kPaddleW / 2);

	if (T < -1.0f) { T = -1.0f; }
	if (T > 1.0f) { T = 1.0f; }

	BallVx += T * 0.65f;

	const float Len = sqrtf(BallVx * BallVx + BallVy * BallVy);
	if (Len > 0.0001f)
	{
		const float Speed = kBaseBallSpeed + (float)(Score / 12) * 0.10f;
		BallVx = (BallVx / Len) * Speed;
		BallVy = (BallVy / Len) * Speed;
	}
}

bool FBreakoutGame::HitBrickAt(int16_t Px, int16_t Py, int16_t& OutRow, int16_t& OutCol) const
{
	const int16_t LocalX = (int16_t)(Px - kBricksX0);
	const int16_t LocalY = (int16_t)(Py - kBricksY0);

	if (LocalX < 0 || LocalY < 0)
	{
		return false;
	}

	const int16_t Col = (int16_t)(LocalX / kBrickW);
	const int16_t Row = (int16_t)(LocalY / kBrickH);

	if (Col < 0 || Col >= kBricksCols || Row < 0 || Row >= kBricksRows)
	{
		return false;
	}

	if (Bricks[Row][Col] == 0)
	{
		return false;
	}

	OutRow = Row;
	OutCol = Col;
	return true;
}

void FBreakoutGame::DestroyBrick(int16_t Row, int16_t Col)
{
	if (Row < 0 || Col < 0 || Row >= kBricksRows || Col >= kBricksCols)
	{
		return;
	}

	if (Bricks[Row][Col] == 0)
	{
		return;
	}

	Bricks[Row][Col] = 0;
	Score += 1;
}

void FBreakoutGame::CollideBricks()
{
	const int16_t Bx0 = (int16_t)BallX;
	const int16_t By0 = (int16_t)BallY;
	const int16_t Bx1 = (int16_t)(Bx0 + kBallSize - 1);
	const int16_t By1 = (int16_t)(By0 + kBallSize - 1);

	int16_t Row = -1;
	int16_t Col = -1;

	const bool bHitA = HitBrickAt(Bx0, By0, Row, Col);
	const bool bHitB = HitBrickAt(Bx1, By0, Row, Col);
	const bool bHitC = HitBrickAt(Bx0, By1, Row, Col);
	const bool bHitD = HitBrickAt(Bx1, By1, Row, Col);

	if (!(bHitA || bHitB || bHitC || bHitD))
	{
		return;
	}

	DestroyBrick(Row, Col);

	const float PrevX = BallX - BallVx;
	const float PrevY = BallY - BallVy;

	int16_t TestRow = -1;
	int16_t TestCol = -1;

	const bool bWasInsideX = HitBrickAt((int16_t)PrevX, By0, TestRow, TestCol) || HitBrickAt((int16_t)PrevX, By1, TestRow, TestCol);
	const bool bWasInsideY = HitBrickAt(Bx0, (int16_t)PrevY, TestRow, TestCol) || HitBrickAt(Bx1, (int16_t)PrevY, TestRow, TestCol);

	if (bWasInsideX && !bWasInsideY)
	{
		BallVy = -BallVy;
	}
	else if (!bWasInsideX && bWasInsideY)
	{
		BallVx = -BallVx;
	}
	else
	{
		BallVy = -BallVy;
	}
}

void FBreakoutGame::Lose()
{
	bLost = true;
	EndMs = 0;
}

void FBreakoutGame::Win()
{
	bWon = true;
	EndMs = 0;
}

void FBreakoutGame::RenderTitle(U8G2& Display) const
{
	Display.drawFrame(0, 0, 72, 40);

	Display.setFont(u8g2_font_6x10_tr);
	Display.drawStr(10, 14, "BREAKOUT");

	Display.setFont(u8g2_font_5x7_tr);
	Display.drawStr(6, 28, "L/R move, X");

	Display.setCursor(6, 36);
	Display.print("start, hold LR");
}

void FBreakoutGame::RenderScene(U8G2& Display) const
{
	RenderBricks(Display);
	RenderPaddle(Display);
	RenderBall(Display);
	RenderHud(Display);

	Display.drawFrame(0, 0, 72, 40);
}

void FBreakoutGame::RenderBricks(U8G2& Display) const
{
	for (int16_t r = 0; r < kBricksRows; ++r)
	{
		for (int16_t c = 0; c < kBricksCols; ++c)
		{
			if (Bricks[r][c] == 0)
			{
				continue;
			}

			const int16_t X = (int16_t)(kBricksX0 + c * kBrickW);
			const int16_t Y = (int16_t)(kBricksY0 + r * kBrickH);

			Display.drawFrame(X, Y, kBrickW, kBrickH);
			Display.drawPixel((int16_t)(X + 1), (int16_t)(Y + 1));
			Display.drawPixel((int16_t)(X + 3), (int16_t)(Y + 1));
			Display.drawPixel((int16_t)(X + 5), (int16_t)(Y + 1));
		}
	}
}

void FBreakoutGame::RenderPaddle(U8G2& Display) const
{
	Display.drawBox(PaddleX, kPaddleY, kPaddleW, kPaddleH);
	Display.drawPixel((int16_t)(PaddleX + 2), (int16_t)(kPaddleY - 1));
	Display.drawPixel((int16_t)(PaddleX + kPaddleW - 3), (int16_t)(kPaddleY - 1));
}

void FBreakoutGame::RenderBall(U8G2& Display) const
{
	Display.drawBox((int16_t)BallX, (int16_t)BallY, kBallSize, kBallSize);
}

void FBreakoutGame::RenderHud(U8G2& Display) const
{
	Display.setFont(u8g2_font_5x7_tr);
	Display.setCursor(2, 8);
	Display.print("S:");
	Display.print(Score);
}

void FBreakoutGame::RenderEnd(U8G2& Display) const
{
	Display.drawBox(10, 14, 52, 12);
	Display.setDrawColor(0);

	Display.setFont(u8g2_font_6x10_tr);

	if (bWon)
	{
		Display.drawStr(18, 24, "WIN");
	}
	else
	{
		Display.drawStr(18, 24, "LOSE");
	}

	Display.setDrawColor(1);
}
