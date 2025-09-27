#include <xc.h>
#include <p33Fxxxx.h>
//do not change the order of the following 2 definitions
#define FCY 12800000UL 
#include <libpic30.h>

#include "lcd.h"
#include "led.h"

/* Configuration of the Chip */
// Initial Oscillator Source Selection = Primary (XT, HS, EC) Oscillator with PLL
#pragma config FNOSC = PRIPLL
// Primary Oscillator Mode Select = XT Crystal Oscillator mode
#pragma config POSCMD = XT
// Watchdog Timer Enable = Watchdog Timer enabled/disabled by user software
// (LPRC can be disabled by clearing the SWDTEN bit in the RCON register)
#pragma config FWDTEN = OFF

int main(){
    //Init LCD and LEDs
    lcd_initialize();
    led_init();
    uint8_t counter = 0;
	
    // Clear the Screen and reset the cursor
    lcd_clear();
    lcd_locate(0, 0);
    
    
    // Print Member Names
    lcd_printf("Group Members:\r\nTim\r\nRamkrishna\r\nBhaskar");
        
    // Stop
    while(1) {
        lcd_locate(0, 6);
        lcd_printf("counter: %d",counter);
        
        //binary counter
        if (counter != 0) {
            TOGGLELED(LED5_PORT);
            if (counter%2 == 0) {
                TOGGLELED(LED4_PORT);
               
            }
            if (counter%4 == 0) {
                TOGGLELED(LED3_PORT);
                 
            }
            if (counter%8 == 0) {
                TOGGLELED(LED2_PORT);
                
            }
            if (counter%16 == 0) {
                TOGGLELED(LED1_PORT);
            }
        }
        
        __delay_ms(1000);
        ++counter;
        
        if (counter == 32) {
            counter = 0;
            lcd_clear_row(1);
            /*
            TOGGLELED(LED5_PORT );
            TOGGLELED(LED4_PORT);
            TOGGLELED(LED3_PORT);
            TOGGLELED(LED2_PORT);
            TOGGLELED(LED1_PORT);*/
            LEDPORT &=~((1<<LED1) | (1<<LED2) | (1<<LED3) |(1<<LED4) |(1<<LED5) );
            
        }
    }
}

