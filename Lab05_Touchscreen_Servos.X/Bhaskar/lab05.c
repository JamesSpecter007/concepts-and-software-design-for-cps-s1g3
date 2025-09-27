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

#define PWM_MIN_US 1000
#define PWM_MID_US 1500
#define PWM_MAX_US 2000
#define PWM_CYC_US 20000

/*
 * touch screen code
 */

// Define constants for ADC channels used by touchscreen
#define TOUCHSCREEN_X_CHANNEL 15 // AN15 for X position
#define TOUCHSCREEN_Y_CHANNEL 9  // AN9 for Y position

// Define macros for setting and clearing bits
#define SETBIT(var, bit) ((var) |= (1 << (bit)))
#define CLEARBIT(var, bit) ((var) &= ~(1 << (bit)))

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
    CLEARBIT(TRISEbits.TRISE2); // Set E2 as output
    CLEARBIT(TRISEbits.TRISE3); // Set E3 as output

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
        SETBIT(PORTEbits.RE2);   // E2 = 1 -> Right (Y+) = Hi-Z
        SETBIT(PORTEbits.RE3);   // E3 = 1 -> Left (Y-) = Hi-Z
        AD1CHS0bits.CH0SA = TOUCHSCREEN_X_CHANNEL; // Set ADC to AN15
    } else if (dimension == 'V') {
        // Read Y-coordinate
        SETBIT(PORTEbits.RE1);   // E1 = 1 -> Bottom (X+) = Hi-Z
        CLEARBIT(PORTEbits.RE2); // E2 = 0 -> Right (Y+) = Vdd
        CLEARBIT(PORTEbits.RE3); // E3 = 0 -> Left (Y-) = GND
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
    PR2 = (FCY / 64 / 50) - 1;   // Set Timer 2 period for 50Hz (20ms)

    // Configure Output Compare modules for PWM
    OC8R = 0;                    // Set initial duty cycle for OC8
    OC8RS = 0;                   // Set initial secondary duty cycle for OC8
    OC8CON1 = 0x1C06;            // Configure OC8 in PWM mode without fault protection
    
    OC7R = 0;                    // Set initial duty cycle for OC7
    OC7RS = 0;                   // Set initial secondary duty cycle for OC7
    OC7CON1 = 0x1C06;            // Configure OC7 in PWM mode without fault protection

    // Enable Timer 2
    SETBIT(T2CONbits.TON);
}

/*
 * Set Duty Cycle for the specified servo
 */
void set_duty_cycle(uint8_t servo_number, uint16_t duty_cycle) {
    // Convert duty cycle to timer ticks based on PWM period
    uint16_t ticks = (duty_cycle * (PR2 + 1)) / PWM_CYC_US;

    if (servo_number == 'X') {
        OC8RS = ticks; // Set duty cycle for X servo (OC8)
    } else if (servo_number == 'Y') {
        OC7RS = ticks; // Set duty cycle for Y servo (OC7)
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

    uint8_t current_corner = 1;

    while (TRUE) {
        // Print current position on LCD
        lcd_locate(0, 3);
        lcd_printf("Corner: %d", current_corner);

        // Move ball to the next corner
        switch (current_corner) {
            case 1:
                set_touchscreen_dimension('H');
                __delay_ms(50); // Delay to ensure position is updated
                set_duty_cycle('X', PWM_MIN_US);
                set_touchscreen_dimension('V');
                __delay_ms(50); // Delay to ensure position is updated
                set_duty_cycle('Y', PWM_MAX_US);
                break;
            case 2:
                set_touchscreen_dimension('H');
                __delay_ms(50); // Delay to ensure position is updated
                set_duty_cycle('X', PWM_MAX_US);
                set_touchscreen_dimension('V');
                __delay_ms(50); // Delay to ensure position is updated
                set_duty_cycle('Y', PWM_MAX_US);
                break;
            case 3:
                set_touchscreen_dimension('H');
                __delay_ms(50); // Delay to ensure position is updated
                set_duty_cycle('X', PWM_MAX_US);
                set_touchscreen_dimension('V');
                __delay_ms(50); // Delay to ensure position is updated
                set_duty_cycle('Y', PWM_MIN_US);
                break;
            case 4:
                set_touchscreen_dimension('H');
                __delay_ms(50); // Delay to ensure position is updated
                set_duty_cycle('X', PWM_MIN_US);
                set_touchscreen_dimension('V');
                __delay_ms(50); // Delay to ensure position is updated
                set_duty_cycle('Y', PWM_MIN_US);
                break;
        }

        // Delay for a while before moving to next corner
        __delay_ms(1000);

        // Move to the next corner
        current_corner = (current_corner % 4) + 1;
    }
}