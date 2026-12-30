/*==================================================================
  File Name: stm8_hw_init.c
  Author   : Emile
  ------------------------------------------------------------------
  Purpose  : This files initializes all the hardware peripherals 
             of the STM8S207R8 uC.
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
  along with this software. If not, see <http://www.gnu.org/licenses/>.
  ================================================================== */ 
#include "stm8_hw_init.h"
#include "scheduler.h"
#include "pixel.h"

extern uint32_t t2_millis;  // needed for delay_msec()
extern uint16_t rgb_bufr[]; // The actual status of the red leds
extern uint16_t rgb_bufg[]; // The actual status of the green leds
extern uint16_t rgb_bufb[]; // The actual status of the blue leds

uint8_t current_row = 0;    // Index which row in the hardware is enabled

uint8_t tmr_1khz_reload = 1; // reload value for 1 kHz interrupt timer
uint8_t tmr_1khz_cnt    = 1; // counter for 1 kHz interrupt timer

//------------------------------------------------
// Buzzer variables
//------------------------------------------------
bool     bz_on = false;    // true = buzzer is enabled
bool     bz_dbl;           // true = generate 2nd beep
uint8_t  bz_std = BZ_OFF;  // std number
uint8_t  bz_rpt;           // buzzer repeat counter
uint8_t  bz_rpt_max;       // number of beeps to make
uint16_t bz_tmr;           // buzzer msec counter
uint8_t  bz_freq = FREQ_1KHZ;

volatile uint8_t frame_cnt = 0; // global shared between ISR and lichtkrant()

/*------------------------------------------------------------------
  Purpose  : This is the buzzer routine which runs every msec. 
             (f=1 kHz). It is used by 1 kHz interrupt routine.
  Variables: freq: [FREQ_1KHz, FREQ_2KHz, FREQ_4KHz]
  Returns  : -
  ------------------------------------------------------------------*/
void buzzer_isr(void)
{
    switch (bz_std)
    {
        case BZ_OFF:   BEEP_CSR_BEEPEN  = 0;       //  Turn off the beep.
                       BEEP_CSR_BEEPSEL = (bz_freq & 0x03); //  0=1 kHz, 1=2 kHz, 2=4 kHz
                       BEEP_CSR_BEEPDIV = 14;      //  Set beep divider to 128/16 kHz
                       if (bz_on) 
                       {
                           bz_tmr = 0;
                           bz_rpt = 0;
                           bz_dbl = false;
                           bz_std = BZ_ON;
                       } // if
                       break;
        case BZ_ON:    BEEP_CSR_BEEPEN = 1;    //  Turn-on the beep.
                       if (++bz_tmr > 200) 
                       {
                           bz_tmr = 0;
                           if (!bz_dbl)
                                bz_std = BZ_SHORT;
                           else bz_std = BZ_BURST;
                       } // if
                       break;
        case BZ_SHORT: BEEP_CSR_BEEPEN  = 0;   //  Turn off the beep.
                       bz_dbl = true;
                       if (++bz_tmr >= 200)
                       {
                           bz_tmr = 0;
                           bz_std = BZ_ON;
                       } // if
                       break;		
        case BZ_BURST: BEEP_CSR_BEEPEN  = 0;   //  Turn off the beep.
                       if (++bz_tmr > 2000)
                       {
                         bz_tmr = 0;  
                         bz_dbl = false;
                         if (++bz_rpt >= bz_rpt_max) 
                         {
                              bz_on  = false;
                              bz_std = BZ_OFF;
                         } // if
                         else bz_std = BZ_ON;
                       } // if
                       break;					   						 
    } // switch
} // buzzer_isr()

/*------------------------------------------------------------------
  Purpose  : This function sets the parameters for the buzzer ISR
             routine.
  Variables: freq: the buzzer-frequency [FREQ_1KHZ, FREQ_2KHZ, FREQ_4KHZ]
             nrbeeps: the number of consecutive beeps
  Returns  : -
  ------------------------------------------------------------------*/
