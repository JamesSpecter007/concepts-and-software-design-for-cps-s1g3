#include "lab05.h"

#include <xc.h>
//do not change the order of the following 2 definitions
#define FCY 12800000UL
#include <libpic30.h>

#include "types.h"
#include "lcd.h"
#include "led.h"

/*
 * PWM code
 */

#define TCKPS_1   0x00
#define TCKPS_8   0x01
#define TCKPS_64  0x02
#define TCKPS_256 0x03

#define PWM_MIN_US 3800
#define PWM_MID_US 3700
#define PWM_MAX_US 3600 //3600 = PWM_CYC_US - 2ms * 1/64 * 12.8MHz
#define PWM_CYC_US 4000 //4000 = 20ms * 1/64prescaler * 12.8MHz

/*
 * touch screen code
 */

// Define constants for ADC channels used by touchscreen
#define TOUCHSCREEN_X_CHANNEL 15 // AN15 for X position
#define TOUCHSCREEN_Y_CHANNEL 9  // AN9 for Y position

// Define macros for setting and clearing bits
//#define SETBIT(var, bit) ((var) |= (1 << (bit)))
//#define CLEARBIT(var, bit) ((var) &= ~(1 << (bit)))

// Function prototypes
void initialize_touchscreen();
void set_touchscreen_dimension(uint8_t dimension);
uint16_t read_ball_position();
void initialize_servos();
void set_duty_cycle(uint8_t servo_number, uint16_t duty_cycle);


/*
 * Touchscreen Initialization same as in page 15 of lab manual
 */
void initialize_touchscreen() {
    // Disable ADC to configure
    CLEARBIT(AD1CON1bits.ADON);

    // Configure I/O pins for touchscreen control
    CLEARBIT(TRISEbits.TRISE1); // Set E1 as output
        Nop();
    CLEARBIT(TRISEbits.TRISE2); // Set E2 as output
        Nop();
    CLEARBIT(TRISEbits.TRISE3); // Set E3 as output
        Nop();

    // Configure ADC settings
    CLEARBIT(AD1CON1bits.AD12B); // 10-bit operation mode
    AD1CON1bits.FORM = 0;        // Data output format: integer
    AD1CON1bits.SSRC = 0x7;      // Internal counter ends sampling and starts conversion

    AD1CON2 = 0;                 // Not using input scanning, use MUX A only

    CLEARBIT(AD1CON3bits.ADRC);  // ADC clock is derived from system clock
    AD1CON3bits.SAMC = 0x1F;     // Auto Sample Time = 31 TAD
    AD1CON3bits.ADCS = 0x2;      // ADC Conversion Clock TAD = 3*Tcy

    // Enable ADC
    SETBIT(AD1CON1bits.ADON);

    __delay_ms(10); // Allow ADC to stabilize
}

/*
 * Set touchscreen dimension
 */
void set_touchscreen_dimension(uint8_t dimension) {
    if (dimension == 'H') {
        // Read X-coordinate
        CLEARBIT(PORTEbits.RE1); // E1 = 0 -> Bottom (X+) = Vdd
        Nop();
        SETBIT(PORTEbits.RE2);   // E2 = 1 -> Right (Y+) = Hi-Z
        Nop();
        SETBIT(PORTEbits.RE3);   // E3 = 1 -> Left (Y-) = Hi-Z
        Nop();
        AD1CHS0bits.CH0SA = TOUCHSCREEN_X_CHANNEL; // Set ADC to AN15
    } else if (dimension == 'V') {
        // Read Y-coordinate
        SETBIT(PORTEbits.RE1);   // E1 = 1 -> Bottom (X+) = Hi-Z
        Nop();
        CLEARBIT(PORTEbits.RE2); // E2 = 0 -> Right (Y+) = Vdd
        Nop();
        CLEARBIT(PORTEbits.RE3); // E3 = 0 -> Left (Y-) = GND
        Nop();
        AD1CHS0bits.CH0SA = TOUCHSCREEN_Y_CHANNEL; // Set ADC to AN9
    }

    __delay_ms(10); // Wait for the touchscreen to stabilize
}

