// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include <ESP_Google_Sheet_Client.h>
#include "activityLog.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#include <secrets.h>              // PlatformIO/Secrets/secrets.h
#define GOOGLE_PROJECT_ID          SECRET_GOOGLE_PROJECT_ID
#define GOOGLE_CLIENT_EMAIL        SECRET_GOOGLE_CLIENT_EMAIL
#define GOOGLE_PRIVATE_KEY_ID      SECRET_GOOGLE_PRIVATE_KEY_ID


// ####################################################################################################
// Constants
// ####################################################################################################


// Service Account's private key
const char GOOGLE_PRIVATE_KEY[] = SECRET_GOOGLE_PRIVATE_KEY;

// ####################################################################################################
// Global Variables
// ####################################################################################################

bool googleReady;
bool googleClientConfigured;

static bool googleReadyPrev;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void tokenStatusCallback(TokenInfo info);


// ####################################################################################################
// Configure Google sheet for data logging
// Executed after confirming interet connectivity
// ####################################################################################################

void google_configure(void) {

  char       logBuf[LOG_BUF_LEN];
  BaseType_t xRc;

  message_log(INFO, "Configuring Google sheets access...");

  googleReady                = false;
  googleReadyPrev            = false;
  googleClientConfigured     = false;

  snprintf(logBuf, sizeof(logBuf), "ESP Google Sheet Client v%s", ESP_GOOGLE_SHEET_CLIENT_VERSION);
  message_log(INFO, logBuf);

  // Set the callback for Google API access token generation status
  GSheet.setTokenCallback(tokenStatusCallback);

  // Set the seconds to refresh the auth token before expire (60 to 3540, default is 300 seconds)
  GSheet.setPrerefreshSeconds(10 * 60);

  // Begin the access token generation for Google API authentication
  GSheet.begin(GOOGLE_CLIENT_EMAIL, GOOGLE_PROJECT_ID, GOOGLE_PRIVATE_KEY);

  message_log(INFO, "...Google sheets configuration complete");

}


// ####################################################################################################
// Google connect
// ####################################################################################################

void google_connect (void) {

    googleReady = GSheet.ready();

    if (!googleReady && googleReadyPrev) {
      googleReadyPrev = false;
      message_log(INFO,"Google Sheets newly disconnected");
      activity_log("Google Sheets newly disconnected");
    }
    else if (googleReady && !googleReadyPrev) {
      googleReadyPrev = true;
      message_log(INFO,"Google Sheets newly connected");
      activity_log("Google Sheets newly connected");
    }

}


// ####################################################################################################
// Google sheet token
// ####################################################################################################

void tokenStatusCallback(TokenInfo info) {

  char logBuf[LOG_BUF_LEN];

  if (info.status == token_status_error) {
    snprintf(logBuf, sizeof(logBuf), "Google Token: type = %s, status = %s", GSheet.getTokenType(info).c_str(), GSheet.getTokenStatus(info).c_str());
    message_log(INFO, logBuf);
    snprintf(logBuf, sizeof(logBuf), "Google Token: %s", GSheet.getTokenError(info).c_str());
    message_log(INFO, logBuf);
  }
  //else {
  //  snprintf(logBuf, sizeof(logBuf), "Google Token: type = %s, status = %s", GSheet.getTokenType(info).c_str(), GSheet.getTokenStatus(info).c_str());
  //  message_log(INFO, logBuf);
  //}
}
