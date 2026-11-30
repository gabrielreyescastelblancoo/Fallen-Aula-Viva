#pragma once
#include "AppTypes.h"
class Scd41Sensor { public: bool begin(); bool poll(Reading& co2, Reading& temp, Reading& rh); };
