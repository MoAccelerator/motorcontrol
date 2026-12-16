// Exercise the actual NEMA8 command parser and motion loop with a 48 MHz clock.
#include <assert.h>
#define main firmware_entry
#include "../../firmware-c/nema8/nema8.c"
#undef main

void board_io_init(void) {}
static uint32_t led, input_mismatch;
static bool attached;
void board_led(uint8_t r, uint8_t g, uint8_t b) { led = (r << 16) | (g << 8) | b; }
int board_vm_mv(void) { return 8600; }
int board_encoder_raw(void) { return -1; }
bool board_power_detached(int mv) { return !attached && mv >= 0 && mv < 2000; }
bool board_temperature(int *value) { *value = 2300; return true; }
void board_pd_tick(int mv) {}
bool board_pd_request(unsigned volts) { return true; }
unsigned board_pd_requested(void) { return 9; }
bool board_pd_ready(int mv) { return mv == 8600; }
const char *board_pd_error(void) { return NULL; }
unsigned board_pd_state(void) { return 5; }
unsigned board_pd_source_profiles(void) { return 4; }
int tmc2209_online(void) { return 1; }
int tmc2209_prepare_jog(void) { return 1; }
int tmc2209_read_inputs(uint32_t *value) {
    *value = ((pins[ENABLE_N] ? IOIN_ENN : 0) | (pins[DIR] ? IOIN_DIR : 0) |
              (pins[STEP] ? IOIN_STEP : 0)) ^ input_mismatch;
    return 1;
}
int tmc2209_read_drive(uint32_t *value) { *value = 9u << 16; return 1; }
int tmc2209_status(struct tmc2209_status *s) {
    *s = (struct tmc2209_status){.mscnt = 256, .drv_status = 0x80020000};
    return tmc2209_read_inputs(&s->ioin);
}

static void send_line(const char *json) {
    tx_length = tx_offset = 0;
    tx[0] = 0;
    assert(strlen(json) < sizeof(line));
    strcpy(line, json);
    command();
}

static void heartbeat(void) {
    send_line("{\"cmd\":\"heartbeat\",\"id\":1}");
    assert(tx_length == 0);
}

#define JOG "{\"cmd\":\"jog\",\"id\":2,\"resolution\":\"full\",\"direction\":1,\"speed_sps\":100,\"acceleration_sps2\":250}"
#define STEP_MOVE "{\"cmd\":\"start\",\"id\":3,\"mode\":\"steps\",\"steps\":1,\"resolution\":\"eighth\",\"direction\":-1,\"speed_sps\":100}"

