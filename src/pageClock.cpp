// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "pageClock.h"
#include "display.h"
#include "pageDisplay.h"
#include "pageDisplayUtilities.h"
#include "fire.h"
#include "power.h"
#include "banner.h"
#include <Timezone.h>
#include <TFT_eSPI.h>
#include <WiFiMulti.h>
#include "Free_Fonts.h"
#include "Large_font_2.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_CLOCK_SPRITE_TIME_WIDTH       420
#define PAGE_CLOCK_SPRITE_TIME_HEIGHT      148
#define PAGE_CLOCK_SPRITE_DATE_WIDTH       480
#define PAGE_CLOCK_SPRITE_DATE_HEIGHT      25
#define PAGE_CLOCK_SPRITE_TIMEZONE_WIDTH   320
#define PAGE_CLOCK_SPRITE_TIMEZONE_HEIGHT  20
#define PAGE_CLOCK_SPRITE_BATTERY_WIDTH    DISPLAY_LCD_WIDTH
#define PAGE_CLOCK_SPRITE_BATTERY_HEIGHT   20
#define PAGE_CLOCK_SPRITE_ITEM_WIDTH       110
#define PAGE_CLOCK_SPRITE_ITEM_HEIGHT      DISPLAY_FONT_HEIGHT

#define PAGE_CLOCK_ITEM_WIDTH   110
#define PAGE_CLOCK_ITEM_HEIGHT  18
#define PAGE_CLOCK_TIME_X       ((DISPLAY_LCD_WIDTH - PAGE_CLOCK_SPRITE_TIME_WIDTH)/2)
#define PAGE_CLOCK_TIME_Y       30
#define PAGE_CLOCK_DATE_X       0
#define PAGE_CLOCK_DATE_Y       (PAGE_CLOCK_TIME_Y + PAGE_CLOCK_SPRITE_TIME_HEIGHT + 50)
#define PAGE_CLOCK_TIMEZONE_X   ((DISPLAY_LCD_WIDTH / 2) - (PAGE_CLOCK_SPRITE_TIMEZONE_WIDTH / 2))
#define PAGE_CLOCK_TIMEZONE_Y   (PAGE_CLOCK_DATE_Y + PAGE_CLOCK_SPRITE_DATE_HEIGHT + 10)
#define PAGE_CLOCK_LOCATION_X   0
#define PAGE_CLOCK_LOCATION_Y   (DISPLAY_LCD_HEIGHT - PAGE_CLOCK_ITEM_HEIGHT)
#define PAGE_CLOCK_WIFI_X       0
#define PAGE_CLOCK_WIFI_Y       (PAGE_CLOCK_LOCATION_Y - PAGE_CLOCK_ITEM_HEIGHT)
// Wi-Fi arcs, with the internet globe (Clock Master) to their right
#define PAGE_CLOCK_ICON_W       44
#define PAGE_CLOCK_WIFI_CX      (PAGE_CLOCK_WIFI_X + 12)
#define PAGE_CLOCK_WIFI_CY      (PAGE_CLOCK_WIFI_Y + 15)   // Centre of the dot
#define PAGE_CLOCK_GLOBE_CX     (PAGE_CLOCK_WIFI_X + 34)
#define PAGE_CLOCK_GLOBE_CY     (PAGE_CLOCK_WIFI_Y + 9)
#define PAGE_CLOCK_GLOBE_R      7
#define PAGE_CLOCK_BATTERY_X    0
#define PAGE_CLOCK_BATTERY_Y    (PAGE_CLOCK_DATE_Y - PAGE_CLOCK_SPRITE_DATE_HEIGHT - 7)

#define PAGE_CLOCK_FONT_TIME     Arial_Narrow_Bold100
#define PAGE_CLOCK_FONT_DATE     FSS12
#define PAGE_CLOCK_FONT_TIMEZONE FSS9
#define PAGE_CLOCK_FONT_BATTERY  DISPLAY_FONT
#define PAGE_CLOCK_FONT_ITEM     DISPLAY_FONT

#define PAGE_CLOCK_BANNER_X       (DISPLAY_LCD_WIDTH/2 - (BANNER_WIDTH/2))
#define PAGE_CLOCK_BANNER_Y       (PAGE_CLOCK_TIMEZONE_Y + 30)
#define PAGE_CLOCK_POWER_X        ((DISPLAY_LCD_WIDTH / 2) - (BANNER_WIDTH / 2))
#define PAGE_CLOCK_POWER_Y        (DISPLAY_LCD_HEIGHT - BANNER_HEIGHT + (DISPLAY_FONT_HEIGHT_FSS12 - DISPLAY_FONT_HEIGHT))

#define PAGE_CLOCK_BUTTON_BANNER_WIDTH   BANNER_WIDTH
#define PAGE_CLOCK_BUTTON_BANNER_HEIGHT  60
#define PAGE_CLOCK_BUTTON_BANNER_X       PAGE_CLOCK_BANNER_X
#define PAGE_CLOCK_BUTTON_BANNER_Y       PAGE_CLOCK_BANNER_Y


// ####################################################################################################
// Constants
// ####################################################################################################

const char *tzNameLong[]    = {"Greenich Mean Time",
                                "Eastern Standard Time",
                                "Atlantic Standard Time",
                                "Newfoundland Standard Time"
                              };

const char *tzNameLongDST[] = {"Greenich Mean Time",
                                "Eastern Daylight Time",
                                "Atlantic Daylight Time",
                                "Newfoundland Daylight Time"
                              };
const char batteryLowText[]   = "Clock Backup Battery Low - Replace CR2032";


// ####################################################################################################
// Global Variables
// ####################################################################################################


static TFT_eSprite clockSpriteTime     = TFT_eSprite(&tft);
static TFT_eSprite clockSpriteDate     = TFT_eSprite(&tft);
static TFT_eSprite clockSpriteTimezone = TFT_eSprite(&tft);
static TFT_eSprite clockSpriteBattery  = TFT_eSprite(&tft);
static TFT_eSprite clockSpriteItem     = TFT_eSprite(&tft);

static bool          clockBatteryLowDisplayed;
static uint8_t       clockDeviceLocationDisplayed;
static bool          clockDstDisplayed;
static uint8_t       clockTzIndexDisplayed;
static int           clockTmYearDisplayed;
static int           clockTmMonDisplayed;
static int           clockTmMdayDisplayed;
static int           clockTmHourDisplayed;
static int           clockTmMinDisplayed;
static int8_t        clockWifiLevelDisplayed;      // Arcs lit 0-3, -1 not connected
static bool          clockInternetDisplayed;
static int16_t       powerSystemDcSystemPowerDisplayed;
static float         powerSystemBatterySoCDisplayed;


// ####################################################################################################
// Configure Clock
// ####################################################################################################

