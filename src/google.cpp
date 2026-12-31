// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <ESP_Google_Sheet_Client.h>
#include <secrets.h>              // PlatformIO/Secrets/secrets.h
#include "display.h"
#include "activityLog.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define GOOGLE_PROJECT_ID     SECRET_GOOGLE_PROJECT_ID
#define GOOGLE_CLIENT_EMAIL   SECRET_GOOGLE_CLIENT_EMAIL
#define GOOGLE_PRIVATE_KEY_ID SECRET_GOOGLE_PRIVATE_KEY_ID
#define GOOGLE_TOKEN_GRACE_MS 10000


// ####################################################################################################
// Constants
// ####################################################################################################

// Service Account's private key
const char GOOGLE_PRIVATE_KEY[] = SECRET_GOOGLE_PRIVATE_KEY;

// ####################################################################################################
// Shared Global Variables
// ####################################################################################################

bool googleReady;
bool googleClientConfigured;


// ####################################################################################################
// Local Global Variables
// ####################################################################################################

static bool     googleReadyPrev;
static bool     googleEverConnected;
static bool     googleDisconnectLogged;
static uint32_t googleNotReadyMillis;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void google_token_status_callback(TokenInfo info);


// ####################################################################################################
// Configure Google sheet for data logging
// Executed after confirming interet connectivity
// ####################################################################################################

void google_configure(void) {

  char       logBuf[LOG_BUF_LEN];

  message_log(INFO, "Configuring Google sheets access...");

  googleReady            = false;
  googleReadyPrev        = false;
  googleEverConnected    = false;
  googleDisconnectLogged = false;
  googleClientConfigured = false;

  snprintf(logBuf, sizeof(logBuf), "ESP Google Sheet Client v%s", ESP_GOOGLE_SHEET_CLIENT_VERSION);
  message_log(INFO, logBuf);

  // Set the callback for Google API access token generation status
  GSheet.setTokenCallback(google_token_status_callback);

  // Set the seconds to refresh the auth token before expire (60 to 3540, default is 300 seconds)
  GSheet.setPrerefreshSeconds(10 * 60);

  // Begin the access token generation for Google API authentication
  GSheet.begin(GOOGLE_CLIENT_EMAIL, GOOGLE_PROJECT_ID, GOOGLE_PRIVATE_KEY);

  message_log(INFO, "...Google sheets configuration complete");

}


// ####################################################################################################
// Google connect
// Called repeated from the main loop, when internet is available, to ensure a connection is maintained
// ####################################################################################################

void google_connect (void) {

  googleReady = GSheet.ready();

  if (googleReady) {

    if (!googleEverConnected) {
        // First successful connection
        googleEverConnected = true;

        message_log(INFO, "Google Sheets newly connected");
        activity_log("Google Sheets newly connected");
    }
    else if (googleDisconnectLogged) {
        // Reconnected after a logged disconnection
        googleDisconnectLogged = false;

        message_log(INFO, "Google Sheets reconnected");
        activity_log("Google Sheets reconnected");
    }

    googleNotReadyMillis = 0;

  }
  else {

    if (googleReadyPrev) {
        // Just became disconnected: start timer
        googleNotReadyMillis = millis();
    }
    else if (googleEverConnected &&
             !googleDisconnectLogged   &&
             googleNotReadyMillis != 0 &&
             (uint32_t)(millis() - googleNotReadyMillis) >= GOOGLE_TOKEN_GRACE_MS) {

        // Disconnected continuously for at least 10 seconds
        googleDisconnectLogged = true;

        message_log(INFO, "Google Sheets disconnected");
        activity_log("Google Sheets disconnected");
    }
  }

  googleReadyPrev = googleReady;

}


// ####################################################################################################
// Google sheet token
// ####################################################################################################

void google_token_status_callback(TokenInfo info) {

  char logBuf[LOG_BUF_LEN];

  if (info.status == token_status_error) {
    snprintf(logBuf, sizeof(logBuf), "Google Token: type = %s, status = %s", GSheet.getTokenType(info).c_str(), GSheet.getTokenStatus(info).c_str());
    message_log(INFO, logBuf);
    snprintf(logBuf, sizeof(logBuf), "Google Token: %s", GSheet.getTokenError(info).c_str());
    message_log(INFO, logBuf);
  }

}
