#include "SnakeGame.h"

EGameId FSnakeGame::GetId() const
{
	return EGameId::Snake;
}

const char* FSnakeGame::GetName() const
{
	return "Snake";
}

void FSnakeGame::OnEnter()
{
	bQuitToMenu = false;
	ResetGame();
	bGameStarted = false;
	AccumMs = 0;
}

void FSnakeGame::OnExit()
{
}

void FSnakeGame::Update(const FGameTick& Tick)
{
	if (Tick.Input->Left.bDown && Tick.Input->Right.bDown)
	{
		bQuitToMenu = true;
		return;
	}

	if (!bGameStarted)
	{
		HandleInput(*Tick.Input);
		return;
	}

	HandleInput(*Tick.Input);

	AccumMs += Tick.DeltaMs;
	if (AccumMs < StepMs)
	{
		return;
	}

	AccumMs = 0;
	Step();
}

void FSnakeGame::Render(U8G2& Display)
{
	if (!bGameStarted)
	{
		DrawTitle(Display);
		return;
	}

	DrawGame(Display);
}

bool FSnakeGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FSnakeGame::SpawnFood()
{
	Food.X = (int8_t)random(0, kGridW);
	Food.Y = (int8_t)random(0, kGridH);
}

void FSnakeGame::ResetGame()
{
	SnakeLen = 3;
	Score = 0;
	DirX = 1;
	DirY = 0;

	for (int32_t i = 0; i < SnakeLen; ++i)
	{
		Snake[i] = { (int8_t)(5 - i), 3 };
	}

	SpawnFood();
}

void FSnakeGame::HandleInput(const FInputState& Input)
{
	if (Input.Up.bPressed && DirY == 0)
	{
		DirX = 0;
		DirY = -1;
		bGameStarted = true;
	}

	if (Input.Down.bPressed && DirY == 0)
	{
		DirX = 0;
		DirY = 1;
		bGameStarted = true;
	}

	if (Input.Left.bPressed && DirX == 0)
	{
		DirX = -1;
		DirY = 0;
		bGameStarted = true;
	}

	if (Input.Right.bPressed && DirX == 0)
	{
		DirX = 1;
		DirY = 0;
		bGameStarted = true;
	}
}

void FSnakeGame::Step()
{
	int8_t NextX = (int8_t)(Snake[0].X + DirX);
	int8_t NextY = (int8_t)(Snake[0].Y + DirY);

	if (NextX < 0) { NextX = (int8_t)(kGridW - 1); }
	else if (NextX >= kGridW) { NextX = 0; }

	if (NextY < 0) { NextY = (int8_t)(kGridH - 1); }
	else if (NextY >= kGridH) { NextY = 0; }

	const FPoint NewHead = { NextX, NextY };

	for (int32_t i = 0; i < SnakeLen; ++i)
	{
		if (NewHead.X == Snake[i].X && NewHead.Y == Snake[i].Y)
		{
			bGameStarted = false;
			ResetGame();
			return;
		}
	}

	for (int32_t i = SnakeLen - 1; i > 0; --i)
	{
		Snake[i] = Snake[i - 1];
	}
	Snake[0] = NewHead;

	if (NewHead.X == Food.X && NewHead.Y == Food.Y)
	{
		if (SnakeLen < 100)
		{
			++SnakeLen;
		}

		++Score;
		SpawnFood();
	}
}

void FSnakeGame::DrawTitle(U8G2& Display)
{
	Display.clearBuffer();

	Display.drawFrame(0, 0, 72, 40);

	Display.setFont(u8g2_font_7x14B_tr);
	Display.drawStr(18, 18, "SNAKE");

	Display.setFont(u8g2_font_4x6_tr);
	Display.drawStr(5, 30, "press any button");
	Display.drawStr(22, 37, "below");

	Display.sendBuffer();
}

void FSnakeGame::DrawGame(U8G2& Display)
{
	Display.clearBuffer();

	Display.setFont(u8g2_font_5x7_tr);
	Display.setCursor(2, 8);
	Display.print("Score:");
	Display.print(Score);
	Display.drawHLine(0, 10, 72);

	Display.drawBox(Snake[0].X * kCellSize, (Snake[0].Y * kCellSize) + kYOffset, 4, 4);

	for (int32_t i = 1; i < SnakeLen; ++i)
	{
		Display.drawFrame(
			Snake[i].X * kCellSize + 1,
			(Snake[i].Y * kCellSize) + kYOffset + 1,
			2,
			2
		);
	}

	Display.drawBox(Food.X * kCellSize + 1, (Food.Y * kCellSize) + kYOffset + 1, 2, 2);

	Display.sendBuffer();
}
