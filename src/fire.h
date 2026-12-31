// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_FIRE_H
#define DISPLAY_FIRE_H


// ####################################################################################################
// Header Includes
// ####################################################################################################

#include "display.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define FIRE_IO_MODE_NONE                  0
#define FIRE_IO_MODE_FAULT                 0
#define FIRE_IO_MODE_ALARM_FIRE            1
#define FIRE_IO_MODE_ALARM_CO              2
#define FIRE_IO_MODE_OUTPUT1               3
#define FIRE_IO_MODE_OUTPUT2               4


// ####################################################################################################
// Constants
// ####################################################################################################

extern const char           displayValueStatusFail[];
extern const unsigned char  bitmapCheckmark[];


// ####################################################################################################
// Type Definitions
// ####################################################################################################

typedef enum {
  FIRE_POWER_NONE,
  FIRE_POWER_ACTIVE,
  FIRE_POWER_FAULT,
  FIRE_POWER_OFFLINE
} firePwrStatus_t;


// ####################################################################################################
// Global Variables
// ####################################################################################################

extern int16_t         displayBacklite;
extern bool            fireAlarm;
extern bool            fireFault;
extern firePwrStatus_t firePwrStatPri;
extern firePwrStatus_t firePwrStatAlt;
extern bool            fireControllerStatus;
extern bool            fireSilenceTimerActive;
extern fireTimer_t     fireSilenceTimer;
extern bool            smokeActionEnable;
extern bool            coActionEnable;
extern uint16_t        fireAutoVerifyDuration;
extern uint16_t        fireAutoVerifySilenceDuration;
extern uint16_t        fireSilenceDuration;
extern uint16_t        fireAlarmTimeout;
extern bool            fireSmokeAutoVerify;
extern bool            fireStationInitiatedSilence;
extern bool            fireAlarmAllFire;
extern bool            fireAlarmAllCo;
extern uint16_t        fireIoMode[IO_COUNT];
extern bool            fireAlarmTimerActive;
extern fireTimer_t     fireAlarmTimer;
extern bool            fireAutoVerifyTimerActive;
extern fireTimer_t     fireAutoVerifyTimer;
extern bool            fireAlarmAllFireConfig;
extern bool            fireAlarmAllCoConfig;
extern bool            fireStationInitiatedSilenceConfig;
extern bool            fireSmokeAutoVerifyConfig;
extern bool            fireStationSynced[STATION_COUNT];
extern bool            fireStationInstalled[STATION_COUNT];
extern bool            fireStationType[STATION_COUNT];
extern bool            fireStationEnvSensorInstalled[STATION_COUNT];
extern bool            fireStationEnvReadingValid[STATION_COUNT];
extern float           fireStationEnvTemperature[STATION_COUNT];
extern float           fireStationEnvHumidity[STATION_COUNT];
extern uint16_t        fireIoModeConfig[IO_COUNT];
extern bool            fireStationSmokeInstalled[STATION_COUNT];
extern bool            fireStationCoInstalled[STATION_COUNT];
extern bool            fireStationHeatInstalled[STATION_COUNT];
extern bool            fireStationSmokeAlarm[STATION_COUNT];
extern bool            fireStationSmokeFault[STATION_COUNT];
extern bool            fireStationCoAlarm[STATION_COUNT];
extern bool            fireStationCoFault[STATION_COUNT];
extern bool            fireStationHeatAlarm[STATION_COUNT];
extern bool            fireStationSilenced[STATION_COUNT];
extern bool            fireStationVerify[STATION_COUNT];
extern TFT_eSprite     displayButtonOption;
extern TFT_eSprite     displayButtonOption2;
extern TFT_eSprite     displayFire;
extern TFT_eSprite     displayItemFire;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void fire_configure(void);
void fire_alarm_on(void);
void fire_controller_status_timer_expire(TimerHandle_t xTimer);
void send_udp_to_fire_controller_config(void);
void fire_status_configure(void);
void fire_status_process(const msgCtrlToDisp_t &status);
void send_udp_to_fire_controller_button(buttonType_t button);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif