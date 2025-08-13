#ifndef __PRINTF__H
#define __PRINTF__H

#include "my_def.h"

int my_printf(UART_HandleTypeDef *huart, const char *format, ...);

#endif