int main(void) {
    disable_driver("");
    vm_mv = board_vm_mv();
    temperature_ok = board_temperature(&temperature);
    update_led(funSysTick32());
    assert(led == 0x001200 && !strcmp(led_color, "green"));
    send_line(JOG);
    assert(strstr(tx, "Browser heartbeat required") && pins[ENABLE_N]);

    // The app sends a heartbeat immediately before the first press, even
    // when the board has been sitting idle for several counter rollovers.
    systick.CNT = (UINT64_C(3) << 32) + 9000;
    heartbeat();
    assert(mode == IDLE && pins[ENABLE_N]);
    send_line(JOG);
    assert(strstr(tx, "\"ok\":true") && mode == CONTINUOUS && !pins[ENABLE_N]);
    assert(led == 0x000012 && !strcmp(led_color, "blue") && report_change);
    send_line("status");
    assert(strstr(tx, "\"led_color\":\"blue\""));
    send_line("{\"cmd\":\"driver_status\",\"id\":10}");
    assert(strstr(tx, "\"ok\":false"));
    systick.CNT += Ticks_from_Us(12000);
    motion_tick(funSysTick32());
    assert(step_edges == 1 && position == 1);
    send_line("{\"cmd\":\"decelerate\",\"id\":12}");
    update_led(funSysTick32());
    assert(mode == BRAKING && led == 0x000012);
    send_line("{\"cmd\":\"stop\",\"id\":4}");
    assert(mode == IDLE && pins[ENABLE_N]);
    update_led(funSysTick32());
    assert(led == 0x001200);
    send_line("{\"cmd\":\"driver_status\",\"id\":11}");
    assert(strstr(tx, "\"mscnt\":256") && strstr(tx, "\"drv_status\":2147614720"));

    // A bad input must not count any steps or leave the bridge enabled.
    uint32_t bad_inputs[] = {IOIN_ENN, IOIN_STEP, IOIN_DIR, IOIN_DIAG};
    for (unsigned i = 0; i < 4; ++i) {
        input_mismatch = bad_inputs[i];
        send_line(JOG);
        update_led(funSysTick32());
        assert(strstr(tx, "\"ok\":false") && driver_fault && led == 0x120000);
        assert(mode == IDLE && pins[ENABLE_N] && step_edges == 1);
    }
    input_mismatch = 0;

    // A fresh heartbeat survives the low word wrapping between JSON lines.
    systick.CNT = (UINT64_C(4) << 32) - 10;
    heartbeat();
    systick.CNT += 20;
    send_line(STEP_MOVE);
    assert(strstr(tx, "\"ok\":true") && mode == FINITE && led == 0x000012);
    systick.CNT += Ticks_from_Us(12000);
    motion_tick(funSysTick32());
    assert(step_edges == 2 && position == 0 && mode == IDLE && pins[ENABLE_N]);

    // A real loss of the controller still stops the motor and blocks restart.
    systick.CNT = (UINT64_C(5) << 32) - Ticks_from_Us(500000);
    heartbeat();
    send_line(JOG);
    assert(mode == CONTINUOUS);
    systick.CNT += Ticks_from_Us(1500000);
    motion_tick(funSysTick32());
    assert(mode == CONTINUOUS);
    ++systick.CNT;
    motion_tick(funSysTick32());
    assert(pins[ENABLE_N] && mode == IDLE && !strcmp(stop_reason, "Browser heartbeat lost"));
    send_line(JOG);
    assert(strstr(tx, "Browser heartbeat required") && pins[ENABLE_N]);
    // A stale timestamp must not look fresh when the low word repeats.
    heartbeat();
    uint64_t expired = systick.CNT;
    systick.CNT += Ticks_from_Us(1500001);
    motion_tick(funSysTick32());
    systick.CNT = expired + (UINT64_C(1) << 32);
    send_line(JOG);
    assert(strstr(tx, "Browser heartbeat required") && pins[ENABLE_N]);

    // One slow full step produces eight real rising edges. A register sample
    // can use a long gap, but must not delay a step that's already due.
    int position_before = position;
    unsigned edges_before = step_edges;
    heartbeat();
    send_line("{\"cmd\":\"start\",\"id\":13,\"mode\":\"steps\",\"steps\":1,\"direction\":1,"
              "\"resolution\":\"full\",\"speed_sps\":6,\"hold_position\":true}");
    assert(mode == FINITE && pulses_left == 8);
    for (unsigned i = 0; i < 8; ++i) {
        systick.CNT += (uint32_t)(next_step - funSysTick32());
        send_line("{\"cmd\":\"driver_status\",\"id\":14}");
        assert(strstr(tx, "\"ok\":false"));
        motion_tick(funSysTick32());
        if (i != 7) {
            send_line("{\"cmd\":\"driver_status\",\"id\":15}");
            assert(strstr(tx, "\"drv_status\":589824"));
        }
    }
    update_led(funSysTick32());
    assert(mode == HOLDING && !pins[ENABLE_N] && led == 0x001200);
    assert(position == position_before + 8 && step_edges == edges_before + 8);
    send_line("{\"cmd\":\"stop\",\"id\":16}");
    heartbeat();
    assert(mode == IDLE && pins[ENABLE_N]);
    vm_mv = 0;
    send_line(JOG);
    assert(strstr(tx, "USB-PD motor supply is not ready") && pins[ENABLE_N]);
    update_led(funSysTick32());
    assert(led == 0x121200 && !strcmp(led_color, "yellow"));
    vm_mv = 1520;
    attached = true;
    send_line("{\"cmd\":\"bootloader\",\"id\":5}");
    assert(!rebooting && strstr(tx, "Disconnect PWR"));
    attached = false;
    send_line("{\"cmd\":\"bootloader\",\"id\":6}");
    assert(rebooting && pins[ENABLE_N] && strstr(tx, "\"ok\":true"));
    puts("NEMA8: heartbeat, motion, LED, driver inputs, timeout and motor power checks passed");
}
