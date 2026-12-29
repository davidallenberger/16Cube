#include <Arduino.h>
#include "CommandState.h"
#include "SignalAcquisition.h"
#include "UARTSender.h"
void setup() {
    Serial.setTxBufferSize(1024);
    Serial.begin(115200);
    CommandState::begin();
    UARTSender::begin();
    SignalAcquisition::begin();
}
// The tasks own all the work, so nothing else touches the UART.
void loop() { delay(1000); }
