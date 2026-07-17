#include "LabyrinthGame.h"
#include <math.h>
#include <string.h>

EGameId FLabyrinthGame::GetId() const
{
	return EGameId::Labyrinth;
}

const char* FLabyrinthGame::GetName() const
{
	return "Labyrinth";
}

void FLabyrinthGame::OnEnter()
{
	bQuitToMenu = false;
	ResetLevel();
}

void FLabyrinthGame::OnExit()
{
}

void FLabyrinthGame::Update(const FGameTick& Tick)
{
	if (Tick.Input->Left.bDown && Tick.Input->Right.bDown)
	{
		bQuitToMenu = true;
		return;
	}

	if (bWon)
	{
		WinMs += Tick.DeltaMs;
		if (WinMs >= 900)
		{
			ResetLevel();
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

void FLabyrinthGame::Render(U8G2& Display)
{
	Display.clearBuffer();
	Render3D(Display);
	RenderHud(Display);

	if (bWon)
	{
		RenderWin(Display);
	}

	Display.sendBuffer();
}

bool FLabyrinthGame::WantsToQuitToMenu() const
{
	return bQuitToMenu;
}

void FLabyrinthGame::ResetLevel()
{
	AccumMs = 0;

	bWon = false;
	WinMs = 0;

	GenerateMaze();

	PlayerX = 1.5f;
	PlayerY = 1.5f;

	PlayerA = 0.0f;

	ComputeExitCell();
	SetTile((int16_t)ExitCell.X, (int16_t)ExitCell.Y, kTileExit);
}

void FLabyrinthGame::ClearMap()
{
	memset(Map, 0, sizeof(Map));
}

void FLabyrinthGame::FillWalls()
{
	for (uint8_t y = 0; y < kMapH; ++y)
	{
		for (uint8_t x = 0; x < kMapW; ++x)
		{
			Map[y][x] = kTileWall;
		}
	}
}

uint8_t FLabyrinthGame::GetTile(int16_t X, int16_t Y) const
{
	if (X < 0 || Y < 0 || X >= (int16_t)kMapW || Y >= (int16_t)kMapH)
	{
		return kTileWall;
	}

	return Map[(uint8_t)Y][(uint8_t)X];
}

void FLabyrinthGame::SetTile(int16_t X, int16_t Y, uint8_t V)
{
	if (X < 0 || Y < 0 || X >= (int16_t)kMapW || Y >= (int16_t)kMapH)
	{
		return;
	}

	Map[(uint8_t)Y][(uint8_t)X] = V;
}

void FLabyrinthGame::GenerateMaze()
{
	FillWalls();

	bool Visited[kCellH][kCellW];
	memset(Visited, 0, sizeof(Visited));

	FCell Stack[kCellW * kCellH];
	int16_t StackTop = 0;

	FCell Start;
	Start.X = 0;
	Start.Y = 0;

	Visited[0][0] = true;

	const int16_t StartMx = 1;
	const int16_t StartMy = 1;
	SetTile(StartMx, StartMy, kTileEmpty);

	Stack[0] = Start;

	while (StackTop >= 0)
	{
		const FCell Current = Stack[StackTop];

		uint8_t NeighCount = 0;
		FCell Neigh[4];

		if (Current.X > 0 && !Visited[Current.Y][(uint8_t)(Current.X - 1)])
		{
			Neigh[NeighCount++] = { (uint8_t)(Current.X - 1), Current.Y };
		}
		if (Current.X + 1 < kCellW && !Visited[Current.Y][(uint8_t)(Current.X + 1)])
		{
			Neigh[NeighCount++] = { (uint8_t)(Current.X + 1), Current.Y };
		}
		if (Current.Y > 0 && !Visited[(uint8_t)(Current.Y - 1)][Current.X])
		{
			Neigh[NeighCount++] = { Current.X, (uint8_t)(Current.Y - 1) };
		}
		if (Current.Y + 1 < kCellH && !Visited[(uint8_t)(Current.Y + 1)][Current.X])
		{
			Neigh[NeighCount++] = { Current.X, (uint8_t)(Current.Y + 1) };
		}

		if (NeighCount == 0)
		{
			--StackTop;
			continue;
		}

		const uint8_t Pick = (uint8_t)random(0, NeighCount);
		const FCell Next = Neigh[Pick];

		Visited[Next.Y][Next.X] = true;

		const int16_t Cx = (int16_t)(2 * Current.X + 1);
		const int16_t Cy = (int16_t)(2 * Current.Y + 1);

		const int16_t Nx = (int16_t)(2 * Next.X + 1);
		const int16_t Ny = (int16_t)(2 * Next.Y + 1);

		SetTile(Cx, Cy, kTileEmpty);
		SetTile(Nx, Ny, kTileEmpty);
		SetTile((Cx + Nx) / 2, (Cy + Ny) / 2, kTileEmpty);

		Stack[++StackTop] = Next;
	}
}

void FLabyrinthGame::ComputeExitCell()
{
	int16_t Dist[kCellH][kCellW];
	for (uint8_t y = 0; y < kCellH; ++y)
	{
		for (uint8_t x = 0; x < kCellW; ++x)
		{
			Dist[y][x] = -1;
		}
	}

	FCell Queue[kCellW * kCellH];
	int16_t QHead = 0;
	int16_t QTail = 0;

	Dist[0][0] = 0;
	Queue[QTail++] = { 0, 0 };

	while (QHead != QTail)
	{
		const FCell C = Queue[QHead++];

		const int16_t Cx = (int16_t)(2 * C.X + 1);
		const int16_t Cy = (int16_t)(2 * C.Y + 1);

		const int16_t Cd = Dist[C.Y][C.X];

		const int16_t Dx[4] = { -1, 1, 0, 0 };
		const int16_t Dy[4] = { 0, 0, -1, 1 };

		for (uint8_t i = 0; i < 4; ++i)
		{
			const int16_t NXc = (int16_t)((int16_t)C.X + Dx[i]);
			const int16_t NYc = (int16_t)((int16_t)C.Y + Dy[i]);

			if (NXc < 0 || NYc < 0 || NXc >= (int16_t)kCellW || NYc >= (int16_t)kCellH)
			{
				continue;
			}

			if (Dist[NYc][NXc] >= 0)
			{
				continue;
			}

			const int16_t Wx = (int16_t)(Cx + Dx[i]);
			const int16_t Wy = (int16_t)(Cy + Dy[i]);

			if (GetTile(Wx, Wy) != kTileEmpty)
			{
				continue;
			}

			Dist[NYc][NXc] = (int16_t)(Cd + 1);
			Queue[QTail++] = { (uint8_t)NXc, (uint8_t)NYc };
		}
	}

	int16_t BestD = -1;
	FCell Best = { 0, 0 };

	for (uint8_t y = 0; y < kCellH; ++y)
	{
		for (uint8_t x = 0; x < kCellW; ++x)
		{
			const int16_t D = Dist[y][x];
			if (D > BestD)
			{
				BestD = D;
				Best = { x, y };
			}
		}
	}

	ExitCell.X = (uint8_t)(2 * Best.X + 1);
	ExitCell.Y = (uint8_t)(2 * Best.Y + 1);

	if (ExitCell.X == 1 && ExitCell.Y == 1)
	{
		ExitCell.X = (uint8_t)(kMapW - 2);
		ExitCell.Y = (uint8_t)(kMapH - 2);
	}
}

void FLabyrinthGame::HandleInput(const FInputState& Input)
{
	if (Input.Left.bDown && !Input.Right.bDown)
	{
		PlayerA -= kRotStep;
	}

	if (Input.Right.bDown && !Input.Left.bDown)
	{
		PlayerA += kRotStep;
	}

	while (PlayerA < 0.0f)
	{
		PlayerA += 6.28318530f;
	}
	while (PlayerA >= 6.28318530f)
	{
		PlayerA -= 6.28318530f;
	}

	const float Dx = cosf(PlayerA) * kMoveStep;
	const float Dy = sinf(PlayerA) * kMoveStep;

	if (Input.Up.bDown && !Input.Down.bDown)
	{
		TryMove(Dx, Dy);
	}

	if (Input.Down.bDown && !Input.Up.bDown)
	{
		TryMove(-Dx, -Dy);
	}
}

void FLabyrinthGame::StepWorld()
{
	const int16_t Tx = (int16_t)floorf(PlayerX);
	const int16_t Ty = (int16_t)floorf(PlayerY);

	if (GetTile(Tx, Ty) == kTileExit)
	{
		Win();
	}
}

bool FLabyrinthGame::TryMove(float Dx, float Dy)
{
	const float NX = PlayerX + Dx;
	const float NY = PlayerY + Dy;

	if (!IsBlocked(NX, PlayerY))
	{
		PlayerX = NX;
	}

	if (!IsBlocked(PlayerX, NY))
	{
		PlayerY = NY;
	}

	return true;
}

bool FLabyrinthGame::IsBlocked(float X, float Y) const
{
	const int16_t Tx = (int16_t)floorf(X);
	const int16_t Ty = (int16_t)floorf(Y);

	const uint8_t T = GetTile(Tx, Ty);
	return (T == kTileWall);
}

void FLabyrinthGame::Win()
{
	bWon = true;
	WinMs = 0;
}

uint8_t FLabyrinthGame::Raycast(float RayA, float& OutDist, uint8_t& OutSide) const
{
	const float RayDirX = cosf(RayA);
	const float RayDirY = sinf(RayA);

	int16_t MapX = (int16_t)floorf(PlayerX);
	int16_t MapY = (int16_t)floorf(PlayerY);

	float DeltaDistX = 1e30f;
	float DeltaDistY = 1e30f;

	const float AbsX = fabsf(RayDirX);
	const float AbsY = fabsf(RayDirY);

	if (AbsX > 0.0001f)
	{
		DeltaDistX = fabsf(1.0f / RayDirX);
	}
	if (AbsY > 0.0001f)
	{
		DeltaDistY = fabsf(1.0f / RayDirY);
	}

	int16_t StepX = 0;
	int16_t StepY = 0;

	float SideDistX = 0.0f;
	float SideDistY = 0.0f;

	if (RayDirX < 0.0f)
	{
		StepX = -1;
		SideDistX = (PlayerX - (float)MapX) * DeltaDistX;
	}
	else
	{
		StepX = 1;
		SideDistX = ((float)(MapX + 1) - PlayerX) * DeltaDistX;
	}

	if (RayDirY < 0.0f)
	{
		StepY = -1;
		SideDistY = (PlayerY - (float)MapY) * DeltaDistY;
	}
	else
	{
		StepY = 1;
		SideDistY = ((float)(MapY + 1) - PlayerY) * DeltaDistY;
	}

	uint8_t HitTile = kTileWall;
	uint8_t Side = 0;

	for (uint8_t Iter = 0; Iter < 64; ++Iter)
	{
		if (SideDistX < SideDistY)
		{
			SideDistX += DeltaDistX;
			MapX = (int16_t)(MapX + StepX);
			Side = 0;
		}
		else
		{
			SideDistY += DeltaDistY;
			MapY = (int16_t)(MapY + StepY);
			Side = 1;
		}

		HitTile = GetTile(MapX, MapY);

		if (HitTile != kTileEmpty)
		{
			break;
		}
	}

	float PerpDist = 1e30f;

	if (Side == 0)
	{
		const float Den = RayDirX;
		if (fabsf(Den) > 0.0001f)
		{
			PerpDist = (((float)MapX - PlayerX) + (1.0f - (float)StepX) * 0.5f) / Den;
		}
	}
	else
	{
		const float Den = RayDirY;
		if (fabsf(Den) > 0.0001f)
		{
			PerpDist = (((float)MapY - PlayerY) + (1.0f - (float)StepY) * 0.5f) / Den;
		}
	}

	if (PerpDist < 0.08f)
	{
		PerpDist = 0.08f;
	}

	OutDist = PerpDist;
	OutSide = Side;
	return HitTile;
}

bool FLabyrinthGame::PatternA(int16_t X, int16_t Y, int32_t Fade) const
{
	const int32_t k = (int32_t)((X >> 1) + Y);
	if ((k & 1) == 0)
	{
		return true;
	}
	return ((Y + Fade) % 3) == 0;
}

bool FLabyrinthGame::PatternB(int16_t X, int16_t Y, int32_t Fade) const
{
	const int32_t k = (int32_t)((Y >> 1) + Fade + (X >> 2));
	return (k & 1) == 0;
}

bool FLabyrinthGame::PatternExit(int16_t X, int16_t Y, int32_t Fade) const
{
	const int32_t k = (int32_t)((Y >> 1) + (X >> 2));
	if ((k & 1) == 0)
	{
		return true;
	}
	return ((Y + Fade) % 4) == 0;
}

void FLabyrinthGame::Render3D(U8G2& Display)
{
	const int16_t ColW = 2;

	for (int16_t X = 0; X < kScreenW; X = (int16_t)(X + ColW))
	{
		const float T = (float)X / (float)(kScreenW - 1);
		const float RayA = PlayerA + (T - 0.5f) * kFov;

		float Dist = 1.0f;
		uint8_t Side = 0;
		const uint8_t HitTile = Raycast(RayA, Dist, Side);

		int16_t WallH = (int16_t)((float)kScreenH / Dist);
		if (WallH > kScreenH) { WallH = kScreenH; }
		if (WallH < 1) { WallH = 1; }

		int16_t StartY = (int16_t)((kScreenH - WallH) / 2);
		int16_t EndY = (int16_t)(StartY + WallH - 1);

		if (StartY < 0) { StartY = 0; }
		if (EndY > (kScreenH - 1)) { EndY = (int16_t)(kScreenH - 1); }

		const int32_t Fade = (int32_t)(Dist * 4.0f);

		for (int16_t Y = StartY; Y <= EndY; ++Y)
		{
			bool bDraw = false;

			if (HitTile == kTileExit)
			{
				bDraw = PatternExit(X, Y, Fade);
			}
			else if (Side == 0)
			{
				bDraw = PatternA(X, Y, Fade);
			}
			else
			{
				bDraw = PatternB(X, Y, Fade);
			}

			if (bDraw)
			{
				Display.drawPixel(X, Y);
				if (X + 1 < kScreenW)
				{
					Display.drawPixel((int16_t)(X + 1), Y);
				}
			}
		}
	}
}

void FLabyrinthGame::RenderHud(U8G2& Display)
{
	Display.setFont(u8g2_font_5x7_tr);

	Display.setCursor(1, 8);
	Display.print("L");

	Display.setCursor(10, 8);
	Display.print((int32_t)kCellW);
	Display.print("x");
	Display.print((int32_t)kCellH);

	Display.setCursor(52, 8);
	Display.print("X");
}

void FLabyrinthGame::RenderWin(U8G2& Display)
{
	Display.drawBox(8, 14, 56, 12);
	Display.setDrawColor(0);
	Display.setFont(u8g2_font_6x10_tr);
	Display.drawStr(18, 24, "EXIT");
	Display.setDrawColor(1);
}
