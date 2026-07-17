#include "TetrixGame.h"
#include <string.h>

EGameId FTetrisGame::GetId() const
{
	return EGameId::Tetris;
}

const char* FTetrisGame::GetName() const
{
	return "Tetris";
}

void FTetrisGame::OnEnter()
{
	bQuitToMenu = false;
	Reset();
}

void FTetrisGame::OnExit()
{
}

void FTetrisGame::Update(const FGameTick& Tick)
{
	if (Tick.Input->Left.bDown && Tick.Input->Right.bDown)
	{
		bQuitToMenu = true;
		return;
	}

	HandleInput(*Tick.Input);

	const uint32_t EffectiveDropMs = (Tick.Input->Down.bDown ? (DropMs / 6) : DropMs);

	AccumMs += Tick.DeltaMs;
	while (AccumMs >= EffectiveDropMs)
	{
		AccumMs -= EffectiveDropMs;

		if (!TryMove(0, 1))
		{
			LockPiece();
			const int32_t Cleared = ClearFullLines();
			ApplyScore(Cleared);
			SpawnNextPieceOrGameOver();
			break;
		}
	}
}

void FTetrisGame::Render(U8G2& Display)
{
	Display.clearBuffer();

	RenderPlayfield(Display);
	RenderCurrentPiece(Display);
	RenderHud(Display);

	Display.sendBuffer();
}

bool FTetrisGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FTetrisGame::Reset()
{
	memset(Board, 0, sizeof(Board));

	Score = 0;
	Lines = 0;
	Level = 1;

	DropMs = 650;
	AccumMs = 0;

	Next = RandomTetromino();
	SpawnNextPieceOrGameOver();
}

FTetrisGame::ETetromino FTetrisGame::RandomTetromino()
{
	return (ETetromino)random(0, 7);
}

void FTetrisGame::ApplyLevel()
{
	Level = 1 + (Lines / 10);

	const int32_t MinDrop = 140;
	const int32_t NewDrop = 650 - (Level - 1) * 45;

	DropMs = (uint32_t)((NewDrop > MinDrop) ? NewDrop : MinDrop);
}

void FTetrisGame::ApplyScore(int32_t Cleared)
{
	if (Cleared <= 0)
	{
		return;
	}

	Lines += Cleared;

	switch (Cleared)
	{
		case 1: Score += 40 * Level; break;
		case 2: Score += 100 * Level; break;
		case 3: Score += 300 * Level; break;
		default: Score += 1200 * Level; break;
	}

	ApplyLevel();
}

void FTetrisGame::SpawnNextPieceOrGameOver()
{
	Current.Type = Next;
	Next = RandomTetromino();

	Current.Rot = 0;
	Current.X = 3;
	Current.Y = 0;

	if (!IsPlacementValid(Current))
	{
		Reset();
	}
}

uint16_t FTetrisGame::GetMask(ETetromino T, uint8_t R)
{
	const uint8_t Rot = (uint8_t)(R & 3);

	switch (T)
	{
		case ETetromino::I:
		{
			static const uint16_t M[4] = { 0x0F00, 0x2222, 0x00F0, 0x4444 };
			return M[Rot];
		}
		case ETetromino::O:
		{
			static const uint16_t M[4] = { 0x0660, 0x0660, 0x0660, 0x0660 };
			return M[Rot];
		}
		case ETetromino::T:
		{
			static const uint16_t M[4] = { 0x0E40, 0x04C4, 0x04E0, 0x0464 };
			return M[Rot];
		}
		case ETetromino::S:
		{
			static const uint16_t M[4] = { 0x06C0, 0x08C4, 0x06C0, 0x08C4 };
			return M[Rot];
		}
		case ETetromino::Z:
		{
			static const uint16_t M[4] = { 0x0C60, 0x04C8, 0x0C60, 0x04C8 };
			return M[Rot];
		}
		case ETetromino::J:
		{
			static const uint16_t M[4] = { 0x08E0, 0x0644, 0x0E20, 0x0446 };
			return M[Rot];
		}
		case ETetromino::L:
		{
			static const uint16_t M[4] = { 0x02E0, 0x0446, 0x0E80, 0x0644 };
			return M[Rot];
		}
	}

	return 0;
}

bool FTetrisGame::IsMaskCellOn(uint16_t Mask, int32_t X, int32_t Y)
{
	const int32_t Bit = (Y * 4) + X;
	return ((Mask >> (15 - Bit)) & 1) != 0;
}

bool FTetrisGame::IsPlacementValid(const FActivePiece& P) const
{
	const uint16_t Mask = GetMask(P.Type, P.Rot);

	for (int32_t y = 0; y < 4; ++y)
	{
		for (int32_t x = 0; x < 4; ++x)
		{
			if (!IsMaskCellOn(Mask, x, y))
			{
				continue;
			}

			const int32_t bx = P.X + x;
			const int32_t by = P.Y + y;

			if (bx < 0 || bx >= kBoardW || by < 0 || by >= kBoardH)
			{
				return false;
			}

			if (Board[by][bx] != 0)
			{
				return false;
			}
		}
	}

	return true;
}

