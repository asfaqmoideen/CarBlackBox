/* 
 * File:   cbb.h
 * Author: asfaq
 *
 * Created on 6 November, 2026, 12:40 PM
 */

#ifndef CBB_H
#define	CBB_H
#define I2CFREQUENCY         100000
#define LOG_LENGTH           11
#define LOG_DATA_LENGTH      10
#define LOG_CAPACITY         10

typedef enum screen
{   
    ViewLogScreen,
    DashboardScreen,
    MainMenuScreen,
    SetTimeScreen, 
    ChangePasswordScreen,
    PasswordScreen,
    LoginScreen
} CarScreens;


static const char gears[6][3] = { "GN","G1","G2","G3","G4","GR" };



typedef struct {
    unsigned int speed;       
    unsigned char gear_pos;   
    char event[3];           
} CarEvent;

static const char *main_menu[5] = {"View log", "Clear log", "Download log","Set Time", "ChangePassword"};


static void get_time(void); 
void set_time(unsigned char *new_time);
void display_dashboard();   

void update_car_event();
void set_password_screen_prompt(char *prompt);
void log_car_event();
CarScreens get_password(unsigned char key);
CarScreens set_new_password(unsigned char key);
CarScreens set_rtc_time(unsigned char key);
void display_main_menu();
void display_setTimeScreen();
void display_changePasswordScreen();
void display_logs();
void display_time(unsigned char *time);

#endif	/* CBB_H */


        