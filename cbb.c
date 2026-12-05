/*
 * File:   cbb.c
 * Author: asfaq
 *
 * Created on 6 November, 2026, 12:40 PM
 */


#include <xc.h>
#include "cbb.h"
#include "adc.h"
#include "clcd.h"
#include "digital_keypad.h"
#include "ds1307.h"
#include "external_eeprom.h"
#include "i2c.h"
#include "string.h"
#include "timers.h"
#include "uart.h"
#define PASSWORD_OFFSET 6

unsigned char time[7], new_time[7]; //HHMMSS
extern CarEvent myCar;
unsigned char log[LOG_LENGTH+1];
unsigned char log_count = 0;
unsigned char log_total = 0;
unsigned char pass_char_count = 0;
unsigned char user_password[5] = {0};
unsigned char new_password[5] = {0};
unsigned char new_password_two[5] = {0};
unsigned char attempts_remaining = 3;
extern volatile unsigned char sec, return_time;
unsigned char change_password_flag = 0;
unsigned char menu_pos = 0, log_scroll_pos = 0;
static unsigned char set_password[5] = "1010";
unsigned char set_time_position = 0;
static const unsigned char max_d[6] = {'2','9','5','9','5','9'};
static unsigned char log_sent = 0;
static unsigned char log_write_pos = 0;


void set_time(unsigned char *new_time)
{
    unsigned char hh = (new_time[0] - '0') * 10 + (new_time[1] - '0');
    unsigned char mm = (new_time[2] - '0') * 10 + (new_time[3] - '0');
    unsigned char ss = (new_time[4] - '0') * 10 + (new_time[5] - '0');

    write_ds1307(HOUR_ADDR, ((hh / 10) << 4) | (hh % 10));
    write_ds1307(MIN_ADDR,  ((mm / 10) << 4) | (mm % 10));
    write_ds1307(SEC_ADDR,  ((ss / 10) << 4) | (ss % 10));
}

static void get_time()
{
    unsigned char clock_reg[3];
    
    clock_reg[0] = read_ds1307(HOUR_ADDR); // HH -> BCD 
    clock_reg[1] = read_ds1307(MIN_ADDR); // MM -> BCD 
    clock_reg[2] = read_ds1307(SEC_ADDR); // SS -> BCD 
    
    /* To store the time in HH:MM:SS format */
    // char time[7];  // "HH:MM:SS"
    // HH -> 
    time[0] = ((clock_reg[0] >> 4) & 0x03) + '0';
    time[1] = (clock_reg[0] & 0x0F) + '0';

    
    //time[2] = ':';
    // MM 
    time[2] = ((clock_reg[1] >> 4) & 0x07) + '0';
    time[3] = (clock_reg[1] & 0x0F) + '0';
    
    //time[5] = ':';
    // SS
    time[4] = ((clock_reg[2] >> 4) & 0x07) + '0';
    time[5] = (clock_reg[2] & 0x0F) + '0';
    time[6] = '\0';
    
    
}

void display_dashboard()
{
    clcd_print("  TIME   EV  SP ", LINE1(0));
    
    get_time();

    clcd_putch(time[0],LINE2(0));
    clcd_putch(time[1],LINE2(1));
    clcd_putch(':',LINE2(2));
        
    clcd_putch(time[2],LINE2(3));
    clcd_putch(time[3],LINE2(4));
    clcd_putch(':',LINE2(5));

    clcd_putch(time[4],LINE2(6));
    clcd_putch(time[5],LINE2(7));

 
    clcd_print(myCar.event, LINE2(9));
    
    clcd_putch((myCar.speed/10) + '0', LINE2(13));
    
    clcd_putch((myCar.speed % 10) + '0', LINE2(14));
}

void update_car_event()
{
    strcpy(myCar.event, gears[myCar.gear_pos]);
}

void log_car_event()
{
    unsigned char address = log_write_pos * LOG_LENGTH;
    
    get_time();
    strncpy(log, time, 6);
    strncpy(&log[6], myCar.event, 2);
    log[8] = (myCar.speed / 10) + '0';
    log[9] = (myCar.speed % 10) + '0';
    log[10] = '\0';
    
    eeprom_write_string(address, log);

    log_write_pos++;
    if (log_write_pos == LOG_CAPACITY)
        log_write_pos = 0;

    if (log_count < LOG_CAPACITY)
        log_count++;
   
}

