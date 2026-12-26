#include <Arduino.h>
#include <HomeSpan.h>
#include <BLEDevice.h>
#include <Wire.h>
#include <SPI.h>
#include <Preferences.h>
#include "mesh_crypto.h"
#include "radio.h"
#include "panel.h"
#include "bridge.h"

SET_LOOP_TASK_STACK_SIZE(16384);
void setup(){bridge::setup();}
void loop(){bridge::tick();}
