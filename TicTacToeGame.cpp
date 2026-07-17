#include "TicTacToeGame.h"

EGameId FTicTacToeGame::GetId() const
{
	return EGameId::TicTacToe;
}

const char* FTicTacToeGame::GetName() const
{
	return "TicTac";
}

void FTicTacToeGame::OnEnter()
{
	bQuitToMenu = false;
	Reset();
}

void FTicTacToeGame::OnExit()
{
}

void FTicTacToeGame::Update(const FGameTick& Tick)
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

	if (bEnded)
	{
		EndMs += Tick.DeltaMs;
		if (EndMs >= 1100)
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

void FTicTacToeGame::Render(U8G2& Display)
{
	Display.clearBuffer();

	if (!bStarted)
	{
		RenderTitle(Display);
		Display.sendBuffer();
		return;
	}

	RenderScene(Display);

	if (bEnded)
	{
		RenderEnd(Display);
	}

	Display.sendBuffer();
}

bool FTicTacToeGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FTicTacToeGame::Reset()
{
	AccumMs = 0;

	bStarted = false;

	bEnded = false;
	EndMs = 0;
	EndResult = 0;

	bPlayerTurn = true;

	AiThinkMs = 0;

	CursorX = 1;
	CursorY = 1;

	for (int32_t y = 0; y < 3; ++y)
	{
		for (int32_t x = 0; x < 3; ++x)
		{
			Board[y][x] = kEmpty;
		}
	}
}

void FTicTacToeGame::StartIfNeeded(const FInputState& Input)
{
	if (Input.Up.bPressed || Input.Down.bPressed || Input.Left.bPressed || Input.Right.bPressed)
	{
		bStarted = true;
	}
}

void FTicTacToeGame::HandleInput(const FInputState& Input)
{
	if (!bPlayerTurn)
	{
		return;
	}

	if (Input.Up.bPressed)
	{
		CursorY = (int8_t)((CursorY + 2) % 3);
	}

	if (Input.Down.bPressed)
	{
		CursorY = (int8_t)((CursorY + 1) % 3);
	}

	if (Input.Left.bPressed)
	{
		CursorX = (int8_t)((CursorX + 2) % 3);
	}

	if (Input.Right.bPressed)
	{
		if (!Place(CursorX, CursorY, kPlayer))
		{
			return;
		}

		const char W = GetWinner();
		if (W != 0)
		{
			BeginEnd(W);
			return;
		}

		bPlayerTurn = false;
		AiThinkMs = 0;
	}
}

void FTicTacToeGame::StepWorld()
{
	if (!bPlayerTurn)
	{
		TickAI(StepMs);
	}
}

bool FTicTacToeGame::Place(int8_t X, int8_t Y, char Mark)
{
	if (X < 0 || X > 2 || Y < 0 || Y > 2)
	{
		return false;
	}

	if (Board[Y][X] != kEmpty)
	{
		return false;
	}

	Board[Y][X] = Mark;
	return true;
}

char FTicTacToeGame::GetWinner() const
{
	for (int32_t y = 0; y < 3; ++y)
	{
		const char a = Board[y][0];
		if (a != kEmpty && a == Board[y][1] && a == Board[y][2])
		{
			return a;
		}
	}

	for (int32_t x = 0; x < 3; ++x)
	{
		const char a = Board[0][x];
		if (a != kEmpty && a == Board[1][x] && a == Board[2][x])
		{
			return a;
		}
	}

	{
		const char a = Board[0][0];
		if (a != kEmpty && a == Board[1][1] && a == Board[2][2])
		{
			return a;
		}
	}

	{
		const char a = Board[0][2];
		if (a != kEmpty && a == Board[1][1] && a == Board[2][0])
		{
			return a;
		}
	}

	if (IsFull())
	{
		return 'D';
	}

	return 0;
}

bool FTicTacToeGame::IsFull() const
{
	for (int32_t y = 0; y < 3; ++y)
	{
		for (int32_t x = 0; x < 3; ++x)
		{
			if (Board[y][x] == kEmpty)
			{
				return false;
			}
		}
	}

	return true;
}

void FTicTacToeGame::BeginEnd(char Result)
{
	bEnded = true;
	EndMs = 0;
	EndResult = Result;
}

void FTicTacToeGame::TickAI(uint32_t DeltaMs)
{
	AiThinkMs += DeltaMs;
	if (AiThinkMs < AiDelayMs)
	{
		return;
	}

	MakeAIMove();

	const char W = GetWinner();
	if (W != 0)
	{
		BeginEnd(W);
		return;
	}

	bPlayerTurn = true;
}

void FTicTacToeGame::MakeAIMove()
{
	int8_t BestX = -1;
	int8_t BestY = -1;

	FindBestMove(BestX, BestY);

	if (BestX >= 0 && BestY >= 0)
	{
		Place(BestX, BestY, kAI);
	}
}

int32_t FTicTacToeGame::MaxI(int32_t A, int32_t B) const
{
	return (A > B) ? A : B;
}

int32_t FTicTacToeGame::MinI(int32_t A, int32_t B) const
{
	return (A < B) ? A : B;
}

int32_t FTicTacToeGame::Minimax(int32_t Depth, bool bAiTurn)
{
	const char W = GetWinner();

	if (W == kAI)
	{
		return 10 - Depth;
	}

	if (W == kPlayer)
	{
		return Depth - 10;
	}

	if (W == 'D')
	{
		return 0;
	}

	if (bAiTurn)
	{
		int32_t Best = -1000;

		for (int32_t y = 0; y < 3; ++y)
		{
			for (int32_t x = 0; x < 3; ++x)
			{
				if (Board[y][x] != kEmpty)
				{
					continue;
				}

				Board[y][x] = kAI;
				const int32_t Score = Minimax(Depth + 1, false);
				Board[y][x] = kEmpty;

				Best = MaxI(Best, Score);
			}
		}

		return Best;
	}

	{
		int32_t Best = 1000;

		for (int32_t y = 0; y < 3; ++y)
		{
			for (int32_t x = 0; x < 3; ++x)
			{
				if (Board[y][x] != kEmpty)
				{
					continue;
				}

				Board[y][x] = kPlayer;
				const int32_t Score = Minimax(Depth + 1, true);
				Board[y][x] = kEmpty;

				Best = MinI(Best, Score);
			}
		}

		return Best;
	}
}

void FTicTacToeGame::FindBestMove(int8_t& OutX, int8_t& OutY)
{
	int32_t BestScore = -1000;

	int8_t CandidatesX[9];
	int8_t CandidatesY[9];
	int8_t CandidateCount = 0;

	for (int8_t y = 0; y < 3; ++y)
	{
		for (int8_t x = 0; x < 3; ++x)
		{
			if (Board[y][x] != kEmpty)
			{
				continue;
			}

			Board[y][x] = kAI;
			const int32_t Score = Minimax(0, false);
			Board[y][x] = kEmpty;

			if (Score > BestScore)
			{
				BestScore = Score;
				CandidateCount = 0;
				CandidatesX[CandidateCount] = x;
				CandidatesY[CandidateCount] = y;
				++CandidateCount;
			}
			else if (Score == BestScore)
			{
				CandidatesX[CandidateCount] = x;
				CandidatesY[CandidateCount] = y;
				++CandidateCount;
			}
		}
	}

	if (CandidateCount <= 0)
	{
		OutX = -1;
		OutY = -1;
		return;
	}

	const int8_t Pick = (int8_t)random(0, CandidateCount);
	OutX = CandidatesX[Pick];
	OutY = CandidatesY[Pick];
}

void FTicTacToeGame::RenderTitle(U8G2& Display) const
{
	Display.drawFrame(0, 0, 72, 40);

	Display.setFont(u8g2_font_6x10_tr);
	Display.drawStr(8, 14, "TIC TAC TOE");

	Display.setFont(u8g2_font_5x7_tr);
	Display.drawStr(8, 28, "D-pad move");

	Display.setCursor(8, 36);
	Display.print("R place, LR");
}

void FTicTacToeGame::RenderScene(U8G2& Display) const
{
	RenderBoard(Display);
	RenderHud(Display);
}

void FTicTacToeGame::RenderBoard(U8G2& Display) const
{
	Display.drawFrame(kBoardX, kBoardY, kGridW, kGridH);

	Display.drawVLine((int16_t)(kBoardX + kCell), kBoardY, kGridH);
	Display.drawVLine((int16_t)(kBoardX + 2 * kCell), kBoardY, kGridH);

	Display.drawHLine(kBoardX, (int16_t)(kBoardY + kCell), kGridW);
	Display.drawHLine(kBoardX, (int16_t)(kBoardY + 2 * kCell), kGridW);

	for (int16_t y = 0; y < 3; ++y)
	{
		for (int16_t x = 0; x < 3; ++x)
		{
			const int16_t X0 = (int16_t)(kBoardX + x * kCell);
			const int16_t Y0 = (int16_t)(kBoardY + y * kCell);

			const char V = Board[y][x];
			if (V == kPlayer)
			{
				DrawX(Display, X0, Y0);
			}
			else if (V == kAI)
			{
				DrawO(Display, X0, Y0);
			}
		}
	}

	if (bPlayerTurn && !bEnded)
	{
		const int16_t X0 = (int16_t)(kBoardX + CursorX * kCell);
		const int16_t Y0 = (int16_t)(kBoardY + CursorY * kCell);
		Display.drawFrame((int16_t)(X0 + 1), (int16_t)(Y0 + 1), (int16_t)(kCell - 2), (int16_t)(kCell - 2));
	}
}

void FTicTacToeGame::DrawX(U8G2& Display, int16_t X0, int16_t Y0) const
{
	const int16_t P0x = (int16_t)(X0 + 3);
	const int16_t P0y = (int16_t)(Y0 + 3);
	const int16_t P1x = (int16_t)(X0 + kCell - 4);
	const int16_t P1y = (int16_t)(Y0 + kCell - 4);

	Display.drawLine(P0x, P0y, P1x, P1y);
	Display.drawLine(P0x, P1y, P1x, P0y);
}

void FTicTacToeGame::DrawO(U8G2& Display, int16_t X0, int16_t Y0) const
{
	const int16_t Cx = (int16_t)(X0 + (kCell / 2));
	const int16_t Cy = (int16_t)(Y0 + (kCell / 2));
	Display.drawCircle(Cx, Cy, 4, U8G2_DRAW_ALL);
}

void FTicTacToeGame::RenderHud(U8G2& Display) const
{
	Display.setFont(u8g2_font_5x7_tr);

	Display.setCursor(kHudX, 10);
	Display.print("You:X");

	Display.setCursor(kHudX, 18);
	Display.print("AI:O");

	Display.setCursor(kHudX, 30);
	if (bPlayerTurn)
	{
		Display.print("Turn X");
	}
	else
	{
		Display.print("Turn O");
	}
}

void FTicTacToeGame::RenderEnd(U8G2& Display) const
{
	Display.drawBox(44, 34, 26, 6);
	Display.setDrawColor(0);
	Display.setFont(u8g2_font_5x7_tr);

	if (EndResult == kPlayer)
	{
		Display.drawStr(46, 39, "WIN");
	}
	else if (EndResult == kAI)
	{
		Display.drawStr(46, 39, "LOSE");
	}
	else
	{
		Display.drawStr(46, 39, "DRAW");
	}

	Display.setDrawColor(1);
}
