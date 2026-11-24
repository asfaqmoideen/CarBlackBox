/*
 * File:   main.c
 * Author: Asfaq
 *
 * Created on 6 November, 2026, 12:09 PM
 */


#include <xc.h>
#include <string.h>
#include "adc.h"
#include "clcd.h"
#include "digital_keypad.h"
#include "ds1307.h"
#include "external_eeprom.h"
#include "i2c.h"
#include "cbb.h"
#include "timers.h"  

#pragma config WDTE = OFF

CarEvent myCar = {
    .speed = 0,
    .event = "ON",
    .gear_pos = 0
};

extern volatile unsigned char return_time;
extern unsigned char menu_pos, log_scroll_pos, log_count;

static void init_config(void) 
{
    init_clcd();
    init_digital_keypad();
    init_i2c(I2CFREQUENCY);
    init_adc();
    init_ds1307();
    init_timer0();
    GIE =   1 ;
}

void main(void) 
{
    
    unsigned char key = ALL_RELEASED;
    
    CarScreens screen_flag = DashboardScreen;
    
    init_config();
    
    while (1) 
    {
        myCar.speed = (unsigned int)(read_adc(CHANNEL0) / 10.23);
        
        if(myCar.speed > 99)
        {
            myCar.speed = 99;
        }
        
        key = read_digital_keypad(STATE);

       if((key == SW1 || key == SW2 ) && (screen_flag !=DashboardScreen))
        {
            screen_flag = DashboardScreen;
            clear_display();
            key = ALL_RELEASED;;
        }
        
        if(key == SW1)
        {
            //increment the gear
              if (myCar.gear_pos < 5) 
                  myCar.gear_pos++;
            
            update_car_event();
            log_car_event();
        }
        else if(key == SW2)
        {
            //decrement the gear 
              if (myCar.gear_pos > 0) 
                  myCar.gear_pos--;
            
             update_car_event();
             log_car_event();
            
        }
        else if(key == SW3)
        {
            //Collision
            strcpy(myCar.event, "C ");
            
            //Neutral after collision
            myCar.gear_pos = 0;
            
            log_car_event();
        }
        
        else if((key == SW4 || key == SW5) && screen_flag == DashboardScreen )
        {
             screen_flag = LoginScreen;
             return_time = 5; 
             set_password_screen_prompt("ENTER PASSWORD");            
             key = ALL_RELEASED;
        }
        
        else if((key == SW4 || key == SW5 || key == SW6) && (screen_flag == MainMenuScreen || screen_flag == ViewLogScreen )) 
        {   
             


             if(screen_flag == MainMenuScreen)
             {  
                clear_display();
                 if(key == SW4)
                 {
                    if(menu_pos > 0)
                        menu_pos--;
                 }
                 else if(key == SW5)
                 {
                    if(menu_pos < 4)
                        menu_pos++;
                 }
    
                 else if(key == SW6)
                 {
                      if(menu_pos == 0 || menu_pos == 3 || menu_pos == 4)
                      {
                             screen_flag = menu_pos;
                                return_time = 10;
                                if(screen_flag == ChangePasswordScreen)
                                    change_password();
                      }
                      else if(menu_pos == 1)
                      {
                            // clear log
                      }
                      else if(menu_pos == 2)
                      {
                           // download log
                      }

                 }

             }

             else if(screen_flag == ViewLogScreen)
             {  
                clear_display();
                 if(key == SW4)
                 {
                    if(log_scroll_pos > 0)
                        log_scroll_pos--;
                 }
                 else if(key == SW5)
                 {
                    if(log_scroll_pos < log_count)
                        log_scroll_pos++;
                 }

             }

        }



        


        switch(screen_flag)
        {
            case DashboardScreen:
                display_dashboard();    
                break;   
            case LoginScreen:
                screen_flag = get_password(key);
                break;
            case MainMenuScreen:
                display_main_menu();
                break;
            case ViewLogScreen:
                display_logs();
                break;
            case SetTimeScreen:
                change_rtc_time();
                break;
            case ChangePasswordScreen:
                screen_flag = set_new_password(key);
                break;
        }
    }
    return;
}


// unsigned char view_log_screen()
// {
//     static unsigned char start, event_num = 0, count = 0, held_key, i, first = 1;
//     unsigned char h, m, s, event_pos, read_speed, key;
//     unsigned char speed_arr[6];
//     unsigned char disp_time[16] = "                ";
//     if(first)
//     {
//         i = event_count;
//         first = 0;
//     }
//     // increment event num based on key press
//     key = read_digital_keypad(LEVEL);
//     if(key == SW1 || key == SW2)
//     {
//         held_key = key;
//         count++;
//     }
//     if(key == ALL_RELEASED)
//     {
//         if(count > 0 && count < 5)
//         {
//             if(held_key == SW2)
//             {
//                 if(event_num + 1 < event_count)
//                     event_num++;
//                 else 
//                     event_num = 0;
//             }
//             else if(held_key == SW1)
//             {
//                 if(event_num > 0)
//                     event_num--;
//                 else 
//                     event_num = event_count - 1;
//             }
//         }
//         count = 0;
//     }
//     if(count >= 5)
//     {
//         count = 0;
//         if(held_key == SW5)
//         {
//             first = 1;
//             return MAIN_MENU_SCREEN;
//         }
            
//     }
    
//     start = event_num*5;
//     if(event_count == 0)
//     {
//         clcd_clear(LINE2(0));
//         clcd_print("No logs available", LINE1(0));
//     }
//     else
//     {
//         i--;
//         if(i > 0)
//         {
//             h = read_external_eeprom(start);
//             m = read_external_eeprom(start + 1);
//             s = read_external_eeprom(start + 2);
//             event_pos = read_external_eeprom(start + 3);
//             read_speed = read_external_eeprom(start + 4);

//             // display the read values
//             fill_speed(read_speed, speed_arr);
//             disp_time[0] = (h/10) + '0';
//             disp_time[1] = (h%10) + '0';
//             disp_time[2] = ':';
//             disp_time[3] = (m/10) + '0';
//             disp_time[4] = (m%10) + '0';
//             disp_time[5] = ':';
//             disp_time[6] = (s/10) + '0';
//             disp_time[7] = (s%10) + '0';
//             disp_time[8] = '\0';

//             unsigned char event_index = event_pos + '0';
//             clcd_print("E.n TIME  E SPEED", LINE1(0));
//             clcd_putch(event_index, LINE2(0));
//             clcd_print(disp_time, LINE2(2));
//             clcd_print(events[event_pos], LINE2(10));
//             clcd_print(speed_arr, LINE2(13));
//         }
//     }
            
//     return VIEW_LOG_SCREEN;
// }