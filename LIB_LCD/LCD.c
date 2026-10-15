#include <stdint.h>
#include "LCD.h"
#include "stm32f1xx_hal.h"



void LCD_Init(){
	
	HAL_Delay(50);
	
	LCD_Cmd(0x08);
	
	HAL_Delay(5);
	
	LCD_Cmd(0x0C);
	LCD_Cmd(0x01);
	
	HAL_Delay(5);
	
	LCD_Cmd(0x06);
}


void LCD_Write_Byte(uint8_t data , uint8_t mode){
		if(mode == M_data){
			//data
			HAL_GPIO_WritePin(GPIOB , GPIO_PIN_0 , 1);
		}
		else if(mode == M_cmd){
			//cmd
			HAL_GPIO_WritePin(GPIOB , GPIO_PIN_0 , 0);
		}
		
		HAL_GPIO_WritePin(GPIOA , GPIO_PIN_0 ,(data & (1 << 0)) ? 1 : 0);
		HAL_GPIO_WritePin(GPIOA , GPIO_PIN_1 ,(data & (1 << 1)) ? 1 : 0);
		HAL_GPIO_WritePin(GPIOA , GPIO_PIN_2 ,(data & (1 << 2)) ? 1 : 0);
		HAL_GPIO_WritePin(GPIOA , GPIO_PIN_3 ,(data & (1 << 3)) ? 1 : 0);
		HAL_GPIO_WritePin(GPIOA , GPIO_PIN_4 ,(data & (1 << 4)) ? 1 : 0);
		HAL_GPIO_WritePin(GPIOA , GPIO_PIN_5 ,(data & (1 << 5)) ? 1 : 0);
		HAL_GPIO_WritePin(GPIOA , GPIO_PIN_6 ,(data & (1 << 6)) ? 1 : 0);
		HAL_GPIO_WritePin(GPIOA , GPIO_PIN_7 ,(data & (1 << 7)) ? 1 : 0);
		
		// khoi tao cho chan enable
		
		HAL_GPIO_WritePin(GPIOB , GPIO_PIN_10 ,0);
		HAL_Delay(1);
		HAL_GPIO_WritePin(GPIOB , GPIO_PIN_10 ,1);
		HAL_Delay(1);
		HAL_GPIO_WritePin(GPIOB , GPIO_PIN_10 ,0);
		HAL_Delay(1);
	}

// gui du lieu
	void LCD_Data(uint8_t data){
		LCD_Write_Byte(data , 1);
	}
	
// gui lenh
	void LCD_Cmd(uint8_t data){
		LCD_Write_Byte(data , 0);
	}
	
//in ra man
	void LCD_Print(char *str){
			while(*str){
				LCD_Data(*str++);
			}
	}