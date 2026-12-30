/*==================================================================
  File Name: snake.c
  Author   : Emile
  ------------------------------------------------------------------
  Purpose  : This file contains the functions for the Snake game.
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
#include "snake.h"
#include "pixel.h"

extern uint16_t rgb_bufr[]; // Buffered version of the red leds
extern uint16_t rgb_bufg[]; // Buffered version of the green leds
extern uint16_t rgb_bufb[]; // Buffered version of the blue leds
extern uint8_t  atascii[128][8]; // Atari XL Font

uint8_t  sLevel, sCount;   // current level, frame count
uint16_t sScore;           // current Snake score
uint8_t  fruitScore;       // score for fruit
uint8_t  mpy;              // multiply factor for score
uint8_t  sScreen    = 0;   // Index in Snake screens
uint8_t  sGameFlags = 0;   // Snake Game-Flags
uint8_t  sCount     = 0;

uint8_t  sStick    = 0;    // The debounced status of the joystick buttons
uint8_t  oldsStick = 0;    // Previous value of joystick variable
uint8_t  dir_travel;       // Direction of Travel
int8_t   head_x;           // Head x-coordinate
int8_t   head_y;           // Head y-coordinate
int8_t   tail_x;           // Tail x-coordinate
int8_t   tail_y;           // Tail y-coordinate
uint8_t  snakeSize;        // Snake of snake including head and tail

/*-------------------------------------------------------------------------
 Purpose   : This function handles the input from the joystick buttons.
             The following inputs are possible:
             UP        : 
             DOWN      : 
             RIGHT     : 
             LEFT      : 
             LEFT+DOWN : Start new Snake game
             RIGHT+DOWN: Pause Sanke game
  Variables: -
  Returns  : -
  -------------------------------------------------------------------------*/
void snakeInputs(void)
{
    sStick = (PF_IDR & STICK_ALL); // Joystick is connected to PORTF: PF7..PF3
    if (((oldsStick ^ sStick) & (STICK_LEFT | STICK_DOWN)) == (STICK_LEFT | STICK_DOWN))
    {	// LEFT & DOWN button pressed at the same time?
        if ((sStick & (STICK_LEFT | STICK_DOWN)) == (STICK_LEFT | STICK_DOWN))
        { // LEFT & DOWN buttons are pressed
            sGameFlags |=  (1<<NEW_GAME);
            sGameFlags &= ~(1<<GAME_OVER);
            sScreen = 0; // start new game
        } // if
    } // if
    if (((oldsStick ^ sStick) & (STICK_RIGHT | STICK_DOWN)) == (STICK_RIGHT | STICK_DOWN))
    {	// RIGHT & DOWN button pressed at the same time?
        if ((sStick & (STICK_RIGHT | STICK_DOWN)) == (STICK_RIGHT | STICK_DOWN))
        { // RIGHT & DOWN buttons are pressed
            sGameFlags |= (1<<NEW_GAME);
            sGameFlags &= ~(1<<GAME_OVER);
            switch (sScreen)
            {
                case 0:  sScreen++;   break; // if in new game screen, start new game
                case 1:  sScreen++;   break; // if in game screen, pause the game
                case 2:  sScreen--;   break; // if in pause screen, resume the game
                case 3:  sScreen = 0; break; // if in game over screen, go to new game screen
                default: sScreen = 0; break; // if anything else (in case somehow screen becomes > 3, go to new game screen
            } // switch
        } // if
    } // if
    if (((oldsStick ^ sStick) & STICK_UP) == STICK_UP)
    {
        if (sStick & STICK_UP)
        { // UP button is pressed
            dir_travel = NORTH;
        } // if
    } // if
    if (((oldsStick ^ sStick) & STICK_LEFT) == STICK_LEFT)
    {
        if (sStick & STICK_LEFT)
        { // LEFT button is pressed:
            dir_travel = WEST;
        } // if
    } // if
    if (((oldsStick ^ sStick) & STICK_DOWN) == STICK_DOWN)
    {
        if (sStick & STICK_DOWN)
        { // DOWN button is pressed
            dir_travel = SOUTH;
        } // if
    } // if
    
    if (((oldsStick ^ sStick) & STICK_RIGHT) == STICK_RIGHT)
    {
        if (sStick & STICK_RIGHT)
        { // RIGHT button is pressed:
            dir_travel = EAST;
        } // if
    } // if
    oldsStick = sStick; // save joystick value
} // snakeInputs()

/*-------------------------------------------------------------------------
  Purpose   : Moves the snake body
  Variables : dir: direction of travel for the head, a check if this is 
                   possible has already been made, so it is safe to travel.
  Returns   : -
  -------------------------------------------------------------------------*/
