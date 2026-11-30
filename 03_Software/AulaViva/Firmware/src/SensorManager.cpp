#include <Arduino.h>
#include <Wire.h>
#include <HardwareSerial.h>
#include <math.h>

#include <SensirionI2cScd4x.h>
#include <Adafruit_BME280.h>

#include "SensorManager.h"
#include "HardwareConfig.h"

namespace {

constexpr uint8_t SCD41_ADDRESS = 0x62;
constexpr uint8_t BME280_ADDRESS_1 = 0x76;
constexpr uint8_t BME280_ADDRESS_2 = 0x77;

constexpr unsigned long SENSOR_RETRY_INTERVAL_MS = 30000UL;
constexpr unsigned long SCD41_STALE_TIMEOUT_MS = 15000UL;
constexpr unsigned long BME280_STALE_TIMEOUT_MS = 30000UL;
constexpr unsigned long PMS5003_STALE_TIMEOUT_MS = 15000UL;
constexpr unsigned long PMS5003_RETRY_INTERVAL_MS = 30000UL;

constexpr size_t PMS_FRAME_SIZE = 32;

SensirionI2cScd4x scd41;
Adafruit_BME280 bme280;
HardwareSerial pmsSerial(2);

bool scd41Initialized = false;
bool bme280Initialized = false;
uint8_t bme280ConsecutiveFailures = 0;
bool pmsInitialized = false;

bool pmsHasReceivedFrame = false;

SensorAvailability scd41State =
    SensorAvailability::NOT_INITIALIZED;

SensorAvailability bme280State =
    SensorAvailability::NOT_INITIALIZED;

SensorAvailability pms5003State =
    SensorAvailability::NOT_INITIALIZED;

unsigned long scd41LastAttempt = 0;
unsigned long bme280LastAttempt = 0;
unsigned long pmsStartedAt = 0;
unsigned long pmsLastFrame = 0;
unsigned long pmsLastRecoveryAttempt = 0;

uint8_t pmsBuffer[PMS_FRAME_SIZE] = {};
size_t pmsBufferLength = 0;

bool validFloat(float value) {
    return isfinite(value);
}

bool validTemperature(float value) {
    return validFloat(value) &&
           value > -45.0f &&
           value < 85.0f;
}

bool validHumidity(float value) {
    return validFloat(value) &&
           value >= 0.0f &&
           value <= 100.0f;
}

bool validPressure(float value) {
    return validFloat(value) &&
           value > 300.0f &&
           value < 1100.0f;
}

void expireScd41Readings(EnvironmentalData& readings,
                         unsigned long now) {

    if (readings.co2Valid &&
        now - readings.co2Timestamp > SCD41_STALE_TIMEOUT_MS) {
        readings.co2Valid = false;
    }

    if (readings.scd41TemperatureValid &&
        now - readings.scd41TemperatureTimestamp >
            SCD41_STALE_TIMEOUT_MS) {
        readings.scd41TemperatureValid = false;
    }

    if (readings.scd41HumidityValid &&
        now - readings.scd41HumidityTimestamp >
            SCD41_STALE_TIMEOUT_MS) {
        readings.scd41HumidityValid = false;
    }
}

void expireBme280Readings(EnvironmentalData& readings,
                          unsigned long now) {

    if (readings.temperatureValid &&
        now - readings.temperatureTimestamp >
            BME280_STALE_TIMEOUT_MS) {
        readings.temperatureValid = false;
    }

    if (readings.humidityValid &&
        now - readings.humidityTimestamp >
            BME280_STALE_TIMEOUT_MS) {
        readings.humidityValid = false;
    }

    if (readings.pressureValid &&
        now - readings.pressureTimestamp >
            BME280_STALE_TIMEOUT_MS) {
        readings.pressureValid = false;
    }
}

void expirePmsReadings(EnvironmentalData& readings) {
    readings.pm1Valid = false;
    readings.pm25Valid = false;
    readings.pm10Valid = false;
}

void scanI2CBus() {
    Serial.println();
    Serial.println("========== I2C BUS SCAN ==========");

    uint8_t detected = 0;

    for (uint8_t address = 1; address < 127; ++address) {
        Wire.beginTransmission(address);

        if (Wire.endTransmission() == 0) {
            Serial.printf("Device detected: 0x%02X\n", address);
            ++detected;
        }
    }

    Serial.println();
    Serial.println("Expected device addresses:");

    struct ExpectedDevice {
        uint8_t address;
        const char* name;
    };

    const ExpectedDevice expected[] = {
        {SCD41_ADDRESS, "SCD41"},
        {BME280_ADDRESS_1, "BME280"},
        {BME280_ADDRESS_2, "BME280"},
        {0x3C, "SSD1306 OLED"},
        {0x3D, "SSD1306 OLED"}
    };

    for (const ExpectedDevice& device : expected) {
        Wire.beginTransmission(device.address);
        const bool responding = Wire.endTransmission() == 0;

        Serial.printf(
            "%s at 0x%02X: %s\n",
            device.name,
            device.address,
            responding ? "ACK detected" : "not detected"
        );
    }

    Serial.printf(
        "\nI2C scan complete: %u device(s) detected\n",
        detected
    );

    Serial.println("==================================");
    Serial.println();
}
bool initializeScd41() {
    scd41.begin(Wire, SCD41_ADDRESS);

    int16_t error = scd41.wakeUp();
    if (error != 0) {
        Serial.printf("SCD41 wakeUp failed: %d\n", error);
        scd41State = SensorAvailability::NOT_INITIALIZED;
        return false;
    }

    error = scd41.stopPeriodicMeasurement();
    if (error != 0) {
        Serial.printf("SCD41 stopPeriodicMeasurement failed: %d\n", error);
        scd41State = SensorAvailability::NOT_INITIALIZED;
        return false;
    }

    error = scd41.reinit();
    if (error != 0) {
        Serial.printf("SCD41 reinit failed: %d\n", error);
        scd41State = SensorAvailability::NOT_INITIALIZED;
        return false;
    }

    error = scd41.startPeriodicMeasurement();
    if (error != 0) {
        Serial.printf("SCD41 startPeriodicMeasurement failed: %d\n", error);
        scd41State = SensorAvailability::NOT_INITIALIZED;
        return false;
    }

    scd41State = SensorAvailability::INITIALIZING;
    Serial.println("SCD41: initialization sequence completed");
    return true;
}

bool initializeBme280() {
    if (bme280.begin(BME280_ADDRESS_1, &Wire)) {
        return true;
    }

    if (bme280.begin(BME280_ADDRESS_2, &Wire)) {
        return true;
    }

    return false;
}

void attemptScd41Recovery(unsigned long now) {
    if (now - scd41LastAttempt < SENSOR_RETRY_INTERVAL_MS) {
        return;
    }

    scd41LastAttempt = now;
    scd41State = SensorAvailability::INITIALIZING;

    scd41Initialized = initializeScd41();

    if (!scd41Initialized) {
        scd41State = SensorAvailability::NOT_INITIALIZED;
    }
}

void attemptBme280Recovery(unsigned long now) {
    if (now - bme280LastAttempt < SENSOR_RETRY_INTERVAL_MS) {
        return;
    }

    bme280LastAttempt = now;
    bme280State = SensorAvailability::INITIALIZING;

    bme280Initialized = initializeBme280();

    if (!bme280Initialized) {
        bme280State = SensorAvailability::NOT_INITIALIZED;
    }
}

bool pmsFrameValid(const uint8_t* frame, size_t length) {
    if (frame == nullptr || length != PMS_FRAME_SIZE) {
        return false;
    }

    if (frame[0] != 0x42 || frame[1] != 0x4D) {
        return false;
    }

    const uint16_t declaredLength =
        (static_cast<uint16_t>(frame[2]) << 8) | frame[3];

    if (declaredLength != 28) {
        return false;
    }

    uint16_t checksum = 0;

    for (size_t i = 0; i < 30; i++) {
        checksum += frame[i];
    }

    const uint16_t receivedChecksum =
        (static_cast<uint16_t>(frame[30]) << 8) | frame[31];

    return checksum == receivedChecksum;
}

void parsePmsBuffer(EnvironmentalData& readings) {
    if (!pmsFrameValid(pmsBuffer, pmsBufferLength)) {
        return;
    }

    // PMS5003 standard particulate measurement fields.
    const uint16_t pm1 =
        (static_cast<uint16_t>(pmsBuffer[4]) << 8) |
        pmsBuffer[5];

    const uint16_t pm25 =
        (static_cast<uint16_t>(pmsBuffer[6]) << 8) |
        pmsBuffer[7];

    const uint16_t pm10 =
        (static_cast<uint16_t>(pmsBuffer[8]) << 8) |
        pmsBuffer[9];

    const unsigned long now = millis();

    readings.pm1 = static_cast<float>(pm1);
    readings.pm25 = static_cast<float>(pm25);
    readings.pm10 = static_cast<float>(pm10);

    readings.pm1Valid = true;
    readings.pm25Valid = true;
    readings.pm10Valid = true;

    readings.pm1Timestamp = now;
    readings.pm25Timestamp = now;
    readings.pm10Timestamp = now;

    pmsLastFrame = now;
    pmsHasReceivedFrame = true;

    pms5003State = SensorAvailability::READY;
}

void recoverPmsSynchronization() {
    size_t nextHeader = PMS_FRAME_SIZE;

    for (size_t i = 1; i + 1 < PMS_FRAME_SIZE; i++) {
        if (pmsBuffer[i] == 0x42 &&
            pmsBuffer[i + 1] == 0x4D) {
            nextHeader = i;
            break;
        }
    }

    if (nextHeader == PMS_FRAME_SIZE) {
        pmsBufferLength = 0;
        return;
    }

    const size_t remaining = PMS_FRAME_SIZE - nextHeader;

    memmove(
        pmsBuffer,
        pmsBuffer + nextHeader,
        remaining
    );

    pmsBufferLength = remaining;
}

void recoverPmsUart(unsigned long now) {
    if (now - pmsLastRecoveryAttempt <
        PMS5003_RETRY_INTERVAL_MS) {
        return;
    }

    pmsLastRecoveryAttempt = now;

    pmsSerial.end();

    pmsBufferLength = 0;
    pmsHasReceivedFrame = false;
    pmsStartedAt = now;
    pmsLastFrame = 0;

    pmsSerial.begin(
        9600,
        SERIAL_8N1,
        AULAVIVA_PMS_RX_PIN,
        AULAVIVA_PMS_TX_PIN
    );

    pmsInitialized = true;
    pms5003State = SensorAvailability::INITIALIZING;

    Serial.println(
        "PMS5003: UART recovery attempted; awaiting valid frames"
    );
}

void consumePmsSerial(EnvironmentalData& readings) {
    while (pmsSerial.available() > 0) {
        const uint8_t byte =
            static_cast<uint8_t>(pmsSerial.read());

        if (pmsBufferLength == 0) {
            if (byte != 0x42) {
                continue;
            }

            pmsBuffer[pmsBufferLength++] = byte;
            continue;
        }

        if (pmsBufferLength == 1) {
            if (byte != 0x4D) {
                pmsBufferLength = 0;

                if (byte == 0x42) {
                    pmsBuffer[pmsBufferLength++] = byte;
                }

                continue;
            }

            pmsBuffer[pmsBufferLength++] = byte;
            continue;
        }

        pmsBuffer[pmsBufferLength++] = byte;

        if (pmsBufferLength == PMS_FRAME_SIZE) {
            if (pmsFrameValid(pmsBuffer, pmsBufferLength)) {
                parsePmsBuffer(readings);
                pmsBufferLength = 0;
            } else {
                recoverPmsSynchronization();
            }
        }
    }

    const unsigned long now = millis();

    if (pmsHasReceivedFrame &&
        now - pmsLastFrame > PMS5003_STALE_TIMEOUT_MS) {

        expirePmsReadings(readings);
        pms5003State = SensorAvailability::STOPPED;

    } else if (!pmsHasReceivedFrame &&
               now - pmsStartedAt > PMS5003_STALE_TIMEOUT_MS) {

        pms5003State = SensorAvailability::NO_VALID_DATA;
    }

    if (pms5003State == SensorAvailability::STOPPED ||
        pms5003State == SensorAvailability::NO_VALID_DATA) {
        recoverPmsUart(now);
    }
}

void updateScd41(EnvironmentalData& readings,
                 unsigned long now) {

    if (!scd41Initialized) {
        attemptScd41Recovery(now);
        expireScd41Readings(readings, now);
        return;
    }

    bool dataReady = false;

    const int16_t statusError =
        scd41.getDataReadyStatus(dataReady);

    if (statusError != 0) {
        scd41Initialized = false;
        scd41State = SensorAvailability::STOPPED;
        expireScd41Readings(readings, now);
        return;
    }

    if (dataReady) {
        uint16_t co2 = 0;
        float temperature = 0.0f;
        float humidity = 0.0f;

        const int16_t readError =
            scd41.readMeasurement(co2, temperature, humidity);

        if (readError != 0) {
            scd41Initialized = false;
            scd41State = SensorAvailability::STOPPED;
            expireScd41Readings(readings, now);
            return;
        }

        if (co2 > 0) {
            readings.co2 = static_cast<float>(co2);
            readings.co2Valid = true;
            readings.co2Timestamp = now;
        }

        if (validTemperature(temperature)) {
            readings.scd41Temperature = temperature;
            readings.scd41TemperatureValid = true;
            readings.scd41TemperatureTimestamp = now;
        }

        if (validHumidity(humidity)) {
            readings.scd41Humidity = humidity;
            readings.scd41HumidityValid = true;
            readings.scd41HumidityTimestamp = now;
        }
    }

    expireScd41Readings(readings, now);

    if (readings.co2Valid ||
        readings.scd41TemperatureValid ||
        readings.scd41HumidityValid) {

        scd41State = SensorAvailability::READY;

    } else {
        scd41State = SensorAvailability::NO_VALID_DATA;
    }
}

void updateBme280(EnvironmentalData& readings,
                  unsigned long now) {

    constexpr uint8_t MAX_CONSECUTIVE_FAILURES = 5;

    if (!bme280Initialized) {
        attemptBme280Recovery(now);
        expireBme280Readings(readings, now);
        return;
    }

    const float temperature = bme280.readTemperature();
    const float humidity = bme280.readHumidity();
    const float pressure = bme280.readPressure() / 100.0f;

    bool anyValidReading = false;

    if (validTemperature(temperature)) {
        readings.temperature = temperature;
        readings.temperatureValid = true;
        readings.temperatureTimestamp = now;
        anyValidReading = true;
    }

    if (validHumidity(humidity)) {
        readings.humidity = humidity;
        readings.humidityValid = true;
        readings.humidityTimestamp = now;
        anyValidReading = true;
    }

    if (validPressure(pressure)) {
        readings.pressure = pressure;
        readings.pressureValid = true;
        readings.pressureTimestamp = now;
        anyValidReading = true;
    }

    if (anyValidReading) {
        bme280ConsecutiveFailures = 0;
        bme280State = SensorAvailability::READY;
    } else {
        if (bme280ConsecutiveFailures < MAX_CONSECUTIVE_FAILURES) {
            ++bme280ConsecutiveFailures;
        }

        if (bme280ConsecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
            bme280Initialized = false;
            bme280State = SensorAvailability::STOPPED;
            Serial.println(
                "BME280: repeated invalid readings; recovery scheduled"
            );
        }
    }

    expireBme280Readings(readings, now);
}

}

void initializeSensorManager() {
    Serial.println("Initializing environmental sensors...");

    Wire.begin(
        AULAVIVA_I2C_SDA_PIN,
        AULAVIVA_I2C_SCL_PIN
    );

    Wire.setClock(100000);
    scanI2CBus();

    const unsigned long now = millis();

    scd41LastAttempt = now;
    bme280LastAttempt = now;

    scd41Initialized = initializeScd41();

    Serial.print("SCD41: ");
    Serial.println(
        scd41Initialized
            ? "measurement started"
            : "not responding"
    );

    bme280Initialized = initializeBme280();

    bme280State = bme280Initialized
        ? SensorAvailability::INITIALIZING
        : SensorAvailability::NOT_INITIALIZED;

    Serial.print("BME280: ");
    Serial.println(
        bme280Initialized
            ? "initialized"
            : "not responding"
    );

    pmsSerial.begin(
        9600,
        SERIAL_8N1,
        AULAVIVA_PMS_RX_PIN,
        AULAVIVA_PMS_TX_PIN
    );

    pmsInitialized = true;
    pmsStartedAt = millis();
pmsLastRecoveryAttempt = pmsStartedAt;
    pmsLastFrame = 0;
    pmsHasReceivedFrame = false;
    pmsBufferLength = 0;

    pms5003State = SensorAvailability::INITIALIZING;

    Serial.println("PMS5003: UART configured; awaiting valid frames");
    Serial.println("MQ-2: awaiting hardware");
    Serial.println("TMP36: awaiting hardware");
    Serial.println("HC-SR04: awaiting hardware");
}

void updateSensorReadings(EnvironmentalData& readings) {
    const unsigned long now = millis();

    readings.timestamp = now;

    updateScd41(readings, now);
    updateBme280(readings, now);

    readings.scd41State = scd41State;
    readings.bme280State = bme280State;
    readings.pms5003State = pms5003State;
}

void updatePmsReadings(EnvironmentalData& readings) {
    if (!pmsInitialized) {
        return;
    }

    consumePmsSerial(readings);

    readings.pms5003State = pms5003State;
}

bool areSensorsInitialized() {
    return scd41Initialized ||
           bme280Initialized ||
           pmsInitialized;
}
