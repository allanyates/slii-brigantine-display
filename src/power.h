// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_POWER_H
#define DISPLAY_POWER_H


// ####################################################################################################
// Constants
// ####################################################################################################

#define DISPLAY_POWER_VALUE_WIDTH       80

// ####################################################################################################
// Type Definitions
// ####################################################################################################

typedef struct {
  bool      active;
  bool      activeBattery;
  bool      activeCharger;
  bool      status;
  bool      systemCcgxRelay;
  bool      systemCcgxRelayValid;
  float     systemBatteryVoltage;
  bool      systemBatteryVoltageValid;
  float     systemBatteryCurrent;
  bool      systemBatteryCurrentValid;
  float     systemBatterySoC;
  bool      systemBatterySoCValid;
  uint32_t  systemBatteryTimeToGo;
  bool      systemBatteryTimeToGoValid;
  uint16_t  systemChargerPower;
  bool      systemChargerPowerValid;
  int16_t   systemDcSystemPower;
  bool      systemDcSystemPowerValid;
  float     batteryBatteryTemperature;
  bool      batteryBatteryTemperatureValid;
  bool      batteryLowVoltageAlarm;
  bool      batteryLowVoltageAlarmValid;
  bool      batteryHighVoltageAlarm;
  bool      batteryHighVoltageAlarmValid;
  bool      batteryLowSoCAlarm;
  bool      batteryLowSoCAlarmValid;
  bool      batteryLowTemperatureAlarm;
  bool      batteryLowTemperatureAlarmValid;
  bool      batteryHighTemperatureAlarm;
  bool      batteryHighTemperatureAlarmValid;
  uint32_t  batteryTimeToGo;
  bool      batteryTimeToGoValid;
  float     chargerOutput1Current;
  bool      chargerOutput1CurrentValid;
  float     chargerOutput1Temperature;
  bool      chargerOutput1TemperatureValid;
  float     chargerAcCurrent;
  bool      chargerAcCurrentValid;
  float     chargerAcCurrentLimit;
  bool      chargerAcCurrentLimitValid;
  uint8_t   chargerMode;
  bool      chargerModeValid;
  uint8_t   chargerState;
  bool      chargerStateValid;
  uint8_t   chargerErrorCode;
  bool      chargerErrorCodeValid;
  bool      chargerRelayOnCharger;
  bool      chargerRelayOnChargerValid;
  bool      chargerLowVoltageAlarm;
  bool      chargerLowVoltageAlarmValid;
  bool      chargerHighVoltageAlarm;
  bool      chargerHighVoltageAlarmValid;
} powerCtx_t;

typedef struct {
  bool systemCcgxRelay;
  bool systemBatteryVoltage;
  bool systemBatteryCurrent;
  bool systemBatterySoC;
  bool systemBatteryTimeToGo;
  bool systemChargerPower;
  bool systemDcSystemPower;
  bool batteryBatteryTemperature;
  bool batteryLowVoltageAlarm;
  bool batteryHighVoltageAlarm;
  bool batteryLowSoCAlarm;
  bool batteryLowTemperatureAlarm;
  bool batteryHighTemperatureAlarm;
  bool batteryTimeToGo;
  bool chargerOutput1Current;
  bool chargerOutput1Temperature;
  bool chargerAcCurrent;
  bool chargerAcCurrentLimit;
  bool chargerMode;
  bool chargerState;
  bool chargerErrorCode;
  bool chargerRelayOnCharger;
  bool chargerLowVoltageAlarm;
  bool chargerHighVoltageAlarm;
} powerValid_t;

typedef struct {
  bool         batteryLowVoltageAlarmPrev;
  bool         batteryLowSoCAlarmPrev;
} powerState_t;


// ####################################################################################################
// External Global Variables
// ####################################################################################################

extern powerCtx_t  powerCtx;
extern powerCtx_t  powerDisplay;
extern TFT_eSprite displayPower;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void power_configure(void);
void udp_data_power_packet_process(const msgPower_t msgPower);
void power_read(void);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif