#ifndef SNAKE_H_
#define SNAKE_H_
/*==================================================================
  File Name: snake.h
  Author   : Emile
  ------------------------------------------------------------------
  Purpose  : This is the header-file for snake.c
  ------------------------------------------------------------------
  This file is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.
 
  This software is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.
 
  You should have received a copy of the GNU General Public License
  along with this software.  If not, see <http://www.gnu.org/licenses/>.
  ================================================================== */ 
#include "random.h"
#include "stm8_hw_init.h"

//---------------------------------------------------------------------------
// SNAKE_SIZE_X: Size of playfield in x-direction (columns)
// SNAKE_SIZE_Y: Size of playfield in y-direction (rows)
//---------------------------------------------------------------------------
#define SNAKE_SIZE_X (SIZE_X)   /* Default x-size of Snake playfield */
#define SNAKE_SIZE_Y (20)       /* Default y-size of Snake playfield */

//---------------------------------------------------------------------------
// MAX_LEVEL    : Max. level of a game. Warning! the higher the maximum level,
//                the slower shapes will fall at level 1
// LEVEL_GAIN   : Points needed to increase the level
//---------------------------------------------------------------------------
#define SNAKE_MAX_LEVEL   (18)
#define SNAKE_LEVEL_GAIN (100)
      
#define NEW_FRUIT   (0) /* Bit0 - generate new shape */
#define GAME_OVER   (1) /* Bit1 - Game-over */      
#define EAT_FRUIT   (2) /* Bit2 - Game-over */      
#define NEW_GAME    (7) /* Bit7 - prepare to start the new game */

// List of game Screens
#define SCREEN_MENU      (0)
#define SCREEN_GAME      (1)
#define SCREEN_PAUSED    (2)
#define SCREEN_GAME_OVER (3)

// List of possible directions of travel
#define NORTH (0)
#define EAST  (1)
#define SOUTH (2)
#define WEST  (3)
#define NODIR (4)

// List of colour for every block used in the game
#define COLOR_HEAD  (YELLOW)
#define COLOR_BODY  (CYAN)
#define COLOR_TAIL  (RED)
#define COLOR_FRUIT (BLUE)

void    snakeInputs(void);
void    moveSnakeBody(uint8_t dir);
void    snakeMain(void);

#endif /* SNAKE_H_ */
