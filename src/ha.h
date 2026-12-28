// Home Assistant bridge via MQTT Discovery, exposing lightState as a light
void initHA();

// keeps the MQTT connection alive and applies incoming commands to lightState
void updateHA();

void publishHALightState();

// reflects the momentary change from the last updateHA() call
struct haState_t {
  bool commanded;
};

extern struct haState_t haState;
