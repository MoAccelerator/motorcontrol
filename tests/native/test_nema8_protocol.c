// Exercise the actual NEMA8 command parser and motion loop with a 48 MHz clock.
#include <assert.h>
#define main firmware_entry
#include "../../firmware-c/nema8/nema8.c"
#undef main

void board_io_init(void) {}
void board_led(uint8_t r, uint8_t g, uint8_t b) {}
int board_vm_mv(void) { return 8600; }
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
    send_line(JOG);
    assert(strstr(tx, "Browser heartbeat required") && pins[ENABLE_N]);

    // The app sends a heartbeat immediately before the first press, even
    // when the board has been sitting idle for several counter rollovers.
    systick.CNT = (UINT64_C(3) << 32) + 9000;
    heartbeat();
    assert(mode == IDLE && pins[ENABLE_N]);
    send_line(JOG);
    assert(strstr(tx, "\"ok\":true") && mode == CONTINUOUS && !pins[ENABLE_N]);
    systick.CNT += Ticks_from_Us(12000);
    motion_tick(funSysTick32());
    assert(step_edges == 1 && position == 1);
    send_line("{\"cmd\":\"stop\",\"id\":4}");
    assert(mode == IDLE && pins[ENABLE_N]);

    // A fresh heartbeat survives the low word wrapping between JSON lines.
    systick.CNT = (UINT64_C(4) << 32) - 10;
    heartbeat();
    systick.CNT += 20;
    send_line(STEP_MOVE);
    assert(strstr(tx, "\"ok\":true") && mode == FINITE);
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

    heartbeat();
    assert(mode == IDLE && pins[ENABLE_N]);
    vm_mv = 0;
    send_line(JOG);
    assert(strstr(tx, "USB-PD motor supply is not ready") && pins[ENABLE_N]);
    puts("NEMA8: heartbeat rollover, jog, step, stop, timeout and motor power checks passed");
}
