#pragma once

#include "Game.h"

class FTetrisGame final : public FGame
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
	static constexpr int32_t kBoardW = 10;
	static constexpr int32_t kBoardH = 8;

	static constexpr int32_t kBlockPx = 4;
	static constexpr int32_t kFramePx = 3;

	static constexpr int32_t kInnerWpx = kBoardW * kBlockPx;
	static constexpr int32_t kInnerHpx = kBoardH * kBlockPx;

	static constexpr int32_t kOuterWpx = kInnerWpx + (kFramePx * 2);
	static constexpr int32_t kOuterHpx = kInnerHpx + (kFramePx * 2);

	static constexpr int32_t kPlayX = 0;
	static constexpr int32_t kPlayY = 0;

	static constexpr int32_t kHudSepX = kPlayX + kOuterWpx;
	static constexpr int32_t kHudTextX = kHudSepX + 2;

	static constexpr int32_t kPreviewCellPx = 2;

	enum class ETetromino : uint8_t
	{
		I, O, T, S, Z, J, L
	};

	struct FActivePiece
	{
		ETetromino Type = ETetromino::I;
		uint8_t Rot = 0;
		int8_t X = 3;
		int8_t Y = 0;
	};

	bool bQuitToMenu = false;

	uint8_t Board[kBoardH][kBoardW];

	FActivePiece Current;
	ETetromino Next;

	int32_t Score = 0;
	int32_t Lines = 0;
	int32_t Level = 1;

	uint32_t AccumMs = 0;
	uint32_t DropMs = 650;

	void Reset();
	void ApplyLevel();
	void ApplyScore(int32_t Cleared);

	static ETetromino RandomTetromino();
	static uint16_t GetMask(ETetromino T, uint8_t R);
	static bool IsMaskCellOn(uint16_t Mask, int32_t X, int32_t Y);

	bool IsPlacementValid(const FActivePiece& P) const;
	bool TryMove(int8_t Dx, int8_t Dy);
	void TryRotate();
	void LockPiece();

	int32_t ClearFullLines();
	void SpawnNextPieceOrGameOver();

	void HandleInput(const FInputState& Input);

	void DrawBlock(U8G2& Display, int32_t BoardX, int32_t BoardY);
	void RenderPlayfield(U8G2& Display);
	void RenderCurrentPiece(U8G2& Display);
	void RenderHud(U8G2& Display);
};
