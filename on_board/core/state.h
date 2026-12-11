#ifndef STATE_H
#define STATE_H

#include <stdbool.h>
#include <stdint.h>

struct distance {
    uint64_t timestamp;      // time_us_64() der Messung, 0 = noch keine Messung
    uint16_t distance_mm;
};

struct speed {
    uint64_t timestamp;
    int32_t speed_mm_s;
};

typedef enum {
    ST_IDLE,
    ST_FREE_ROAM,
    ST_ERROR,
    ST_KEEPING_DISTANCE,
    ST_STOPPED,
    ST_RETURNING_TO_IDLE,
    ST_EMERGENCY,
    ST_MEASURING

} robot_state_t;

// Einzelne Werte: ein volatile reicht, der Zugriff ist atomar
typedef enum { CMD_NONE, CMD_START, CMD_STOP, CMD_RESET} cmd_t;
void cmd_post(cmd_t c);
cmd_t cmd_take(void);

extern volatile robot_state_t g_state;

// Muss einmal in main() vor allem anderen aufgerufen werden
void state_init(void);

// Zusammengehörige Werte: nur über diese Funktionen
void state_set_distance(uint16_t mm);
void state_set_speed(int32_t mm_s);
struct distance state_get_distance(void);
struct speed state_get_speed(void);

const char *state_name(robot_state_t s);
const char *cmd_name(cmd_t c);

#endif