void clear_logs()
{
    unsigned int address;

    for (address = 0; address < LOG_CAPACITY * LOG_LENGTH; address++)
        write_external_eeprom((unsigned char)address, 0);

    log_count = 0;
    log_write_pos = 0;
    log_scroll_pos = 0;
}

CarScreens get_password(unsigned char key)
{

    if (key == SW4 || key == SW5)
    {   
        return_time = 5; 
        user_password[pass_char_count] = (key == SW4) ? '0' : '1';
        clcd_putch('*', LINE2(pass_char_count + PASSWORD_OFFSET));
        pass_char_count++;
        key = ALL_RELEASED;
    }

    if (return_time == 0)
    {
        pass_char_count = 0;           
        clear_display();
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        return DashboardScreen;
    }

    if (pass_char_count == 4) 
    {   
        
        clear_display();
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        user_password[4] = '\0';
        pass_char_count = 0;
        if (strcmp(set_password, user_password) ==0)
        {  
            clcd_print("Login Success !", LINE2(2));
            __delay_ms(4000);
            clear_display();
            return MainMenuScreen;
        }

        if (--attempts_remaining == 0)
        {
            clear_display();
            clcd_print("You are blocked.", LINE1(0));
            sec = 20; 
            clcd_print("s remaining ", LINE2(2));
            while (sec)
            {
                clcd_putch('0' + sec / 10, LINE2(0));
                clcd_putch('0' + sec % 10, LINE2(1));
            }

            attempts_remaining = 3;
            key = ALL_RELEASED;
            set_password_screen_prompt("ENTER PASSWORD");
            return LoginScreen;
        }
        else
        {   
            clear_display();
            clcd_print("Wrong Password", LINE1(0));
            clcd_putch(attempts_remaining + '0', LINE2(0));
            clcd_print("attempts left.", LINE2(3));
            __delay_ms(2000);
            key = ALL_RELEASED;
            set_password_screen_prompt("ENTER PASSWORD");
            return LoginScreen;
        }

        
    }
    return LoginScreen;
}

void display_main_menu()
{   

    clcd_putch(RIGHT_ARROW, LINE1(0));
    
    clcd_print(main_menu[menu_pos], LINE1(1));
    clcd_print(main_menu[menu_pos+1], LINE2(1));
    
}

void set_password_screen_prompt(char *prompt)
{
    //clear screen 
    clear_display();

    //display enter password
    clcd_print(prompt, LINE1(0));
    //turn on the cursor
    clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);

}

void display_logs()
{
    // clcd_print("Display Logs ", LINE1(0));
     
    clcd_print("#  TIME   EV  SP", LINE1(0));
    char temp[LOG_LENGTH + 1];
    if(log_count == 0)
    {
        clcd_print("No logs available", LINE2(0));
        return;
    }

    unsigned char log_index = log_scroll_pos;
    if (log_count == LOG_CAPACITY)
        log_index = (log_write_pos + log_scroll_pos) % LOG_CAPACITY;

    eeprom_read_string(log_index * LOG_LENGTH, temp);

    char log_line[17] = {
        log_scroll_pos + '0', ' ',
        temp[0], temp[1], ':', temp[2], temp[3], ':', temp[4], temp[5],
        ' ', temp[6], temp[7], ' ', temp[8], temp[9], '\0'
    };
    clcd_print(log_line, LINE2(0));

}

void display_changePasswordScreen()
{
    clcd_print("Change Password ", LINE1(0));
    __delay_ms(1000);
    set_password_screen_prompt("ENTER OLD PASS");  

}