void moveSnakeBody(uint8_t dir)
{
    int8_t  curx = head_x;
    int8_t  cury = head_y;
    uint8_t curdir = NODIR;
    bool    tailFound = false;
    
    setPixel(SCREEN,head_x,head_y,COLOR_BODY); // head -> body
    // Move the head
    switch (dir)
    {
        case NORTH: head_y++; break;
        case EAST : head_x++; break;
        case SOUTH: head_y--; break;
        case WEST : head_x--; break;
        default: break;
    } // switch
    setPixel(SCREEN,head_x,head_y,COLOR_HEAD); // new head
    while (!tailFound)
    {   // move the rest of the body
        if ((getPixel(SCREEN,curx-1,cury) == COLOR_BODY) && (curdir != WEST))
        {   // previous body  element is to the WEST
            curx--;
            curdir = EAST; // previous element was connected to EAST
        }
        else if ((getPixel(SCREEN,curx+1,cury) == COLOR_BODY) && (curdir != EAST))
        {   // previous body element is to the EAST
            curx++;
            curdir = WEST; // previous element was connected to WEST
        }
        else if ((getPixel(SCREEN,curx,cury+1) == COLOR_BODY) && (curdir != NORTH))
        {   // previous body element is to the NORTH    
            cury++;
            curdir = SOUTH; // previous element was connected to SOUTH
        } // else if
        else if ((getPixel(SCREEN,curx,cury-1) == COLOR_BODY) && (curdir != SOUTH))
        {   // previous body element is to the SOUTH
            cury--;
            curdir = NORTH; // previous element was connected to NORTH
        } // else if
        else if (getPixel(SCREEN,curx-1,cury) == COLOR_TAIL)
        {   // previous body element is the tail
            setPixel(SCREEN,curx  ,cury,COLOR_TAIL); // this element becomes the tail
            setPixel(SCREEN,curx-1,cury,BLACK);      // remove old tail
            tailFound = true;
        } // else if
        else if (getPixel(SCREEN,curx+1,cury) == COLOR_TAIL)
        {   // previous body element is the tail
            setPixel(SCREEN,curx  ,cury,COLOR_TAIL); // this element becomes the tail
            setPixel(SCREEN,curx+1,cury,BLACK);      // remove old tail
            tailFound = true;
        } // else if
        else if (getPixel(SCREEN,curx,cury+1) == COLOR_TAIL)
        {   // previous body element is the tail
            setPixel(SCREEN,curx,cury  ,COLOR_TAIL); // this element becomes the tail
            setPixel(SCREEN,curx,cury+1,BLACK);      // remove old tail
            tailFound = true;
        } // else if
        else if (getPixel(SCREEN,curx,cury-1) == COLOR_TAIL)
        {   // previous body element is the tail
            setPixel(SCREEN,curx,cury  ,COLOR_TAIL); // this element becomes the tail
            setPixel(SCREEN,curx,cury-1,BLACK);      // remove old tail
            tailFound = true;
        } // else if
    } // while
} // moveSnakeBody()

/*-------------------------------------------------------------------------
  Purpose   : Eats the fruit and make the snake one longer
  Variables : dir: direction of travel for the head, a check if this is 
                   possible has already been made, so it is safe to travel.
  Returns   : -
  -------------------------------------------------------------------------*/
void eatFruit(uint8_t dir)
{
    setPixel(SCREEN,head_x,head_y,COLOR_BODY); // head -> body
    switch (dir)
    {
        case NORTH: head_y++; break;
        case EAST : head_x++; break;
        case SOUTH: head_y--; break;
        case WEST : head_x--; break;
    } // switch
    setPixel(SCREEN,head_x,head_y,COLOR_HEAD); // fruit -> head
    snakeSize++;
    sScore += fruitScore * mpy;
    sGameFlags |= (1<<NEW_FRUIT); // Generate new fruit
} // eatFruit()

/*-------------------------------------------------------------------------
  Purpose   : the Tetris Game Screen
  Variables : -
  Returns   : -
  -------------------------------------------------------------------------*/
