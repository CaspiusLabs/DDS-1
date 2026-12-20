/*
 * DDS-1 Board Support Package: WeAct STM32H7xx V1.2 on-board LED and key.
 */
#include "bsp_board.h"

#include "bsp_pins.h"
#include "platform_fault.h"
#include "stm32h7xx_hal.h"

void bsp_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* LED: set the output latch to "off" before enabling the output. */
    bsp_led_off();
    gpio.Pin = BSP_LED_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BSP_LED_PORT, &gpio);

    /* K1: active high, no external pull-down on the board. */
    gpio.Pin = BSP_KEY_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLDOWN;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BSP_KEY_PORT, &gpio);
}

void bsp_led_set(bool on)
{
    const bool level = BSP_LED_ACTIVE_HIGH ? on : !on;
    HAL_GPIO_WritePin(BSP_LED_PORT, BSP_LED_PIN, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void bsp_led_on(void)
{
    bsp_led_set(true);
}

void bsp_led_off(void)
{
    bsp_led_set(false);
}

void bsp_led_toggle(void)
{
    HAL_GPIO_TogglePin(BSP_LED_PORT, BSP_LED_PIN);
}

bool bsp_key_pressed(void)
{
    const bool level = HAL_GPIO_ReadPin(BSP_KEY_PORT, BSP_KEY_PIN) == GPIO_PIN_SET;
    return BSP_KEY_ACTIVE_HIGH ? level : !level;
}

/*
 * Fault indication (overrides the weak default in platform_fault.c):
 * repeat forever: <type> short blinks, then a long pause. Uses direct
 * register access and a spin delay, because interrupts are disabled and
 * the HAL tick is not running. If the fault happened before bsp_init(),
 * the GPIO is configured here.
 */
void platform_fault_signal(platform_fault_type_t type)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;
    /* LED pin as push-pull output: MODER = 01. */
    const uint32_t pos = (uint32_t)__builtin_ctz(BSP_LED_PIN) * 2u;
    BSP_LED_PORT->MODER = (BSP_LED_PORT->MODER & ~(3u << pos)) | (1u << pos);
    const uint32_t on = BSP_LED_ACTIVE_HIGH ? BSP_LED_PIN : ((uint32_t)BSP_LED_PIN << 16);
    const uint32_t off = BSP_LED_ACTIVE_HIGH ? ((uint32_t)BSP_LED_PIN << 16) : BSP_LED_PIN;

    const uint32_t count = (type == PLATFORM_FAULT_NONE) ? 1u : (uint32_t)type;
    for (;;) {
        for (uint32_t i = 0; i < count; i++) {
            BSP_LED_PORT->BSRR = on;
            bsp_spin_delay_ms(150u);
            BSP_LED_PORT->BSRR = off;
            bsp_spin_delay_ms(250u);
        }
        bsp_spin_delay_ms(1200u);
    }
}
