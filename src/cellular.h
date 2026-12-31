// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_CELLULAR_H
#define DISPLAY_CELLULAR_H

#include <Arduino.h>
#include "peplinkData.h"


// ####################################################################################################
// Type Definitions
// ####################################################################################################

// Session with the router. The data read from it is in peplinkData_t (peplinkData.h)
typedef struct {
  bool     active;                 // The router is answering
  String   token;
  bool     tokenValid;
  uint32_t tokenExpiresMillis;
} peplinkCtx_t;


// ####################################################################################################
// External Global Variables
// ####################################################################################################

extern peplinkCtx_t peplinkCtx;
extern peplinkCtx_t peplinkDisplay;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void cellular_configure(void);
void peplink_read(void);
void peplink_snapshot(peplinkData_t &copy);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif
