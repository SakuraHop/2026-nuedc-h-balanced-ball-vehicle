#ifndef    __JY61P_H__
#define    __JY61P_H__

#include "sys.h"
extern float acc_car;
extern volatile float pitch_angle,pitch_omega;//¸©Ñö½Ç¶È¡¢½ÇËÙ¶È
uint8_t CalculateChecksum2(uint8_t *data, uint16_t length, uint8_t type);
void ParseAndPrintData2(uint8_t *data, uint16_t length);
uint8_t CalculateChecksum3(uint8_t *data, uint16_t length, uint8_t type);
void ParseAndPrintData3(uint8_t *data, uint16_t length);

#endif  
