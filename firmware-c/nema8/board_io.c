#include "ch32fun.h"
#include "board_io.h"

#define USBPD_IMPLEMENTATION
#include "vendor/ch32fun/examples_x035/usbpd_sink/usbpd.h"
#define WS2812BSIMPLE_IMPLEMENTATION
#include "ws2812b_simple.h"

#define I2C_SCL PA5
#define I2C_SDA PB1
#define VM_ADC PA7
#define TMP102_WRITE 0x90
#define TMP102_READ 0x91
#define MT6701_WRITE (0x06 << 1)

static unsigned requested;
static bool sent;
static bool accepted;
static const char *pd_error;
static uint32_t requested_at;
static uint32_t last_pd_tick;

void board_led(uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t data[] = {green, red, blue};
    WS2812BSimpleSend(GPIOA, 2, data, sizeof(data));
}

static void i2c_drive(int pin, int value)
{
    funDigitalWrite(pin, value);
    Delay_Us(4);
}

static void i2c_start(void)
{
    i2c_drive(I2C_SDA, 1);
    i2c_drive(I2C_SCL, 1);
    i2c_drive(I2C_SDA, 0);
    i2c_drive(I2C_SCL, 0);
}

static void i2c_stop(void)
{
    i2c_drive(I2C_SDA, 0);
    i2c_drive(I2C_SCL, 1);
    i2c_drive(I2C_SDA, 1);
}

static bool i2c_write(uint8_t value)
{
    for (unsigned bit = 0; bit < 8; ++bit) {
        i2c_drive(I2C_SDA, value & 0x80);
        i2c_drive(I2C_SCL, 1);
        i2c_drive(I2C_SCL, 0);
        value <<= 1;
    }
    i2c_drive(I2C_SDA, 1);
    i2c_drive(I2C_SCL, 1);
    bool ack = funDigitalRead(I2C_SCL) && !funDigitalRead(I2C_SDA);
    i2c_drive(I2C_SCL, 0);
    return ack;
}

static uint8_t i2c_read(bool last)
{
    uint8_t value = 0;
    i2c_drive(I2C_SDA, 1);
    for (unsigned bit = 0; bit < 8; ++bit) {
        i2c_drive(I2C_SCL, 1);
        value = (uint8_t)((value << 1) | funDigitalRead(I2C_SDA));
        i2c_drive(I2C_SCL, 0);
    }
    i2c_drive(I2C_SDA, last);
    i2c_drive(I2C_SCL, 1);
    i2c_drive(I2C_SCL, 0);
    return value;
}

bool board_temperature(int *centic)
{
    if (!funDigitalRead(I2C_SCL) || !funDigitalRead(I2C_SDA))
        return false;
    i2c_start();
    bool ok = i2c_write(TMP102_WRITE) && i2c_write(0);
    if (ok) {
        i2c_start();
        ok = i2c_write(TMP102_READ);
        if (ok) {
            int raw = (int)i2c_read(false) << 4;
            raw |= i2c_read(true) >> 4;
            if (raw & 0x800) raw -= 4096;
            *centic = raw * 625 / 100;
            ok = *centic >= -4000 && *centic <= 12500;
        }
    }
    i2c_stop();
    return ok;
}

// Diagnostic only. A responding encoder does not imply a fitted shaft magnet.
int board_encoder_raw(void)
{
    unsigned raw = 0;
    for (unsigned reg = 3; reg <= 4; ++reg) {
        if (!funDigitalRead(I2C_SCL) || !funDigitalRead(I2C_SDA)) return -1;
        i2c_start();
        bool ok = i2c_write(MT6701_WRITE) && i2c_write(reg);
        if (ok) {
            i2c_start();
            ok = i2c_write(MT6701_WRITE | 1);
            if (ok) raw = (raw << 8) | i2c_read(true);
        }
        i2c_stop();
        if (!ok) return -1;
    }
    return raw >> 2;
}