void snakeGameScreen(void)
{
    uint8_t px;  // pixel
    int8_t  x,y; // coordinates for fruit
    
    printScore(sScore); // print Tetris current score
    if (sGameFlags & (1<<NEW_GAME)) // Game just started
    {
        clearScreen(SCREEN);
        head_x = 7; head_y = 10;
        tail_x = head_x; tail_y = head_y-2;
        snakeSize = 3;
        setPixel(SCREEN,head_x,head_y,COLOR_HEAD);
        setPixel(SCREEN,head_x,head_y-1,COLOR_BODY);
        setPixel(SCREEN,tail_x,tail_y,COLOR_TAIL);
        drawLine(SCREEN,0,SNAKE_SIZE_Y,SNAKE_SIZE_X-1,SNAKE_SIZE_Y,WHITE);
        // unset new_game flag and all others, just in case
        sGameFlags = (1<<NEW_FRUIT); // Generate new fruit
        sScore = 0;
        dir_travel = NORTH;
    } // if

    sLevel = (sScore / SNAKE_LEVEL_GAIN) + 1; // increase level every LEVEL_GAIN points
    if (sLevel > SNAKE_MAX_LEVEL) sLevel = SNAKE_MAX_LEVEL;
    if (sLevel >= 8) 
         mpy = 5;
    else mpy = 1 + sLevel>>1;

    if (sGameFlags & (1<<NEW_FRUIT)) // Place new fruit
    {
        bool empty = false;
        while (!empty)
        {
            x = RandomNumber() % SNAKE_SIZE_X;
            y = RandomNumber() % SNAKE_SIZE_Y;
            empty = (getPixel(SCREEN,x,y) == BLACK);
        } // while
        setPixel(SCREEN,x,y,COLOR_FRUIT);
        fruitScore = 1;
        if ((x == 0) || (x == SNAKE_SIZE_X-1)) fruitScore *= 5;
        if ((y == 0) || (y == SNAKE_SIZE_Y-1)) fruitScore *= 5;
        sGameFlags &= ~(1<<NEW_FRUIT); // unset new fruit flag
    } // if

    if (sCount > (SNAKE_MAX_LEVEL - sLevel)) 
    {   
        sCount = 0;
        switch (dir_travel)
        {   // Start by checking for game-over or fruit pick-up
            case NORTH: 
                if (head_y < SNAKE_SIZE_Y-1)
                {   // there's room to travel NORTH
                    px = getPixel(SCREEN,head_x,head_y+1); // check pixel in NORTH
                    if ((px == COLOR_BODY) || (px == COLOR_TAIL))
                         sGameFlags |= (1<<GAME_OVER);
                    else if (px == COLOR_FRUIT)
                         eatFruit(NORTH);      // Eat fruit
                    else moveSnakeBody(NORTH); // go one NORTH
                } // if
                else sGameFlags |= (1<<GAME_OVER);
                break;
            case EAST:
                if (head_x < SNAKE_SIZE_X-1)
                {   // there's room to travel EAST
                    px = getPixel(SCREEN,head_x+1,head_y); // check pixel in EAST
                    if ((px == COLOR_BODY) || (px == COLOR_TAIL))
                         sGameFlags |= (1<<GAME_OVER);
                    else if (px == COLOR_FRUIT)
                         eatFruit(EAST);      // Eat fruit
                    else moveSnakeBody(EAST); // go one EAST
                } // if
                else sGameFlags |= (1<<GAME_OVER);
                break;
            case SOUTH:
                if (head_y > 0)
                {   // there's room to travel SOUTH
                    px = getPixel(SCREEN,head_x,head_y-1); // check pixel in SOUTH
                    if ((px == COLOR_BODY) || (px == COLOR_TAIL))
                         sGameFlags |= (1<<GAME_OVER);
                    else if (px == COLOR_FRUIT)
                         eatFruit(SOUTH);      // eat fruit
                    else moveSnakeBody(SOUTH); // go one SOUTH    
                } // if
                else sGameFlags |= (1<<GAME_OVER);
                break;
            case WEST:
                if (head_x > 0)
                {   // there's room to travel WEST
                    px = getPixel(SCREEN,head_x-1,head_y); // check pixel in WEST
                    if ((px == COLOR_BODY) || (px == COLOR_TAIL))
                         sGameFlags |= (1<<GAME_OVER);
                    else if (px == COLOR_FRUIT)
                         eatFruit(WEST);      // eat fruit
                    else moveSnakeBody(WEST); // go one WEST
                } // if
                else sGameFlags |= (1<<GAME_OVER);
                break;
        } // switch
    } // if
    else sCount++;
} // snakeGameScreen()

/*-------------------------------------------------------------------------
  Purpose   : the Snake Menu Screen
  Variables : -
  Returns   : -
  -------------------------------------------------------------------------*/