void page_clock_configure(void) {

  clockSpriteTime.setColorDepth(1);
  clockSpriteTime.createSprite(PAGE_CLOCK_SPRITE_TIME_WIDTH, PAGE_CLOCK_SPRITE_TIME_HEIGHT);
  clockSpriteTime.setTextSize(1);
  clockSpriteTime.loadFont(PAGE_CLOCK_FONT_TIME);

  clockSpriteDate.setColorDepth(1);
  clockSpriteDate.createSprite(PAGE_CLOCK_SPRITE_DATE_WIDTH, PAGE_CLOCK_SPRITE_DATE_HEIGHT);
  clockSpriteDate.setFreeFont(PAGE_CLOCK_FONT_DATE);
  clockSpriteDate.setTextColor(TFT_WHITE);
  clockSpriteDate.setTextDatum(TC_DATUM);

  clockSpriteTimezone.setColorDepth(1);
  clockSpriteTimezone.createSprite(PAGE_CLOCK_SPRITE_TIMEZONE_WIDTH, PAGE_CLOCK_SPRITE_TIMEZONE_HEIGHT);
  clockSpriteTimezone.setFreeFont(PAGE_CLOCK_FONT_TIMEZONE);
  clockSpriteTimezone.setTextColor(TFT_WHITE);
  clockSpriteTimezone.setTextDatum(TC_DATUM);

  clockSpriteBattery.setColorDepth(1);
  clockSpriteBattery.createSprite(PAGE_CLOCK_SPRITE_BATTERY_WIDTH,PAGE_CLOCK_SPRITE_BATTERY_HEIGHT);
  clockSpriteBattery.setFreeFont(PAGE_CLOCK_FONT_BATTERY);
  clockSpriteBattery.setTextDatum(TC_DATUM);

  clockSpriteItem.setColorDepth(1);
  clockSpriteItem.createSprite(PAGE_CLOCK_SPRITE_ITEM_WIDTH,PAGE_CLOCK_SPRITE_ITEM_HEIGHT);
  clockSpriteItem.setFreeFont(PAGE_CLOCK_FONT_ITEM);
  clockSpriteItem.setTextColor(TFT_WHITE);
  clockSpriteItem.setTextDatum(TC_DATUM);
}


// ####################################################################################################
// Draw the time with the colon fixed at the centre
// ####################################################################################################

// Centring the whole string moves the colon, because its measured width depends on the shape of the
// last digit. Instead the colon is placed first and the digits are placed around it by their advance
// widths, which (unlike their ink widths) are the same for all ten digits of this font.
static void clock_draw_time(const char *hours, const char *minutes) {

  uint16_t colon;
  uint16_t zero;

  if (!clockSpriteTime.getUnicodeIndex(':', &colon) || !clockSpriteTime.getUnicodeIndex('0', &zero)) {
    return;
  }

  // Left edge of the colon's character cell, such that its dots are centred
  const int32_t colonX = (PAGE_CLOCK_SPRITE_TIME_WIDTH / 2) -
                         clockSpriteTime.gdX[colon] - (clockSpriteTime.gWidth[colon] / 2);
  const int32_t pairWidth = 2 * clockSpriteTime.gxAdvance[zero];

  clockSpriteTime.fillSprite(0);
  clockSpriteTime.setTextDatum(TL_DATUM);
  clockSpriteTime.drawString(hours,   colonX - pairWidth, 0);
  clockSpriteTime.drawString(":",     colonX, 0);
  clockSpriteTime.drawString(minutes, colonX + clockSpriteTime.gxAdvance[colon], 0);
  clockSpriteTime.setBitmapColor(TFT_WHITE, TFT_BLACK);
  clockSpriteTime.pushSprite(PAGE_CLOCK_TIME_X, PAGE_CLOCK_TIME_Y);

}


// ####################################################################################################
// Connectivity symbols
// ####################################################################################################

// Signal strength as the number of arcs, -1 when not connected
static int8_t clock_wifi_level(void) {

  if (WiFi.status() != WL_CONNECTED) {
    return -1;
  }
  int32_t rssi = WiFi.RSSI();
  return (rssi >= -60) ? 3 : (rssi >= -70) ? 2 : (rssi >= -80) ? 1 : 0;

}


