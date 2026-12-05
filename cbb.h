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

/* Screen types of the car black box */
typedef enum screen
{   
    ViewLogScreen,
    DashboardScreen,
    MainMenuScreen,
    SetTimeScreen, 
    ChangePasswordScreen,
    PasswordScreen,
    LoginScreen,        
    DownloadLogScreen,
} CarScreens;


/* Gear positions of the car */
static const char gears[6][3] = { "GN","G1","G2","G3","G4","GR" };


/* Structure to hold the car event data */
typedef struct {
    unsigned int speed;       
    unsigned char gear_pos;   
    char event[3];           
} CarEvent;

/* Main menu options */
static const char *main_menu[5] = {"View log", "Clear log", "Download log","Set Time", "ChangePassword"};

/* Function prototypes */

/* Function to get the current time from the RTC */
static void get_time(void); 

/* Function to set the time in the RTC */
/**
 * @params new_time: Pointer to an array containing the new time in HHMMSS format
 */
void set_time(unsigned char *new_time);

/* Function to display the main menu on the CLCD */
void display_dashboard();   

/* Function to update the car event data */
void update_car_event();

/* Function to set the password screen prompt 
@params prompt: Pointer to the prompt string
*/
void set_password_screen_prompt(char *prompt);

/* Function to log car events */
void log_car_event();

/* Function to clear the logs */
void clear_logs();

/* Function to get the password from the user 
@params key: The key pressed by the user
@returns: The next screen to be displayed after getting the password
*/
CarScreens get_password(unsigned char key);

/* Function to set the new password
@params key: The key pressed by the user
@returns: The next screen to be displayed after setting the new password
*/
CarScreens set_new_password(unsigned char key);

/* Function to set the RTC time
@params key: The key pressed by the user
@returns: The next screen to be displayed after setting the time
*/
CarScreens set_rtc_time(unsigned char key);
void display_main_menu();

/* Function to display the set time screen */
void display_setTimeScreen();

/* Function to display the change password screen */
void display_changePasswordScreen();

/* Function to display the dashboard screen */
void display_DownloadLogScreen();

/* Function to download logs through UART */
void display_logs();

/* Function to display the time on the CLCD
@params time: Pointer to an array containing the time in HHMMSS format
*/
void display_time(unsigned char *time);

/* Function to download logs through UART
@returns: The next screen to be displayed after downloading logs
*/
CarScreens download_logs_through_uart();

#endif	/* CBB_H */


        