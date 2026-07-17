#pragma once

#include "Game.h"

class FTicTacToeGame final : public FGame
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
	static constexpr uint32_t StepMs = 20;

	static constexpr int16_t kBoardX = 2;
	static constexpr int16_t kBoardY = 4;
	static constexpr int16_t kCell = 12;

	static constexpr int16_t kGridW = 36;
	static constexpr int16_t kGridH = 36;

	static constexpr int16_t kHudX = 42;

	static constexpr char kEmpty = 0;
	static constexpr char kPlayer = 'X';
	static constexpr char kAI = 'O';

	bool bQuitToMenu = false;

	uint32_t AccumMs = 0;

	bool bStarted = false;

	bool bEnded = false;
	uint32_t EndMs = 0;
	char EndResult = 0;

	bool bPlayerTurn = true;

	uint32_t AiThinkMs = 0;
	static constexpr uint32_t AiDelayMs = 250;

	int8_t CursorX = 1;
	int8_t CursorY = 1;

	char Board[3][3];

	void Reset();
	void StartIfNeeded(const FInputState& Input);

	void HandleInput(const FInputState& Input);
	void StepWorld();

	bool Place(int8_t X, int8_t Y, char Mark);

	char GetWinner() const;
	bool IsFull() const;

	void BeginEnd(char Result);

	void TickAI(uint32_t DeltaMs);
	void MakeAIMove();

	int32_t Minimax(int32_t Depth, bool bAiTurn);
	void FindBestMove(int8_t& OutX, int8_t& OutY);

	int32_t MaxI(int32_t A, int32_t B) const;
	int32_t MinI(int32_t A, int32_t B) const;

	void RenderTitle(U8G2& Display) const;
	void RenderScene(U8G2& Display) const;
	void RenderBoard(U8G2& Display) const;
	void RenderHud(U8G2& Display) const;
	void RenderEnd(U8G2& Display) const;

	void DrawX(U8G2& Display, int16_t X0, int16_t Y0) const;
	void DrawO(U8G2& Display, int16_t X0, int16_t Y0) const;
};