static void clock_draw_connectivity(const int8_t level, const bool internet) {

  tft.fillRect(PAGE_CLOCK_WIFI_X, PAGE_CLOCK_WIFI_Y, PAGE_CLOCK_ICON_W, PAGE_CLOCK_ITEM_HEIGHT, TFT_BLACK);

  if (level < 0) {
    return;
  }

  // A dot with three arcs above it; those beyond the signal level are dim.
  // Angles are clockwise from 6 o'clock, so 135 to 225 is a quarter circle at the top
  tft.fillCircle(PAGE_CLOCK_WIFI_CX, PAGE_CLOCK_WIFI_CY, 2, TFT_WHITE);
  for (uint8_t arc = 1; arc <= 3; arc++) {
    int32_t radius = 1 + (arc * 4) + 1;                       // 6, 10, 14
    tft.drawArc(PAGE_CLOCK_WIFI_CX, PAGE_CLOCK_WIFI_CY, radius, radius - 2, 135, 225,
                (arc <= level) ? TFT_WHITE : TFT_DARKGREY, TFT_BLACK);
  }

  // Globe: outline, meridian and equator
  if (internet) {
    tft.drawCircle (PAGE_CLOCK_GLOBE_CX, PAGE_CLOCK_GLOBE_CY, PAGE_CLOCK_GLOBE_R, TFT_WHITE);
    tft.drawEllipse(PAGE_CLOCK_GLOBE_CX, PAGE_CLOCK_GLOBE_CY, 3, PAGE_CLOCK_GLOBE_R, TFT_WHITE);
    tft.drawFastHLine(PAGE_CLOCK_GLOBE_CX - PAGE_CLOCK_GLOBE_R, PAGE_CLOCK_GLOBE_CY,
                      (2 * PAGE_CLOCK_GLOBE_R) + 1, TFT_WHITE);
  }

}


// ####################################################################################################
// Display Page Clock
// ####################################################################################################

