// Host stand-in for the CH32X035. Keep CNT 64-bit, even on a 32-bit MCU.
#pragma once
#include <stdint.h>
#include <stdio.h>

static struct { uint64_t CNT; } systick;
static struct { uint32_t UID0, UID1, UID2; } chip_id;
static struct { uint32_t CTLR; } afio;
#define SysTick (&systick)
#define funSysTick32() ((uint32_t)SysTick->CNT)
#define Ticks_from_Us(us) ((us) * 48u)
#define ESIG (&chip_id)
#define AFIO (&afio)
#define mini_snprintf snprintf

enum { PA1, PA4, PB11, PB12, USB_IRQn, GPIO_CFGLR_OUT_10Mhz_PP };
static int pins[4];
static unsigned step_edges;
static void funDigitalWrite(int pin, int high) {
    if (pin == PB11 && !pins[pin] && high) ++step_edges;
    pins[pin] = high;
}
#define SystemInit() ((void)0)
#define funGpioInitAll() ((void)0)
#define funPinMode(pin, mode) ((void)0)
#define Delay_Us(us) ((void)0)
#define Delay_Ms(ms) ((void)0)
#define funRebootToBootloader() ((void)0)
#define NVIC_DisableIRQ(irq) ((void)0)
#define NVIC_EnableIRQ(irq) ((void)0)
