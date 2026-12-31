// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef WIFI_H
#define WIFI_H


// ####################################################################################################
// Header Includes
// ####################################################################################################

#include "display.h"


// ####################################################################################################
// Constants
// ####################################################################################################

#define WIFI_STA_HOSTNAME_SUFFIX  "Display"
#define WIFI_TIMEOUT_MS           20000
#define WIFI_OT_CONNECT           5
#define WIFI_OT_DELAY             5
#define ACCESS_POINT_IP_MAX_LEN   20

extern const char *softAP_SSID;


// ####################################################################################################
// Type Definitions
// ####################################################################################################


// ####################################################################################################
// External Global Variables
// ####################################################################################################

extern char softAccessPointIP[ACCESS_POINT_IP_MAX_LEN];
extern char wifiHostname[DEVICE_NAME_MAX_LEN];


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

typedef enum { WIFI_KNOWN_NONE, WIFI_KNOWN_SECRET, WIFI_KNOWN_SAVED } wifiKnown_t;

typedef enum {
  WIFI_JOIN_IDLE,
  WIFI_JOIN_CONNECTING,
  WIFI_JOIN_OK,
  WIFI_JOIN_BAD_PASSWORD,
  WIFI_JOIN_NOT_FOUND,
  WIFI_JOIN_FAILED
} wifiJoinState_t;

wifiKnown_t     wifi_network_known (const char *ssid);
bool            wifi_join_request  (const char *ssid, const char *pass);
bool            wifi_forget_request(const char *ssid);
bool            wifi_join_busy     (void);
wifiJoinState_t wifi_join_state    (void);
void            wifi_wake          (void);   // Run the house task now
void            wifi_wait          (const TickType_t ticks);

void wifi_connect          (void);
void wifi_configure        (void);
void internet_connect_test (void);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif