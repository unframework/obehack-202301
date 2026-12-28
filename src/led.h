// init LED hardware loop
void initLEDOutput();

// prepare 16x16 byte render buffer for hardware output
void updateRenderQueue(unsigned char *buffer);

void startLEDOutput();
void stopLEDOutput();
