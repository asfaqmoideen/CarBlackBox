/* 
 * File:   uart.h
 * Author: asfaq
 *
 * Created on 2 November, 2026, 7:25 AM
 */

#ifndef UART_H
#define	UART_H

#define FOSC                20000000

void init_uart(unsigned long baud);
unsigned char getchar(void);
void putchar(unsigned char data);
void puts(const char *s);

#endif	/* UART_H */

