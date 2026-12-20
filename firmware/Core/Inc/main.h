/*
 * DDS-1 firmware entry point.
 */
#ifndef MAIN_H
#define MAIN_H

#include "stm32h7xx_hal.h"

/* STM32Cube convention: called on unrecoverable HAL errors. Never returns. */
__attribute__((noreturn)) void Error_Handler(void);

#endif /* MAIN_H */
