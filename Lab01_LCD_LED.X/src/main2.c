#include <stdio.h>
#define LED5_PORT 0
#define LED4_PORT 1
#define LED3_PORT 2
#define LED2_PORT 3
#define LED1_PORT 4
#define TOGGLELED(LEDPORT, LED) (LEDPORT ^= (1 << LED))
#define SETLED(LEDPORT, LED)    (LEDPORT |= (1 << LED))
#define CLEARLED(LEDPORT, LED)  (LEDPORT &= ~(1 << LED))
void Nop() {
    // No-operation function
    // You can implement the actual no-operation instruction for your platform here
}
void showBinary(unsigned int LEDPORT) {
    printf("Binary representation of LEDPORT: ");
    for (int i = 4; i >= 0; i--) {
        if (LEDPORT & (1 << i)) {
            printf("1");
        } else {
            printf("0");
        }
    }
    printf("\n");
}
int main() {
    unsigned int LEDPORT = 0; // Initialize LEDPORT
    unsigned int counter = 0; // Initialize counter
    while (1) {
        // Set LEDs based on the counter value
        SETLED(LEDPORT, LED5_PORT); // Turn on LED5 if the first bit is 1
        if (counter & (1 << 1)) {
            SETLED(LEDPORT, LED4_PORT); // Turn on LED4 if the second bit is 1
        }
        if (counter & (1 << 2)) {
            SETLED(LEDPORT, LED3_PORT); // Turn on LED3 if the third bit is 1
        }
        if (counter & (1 << 3)) {
            SETLED(LEDPORT, LED2_PORT); // Turn on LED2 if the fourth bit is 1
        }
        if (counter & (1 << 4)) {
            SETLED(LEDPORT, LED1_PORT); // Turn on LED1 if the fifth bit is 1
        }
        // Print the binary representation of LEDPORT
        showBinary(LEDPORT);
        // Increment counter
        counter++;
        // Reset counter if it reaches 32
        if (counter == 32) {
            counter = 0;
        }
    }
    return 0;
}
