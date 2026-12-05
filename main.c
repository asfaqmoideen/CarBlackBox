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
#include "uart.h"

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
    init_uart(9600);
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
        
        if(key == SW1 && screen_flag == DashboardScreen)
        {
            //increment the gear
              if (myCar.gear_pos < 5) 
                  myCar.gear_pos++;
            
            update_car_event();
            log_car_event();
        }
        else if(key == SW2 && screen_flag == DashboardScreen)
        {
            //decrement the gear 
              if (myCar.gear_pos > 0) 
                  myCar.gear_pos--;
            
             update_car_event();
             log_car_event();
            
        }
        else if(key == SW3 && screen_flag == DashboardScreen)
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
                      if(menu_pos == ChangePasswordScreen)
                      {
                            return_time = 10;
                            screen_flag = ChangePasswordScreen;
                            display_changePasswordScreen();
                      }
                      else if(menu_pos == SetTimeScreen)
                      { 
                            screen_flag = SetTimeScreen;
                            display_setTimeScreen();
                      }
                      else if(menu_pos == 0)
                      {
                           screen_flag = ViewLogScreen;
                           log_scroll_pos = 0;
                      }
                      else if(menu_pos == 1)
                      {
                           clcd_print("Clearing logs...", LINE1(0));
                           clear_logs();
                           clcd_print("Logs cleared", LINE2(2));
                           __delay_ms(1500);
                           clear_display();
                      }
                      else if(menu_pos ==  2)
                      {
                           // download log
                           screen_flag = DownloadLogScreen;
                           display_DownloadLogScreen();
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
                    if(log_scroll_pos + 1 < log_count)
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
                screen_flag = set_rtc_time(key);
                break;
            case ChangePasswordScreen:
                screen_flag = set_new_password(key);
                break;
            case DownloadLogScreen:
                screen_flag = download_logs_through_uart();
                break;
        }
    }
    return;
}