bool FTetrisGame::TryMove(int8_t Dx, int8_t Dy)
{
	FActivePiece Test = Current;
	Test.X = (int8_t)(Test.X + Dx);
	Test.Y = (int8_t)(Test.Y + Dy);

	if (IsPlacementValid(Test))
	{
		Current = Test;
		return true;
	}

	return false;
}

void FTetrisGame::TryRotate()
{
	FActivePiece Test = Current;
	Test.Rot = (uint8_t)((Test.Rot + 1) & 3);

	if (IsPlacementValid(Test))
	{
		Current = Test;
		return;
	}

	Test.X = (int8_t)(Test.X - 1);
	if (IsPlacementValid(Test))
	{
		Current = Test;
		return;
	}

	Test.X = (int8_t)(Test.X + 2);
	if (IsPlacementValid(Test))
	{
		Current = Test;
		return;
	}
}

void FTetrisGame::LockPiece()
{
	const uint16_t Mask = GetMask(Current.Type, Current.Rot);

	for (int32_t y = 0; y < 4; ++y)
	{
		for (int32_t x = 0; x < 4; ++x)
		{
			if (!IsMaskCellOn(Mask, x, y))
			{
				continue;
			}

			const int32_t bx = Current.X + x;
			const int32_t by = Current.Y + y;

			if (bx >= 0 && bx < kBoardW && by >= 0 && by < kBoardH)
			{
				Board[by][bx] = 1;
			}
		}
	}
}

int32_t FTetrisGame::ClearFullLines()
{
	int32_t Cleared = 0;

	for (int32_t y = kBoardH - 1; y >= 0; --y)
	{
		bool bFull = true;

		for (int32_t x = 0; x < kBoardW; ++x)
		{
			if (Board[y][x] == 0)
			{
				bFull = false;
				break;
			}
		}

		if (!bFull)
		{
			continue;
		}

		for (int32_t yy = y; yy > 0; --yy)
		{
			memcpy(Board[yy], Board[yy - 1], kBoardW);
		}
		memset(Board[0], 0, kBoardW);

		++Cleared;
		++y;
	}

	return Cleared;
}

void FTetrisGame::HandleInput(const FInputState& Input)
{
	if (Input.Left.bPressed)
	{
		TryMove(-1, 0);
	}

	if (Input.Right.bPressed)
	{
		TryMove(1, 0);
	}

	if (Input.Up.bPressed)
	{
		TryRotate();
	}
}

void FTetrisGame::DrawBlock(U8G2& Display, int32_t BoardX, int32_t BoardY)
{
	const int32_t px = kPlayX + kFramePx + (BoardX * kBlockPx);
	const int32_t py = kPlayY + kFramePx + (BoardY * kBlockPx);

	Display.drawBox(px, py, kBlockPx, kBlockPx);
}

void FTetrisGame::RenderPlayfield(U8G2& Display)
{
	for (int32_t i = 0; i < kFramePx; ++i)
	{
		Display.drawFrame(
			(int16_t)(kPlayX + i),
			(int16_t)(kPlayY + i),
			(uint8_t)(kOuterWpx - i * 2),
			(uint8_t)(kOuterHpx - i * 2)
		);
	}

	for (int32_t y = 0; y < kBoardH; ++y)
	{
		for (int32_t x = 0; x < kBoardW; ++x)
		{
			if (Board[y][x] != 0)
			{
				DrawBlock(Display, x, y);
			}
		}
	}
}

void FTetrisGame::RenderCurrentPiece(U8G2& Display)
{
	const uint16_t Mask = GetMask(Current.Type, Current.Rot);

	for (int32_t y = 0; y < 4; ++y)
	{
		for (int32_t x = 0; x < 4; ++x)
		{
			if (!IsMaskCellOn(Mask, x, y))
			{
				continue;
			}

			const int32_t bx = Current.X + x;
			const int32_t by = Current.Y + y;

			if (bx >= 0 && bx < kBoardW && by >= 0 && by < kBoardH)
			{
				DrawBlock(Display, bx, by);
			}
		}
	}
}

void FTetrisGame::RenderHud(U8G2& Display)
{
	Display.drawVLine((int16_t)kHudSepX, 0, 40);

	Display.setFont(u8g2_font_5x7_tr);

	Display.setCursor((int16_t)kHudTextX, 8);
	Display.print("S:");
	Display.print(Score);

	Display.setCursor((int16_t)kHudTextX, 18);
	Display.print("Next");

	const uint16_t NextMask = GetMask(Next, 0);

	const int16_t PreviewX = (int16_t)(kHudTextX + 2);
	const int16_t PreviewY = 20;

	for (int32_t y = 0; y < 4; ++y)
	{
		for (int32_t x = 0; x < 4; ++x)
		{
			if (!IsMaskCellOn(NextMask, x, y))
			{
				continue;
			}

			Display.drawBox(
				(int16_t)(PreviewX + x * kPreviewCellPx),
				(int16_t)(PreviewY + y * kPreviewCellPx),
				(uint8_t)kPreviewCellPx,
				(uint8_t)kPreviewCellPx
			);
		}
	}

	Display.setFont(u8g2_font_4x6_tr);

	Display.setCursor((int16_t)kHudTextX, 35);
	Display.print("L:");
	Display.print(Lines);

	Display.setCursor((int16_t)kHudTextX, 39);
	Display.print("Lv:");
	Display.print(Level);
}
