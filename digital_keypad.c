#include <xc.h>
#include "clcd.h"
#include "digital_keypad.h"

void init_digital_keypad(void)
{
    /* Set Keypad Port as input */
    KEYPAD_PORT_DDR = KEYPAD_PORT_DDR | INPUT_LINES;
}

unsigned char read_digital_keypad(unsigned char mode)
{
    static unsigned char once = 1;
    unsigned char key = KEYPAD_PORT & INPUT_LINES;
    
    if (mode == LEVEL_DETECTION)
    {
        return key;
    }
    else
    {
        if (key == ALL_RELEASED)
        {
            if (!once)
            {
                __delay_ms(20);
                if ((KEYPAD_PORT & INPUT_LINES) == ALL_RELEASED)
                {
                    once = 1;
                }
            }
        }
        else if (once)
        {
            __delay_ms(20);
            if ((KEYPAD_PORT & INPUT_LINES) == key)
            {
                once = 0;
                return key;
            }
        }
    }
    
    return ALL_RELEASED;
}
