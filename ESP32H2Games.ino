#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

#include "CommonSettings.h"
#include "InputManager.h"
#include "GameManager.h"

#include "SnakeGame.h"
#include "TetrixGame.h"
#include "SpaceImpactGame.h"
#include "Racing.h"
#include "LabyrinthGame.h"
#include "FlappyBirdGame.h"
#include "DinoRunGame.h"
#include "BreakoutGame.h"
#include "TicTacToeGame.h"

U8G2_SSD1306_72X40_ER_F_HW_I2C GDisplay(U8G2_R0, U8X8_PIN_NONE);

static FInputManager GInput;
static FGameManager GGameManager;

static FSnakeGame GSnake;
static FTetrisGame GTetris;
static FSpaceImpactGame GSpaceImpact;
static FRacingGame GRacing;
static FLabyrinthGame GLabyrinth;
static FFlappyBirdGame GFlappy;
static FDinoRunGame GDino;
static FBreakoutGame GBreakout;
static FTicTacToeGame GTicTacToe;


static FGame* GRegisteredGames[kMaxRegisteredGames];
static uint8_t GRegisteredGameCount = 0;

static uint32_t GPrevMs = 0;

static void AddGame(FGame* Game)
{
	if (Game == nullptr)
	{
		return;
	}

	if (GRegisteredGameCount >= kMaxRegisteredGames)
	{
		return;
	}

	GRegisteredGames[GRegisteredGameCount] = Game;
	++GRegisteredGameCount;
}

void setup()
{
	Wire.begin(kSdaPin, kSclPin);
	Wire.setClock(400000);

	GDisplay.begin();
	GDisplay.setBusClock(400000);

	randomSeed((uint32_t)analogRead(A0) ^ (uint32_t)micros());

	GInput.Init();

	AddGame(&GSnake);
	AddGame(&GTetris);
	AddGame(&GSpaceImpact);
	AddGame(&GRacing);
	AddGame(&GLabyrinth);
	AddGame(&GFlappy);
	AddGame(&GDino);
	AddGame(&GBreakout);
	AddGame(&GTicTacToe);


	GGameManager.Init(GRegisteredGames, GRegisteredGameCount);

	GPrevMs = millis();
}

void loop()
{
	const uint32_t NowMs = millis();
	const uint32_t DeltaMs = NowMs - GPrevMs;
	GPrevMs = NowMs;

	GInput.Tick(NowMs);

	FGameTick Tick;
	Tick.NowMs = NowMs;
	Tick.DeltaMs = DeltaMs;
	Tick.Input = &GInput.GetState();

	GGameManager.UpdateAndRender(Tick, GDisplay);
}
