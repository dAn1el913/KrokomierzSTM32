/**
 * @file stm32l4xx_it.c
 * @brief Interrupt handlers for the STM32L4xx family.
 *
 * Contains the Cortex-M4 processor exception handlers and
 * peripheral interrupt handlers used by the application.
 */

#include "main.h"
#include "stm32l4xx_it.h"

/* ============================================================================
 * Cortex-M4 Processor Exception Handlers
 * ============================================================================ */

/**
 * @brief Non-Maskable Interrupt handler.
 */
void NMI_Handler(void)
{
    while (1) {
        /* Intentional infinite loop */
    }
}

/**
 * @brief Hard Fault handler.
 *
 * Triggered by bus errors, memory faults, or usage faults
 * when their respective handlers are not enabled.
 */
void HardFault_Handler(void)
{
    while (1) {
        /* Intentional infinite loop - debug with breakpoint here */
    }
}

/**
 * @brief Memory Management fault handler.
 */
void MemManage_Handler(void)
{
    while (1) {
        /* Intentional infinite loop */
    }
}

/**
 * @brief Bus Fault handler.
 */
void BusFault_Handler(void)
{
    while (1) {
        /* Intentional infinite loop */
    }
}

/**
 * @brief Usage Fault handler.
 */
void UsageFault_Handler(void)
{
    while (1) {
        /* Intentional infinite loop */
    }
}

/**
 * @brief Supervisor Call handler.
 */
void SVC_Handler(void)
{
    /* Not used in this application */
}

/**
 * @brief Debug Monitor handler.
 */
void DebugMon_Handler(void)
{
    /* Not used in this application */
}

/**
 * @brief PendSV handler.
 */
void PendSV_Handler(void)
{
    /* Not used in this application */
}

/**
 * @brief SysTick handler.
 *
 * Called every 1ms to increment the HAL tick counter.
 * This is the timebase for HAL_Delay() and HAL_GetTick().
 */
void SysTick_Handler(void)
{
    HAL_IncTick();
}