CarScreens set_new_password(unsigned char key)
{

    if (key == SW4 || key == SW5)
    {   
        return_time = 5;
        if(change_password_flag == 0)
        {
            clcd_putch('*', LINE2(pass_char_count + PASSWORD_OFFSET));
            user_password[pass_char_count] = (key == SW4) ? '0' : '1';
        }
        else if(change_password_flag == 1)
        {
            new_password[pass_char_count] = (key == SW4) ? '0' : '1';
            clcd_putch(new_password[pass_char_count], LINE2(pass_char_count + PASSWORD_OFFSET));
        }
        else
        {
            new_password_two[pass_char_count] = (key == SW4) ? '0' : '1';
            clcd_putch(new_password_two[pass_char_count], LINE2(pass_char_count + PASSWORD_OFFSET));
        }
        pass_char_count++;
    }

    if (return_time == 0)
    {
        pass_char_count = 0;   
        change_password_flag = 0;        
        clear_display();
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        return DashboardScreen;
    }

    if (pass_char_count == 4 && change_password_flag == 0) 
    {   
        
        clear_display();
        set_password_screen_prompt("ENTER OLD PASS");
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        user_password[4] = '\0';
        pass_char_count = 0;
        if (strcmp(set_password, user_password) ==0)
        {  
            clear_display();
            set_password_screen_prompt("ENTER NEW PASS");
            change_password_flag = 1;
            return ChangePasswordScreen;
        }

        set_password_screen_prompt("WRONG PASSWORD");
        __delay_ms(2000);
        set_password_screen_prompt("ENTER OLD PASS");
        return ChangePasswordScreen;

        
    }
    else if(pass_char_count == 4 && change_password_flag == 1)
    {   
        
        clear_display();
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        change_password_flag = 2;
        set_password_screen_prompt("RE-ENTER PASS");
        new_password[4] = '\0';
        pass_char_count = 0;
        
    }
    else if(pass_char_count == 4 && change_password_flag == 2)
    {   
        
        clear_display();
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        new_password_two[4] = '\0';
        pass_char_count = 0;   
        if (strcmp(new_password, new_password_two) ==0)
        {  
            change_password_flag = 0;  
            clcd_print("PasswordsMatch", LINE2(2));
            __delay_ms(2000);
            clear_display();
            strcpy(set_password, new_password);
            set_password_screen_prompt("PassChanged!");
            clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
             __delay_ms(2000);
            return MainMenuScreen;
            
        }
        else
        {   
            clear_display();
            clcd_print("Pass Not Match", LINE1(0));
            __delay_ms(2000);
            set_password_screen_prompt("RE-ENTER PASS");
        }

        
    }
    return ChangePasswordScreen;
}

void display_setTimeScreen()
{       
    clear_display();
    clcd_print("Change RTC Time", LINE1(0));
    
    get_time();

    strcpy(new_time, time);

    display_time(new_time);
    
}


void display_time(unsigned char *time)
{
    clcd_putch(time[0],LINE2(4));
    clcd_putch(time[1],LINE2(5));
    clcd_putch(':',LINE2(6));
        
    clcd_putch(time[2],LINE2(7));
    clcd_putch(time[3],LINE2(8));
    clcd_putch(':',LINE2(9));

    clcd_putch(time[4],LINE2(10));
    clcd_putch(time[5],LINE2(11));
}


CarScreens set_rtc_time(unsigned char key)
{   
    
    display_time(new_time);
   clcd_write(LINE2(4 + set_time_position + set_time_position/2), INST_MODE);

    if(key == SW4)
    {   
        if(set_time_position < 5)
        {
            set_time_position++;
            return SetTimeScreen;
        }

        clear_display();
        clcd_print("Time Set!", LINE2(4));
        set_time(new_time);
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        __delay_ms(2000);
        set_time_position = 0;
        clear_display();
        return MainMenuScreen;
    }


    if(key == SW5) {
        if(++new_time[set_time_position] > max_d[set_time_position])
            new_time[set_time_position] = '0';
    }

    return SetTimeScreen;
}


void display_DownloadLogScreen()
{
    log_sent = 0;
    clear_display();
    clcd_print("Download Logs ", LINE1(0));

    clcd_print("UART: 9600bps", LINE2(0));
}

CarScreens download_logs_through_uart()
{
    unsigned char i, log_index;
    char temp[LOG_LENGTH + 1];

    if (!log_sent)
    {
        puts("#  TIME   EV  SP\r\n");
        if (log_count == 0)
        {
            puts("No logs available\r\n");
        }
        else
        {
            for (i = 0; i < log_count; i++)
            {
                log_index = i;
                if (log_count == LOG_CAPACITY)
                    log_index = (log_write_pos + i) % LOG_CAPACITY;

                eeprom_read_string(log_index * LOG_LENGTH, temp);

                char log_line[17] = {
                    i + '0', ' ',
                    temp[0], temp[1], ':', temp[2], temp[3], ':', temp[4], temp[5],
                    ' ', temp[6], temp[7], ' ', temp[8], temp[9], '\0'
                };
                puts(log_line);
                puts("\r\n");
            }
        }
        log_sent = 1;
        clcd_print("Done!         ", LINE2(0));
        __delay_ms(2000);
        clear_display();
        return DashboardScreen;

    }
    return DownloadLogScreen;           
}