void set_buzzer(uint8_t freq, uint8_t nrbeeps)
{
    bz_freq    = (freq & 0x03); // frequency of beep
    bz_rpt_max = nrbeeps;
    bz_on      = true;
} // set_buzzer()


/*------------------------------------------------------------------
  Purpose  : Helper function to speed up sending RGB bits to the
             HC595 shift-registers.
  Variables: r: red color to send
             g: green color to send
             b: blue color to send
  Returns  : -
  ------------------------------------------------------------------*/
void shift_byte_pc(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint8_t i = 8; i != 0; i--)
    {   // shift 8 bits into HC595 shift-register
        uint8_t v = 0x00; // reset entire (!) Port C: SHCP clock = 0, all colors init to 0
        if (r & 1u) v |= SDIN_R;
        if (g & 1u) v |= SDIN_G;
        if (b & 1u) v |= SDIN_B;

        PC_ODR = v; // only works if SHCP, SDIN_R, SDIN_G, SDIN_B are connected to port C
        r >>= 1;    // shift red color info
        g >>= 1;    // shift green color info
        b >>= 1;    // shift blue color info
        PC_ODR = (uint8_t)(SHCP | v); // SHCP clock = 1, set color-info
    } // for i
} // shift_byte_pc()

/*------------------------------------------------------------------
  Purpose  : This is the Timer-interrupt routine for the Timer 2 
             Overflow handler which runs every msec. (f=1 kHz). 
             It is used by the task-scheduler.
  Variables: -
  Returns  : -
  ------------------------------------------------------------------*/
#pragma vector = TIM2_OVR_UIF_vector
__interrupt void TIM2_UPD_OVF_IRQHandler(void)
{
    IRQ_LEDb = 1;      // Start Time-measurement
    if (--tmr_1khz_cnt == 0)
    {
        tmr_1khz_cnt = tmr_1khz_reload; // reload counter
        t2_millis++;                    // now exact 1x per ms (1 kHz)
        scheduler_isr();                // 1 kHz task-scheduler
        buzzer_isr();                   // 1 kHz buzzer
    } // if

    ROWENAb = 0;       // Disable PCB-card 3-to-8 decoder
//    uint16_t colmask = 0x0001; // start with bit 0 to send to shift-register
//    for (uint8_t i = 0; i < SIZE_X; i++)
//    {   // shift color bits to hardware shift-registers
//        // A LED in hardware is enabled when the bit is 0, bits are inverted here.
//        SDIN_Rb   = (rgb_bufr[current_row] & colmask) ? 0 : 1;
//        SDIN_Gb   = (rgb_bufg[current_row] & colmask) ? 0 : 1;
//        SDIN_Bb   = (rgb_bufb[current_row] & colmask) ? 0 : 1;
//        SHCPb     = 1; // set clock for shift-register;
//        colmask <<= 1; // select next bit
//        SHCPb     = 0; // set clock to 0 again
//    } // for i
//    Fast version made by AI:
    uint8_t row  = current_row;
    uint16_t r   = (uint16_t)~rgb_bufr[row];
    uint16_t g   = (uint16_t)~rgb_bufg[row];
    uint16_t b   = (uint16_t)~rgb_bufb[row];

    shift_byte_pc((uint8_t)r,        (uint8_t)g,        (uint8_t)b);
    shift_byte_pc((uint8_t)(r >> 8), (uint8_t)(g >> 8), (uint8_t)(b >> 8));
    SHCPb = 0; // reset SHCP before STCP is set
    
    // Now clock bits from shift-registers to output-registers
    STCPb = 1; // set clock to 1
    //---------------------------------------------------------------
    // Select the next row: this varies from 0 to MAX_Y
    //---------------------------------------------------------------
    PB_ODR = ROWENA | (current_row & 0x7F); // ROWENA=1 + Set PCB nr and ROW nr
    STCPb  = 0; // set clock to 0 again
    if (++current_row >= MAX_Y)
    {   // cycle through rows, enable one at a time
        current_row = 0;
        frame_cnt++; // exactly once per 128 ticks (16,13 ms)
    } // if
    IRQ_LEDb     = 0; // Stop Time-measurement
    TIM2_SR1_UIF = 0; // Reset the interrupt otherwise it will fire again straight away.
} // TIM2_UPD_OVF_IRQHandler()

