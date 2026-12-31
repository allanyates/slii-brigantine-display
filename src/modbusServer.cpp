// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h" 
#include "modbusServer.h"
#include <WiFi.h>
#include <ArduinoModbus.h>


// ####################################################################################################
// Definitions
// ####################################################################################################


// ####################################################################################################
// Constants
// ####################################################################################################


// ####################################################################################################
// Type Definitions
// ####################################################################################################

// ####################################################################################################
// Global Variables
// ####################################################################################################

WiFiServer      wifiServer(502);
bool            modbusClientConnected;
ModbusTCPServer modbusTCPServer;
WiFiClient      wifiClient;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################


// ####################################################################################################
// Configure Modbus TCP server
// ####################################################################################################

void modbus_server_configure(void) {

  message_log(INFO,"Configure Modbus TCP server...");

  wifiServer.begin();

  if (!modbusTCPServer.begin(wifiServer)) {
    message_log(WARN,"Failed to start Modbus TCP Server");
    return;
  }

  // Configure holding registers for station temperature/humidity
  // Reaings are signed 16 bit integers
  //  0 - PO's Mess Temperature
  //  1 - POs's Mess Humidity
  //  2 - Midship Mess Temperature
  //  3 - Midship Mess Humidity
  //  4 - Wardroom Temperature
  //  5 - Wardroom Humidity
  //  6 - Captain's Cabin Temperature
  //  7 - Captain's Cabin Humidity
  //  8 - Engine Room Temperature
  //  9 - Engine Room Humidity
  // 10 - Deck House Temperature
  // 11 - Deck House Humidity

  modbusTCPServer.configureHoldingRegisters(0,12);

}


// ####################################################################################################
//  Modbus TCP server
// ####################################################################################################

void modbus_server_respond(void) {

  char logBuf[LOG_BUF_LEN];

  if (modbusClientConnected) {

    if (wifiClient.connected()) {
      modbusTCPServer.poll();
    }
    else {
      wifiClient.stop();
      modbusClientConnected = false;
      message_log(INFO,"Client disconnected from local modbus server");
    }

  }
  else {

    wifiClient = wifiServer.accept();

    if (wifiClient) {

      snprintf(logBuf,sizeof(logBuf),"Client %s connected to local Modbus server",wifiClient.remoteIP().toString().c_str());
      message_log(INFO,logBuf);

      modbusTCPServer.accept(wifiClient);
      modbusClientConnected = true;

    }

  }

}