void display_page_clock(const bool newPage) {

  char         hourBuf[4];
  char         minuteBuf[4];
  char         dateBuf[DTTM_STR_SIZE];
  char         dateBufT[DTTM_STR_SIZE];
  time_t       timeGmt;
  time_t       timeLocal;
  tm          *timeInfoLocal;
  Timezone    *timeZonePtr;
  char         valueFormatted[LOG_BUF_LEN];

  if (newPage) {
    banner_initialise();
  }

  if (deviceDttm.dttmValid) {

    timeGmt  = rtcEsp.getEpoch();

    if (deviceDttm.dstSync == DST_SYNC_AUTO) {
      timeZonePtr = timezones[deviceDttm.tzIdx];
    }
    else {
      if (deviceDttm.dst) {
        timeZonePtr = timezonesDst[deviceDttm.tzIdx];
      }
      else {
        timeZonePtr = timezonesStd[deviceDttm.tzIdx];
      }
    }

    // Calculate time in local timezone including DST
    timeLocal = (*timeZonePtr).toLocal(timeGmt, &tcr);

    // Parse current date/time
    timeInfoLocal = gmtime(&timeLocal);

    if ((timeInfoLocal->tm_hour != clockTmHourDisplayed) ||
        (timeInfoLocal->tm_min  != clockTmMinDisplayed)  || newPage) {

      clockTmHourDisplayed = timeInfoLocal->tm_hour;
      clockTmMinDisplayed  = timeInfoLocal->tm_min;

      // Format time
      snprintf(hourBuf,   sizeof(hourBuf),   "%02d", clockTmHourDisplayed);
      snprintf(minuteBuf, sizeof(minuteBuf), "%02d", clockTmMinDisplayed);

      // Display time
      clock_draw_time(hourBuf, minuteBuf);

   }
  }
  else {
    if ((clockTmHourDisplayed != 99) || newPage) {
      clockTmHourDisplayed = 99;
      clock_draw_time("", "");   // Just the colon, in the same place
    }
  }

  if (deviceDttm.dttmValid) {

    if ((timeInfoLocal->tm_mday != clockTmMdayDisplayed) ||
        (timeInfoLocal->tm_mon  != clockTmMonDisplayed)  ||
        (timeInfoLocal->tm_year != clockTmYearDisplayed) || newPage) {

      clockTmMdayDisplayed = timeInfoLocal->tm_mday;
      clockTmMonDisplayed  = timeInfoLocal->tm_mon;
      clockTmYearDisplayed = timeInfoLocal->tm_year;

      // Format date
      strftime(dateBuf, sizeof(dateBuf), "%A %B ", timeInfoLocal);
      itoa(clockTmMdayDisplayed, dateBufT, 10);
      strcat(dateBuf, dateBufT);
      strftime(dateBufT, sizeof(dateBufT), ", %Y", timeInfoLocal);
      strcat(dateBuf, dateBufT);

      // Display date
      clockSpriteDate.fillSprite(0);
      clockSpriteDate.drawString(dateBuf, PAGE_CLOCK_SPRITE_DATE_WIDTH / 2, 0);
      clockSpriteDate.setBitmapColor(TFT_WHITE, TFT_BLACK);
      clockSpriteDate.pushSprite(PAGE_CLOCK_DATE_X, PAGE_CLOCK_DATE_Y);
    }

    // Display time zone, modified for daylight savings
    if ((deviceDttm.tzIdx != clockTzIndexDisplayed) || (deviceDttm.dst != clockDstDisplayed) || newPage) {

      clockTzIndexDisplayed = deviceDttm.tzIdx;
      clockDstDisplayed     = deviceDttm.dst;

      clockSpriteTimezone.fillSprite(0);
      if (deviceDttm.dstSync == DST_SYNC_AUTO) {
        if ((*timeZonePtr).locIsDST(timeLocal)) {
          clockSpriteTimezone.drawString(tzNameLongDST[deviceDttm.tzIdx], PAGE_CLOCK_SPRITE_TIMEZONE_WIDTH / 2, 0);
        }
        else {
          clockSpriteTimezone.drawString(tzNameLong[deviceDttm.tzIdx], PAGE_CLOCK_SPRITE_TIMEZONE_WIDTH / 2, 0);
        }
      }
      else {
        if (deviceDttm.dst) {
          clockSpriteTimezone.drawString(tzNameLongDST[deviceDttm.tzIdx], PAGE_CLOCK_SPRITE_TIMEZONE_WIDTH / 2, 0);
        }
        else {
          clockSpriteTimezone.drawString(tzNameLong[deviceDttm.tzIdx], PAGE_CLOCK_SPRITE_TIMEZONE_WIDTH / 2, 0);
        }
      }
      clockSpriteTimezone.setBitmapColor(TFT_WHITE, TFT_BLACK);
      clockSpriteTimezone.pushSprite(PAGE_CLOCK_TIMEZONE_X, PAGE_CLOCK_TIMEZONE_Y);
    }

  }

  // Display location
  if ((deviceLocation != clockDeviceLocationDisplayed) || newPage) {
    clockDeviceLocationDisplayed = deviceLocation;
    displayItem.setTextDatum(TL_DATUM);
    displayItem.fillSprite(0);
    displayItem.setFreeFont(DISPLAY_FONT);
    displayItem.drawString(locationName[deviceLocation], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_CLOCK_LOCATION_X, PAGE_CLOCK_LOCATION_Y);
  }

  // Display Wi-Fi signal and, on the Clock Master, internet connectivity
  int8_t wifiLevel = clock_wifi_level();
  bool   internet  = (clockMode == CLOCK_MASTER) && (wifiLevel >= 0) && internetConnected;
  if ((wifiLevel != clockWifiLevelDisplayed) || (internet != clockInternetDisplayed) || newPage) {
    clockWifiLevelDisplayed = wifiLevel;
    clockInternetDisplayed  = internet;
    clock_draw_connectivity(wifiLevel, internet);
  }

  if (newPage) {
    display_draw_button_menu_inactive();
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  // Low clock battery warning
  if ((clockBatteryLow != clockBatteryLowDisplayed) || newPage) {
    clockBatteryLowDisplayed = clockBatteryLow;
    clockSpriteBattery.fillSprite(0);
    if (clockBatteryLow) {
      clockSpriteBattery.drawString(batteryLowText, PAGE_CLOCK_SPRITE_BATTERY_WIDTH / 2, 0);
      clockSpriteBattery.setBitmapColor(TFT_ORANGE, TFT_BLACK);
    }
    clockSpriteBattery.pushSprite(PAGE_CLOCK_BATTERY_X, PAGE_CLOCK_BATTERY_Y);
  }

  banner_display(PAGE_CLOCK_BANNER_X, PAGE_CLOCK_BANNER_Y);

  if (bannerMode != BANNER_DEVICE_MODE_FIRE) {

    // Display power consumption
    if (powerCtx.active && (powerCtx.systemDcSystemPowerValid || powerCtx.systemBatterySoCValid)) {

      if ((powerCtx.systemDcSystemPower != powerSystemDcSystemPowerDisplayed) ||
          (powerCtx.systemBatterySoC    != powerSystemBatterySoCDisplayed)    ||
          (bannerMode                   == BANNER_MODE_POSTFIRE)              || newPage)  {
        bannerMode                        = BANNER_MODE_POWER;
        powerSystemDcSystemPowerDisplayed = powerCtx.systemDcSystemPower;
        powerSystemBatterySoCDisplayed    = powerCtx.systemBatterySoC;
        
        if (powerCtx.systemDcSystemPowerValid) {
          snprintf(valueFormatted, sizeof(valueFormatted), "Usage %dW", powerCtx.systemDcSystemPower);
        }
        else if (powerCtx.systemBatterySoCValid) {
          snprintf(valueFormatted, sizeof(valueFormatted), "Usage %dW, %5.1f%% SoC",
                   powerCtx.systemDcSystemPower, powerCtx.systemBatterySoC);
        }
        spriteBanner.fillSprite(0);
        spriteBanner.setTextDatum(TC_DATUM);
        spriteBanner.setFreeFont(DISPLAY_FONT);
        spriteBanner.drawString(valueFormatted, BANNER_WIDTH / 2, 0);
        spriteBanner.setBitmapColor(TFT_WHITE, TFT_BLACK);
        spriteBanner.pushSprite(PAGE_CLOCK_POWER_X, PAGE_CLOCK_POWER_Y);
      }
    }
  }

}  // page_clock


// ####################################################################################################
// Check for button touched - PAGE_CLOCK
// ####################################################################################################

void touch_page_clock(const uint32_t xS,const uint32_t yS) {

  // Hidden shortcut to fire page if fire banner being display; just in case folk hit the alarm message
  if (fireFault || fireAlarm) {
    if ((xS > PAGE_CLOCK_BUTTON_BANNER_X) && (xS < (PAGE_CLOCK_BUTTON_BANNER_X + PAGE_CLOCK_BUTTON_BANNER_WIDTH)) &&
        (yS > PAGE_CLOCK_BUTTON_BANNER_Y) && (yS < (PAGE_CLOCK_BUTTON_BANNER_Y + PAGE_CLOCK_BUTTON_BANNER_HEIGHT))) {
      message_log(INFO, "...Clock fire fault/alarm banner touched");
      displayPage = DISPLAY_PAGE_FIRE;
      return;
    }
  }

  // Hidden shortcut to power page if power banner being display; just in case folk hit the alarm message
  if (powerCtx.batteryLowVoltageAlarm || powerCtx.batteryLowSoCAlarm) {
    if ((xS > PAGE_CLOCK_BUTTON_BANNER_X) && (xS < (PAGE_CLOCK_BUTTON_BANNER_X + PAGE_CLOCK_BUTTON_BANNER_WIDTH)) &&
        (yS > PAGE_CLOCK_BUTTON_BANNER_Y) && (yS < (PAGE_CLOCK_BUTTON_BANNER_Y + PAGE_CLOCK_BUTTON_BANNER_HEIGHT))) {
      message_log(INFO, "...Clock power alarm banner touched");
      displayPage = DISPLAY_PAGE_POWER;
      return;
    }
  }

  return;

}