/*-----------------------------------------------------------------------------
  Purpose  : This routine initialises the system clock to run at 24 MHz.
             It uses the external HSE oscillator. 
             NOTE: For 24 MHz, set ST-LINK->Option Bytes...->Flash_Wait_states to 1
  Variables: clk: which oscillator to use: HSI (0xE1), HSE (0xB4) or LSI (0xD2)
  Returns  : which oscillator is active: HSI (0xE1), HSE (0xB4) or LSI (0xD2)
  ---------------------------------------------------------------------------*/
uint8_t initialise_system_clock(uint8_t clk)
{
    CLK_ECKR       = 0;           //  Reset the External Clock Register.
    CLK_ECKR_HSEEN = 1;           //  Enable the HSE.
    while (CLK_ECKR_HSERDY == 0); //  Wait for the HSE to be ready for use.
    CLK_CKDIVR     = 0;           //  Ensure the clocks are running at full speed.
 
    // The datasheet lists that the max. ADC clock is equal to 6 MHz (4 MHz when on 3.3V).
    // Because fMASTER is now at 24 MHz, we need to set the ADC-prescaler to 6.
    ADC_CR1_SPSEL  = 0x03;        //  Set prescaler to 6, fADC = 4 MHz
    CLK_SWIMCCR    = 0;           //  Set SWIM to run at clock / 2.
    while (CLK_SWCR_SWBSY != 0);  //  Pause while the clock switch is busy.

    //  Enable switching for 24 MHz
    if (clk == HSE) CLK_SWCR_SWEN  = 1;
    CLK_SWR        = 0xB4;        //  Use HSE as the clock source.
    while (CLK_SWCR_SWIF == 0);   //  Target clock source not ready  
    CLK_SWCR       = 0;           //  Reset the clock switch control register.
    CLK_SWCR_SWEN  = 1;           //  Enable switching.
    while (CLK_SWCR_SWBSY != 0);  //  Pause while the clock switch is busy.
    return CLK_CMSR;              //  Return which oscillator is active
} // initialise_system_clock()

/*-----------------------------------------------------------------------------
  Purpose  : This routine initialises Timer 2 to generate a system interrupt,
             which is used to send all LED-data to the LEDs. The system-clock
             is divided by 16 by the prescaler, so the effective timer-clock is
             1 MHz. For 8 boards, there are 128 (MAX_Y) rows to update. 
             For a 1 kHz interrupt, this is an update of 7.8 times per second.

             freq. upd/s  fclk   divider    TIM2_ARRH TIM2_ARRL 
             --------------------------------------------------
             1 kHz  7.8  16 MHz 1000=0x03E8   0x03      0xE8
             1 kHz  7.8  24 MHz 1500=0x05DC   0x05      0xDC
             2 kHz 15.6  16 MHz  500=0x01F4   0x01      0xF4
             2 kHz 15.6  24 MHz  750=0x02EE   0x02      0xEE
             4 kHz 31.3  16 MHz  250=0x00FA   0x00      0xFA
             4 kHz 31.3  24 MHz  375=0x0177   0x01      0x77
             6 kHz 46.9  16 MHz  167=0x00A7   0x00      0xA7
             6 kHz 46.9  24 MHz  250=0x00FA   0x00      0xFA
             7 kHz 55.7  16 MHz  143=0x008F   0x00      0x8F
             7 kHz 55.7  24 MHz  214=0x00D6   0x00      0xD6
             8 kHz 62.5  16 MHz  125=0x007D   0x00      0x7D
             8 kHz 62.5  24 MHz  188=0x00BC   0x00      0xBC
  Variables: clk : [HSE,HSI]
             freq: [FREQ_1KHZ, FREQ_2KHZ, FREQ_4KHz, FREQ_6KHz, FREQ_7KHz, FREQ_8KHz]
  Returns  : -
  ---------------------------------------------------------------------------*/
