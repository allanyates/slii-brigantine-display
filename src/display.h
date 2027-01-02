// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_DISPLAY_H
#define DISPLAY_DISPLAY_H


// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <ESP32Time.h>           // https://github.com/fbiego/ESP32Time
#include <Timezone.h>
#include <TFT_eSPI.h>
#include <WiFiMulti.h>
#include <WiFiUdp.h>
#include <Preferences.h>
#include <brignet_udp.h>         // Shared network messages (Libraries/BrigNet)
#include <fire_stations.h>       // Shared station definitions (Libraries/FireBus)


// ####################################################################################################
// Definitions
// ####################################################################################################

#define LOG_BUF_LEN                   120
#define LOG_MSG_SIZE                  170
#define DISPLAY_TIMEOUT_OFF           0
#define DISPLAY_TIMEOUT_60S           60
#define DISPLAY_TIMEOUT_5M            300
#define DISPLAY_TIMEOUT_10M           600
#define LCD_BACKLITE_GPIO             5
#define LCD_BACKLITE_MINIMUM          0
#define LCD_BACKLITE_MAXIMUM          255
#define DISPLAY_TIMEOUT_DEFAULT_S     DISPLAY_TIMEOUT_10M
#define LCD_BACKLITE_KNEE            20
#define LCD_BACKLITE_INCR_LARGE      5
#define LCD_BACKLITE_INCR_SMALL      1
#define IO_COUNT                     4
#define WIFI_SSID_MAX_LEN            33    // 32 characters + null terminator
#define RELAY_GPIO                   26
#define I2C_MUTEX_TIMEOUT_MS         5000  // 5s
#define TSC_ADDR_I2C                 0x48
#define FORMATTED_VALUE_LEN          30
#define DTTM_STR_SIZE                80
#define NVS_DISPLAY_BUZZER_MODE      "buzzerMode"
#define NVS_DISPLAY_BUZZER_TRIGGER   "buzzerTrigger"
#define NVS_DISPLAY_RELAY_MODE       "relayMode"
#define NVS_DISPLAY_RELAY_TRIGGER    "relayTrigger"
#define NVS_DISPLAY_TIMEOUT          "displayTimeout"
#define NVS_DISPLAY_BACKLITE_MINIMUM "backliteMinimum"
#define CLOCK_BATTERY_VOLTAGE_LOW  2.7
#define DEVICE_NAME_MAX_LEN          50
#define NVS_APP_NAME                 "SLII-Clock"


// ####################################################################################################
// Constants
// ####################################################################################################

extern const char *tzNameShort[];
extern const char *tzNameShortDST[];
extern const char *clockModeName[];
extern const char *deviceModeName[];
extern const char *DST_SYNC_NAMES[];
extern const char *TZ_SYNC_NAMES[];
extern const char* locationName[];
extern const char *boolText[];


// ####################################################################################################
// Type Definitions
// ####################################################################################################

typedef uint8_t  macAddr_t[6];

typedef enum {
  ENVIRONMENT_PRODUCTION,
  ENVIRONMENT_DEVELOPMENT
} environment_t;

















typedef struct __attribute__ ((packed)) {
  bool        valid;
  msgEngine_t msg;
} engineStore_t;

// Clock Mode
typedef enum {
  CLOCK_MASTER,
  CLOCK_SLAVE,
  CLOCK_NONE
} clockMode_t;

// Device Mode
typedef enum {
  DEVICE_MODE_CLOCK,
  DEVICE_MODE_FIRE,
  DEVICE_MODE_ENGINE
} deviceMode_t;

// Fire Mode
typedef enum {
  DEVICE_MODE_FIRE_RW,
  DEVICE_MODE_FIRE_RO
} deviceModeFire_t;

// Log Severity
typedef enum {
  INFO  = 0,
  WARN  = 1,
  ERROR = 2
} sev_t;


