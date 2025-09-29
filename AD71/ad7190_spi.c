#include "ad7190_spi.h"
#include <stdio.h>

extern SPI_HandleTypeDef hspi1; //заменить на тот что установлен cubeide

char buffer[24];

//Проверка mode регистра на добавление status к data
uint8_t checkModeReg(uint32_t modeRegVal){
	if(((modeRegVal >> 20) & 0x01) > 0){
		return 5;
	}else{
		return 4;
	}
}

// Запись в регистр
void AD71_WriteRegister(uint8_t reg_addr, uint32_t data) {

	// Создаем 4-байтный буфер передачи(массив всего что скинем)
	// И кол-во передаваемых битов (для регистров < 24 бит)
	uint8_t send_buf[4];
	uint8_t bytes_to_write = 2;

	switch(reg_addr) {
	    case 0x00:
	    case 0x03:
	    case 0x04:
	    	return;//Не пишем в readonly регистры

	    case 0x05:
	      bytes_to_write = 2;
	      send_buf[0] = 0x28;
	      send_buf[1] = data & 0xFF;
	      send_buf[2] = 0;
	      send_buf[3] = 0;
	      break;

	    default:
	      bytes_to_write = 4;
	      // Формируем 1 байт - Команда на запись(запрос к COMMUNICATIONS регистру)
	      // reg_addr - номер регистра(RS0-2). Сдвигаем его на 3 бита влево, остальные биты 0
	      send_buf[0] = reg_addr << 3;

	      // data - 24-битное число, ширина шины - 8, так что разбиваем его на 3 байта
	      send_buf[1] = data >> 16; 		  // старший (MSB) байт
	      send_buf[2] = (data >> 8) & 0xFF; // средний байт
	      send_buf[3] = data & 0xFF;        // младший (LSB) байт
	      break;
	}
	// Устанавливаем линию CS в LOW.
	// Я привязал CS к пину A4
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_Delay(1);
	// Передача всех данных.
	HAL_SPI_Transmit(&hspi1, send_buf, bytes_to_write, 10);
	HAL_Delay(1);
	// Устанавливаем линию CS в HIGH.
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
	HAL_Delay(10); // Короткая пауза перед остальными операциями
}

// Чтение регистра
uint32_t AD71_ReadRegister(uint8_t reg_addr) {
	uint8_t send_buf[4] = {0}; // Буфер для передачи
	uint8_t res_buf[4] = {0}; // Буфер для приема
	uint32_t result = 0; // Конечное значение
	uint8_t bytes_to_read = 4;

	switch(reg_addr) {
		case 0x00:
		case 0x04:
		case 0x05:
			bytes_to_read = 2;
			break;

		default:
		  bytes_to_read = 4;
		  break;
	}

	send_buf[0] = (reg_addr << 3) | 0x40;

	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_Delay(1);
	// Отправитm содержимое send_buf и одновременно записать приходящие данные в res_buf
	HAL_SPI_TransmitReceive(&hspi1, send_buf, res_buf, bytes_to_read, 10);
	HAL_Delay(1);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

	// сборка полученных байт в одно значение
	switch(bytes_to_read){
		case 2:
			result = res_buf[1];
			break;
		case 4:
			result = (res_buf[1] << 16) | (res_buf[2] << 8) | res_buf[3];
			break;
	}

	return result;
}

// Установка режима
void AD71_SetMode(uint32_t mode){
	uint32_t mode_reg = 0;
	mode_reg |= mode  << 21;  //MD2 to MD0
	mode_reg |= 0b0   << 20;  //DAT_STA
	mode_reg |= 0b10  << 18;  //CLK1 to CLK0
	mode_reg |= 0b0;  //These bits must be programmed with a Logic 0 for correct operation.
	mode_reg |= 0b0   << 15;  //SINC
	mode_reg |= 0b0;  //This bit must be programmed with a Logic 0 for correct operation.
	mode_reg |= 0b0   << 13;  //ENPAR
	mode_reg |= 0b0;  //This bit must be programmed with a Logic 0 for correct operation.
	mode_reg |= 0b0   << 11;  //Single
	mode_reg |= 0b0   << 10;  //REJ60
	mode_reg |= 0x3FF;  	  //FS9 to FS0

	AD71_WriteRegister(0x01, mode_reg);
}

// Установка конфигурации и переключения каналов
void AD71_SetConf(uint32_t ch){
	// настройка conf регистра
	uint32_t config_reg = 0;
	config_reg |= 0b0   << 23;  //Chop
	config_reg |= 0b0;  //These bits must be programmed with a Logic 0 for correct operation.
	config_reg |= 0b0   << 20;  //REFSEL
	config_reg |= 0b0;  //These bits must be programmed with a Logic 0 for correct operation.
	config_reg |= ch    <<  8;  //CH7 to CH0
	config_reg |= 0b0   <<  7;  //Burn
	config_reg |= 0b0   <<  6;  //REFDET
	config_reg |= 0b0;	//These bits must be programmed with a Logic 0 for correct operation.
	config_reg |= 0b1   <<  4;  //BUF
	config_reg |= 0b0   <<  3;  //U/B
	config_reg |= 0x0;  	 	//G2 to G0

	AD71_WriteRegister(0x02, config_reg);
}

//Калибровка АЦП
void AD71_Calibrate(uint32_t cal_type) {

	AD71_SetMode(cal_type);

	while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) != GPIO_PIN_RESET) {
		HAL_Delay(10);
	}
}

//Калибровка АЦП
void AD71_ChangeChannel(uint32_t channel) {
	AD71_SetConf(channel);
	HAL_Delay(10);
	AD71_Calibrate(0b100);
	HAL_Delay(10);
}

//Инициализация АЦП
void AD71_Init(void) {

	// Аппаратный сброс через SYNC.
	// Установка SYNC в LOW на >40 тактов это reset АЦП
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);
	HAL_Delay(5);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET);
	HAL_Delay(10);

	//Калибровка и установка в рабочее состояние
	AD71_Calibrate(0b110);
	HAL_Delay(10);
	AD71_SetMode(0);
	HAL_Delay(10);
	AD71_SetConf(0x02);
	HAL_Delay(10);

	// настройка gpo_con регистра
	uint32_t gpo_reg = 0;
	AD71_WriteRegister(0x05, gpo_reg);

	HAL_Delay(500);
}

float AD71_GetVoltage(uint32_t raw_data){
//  float voltage = ((float)raw_data * vref)/(16777216.0f * (float)gain); //unipolar
	float voltage = (((float)raw_data / 8388608.0f)-1.0f)/0.4f; //bipolar
	return voltage;
}