void setup_timers(uint8_t clk, uint8_t freq)
{
    const uint8_t hseTmrM[6] = {0x05,0x02,0x01,0x00,0x00,0x00};
    const uint8_t hseTmrL[6] = {0xDC,0xEE,0x77,0xFA,0xD6,0xBC};
    const uint8_t hsiTmrM[6] = {0x03,0x01,0x00,0x00,0x00,0x00};
    const uint8_t hsiTmrL[6] = {0xE8,0xF4,0xFA,0xA7,0x8F,0x7D};
    const uint8_t kHzTmr[6]  = {   1,   2,   4,   6,   7,   8};

    TIM2_PSCR = 0x04;  //  Prescaler = 16
    if (clk == HSE)
    {   // external 24 MHz HSE oscillator
        TIM2_ARRH = hseTmrM[freq];
        TIM2_ARRL = hseTmrL[freq];
    } // if
    else
    {   // internal 16 MHz HSI oscillator
        TIM2_ARRH = hsiTmrM[freq];
        TIM2_ARRL = hsiTmrL[freq];
    } // else
    tmr_1khz_reload = kHzTmr[freq]; // set reload timer for interrupt
    tmr_1khz_cnt    = kHzTmr[freq]; // init. counter to reload value
    TIM2_IER_UIE = 1;     //  Enable the update interrupts
    TIM2_CR1_CEN = 1;     //  Finally enable the timer
} // setup_timers()

/*-----------------------------------------------------------------------------
  Purpose  : This routine initialises all the GPIO pins of the STM8 uC.
  Variables: -
  Returns  : -
  ---------------------------------------------------------------------------*/
void setup_gpio_ports(void)
{
    //-----------------------------
    // PORT A defines
    //-----------------------------
    //  RX1 & TX1 are initialized by the UART module
    
    //-----------------------------
    // PORT B defines
    //-----------------------------
    PB_DDR     |=   (ROWENA | PCBSEL | ROWSEL); // Set as output
    PB_CR1     |=   (ROWENA | PCBSEL | ROWSEL); // Set to push-pull
    PB_ODR     &=  ~(ROWENA | PCBSEL | ROWSEL); // All outputs 0 at power-up
    
    //-----------------------------
    // PORT C defines
    //-----------------------------
    PC_DDR     |=  (SHCP | STCP | SDIN_R | SDIN_G | SDIN_B); // Set as outputs
    PC_CR1     |=  (SHCP | STCP | SDIN_R | SDIN_G | SDIN_B); // Set to Push-Pull
    PC_ODR     &= ~(SHCP | STCP | SDIN_R | SDIN_G | SDIN_B); // Outputs are OFF

    //-----------------------------
    // PORT D defines
    //-----------------------------
    // RX2 & TX2 are initialized by the UART module
    // SWIM is initialized by the JTAG module
    // BEEP function: set ST-LINK->Option Bytes->AFR7 to Alternate Active
    
    //-----------------------------
    // PORT E defines
    //-----------------------------
    PE_ODR     |=  (SCL0 | SDA0); // Must be set here, or I2C will not work
    PE_DDR     |=  (SCL0 | SDA0); // Set as outputs
    PE_CR1     |=  (SCL0 | SDA0); // Set to push-pull
    PE_DDR     &=  ~(SW3 | SW2 | SW1 | SW0); // Set as inputs
    PE_CR1     |=   (SW3 | SW2 | SW1 | SW0); // Enable pull-up resistors
    
    //-----------------------------
    // PORT F defines
    //-----------------------------
    PF_DDR     &=  ~STICK_ALL; // Set as inputs
    PF_CR1     |=   STICK_ALL; // Enable pull-up resistors
    
    //-----------------------------
    // PORT G defines
    //-----------------------------
    PG_DDR     |=  (IRQ_LED | BG_LED); // Set as outputs
    PG_CR1     |=  (IRQ_LED | BG_LED); // Set to push-pull
    PG_ODR     &= ~(IRQ_LED | BG_LED); // disable leds at power-up
} // setup_gpio_ports()
