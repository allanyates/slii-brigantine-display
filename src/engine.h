// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_ENGINE_H
#define DISPLAY_ENGINE_H


// ####################################################################################################
// Definitions
// ####################################################################################################

#define ENGINE_NVS_ALTERNATOR_POLE_COUNT  "nvsAlternatorPoleCount"  // Maximum 15 characters
#define ENGINE_HOUR_METER_WIDTH           200
#define ENGINE_HOUR_METER_HEIGHT          48


// ####################################################################################################
// Constants
// ####################################################################################################

extern const char *engineStateText[];
extern const char *generatorStateText[];
extern const char  engineTimeInvalidText[];


// ####################################################################################################
// Type Definitions
// ####################################################################################################

typedef enum {
  ENGINE_STATE_UNKNOWN,
  ENGINE_STATE_OFF,
  ENGINE_STATE_ON,
  ENGINE_STATE_RUNNING,
} engineState_t;

typedef enum {
  ENGINE_ALT_CONFIG_DISABLED,
  ENGINE_ALT_CONFIG_ENABLED
} engineAltCfg_t;

typedef struct {
  bool          active;
  engineState_t engineState;
  float         engineAltPulleyRatio;
  uint8_t       engineAltPoleCount;
  float         engineBatteryVoltage;
  bool          engineOn;
  float         engineChargeWarningLight;
  bool          engineOilPressureLow;
  bool          engineWaterTemperatureHigh;
  float         engineHourMeter;
  uint16_t      engineTachometer;
  float         engineWaterTemperature;
  float         engineOilPressure;
  float         engineAlternatorCurrent;
  engineState_t generatorState;
  float         generatorBatteryVoltage;
  bool          generatorOn;
  bool          generatorRunning;
  bool          generatorAlarm;
  float         generatorHourMeter;
  float         generatorWaterTemperature;
  float         generatorOilPressure;
  float         generatorAlternatorCurrent;
} engineCtx_t;

typedef struct {
  float          engineAltPulleyRatio;
  uint8_t        engineAltPoleCount;
  engineAltCfg_t engineAltCurrentConfig;
  engineAltCfg_t generatorAltCurrentConfig;
} engineConfig_t;

typedef struct {
  uint32_t      engineRunTime;
  bool          engineRunTimeValid;
  uint32_t      engineRunTimeHist1;
  bool          engineRunTimeHist1Valid;
  uint32_t      engineRunTimeHist2;
  bool          engineRunTimeHist2Valid;
  uint32_t      engineRunTimeHist3;
  bool          engineRunTimeHist3Valid;
  uint32_t      generatorRunTime;
  bool          generatorRunTimeValid;
  uint32_t      generatorRunTimeHist1;
  bool          generatorRunTimeHist1Valid;
  uint32_t      generatorRunTimeHist2;
  bool          generatorRunTimeHist2Valid;
  uint32_t      generatorRunTimeHist3;
  bool          generatorRunTimeHist3Valid;
} engineHistory_t;

typedef struct {
  bool          active;
  engineState_t engineState;
  engineState_t generatorState;
  float         engineHourMeter;
  uint16_t      engineTachometer;
  float         engineWaterTemperature;
  float         engineOilPressure;
  float         engineAlternatorCurrent;
  uint32_t      engineRunTime;
  bool          engineRunTimeValid;
  uint32_t      engineRunTimeHist1;
  bool          engineRunTimeHist1Valid;
  uint32_t      engineRunTimeHist2;
  bool          engineRunTimeHist2Valid;
  uint32_t      engineRunTimeHist3;
  bool          engineRunTimeHist3Valid;
  uint32_t      generatorRunTime;
  bool          generatorRunTimeValid;
  uint32_t      generatorRunTimeHist1;
  bool          generatorRunTimeHist1Valid;
  uint32_t      generatorRunTimeHist2;
  bool          generatorRunTimeHist2Valid;
  uint32_t      generatorRunTimeHist3;
  bool          generatorRunTimeHist3Valid;
  float         generatorHourMeter;

} engineDisplay_t;

typedef enum {
  ARROW_MODE_NONE,
  ARROW_MODE_UP,
  ARROW_MODE_DOWN
} engineArrowMode_t;


// ####################################################################################################
// External Global Variables
// ####################################################################################################

extern engineCtx_t     engineCtx;
extern engineDisplay_t engineDisplay;
extern uint8_t         engineHistCol1Width;
extern uint8_t         engineHistCol2Width;
extern uint8_t         engineHistCol3Width;
extern uint8_t         engineHistCol4Width;
extern TFT_eSprite     sprHourMeter;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void engine_configure(void);
void engine_nvs_write(void);
void engine_nvs_read(void);


void send_data_engine_update(configEngineDataAction_t action, float hours);
void engine_hour_meter_set(const msgEngineUpd_t &update);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif