#pragma once

#include <Arduino.h>
#include <U8g2lib.h>

static constexpr uint8_t kSdaPin = 10;
static constexpr uint8_t kSclPin = 11;

static constexpr uint8_t kBtnUpPin = 0;
static constexpr uint8_t kBtnDownPin = 1;
static constexpr uint8_t kBtnLeftPin = 2;
static constexpr uint8_t kBtnRightPin = 3;

static constexpr uint8_t kMaxRegisteredGames = 9;

extern U8G2_SSD1306_72X40_ER_F_HW_I2C GDisplay;

enum class EGameId : uint8_t
{
	Snake = 0,
	Tetris,
	SpaceImpact,
	Racing,
	Labyrinth,
	FlappyBird,
	DinoRun,
	Breakout,
	TicTacToe
};

struct FButtonState
{
	bool bDown = false;
	bool bPressed = false;
	bool bReleased = false;
};

struct FInputState
{
	FButtonState Up;
	FButtonState Down;
	FButtonState Left;
	FButtonState Right;
};

struct FGameTick
{
	uint32_t NowMs = 0;
	uint32_t DeltaMs = 0;
	const FInputState* Input = nullptr;
};