// LCD Page
typedef enum {
  DISPLAY_PAGE_NONE,
  DISPLAY_PAGE_CELLULAR,
  DISPLAY_PAGE_CLIMATE,
  DISPLAY_PAGE_CLOCK,
  DISPLAY_PAGE_CONFIG,
  DISPLAY_PAGE_CONFIG_DISPLAY,
  DISPLAY_PAGE_CONFIG_ENGINE,
  DISPLAY_PAGE_CONFIG_FIRE,
  DISPLAY_PAGE_CONFIG_TOUCH,
  DISPLAY_PAGE_ENGINE,
  DISPLAY_PAGE_FIRE,
  DISPLAY_PAGE_MENU,
  DISPLAY_PAGE_POWER,
  DISPLAY_PAGE_SYSTEM,
  DISPLAY_PAGE_WIFI_SAP,
  DISPLAY_PAGE_WIFI_STATION,
  DISPLAY_PAGE_WIFI_SELECT,
  DISPLAY_PAGE_WIFI_PASSWORD,
  DISPLAY_PAGE_LOG,
  DISPLAY_PAGE_GOOGLE,
  DISPLAY_PAGE_VICTRON,
  DISPLAY_PAGE_CONFIG_FIRMWARE,
  DISPLAY_PAGE_COUNT
} displayPage_t;

typedef enum {
  DISPLAY_PAGE_TAB_ONE,
  DISPLAY_PAGE_TAB_TWO,
  DISPLAY_PAGE_TAB_THREE,
} displayPageTab_t;

// Log Message for queue
typedef struct {
  uint32_t millis;
  time_t   t;
  sev_t    sev;
  char     msg[LOG_MSG_SIZE];
} msgLog_t;





typedef enum {
  STATUS_NONE,
  STATUS_NOTINSTALLED,
  STATUS_INSTALLED,
  STATUS_ALARM,
  STATUS_FAULT,
  STATUS_SILENCED,
  STATUS_VERIFY
} status_t;

typedef enum {
  BUTTON_TYPE_SILENCE,
  BUTTON_TYPE_RESET_SMOKE,
  BUTTON_TYPE_RESET_CO,
  BUTTON_TYPE_ALARM_TEST
} buttonType_t;

typedef enum {
  BUTTON_MODE_INACTIVE,
  BUTTON_MODE_ACTIVE,
  BUTTON_MODE_PRESSED,
  BUTTON_MODE_GREY,
  BUTTON_MODE_GREYHIGHLIGHT
} buttonMode_t;

typedef enum {
  NOT_INSTALLED,
  OFFLINE,
  ONLINE,
  SILENCED,
  VERIFY
} stationState_t;

typedef enum {
  TZ_SYNC_LOCAL,
  TZ_SYNC_MASTER,
  TZ_SYNC_SWITCH,
  TZ_SYNC_NONE
} tzSync_t;

typedef enum {
  DST_SYNC_AUTO,
  DST_SYNC_MASTER,
  DST_SYNC_ON,
  DST_SYNC_OFF,
  DST_SYNC_NONE
} dstSync_t;

typedef struct {
  char    ipStr[16];
  int32_t rssi;
  char    hostName[32];
} hostInfo_t;

typedef struct {
  bool         dttmValid;
  dttmSource_t dttmSource;
  time_t       dttmLastUpd;
  time_t       dttmGmt;
  tzSync_t     tzSync;
  tzIdx_t      tzIdxMaster;
  tzIdx_t      tzIdx;
  dstSync_t    dstSync;
  bool         dstMaster;
  bool         dst;
} deviceDttm_t;


typedef enum {
  BUTTON_STATE_INACTIVE,
  BUTTON_STATE_ACTIVE,
  BUTTON_STATE_GREY,
  BUTTON_STATE_GREEN,
  BUTTON_STATE_ORANGE,
  BUTTON_STATE_RED
} buttonState_t;

typedef enum {
  TABS_ONE_BUTTON,
  TABS_TWO_BUTTON
} tabsButtonCount_t;

typedef enum {
  BUZZER_MODE_OFF,
  BUZZER_MODE_PULSE,
  BUZZER_MODE_SOLID
} buzzerMode_t;

typedef enum {
  BUZZER_TRIGGER_FIRE  = (1 << 0),  // 0001
  BUZZER_TRIGGER_POWER = (1 << 1)   // 0010
} buzzerTrigger_t;

typedef enum {
  RELAY_MODE_OFF,
  RELAY_MODE_PULSE,
  RELAY_MODE_SOLID
} relayMode_t;

