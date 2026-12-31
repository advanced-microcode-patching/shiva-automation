#include "shiva_module.h"
#include "mongoose.h"

void fn(struct mg_connection *c, int ev, void *ev_data) {
 

if (ev == MG_EV_MQTT_CMD) {
        struct mg_mqtt_message *mm = (struct mg_mqtt_message *)ev_data;
        if (mm && mm->cmd == MQTT_CMD_SUBSCRIBE) {
            // Simple fix: reject oversized SUBSCRIBE packets before they
            // reach the vulnerable loop in the original fn
            if (mm->dgram.len > 1024) {          // arbitrary safe limit
                mg_error(c, "SUBSCRIBE too large");
                return;
            }
        }
    }

    // Call the original function
    SHIVA_HELPER_CALL_EXTERNAL_ARGS3(fn, c, ev, ev_data);
}
