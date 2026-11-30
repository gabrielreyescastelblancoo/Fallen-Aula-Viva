#pragma once
#include "AppTypes.h"
class Bme280Sensor { public: bool begin(); bool poll(Reading& temp, Reading& rh); };
