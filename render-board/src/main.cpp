#include <Arduino.h>
#include "CubeCore.h"
#include "CubeSystem.h"
#include "TestDemo.h"
#if CUBINA_WEB_REMOTE
#include "WebRemote.h"
#endif

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("Cubina render board starting");

#if CUBINA_WEB_REMOTE
  // Phone remote: start Wi-Fi before the LEDs. Its first start may write
  // calibration to flash, which stalls the LED refill if frames are going.
  WebRemote::begin();
#endif

  initCube();  // LEDs, brightness, a cleared cube and the random seed.

#if CUBINA_WIRING_LOOP
  // Recovery build (env "wiring"): only the slow wiring check, forever.
  Serial.println("Wiring build: running the slow wiring check forever");
  runWiringLoopForever();
#endif

  // Every boot: five seconds of rainbow X-planes, then one plane sweeping
  // across the cube, so a wiring fault shows before anything else runs.
  TestDemo::runHardwareWiringTest();

  CubeSystem::setup();
  Serial.println("setup done");
}

void loop() {
  CubeSystem::loop();
}
