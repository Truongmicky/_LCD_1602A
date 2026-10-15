#ifndef LCD_H
#define LCD_H
#include "stm32f1xx_hal.h"



#define M_data 0x01
#define M_cmd  0x00

	void LCD_Init();
	
	void LCD_Write_Byte(uint8_t data , uint8_t mode);
	
	void LCD_Data(uint8_t data);
	
	void LCD_Cmd(uint8_t data);
	
	void LCD_Print(char *str);



#endif