typedef enum {
  RELAY_TRIGGER_FIRE  = (1 << 0),  // 0001
  RELAY_TRIGGER_POWER = (1 << 1)   // 0010
} relayTrigger_t;


// ####################################################################################################
// External Global Variables
// ####################################################################################################

extern displayPage_t     displayPage;
extern displayPage_t     displayPagePrev;
extern displayPageTab_t  displayPageTab;
extern displayPageTab_t  displayPageTabPrev;
extern TimerHandle_t     displayPageTimeoutTimer;
extern int16_t     displayBacklite;

extern deviceDttm_t      deviceDttm;
extern ESP32Time         rtcEsp;
extern TimeChangeRule    tzrGMT;
extern Timezone          tzGMT;
extern TimeChangeRule    tzrEDT ;
extern TimeChangeRule    tzrEST ;
extern Timezone          tzEastern;
extern Timezone          tzEasternStd;
extern Timezone          tzEasternDst;

extern TimeChangeRule  tzrADT;        // UTC - 3.0 hours
extern TimeChangeRule  tzrAST ;       // UTC - 4.0 hours
extern Timezone        tzAtlantic;
extern Timezone        tzAtlanticStd;
extern Timezone        tzAtlanticDst;
extern TimeChangeRule  tzrNDT;        // UTC - 2.5 hours
extern TimeChangeRule  tzrNST;        // UTC - 3.5 hours
extern Timezone        tzNewfoundland;
extern Timezone        tzNewfoundlandStd;
extern Timezone        tzNewfoundlandDst;
extern Timezone*       timezones[] ;
extern Timezone*       timezonesStd[] ;
extern Timezone*       timezonesDst[] ;
extern Timezone*       tz;
extern TimeChangeRule* tcr;
extern bool            lastBootDttmValid;
extern uint32_t        lastBootDttmGmt;
extern TFT_eSPI        tft;
extern deviceMode_t    deviceMode;
extern bool            clockBatteryLow;
extern bool            buttonMenuActive;
extern Preferences     prefDisplay;
extern TFT_eSprite     displayItem;
extern environment_t   environment;
extern macAddr_t       deviceMacAddr;
extern bool            psramInstalled;
extern relayMode_t     relayMode;
extern relayTrigger_t  relayTrigger;
extern buzzerMode_t    buzzerMode;
extern buzzerTrigger_t buzzerTrigger;
extern tzIdx_t         clockSwTz;
extern bool            tzSwitchInstalled;
extern clockMode_t     clockMode;
extern bool            buttonActiveDisplay;
extern uint32_t        buttonMillis;
extern uint8_t         deviceLocation;
extern uint8_t         displayBackliteMinimum;
extern uint16_t        displayTimeout;
extern char            deviceLocationName[];
extern deviceModeFire_t  deviceModeFire;
extern SemaphoreHandle_t buzzerMutex;
extern bool              buzzerOn;
extern time_t            rtcLastUpdate;
extern uint16_t          clockSwTzAdc;
extern bool              adsInstalled;
extern float             voltage3v;
extern float             voltage3vBattery;
extern int8_t            hostInfoPtr;
extern bool              internetConnected;
extern bool              relayActive;
extern uint32_t          loopMinHeap;
extern TaskHandle_t      houseTaskHndl;
extern bool              houseTaskCreated;
extern TaskHandle_t      rtcUpdateTaskHndl;
extern bool              rtcUpdateTaskCreated;
extern TaskHandle_t      loggerTaskHndl;
extern bool              loggerTaskCreated;
extern bool              rtcValid;
extern bool              rtcInstalled;
#define HOSTINFO_MAX 10
extern hostInfo_t        hostInfo[];
extern SemaphoreHandle_t i2cMutex;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void message_log(const sev_t sev, const char* msg);
void buzzer_on(void);
void buzzer_off(void);
void backlite_minimum_decrement(void);
void backlite_minimum_increment(void);
void rotary_encoder_decrement(void);
void rotary_encoder_increment(void);
void udp_data_dttm_send(void);
void ads_read_bus_voltages(void);
void ads_read_clock_battery(void);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif