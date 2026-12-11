#include "core/state.h"
#include "pico/time.h"
#include "pico/critical_section.h"

volatile robot_state_t g_state = ST_IDLE;

static struct distance s_distance = { .timestamp = 0, .distance_mm = 0 };
static struct speed s_speed = { .timestamp = 0, .speed_mm_s = 0 };
static cmd_t s_cmd = CMD_NONE;
static critical_section_t s_lock;

void state_init(void) {
    critical_section_init(&s_lock);
}

void state_set_distance(uint16_t mm) {
    uint64_t now = time_us_64();
    critical_section_enter_blocking(&s_lock);
    s_distance.timestamp = now;
    s_distance.distance_mm = mm;
    critical_section_exit(&s_lock);
}

void state_set_speed(int32_t mm_s) {
    uint64_t now = time_us_64();
    critical_section_enter_blocking(&s_lock);
    s_speed.timestamp = now;
    s_speed.speed_mm_s = mm_s;
    critical_section_exit(&s_lock);
}

struct distance state_get_distance(void) {
    critical_section_enter_blocking(&s_lock);
    struct distance d = s_distance;     // Kopie unter Sperre
    critical_section_exit(&s_lock);
    return d;
}

struct speed state_get_speed(void) {
    critical_section_enter_blocking(&s_lock);
    struct speed v = s_speed;
    critical_section_exit(&s_lock);
    return v;
}

cmd_t cmd_take(void) {
    critical_section_enter_blocking(&s_lock);
    cmd_t cmd = s_cmd;
    critical_section_exit(&s_lock);
    return cmd;
}

void cmd_post(cmd_t c) {
    critical_section_enter_blocking(&s_lock);
    s_cmd = c;
    critical_section_exit(&s_lock);
}

const char *state_name(robot_state_t s) {
    switch (s) {
        case ST_IDLE:             return "IDLE";
        case ST_FREE_ROAM:        return "FREE_ROAM";
        case ST_ERROR:            return "ERROR";
        case ST_KEEPING_DISTANCE: return "KEEPING_DISTANCE";
        case ST_STOPPED:          return "STOPPED";
        case ST_EMERGENCY:        return "EMERGENCY";
        case ST_MEASURING:        return "MEASURING";
        case ST_RETURNING_TO_IDLE:return "RETURNING_TO_IDLE";
        default:                  return "?";
    }
}

const char *cmd_name(cmd_t c) {
    switch(c) {
        case CMD_NONE: return "NO_CMD";
        case CMD_RESET: return "RESET";
        case CMD_START: return "START";
        case CMD_STOP: return "STOP";
    }
}