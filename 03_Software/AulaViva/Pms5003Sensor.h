#pragma once
#include "AppTypes.h"
class Pms5003Sensor { public: bool begin(); bool poll(Reading& pm25); };