/*
 * Read ball position from the ADC
 */
uint16_t read_ball_position() {
    // Start ADC sampling
    SETBIT(AD1CON1bits.SAMP);    // Start sampling
    while (!AD1CON1bits.DONE);   // Wait until conversion is done
    CLEARBIT(AD1CON1bits.DONE);  // Clear the done bit
    
    return ADC1BUF0;             // Return the ADC result
}

/*
 * Initialize Servos
 */
void initialize_servos() {
    // Initialize Timer 2 for PWM with a prescaler of 1/64
    CLEARBIT(T2CONbits.TON);     // Disable Timer 2
    CLEARBIT(T2CONbits.TCS);     // Select internal clock source
    CLEARBIT(T2CONbits.TGATE);   // Disable gated timer mode
    TMR2 = 0x00;                 // Clear Timer 2 counter
    T2CONbits.TCKPS = TCKPS_64;  // Set prescaler to 1/64
    CLEARBIT(IFS0bits.T2IF);     // Clear Timer 2 interrupt flag
    CLEARBIT(IEC0bits.T2IE);     // Disable Timer 2 interrupt
    PR2 = PWM_CYC_US;
    
    // Configure Output Compare modules for PWM
    OC8R = PWM_MID_US;                    // Set initial duty cycle for OC8: 1.5ms
    OC8RS = PWM_MID_US;                   // Set initial secondary duty cycle for OC8
    OC8CON = 0x1C06;            // Configure OC8 in PWM mode without fault protection
    
    OC7R = PWM_MID_US;                    // Set initial duty cycle for OC7
    OC7RS = PWM_MID_US;                   // Set initial secondary duty cycle for OC7
    OC7CON = 0x1C06;            // Configure OC7 in PWM mode without fault protection

    // Enable Timer 2
    SETBIT(T2CONbits.TON);
}

/*
 * Set Duty Cycle for the specified servo
 */
void set_duty_cycle(uint8_t servo_number, uint16_t duty_cycle) {
    // Convert duty cycle to timer ticks based on PWM period
    //uint16_t ticks = (duty_cycle * (PR2 + 1)) / PWM_CYC_US;

    if (servo_number == 'X') {
        OC8RS = duty_cycle; // Set duty cycle for X servo (OC8)
    } else if (servo_number == 'Y') {
        OC7RS = duty_cycle; // Set duty cycle for Y servo (OC7)
    }
}

/*
 * main loop
 */

void main_loop() {
    // Print assignment information
    lcd_printf("Lab05: Touchscreen &\r\n");
    lcd_printf("       Servos");
    lcd_locate(0, 2);
    lcd_printf("Group: S3G1");

    // Initialize touchscreen and servos
    initialize_touchscreen();
    initialize_servos();
    __delay_ms(2000);
    
    uint8_t current_corner = 1;
    uint16_t x_position = 0;
    uint16_t y_position = 0;

    while (TRUE) {
        // Print current position on LCD
        lcd_locate(0, 3);
        //lcd_printf("Corner: %d", current_corner);
        
        
        set_touchscreen_dimension('H');
        y_position = read_ball_position();
        __delay_ms(50); // Delay to ensure position is updated
        set_touchscreen_dimension('V');
        x_position = read_ball_position();
        lcd_locate(0, 5);
        lcd_printf("X/Y: %d/%d", x_position, y_position);
        
        // Move ball to the next corner
        switch (current_corner) {
            case 1:
                set_duty_cycle('X', PWM_MIN_US);
                set_duty_cycle('Y', PWM_MIN_US);
                break;
            case 2:
                set_duty_cycle('X', PWM_MIN_US);
                set_duty_cycle('Y', PWM_MAX_US);
                break;
            case 3:
                set_duty_cycle('X', PWM_MAX_US);
                set_duty_cycle('Y', PWM_MAX_US);
                break;
            case 4:
                set_duty_cycle('X', PWM_MAX_US);
                set_duty_cycle('Y', PWM_MIN_US);
                break;
        }

        // Delay for a while before moving to next corner
        __delay_ms(5000);

        // Move to the next Scorner
        current_corner = (current_corner % 4) + 1;
    }
}