void board_io_init(void)
{
    funDigitalWrite(I2C_SCL, 1);
    funDigitalWrite(I2C_SDA, 1);
    funPinMode(I2C_SCL, GPIO_CFGLR_OUT_10Mhz_OD);
    funPinMode(I2C_SDA, GPIO_CFGLR_OUT_10Mhz_OD);

    funPinMode(VM_ADC, GPIO_CFGLR_IN_ANALOG);
    RCC->APB2PCENR |= RCC_ADC1EN;
    ADC1->CTLR3 = (ADC1->CTLR3 & ~ADC_CTLR3_CLK_DIV) | ADC_CTLR3_CLK_DIV_3;
    ADC1->RSQR3 = ADC_Channel_7;
    ADC1->SAMPTR2 = 7u << (3 * ADC_Channel_7);
    ADC1->CTLR2 = ADC_ADON | ADC_EXTSEL;
    USBPD_Init(eUSBPD_VCC_3V3);
    // This board provides its own Rd resistors. Match WCH's floating GPIO
    // configuration and low attach comparator threshold for sink detection.
    funPinMode(PC14, GPIO_CFGLR_IN_FLOAT);
    funPinMode(PC15, GPIO_CFGLR_IN_FLOAT);
    USBPD->PORT_CC1 = (USBPD->PORT_CC1 & ~CC_CMP_MASK) | CC_CMP_22;
    USBPD->PORT_CC2 = (USBPD->PORT_CC2 & ~CC_CMP_MASK) | CC_CMP_22;
}

int board_vm_mv(void)
{
    ADC1->CTLR2 |= ADC_SWSTART;
    uint32_t start = SysTick->CNT;
    while (!(ADC1->STATR & ADC_EOC)) {
        if ((uint32_t)(SysTick->CNT - start) > Ticks_from_Us(100))
            return -1;
    }
    // PA7 sees VM through 270k / 47k. The ADC reference is nominally 3.3 V.
    return (int)((ADC1->RDATAR & 4095u) * (3300u * 317u) / (4095u * 47u));
}

bool board_pd_request(unsigned volts)
{
    if (volts != 9 && volts != 15) return false;
    requested = volts;
    sent = accepted = false;
    pd_error = NULL;
    requested_at = SysTick->CNT;
    return true;
}

unsigned board_pd_requested(void) { return requested; }
const char *board_pd_error(void) { return pd_error; }
unsigned board_pd_state(void) { return USBPD_GetState(); }
unsigned board_pd_source_profiles(void) { return USBPD_GetCapabilities(NULL); }

bool board_power_detached(int vm_mv)
{
    // DATA alone can bias VM to ~1.5 V. Check both CC lines as well as the
    // divider and negotiation state before entering the ROM bootloader.
    return vm_mv >= 0 && vm_mv < 2000 && !accepted && USBPD_GetState() == eSTATE_IDLE &&
           !board_pd_source_profiles() && GetActiveCCLine() == eUSBPD_CCNONE;
}

bool board_pd_ready(int vm_mv)
{
    // Allow regulation tolerance, divider tolerance and the series diode.
    return accepted && vm_mv >= (int)requested * 1000 - 1200 &&
           vm_mv <= (int)requested * 1000 + 800;
}

void board_pd_tick(int vm_mv)
{
    uint32_t now = SysTick->CNT;
    if ((uint32_t)(now - last_pd_tick) < Ticks_from_Us(2000)) return;
    last_pd_tick = now;
    if (vm_mv < 3500 && accepted) {
        USBPD_Reset();
        sent = accepted = false;
        pd_error = "PWR disconnected";
    }
    // Listen for a source even if the ADC sees no power. Keep a higher-voltage
    // request gated on a healthy default VBUS path through the fuse and diode.
    if (USBPD_SinkNegotiate() == eUSBPD_OK && vm_mv >= 3500 && requested && !pd_error) {
        if (sent) {
            accepted = true;
        } else if (!(USBPD->CONTROL & PD_TX_EN)) {
            USBPD_SPR_CapabilitiesMessage_t *caps;
            size_t count = USBPD_GetCapabilities(&caps);
            pd_error = "PWR supply does not offer the selected USB-PD voltage";
            for (unsigned index = 0; index < count; ++index) {
                const USBPD_SourcePDO_t *pdo = &caps->Source[index];
                if (pdo->Header.PDOType != eUSBPD_PDO_FIXED ||
                    pdo->FixedSupply.VoltageIn50mV != requested * 20 ||
                    pdo->FixedSupply.MaxCurrentIn10mA < 50) continue;
                // Wait for a new Accept/PS_RDY rather than accepting the initial 5 V contract.
                s_instance.state = eSTATE_WAIT_ACCEPT;
                if (USBPD_SelectPDO(index, 0) == eUSBPD_OK) {
                    sent = true;
                    pd_error = NULL;
                }
                break;
            }
        }
    }
    if (requested && !pd_error && !board_pd_ready(vm_mv) &&
        (uint32_t)(now - requested_at) > Ticks_from_Us(4500000)) {
        pd_error = vm_mv >= 3500 ? "USB-PD contract or motor rail voltage could not be verified" :
                   board_pd_source_profiles() ? "USB-PD source detected but PWR voltage is missing on the motor rail" :
                   "No USB-PD source or motor voltage detected on PWR";
    }
}