void snakeMenuScreen(void)
{
    static int8_t shift = 0;
    static bool   direction = true;

	sGameFlags |= (1<<NEW_GAME);
	printChar(2, shift+40, 'S', RED    ,VERT);
	printChar(2, shift+32, 'N', GREEN  ,VERT);
	printChar(2, shift+24, 'A', BLUE   ,VERT);
	printChar(2, shift+16, 'K', MAGENTA,VERT);
	printChar(2, shift+ 8, 'E', YELLOW ,VERT);

	if (direction) shift++;
	else           shift--;
	if ((shift >= 32) || (shift < -16))
		direction = !direction;
} // snakeMenuScreen()

/*-------------------------------------------------------------------------
  Purpose   : the Snake Pause Screen
  Variables : -
  Returns   : -
  -------------------------------------------------------------------------*/
void snakePauseScreen(void)
{
    static int8_t shift = 0;
    static bool   direction = true;
    uint8_t       lvl1, lvl2;
        
    printChar(1,shift+29,'P', RED, VERT);
    printChar(1,shift+21,'a', RED, VERT);
    printChar(1,shift+14,'u', RED, VERT);
    printChar(1,shift+ 7,'s', RED, VERT);
    printChar(1,shift   ,'e', RED, VERT);

    printChar(9,shift+37,'L', GREEN, VERT);
    printChar(9,shift+29,'e', GREEN, VERT);
    printChar(9,shift+21,'v', GREEN, VERT);
    printChar(9,shift+14,'e', GREEN, VERT);
    printChar(9,shift+ 7,'l', GREEN, VERT);
    lvl2 = sLevel / 10;
    lvl1 = sLevel - 10*lvl2;

    printChar(9,shift  ,'0'+lvl2, YELLOW,VERT); // | Current
    printChar(9,shift-7,'0'+lvl1, YELLOW,VERT); // |  Level

    if (direction) shift++;
    else	       shift--;
    if ((shift >= 7) || (shift <= -29))
            direction = !direction;
} // snakePauseScreen()

/*-------------------------------------------------------------------------
  Purpose   : the Snake Game-Over Screen
  Variables : -
  Returns   : -
  -------------------------------------------------------------------------*/
void snakeGameOverScreen(void)
{
    static int8_t shift = 0;
    static bool   direction = true;
    uint8_t       ch1, ch2, ch3, ch4, ch5, ch6;
    uint16_t      tmpScore = sScore;
        
    printChar(1,shift+56, 'G', RED,VERT);
    printChar(1,shift+48, 'A', RED,VERT);
    printChar(1,shift+40, 'M', RED,VERT);
    printChar(1,shift+32, 'E', RED,VERT);

    printChar(1,shift+24, 'O', RED,VERT);
    printChar(1,shift+16, 'V', RED,VERT);
    printChar(1,shift+ 8, 'E', RED,VERT);
    printChar(1,shift   , 'R', RED,VERT);
    ch6 = tmpScore / 100000; tmpScore -= ch6 * 100000;
    ch5 = tmpScore /  10000; tmpScore -= ch5 *  10000;
    ch4 = tmpScore /   1000; tmpScore -= ch4 *   1000;
    ch3 = tmpScore /    100; tmpScore -= ch3 *    100;
    ch2 = tmpScore /    10;  tmpScore -= ch2 *     10;
    ch1 = tmpScore;

    printChar(9,shift+48, '0'+ch6, YELLOW,VERT); // |
    printChar(9,shift+40, '0'+ch5, YELLOW,VERT); // | Final
    printChar(9,shift+32, '0'+ch4, YELLOW,VERT); // |
    printChar(9,shift+24, '0'+ch3, YELLOW,VERT); // |
    printChar(9,shift+16, '0'+ch2, YELLOW,VERT); // |	score
    printChar(9,shift+ 8, '0'+ch1, YELLOW,VERT); // |

    if (direction) shift++;
    else	   shift--;
    if ((shift >= 24) || (shift <= -56))
            direction = !direction;
} // snakeGameOverScreen()

/*-------------------------------------------------------------------------
  Purpose   : Main entry-point for the Snake Game
  Variables : -
  Returns   : -
  -------------------------------------------------------------------------*/
void snakeMain(void)
{
    snakeInputs();        // read joystick values and update game Flags

    switch (sScreen)
    {
        case 0:  // Menu Screen
                 snakeMenuScreen();
                 break;
        case 1:  // Game screen
                 snakeGameScreen();
                 break;
        case 2:  // pause screen
                 snakePauseScreen();
                 break;
        case 3:  // Game-Over screen
                 snakeGameOverScreen();
                 break;
        default: sScreen = 0; // Menu Screen
                 break;
    } // switch
} // snakeMain(()
