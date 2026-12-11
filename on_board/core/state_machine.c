#include <stdint.h>
#include "core/state.h"

#define D_NOT 150
#define D_0 250
#define D_RESUME 300

typedef struct {
    cmd_t cmd; // Momentaner Command
    bool lead_present; // gültiger Abstand im Messbereich (gefiltert)
    bool sensor_fault; // Sensor liefert dauerhaft Unsinn / Timeout
    bool link_lost; // keine Anfrage vom PC seit x Sekunden
    uint16_t dist_mm;
    int32_t v_mm_s;
} sm_inputs_t;

static robot_state_t next_state(const sm_inputs_t *in) {

    if (in->sensor_fault && g_state != ST_IDLE && g_state != ST_ERROR) return ST_ERROR;
    bool moving = g_state == ST_FREE_ROAM || g_state == ST_KEEPING_DISTANCE || g_state == ST_RETURNING_TO_IDLE;
    if (moving && in->lead_present && in->dist_mm < D_NOT) return ST_EMERGENCY;

    switch(g_state) {
        ST_IDLE:
            return in->cmd == CMD_START ? ST_MEASURING : g_state;
        ST_MEASURING:
            if(!in->lead_present) return ST_FREE_ROAM;
            return in->dist_mm <= D_0 ? ST_STOPPED : ST_KEEPING_DISTANCE;
        ST_KEEPING_DISTANCE:
            if(!in->lead_present) return ST_FREE_ROAM;
            if(in->v_mm_s == 0 ) return ST_STOPPED;
            if(in->dist_mm <= D_NOT) return ST_EMERGENCY;
            return g_state;
        ST_FREE_ROAM:
            if(!in->lead_present) return g_state;
            if(in->dist_mm > D_0) return ST_KEEPING_DISTANCE;
            if(in->dist_mm <= D_NOT) return ST_EMERGENCY; 
        ST_STOPPED:
            if(!in->lead_present) return ST_FREE_ROAM;
            if(in->dist_mm >= D_RESUME) return ST_KEEPING_DISTANCE;
            return g_state;
        ST_RETURNING_TO_IDLE:
            return in->v_mm_s == 0 ? ST_IDLE : g_state;
        ST_EMERGENCY: 
        ST_ERROR:
            return in->v_mm_s == 0 && in->cmd == CMD_RESET ? ST_IDLE : g_state;
        default:
            return ST_EMERGENCY;
    }
} 

void state_machine_step(void) {
    
}