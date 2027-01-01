// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_H
#define DISPLAY_H

// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include <TFT_eSPI.h>
#include "Free_Fonts.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define DISPLAY_LCD_WIDTH                  480
#define DISPLAY_LCD_HEIGHT                 320

#define DISPLAY_TIME_CORNER_WIDTH          60
#define DISPLAY_TIME_CORNER_X              (DISPLAY_LCD_WIDTH - DISPLAY_TIME_CORNER_WIDTH)
#define DISPLAY_TIME_CORNER_Y              0

#define DISPLAY_BUTTON_SPACING             10
#define BUTTON_SPACING                      DISPLAY_BUTTON_SPACING
#define DISPLAY_BUTTON_RADIUS              5
#define DISPLAY_BUTTON_WIDTH               70
#define DISPLAY_BUTTON_HEIGHT              60

#define DISPLAY_BUTTON_MENU_X              (DISPLAY_LCD_WIDTH  - DISPLAY_BUTTON_WIDTH)
#define DISPLAY_BUTTON_MENU_Y              (DISPLAY_LCD_HEIGHT - DISPLAY_BUTTON_HEIGHT)

#define DISPLAY_BUTTON_SAVE_X              (DISPLAY_LCD_WIDTH  - (2 * DISPLAY_BUTTON_WIDTH) - DISPLAY_BUTTON_SPACING)
#define DISPLAY_BUTTON_SAVE_Y              DISPLAY_BUTTON_MENU_Y

#define DISPLAY_HEADER_X_INTERVAL          10
#define DISPLAY_LINE_INTERVAL              22

#define DISPLAY_HEADER_X                   0
#define DISPLAY_HEADER_Y                   0

#define DISPLAY_HEADER_LINE_START_X        0
#define DISPLAY_HEADER_LINE_END_X          DISPLAY_LCD_WIDTH
#define DISPLAY_HEADER_LINE_Y              25
#define DISPLAY_HEADER_LINE_SPACE_BELOW    5

#define DISPLAY_BUTTON_FEEDBACK_DELAY_MS   200
#define DISPLAY_BUTTON_COLOUR_ACTIVE       TFT_GREEN
#define DISPLAY_BUTTON_COLOUR_GREY         TFT_DARKGREY

#define DISPLAY_TAB_SPACING                30
#define DISPLAY_TAB_WIDTH                  85
#define DISPLAY_TAB_SELECT_COLOUR          TFT_GOLD
#define DISPLAY_TAB_START_Y                (DISPLAY_HEADER_LINE_Y + 1)
#define DISPLAY_TAB_END_X                  DISPLAY_LCD_WIDTH
#define DISPLAY_TAB_END_Y                  (DISPLAY_LCD_HEIGHT - DISPLAY_BUTTON_HEIGHT - 1)
#define DISPLAY_TAB_LINE_Y                 DISPLAY_TAB_END_Y
#define DISPLAY_TAB_Y                      (DISPLAY_TAB_LINE_Y + (DISPLAY_BUTTON_HEIGHT / 2))
#define DISPLAY_TAB_1_START_X              0
#define DISPLAY_TAB_1_START_Y              (DISPLAY_TAB_END_Y + 1)
#define DISPLAY_TAB_1_END_X                (DISPLAY_TAB_1_START_X + DISPLAY_TAB_WIDTH)
#define DISPLAY_TAB_1_END_Y                (DISPLAY_TAB_1_START_Y + DISPLAY_BUTTON_HEIGHT)
#define DISPLAY_TAB_1_X                    (DISPLAY_TAB_1_START_X + (DISPLAY_TAB_WIDTH / 2))
#define DISPLAY_TAB_2_START_X              (DISPLAY_TAB_1_END_X   + DISPLAY_TAB_SPACING)
#define DISPLAY_TAB_2_START_Y              (DISPLAY_TAB_1_START_Y)
#define DISPLAY_TAB_2_END_X                (DISPLAY_TAB_2_START_X + DISPLAY_TAB_WIDTH)
#define DISPLAY_TAB_2_END_Y                (DISPLAY_TAB_1_END_Y)
#define DISPLAY_TAB_2_X                    (DISPLAY_TAB_2_START_X + (DISPLAY_TAB_WIDTH / 2))
#define DISPLAY_TAB_3_START_X              (DISPLAY_TAB_2_END_X   + DISPLAY_TAB_SPACING)
#define DISPLAY_TAB_3_START_Y              DISPLAY_TAB_1_START_Y
#define DISPLAY_TAB_3_END_X                (DISPLAY_TAB_3_START_X + DISPLAY_TAB_WIDTH)
#define DISPLAY_TAB_3_END_Y                DISPLAY_TAB_1_END_Y
#define DISPLAY_TAB_3_X                    (DISPLAY_TAB_3_START_X + (DISPLAY_TAB_WIDTH / 2))
#define DISPLAY_TAB_BKGRND_X               0
#define DISPLAY_TAB_BKGRND_Y               (DISPLAY_LCD_HEIGHT - DISPLAY_BUTTON_HEIGHT + 2)
#define DISPLAY_TAB_BKGRND_WIDTH1          (DISPLAY_BUTTON_MENU_X - 1)
#define DISPLAY_TAB_BKGRND_WIDTH2          (DISPLAY_BUTTON_SAVE_X - 1)
#define DISPLAY_TAB_BKGRND_HEIGHT          (DISPLAY_BUTTON_HEIGHT - 3)

#define DISPLAY_TAB_AREA_WIDTH             (DISPLAY_LCD_WIDTH)
#define DISPLAY_TAB_AREA_HEIGHT            (DISPLAY_TAB_END_Y - DISPLAY_TAB_START_Y - 1)
#define DISPLAY_TAB_AREA_START_X           0
#define DISPLAY_TAB_AREA_START_Y           (DISPLAY_HEADER_LINE_Y + 1)

#define DISPLAY_CONFIG_BUTTON_SPACING_X    DISPLAY_BUTTON_SPACING
#define DISPLAY_CONFIG_BUTTON_SPACING_Y    15
#define DISPLAY_CONFIG_BUTTON_WIDTH        80
#define DISPLAY_CONFIG_BUTTON_HEIGHT       40
#define DISPLAY_CONFIG_LINE_START_X        80
#define DISPLAY_CONFIG_BUTTON_1_X          (DISPLAY_CONFIG_LINE_START_X + 10)
#define DISPLAY_CONFIG_BUTTON_2_X          (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH  + DISPLAY_CONFIG_BUTTON_SPACING_X)
#define DISPLAY_CONFIG_BUTTON_3_X          (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH  + DISPLAY_CONFIG_BUTTON_SPACING_X)
#define DISPLAY_CONFIG_BUTTON_4_X          (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH  + DISPLAY_CONFIG_BUTTON_SPACING_X)
#define DISPLAY_CONFIG_OPT_1_Y             (DISPLAY_HEADER_LINE_Y     + 10)
#define DISPLAY_CONFIG_OPT_2_Y             (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT + DISPLAY_CONFIG_BUTTON_SPACING_Y)
#define DISPLAY_CONFIG_OPT_3_Y             (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT + DISPLAY_CONFIG_BUTTON_SPACING_Y)
#define DISPLAY_CONFIG_OPT_4_Y             (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT + DISPLAY_CONFIG_BUTTON_SPACING_Y)

#define DISPLAY_FONT                       FSS9
#define DISPLAY_FONT_PAGE_HEADER           FSS12
#define DISPLAY_FONT_TIME_CORNER           FSS12
#define DISPLAY_FONT_HEIGHT                18      // FSS9
#define DISPLAY_FONT_HEIGHT_FSS12          22
#define DISPLAY_LINE_0_Y                   0
#define DISPLAY_LINE_1_Y                   DISPLAY_LINE_0_Y + DISPLAY_LINE_INTERVAL + 7
#define DISPLAY_SEPARATOR_Y                DISPLAY_LINE_1_Y + DISPLAY_LINE_INTERVAL - 1
#define DISPLAY_LINE_2_Y                   DISPLAY_SEPARATOR_Y + 7
#define DISPLAY_BITMAP_CHECKMARK_WIDTH     16
#define DISPLAY_BITMAP_CHECKMARK_HEIGHT    16
#define DISPLAY_SPRITE_DELTA_Y             1
#define DISPLAY_VALUE_WIDTH                110
#define DISPLAY_CONFIG_LINE_COLOUR         TFT_GOLD
#define DISPLAY_VALUE_LENGTH               30

#define DISPLAY_BITMAP_CHECKMARK_WIDTH     16
#define DISPLAY_BITMAP_CHECKMARK_HEIGHT    16

#define DISPLAY_BUTTON_MENU_WIDTH          100
#define DISPLAY_BUTTON_MENU_HEIGHT         70

#define DISPLAY_BUTTON_MENU_ROW_1_Y        (DISPLAY_LCD_HEIGHT  - (3*DISPLAY_BUTTON_MENU_HEIGHT) - (2*DISPLAY_BUTTON_SPACING))
#define DISPLAY_BUTTON_MENU_ROW_2_Y        (DISPLAY_LCD_HEIGHT  - (2*DISPLAY_BUTTON_MENU_HEIGHT) - (1*DISPLAY_BUTTON_SPACING))
#define DISPLAY_BUTTON_MENU_ROW_3_Y        (DISPLAY_LCD_HEIGHT  - (1*DISPLAY_BUTTON_MENU_HEIGHT))
#define DISPLAY_BUTTON_MENU_COL_1_X        (DISPLAY_LCD_WIDTH/2 - (DISPLAY_BUTTON_SPACING/2)     - (2*DISPLAY_BUTTON_MENU_WIDTH) - (1*DISPLAY_BUTTON_SPACING))
#define DISPLAY_BUTTON_MENU_COL_2_X        (DISPLAY_LCD_WIDTH/2 - (DISPLAY_BUTTON_SPACING/2)     - (1*DISPLAY_BUTTON_MENU_WIDTH))
#define DISPLAY_BUTTON_MENU_COL_3_X        (DISPLAY_LCD_WIDTH/2 + (DISPLAY_BUTTON_SPACING/2))
#define DISPLAY_BUTTON_MENU_COL_4_X        (DISPLAY_LCD_WIDTH/2 + (DISPLAY_BUTTON_SPACING/2)     + (1*DISPLAY_BUTTON_MENU_WIDTH) + (1*DISPLAY_BUTTON_SPACING))

#define DISPLAY_BUTTON_MENU_1_X             DISPLAY_BUTTON_MENU_COL_1_X
#define DISPLAY_BUTTON_MENU_1_Y             DISPLAY_BUTTON_MENU_ROW_1_Y
#define DISPLAY_BUTTON_MENU_2_X             DISPLAY_BUTTON_MENU_COL_2_X
#define DISPLAY_BUTTON_MENU_2_Y             DISPLAY_BUTTON_MENU_ROW_1_Y
#define DISPLAY_BUTTON_MENU_3_X             DISPLAY_BUTTON_MENU_COL_3_X
#define DISPLAY_BUTTON_MENU_3_Y             DISPLAY_BUTTON_MENU_ROW_1_Y
#define DISPLAY_BUTTON_MENU_4_X             DISPLAY_BUTTON_MENU_COL_4_X
#define DISPLAY_BUTTON_MENU_4_Y             DISPLAY_BUTTON_MENU_ROW_1_Y
#define DISPLAY_BUTTON_MENU_5_X             DISPLAY_BUTTON_MENU_COL_1_X
#define DISPLAY_BUTTON_MENU_5_Y             DISPLAY_BUTTON_MENU_ROW_2_Y
#define DISPLAY_BUTTON_MENU_6_X             DISPLAY_BUTTON_MENU_COL_2_X
#define DISPLAY_BUTTON_MENU_6_Y             DISPLAY_BUTTON_MENU_ROW_2_Y
#define DISPLAY_BUTTON_MENU_7_X             DISPLAY_BUTTON_MENU_COL_3_X
#define DISPLAY_BUTTON_MENU_7_Y             DISPLAY_BUTTON_MENU_ROW_2_Y
#define DISPLAY_BUTTON_MENU_8_X             DISPLAY_BUTTON_MENU_COL_4_X
#define DISPLAY_BUTTON_MENU_8_Y             DISPLAY_BUTTON_MENU_ROW_2_Y
#define DISPLAY_BUTTON_MENU_9_X             DISPLAY_BUTTON_MENU_COL_1_X
#define DISPLAY_BUTTON_MENU_9_Y             DISPLAY_BUTTON_MENU_ROW_3_Y
#define DISPLAY_BUTTON_MENU_10_X            DISPLAY_BUTTON_MENU_COL_2_X
#define DISPLAY_BUTTON_MENU_10_Y            DISPLAY_BUTTON_MENU_ROW_3_Y
#define DISPLAY_BUTTON_MENU_11_X            DISPLAY_BUTTON_MENU_COL_3_X
#define DISPLAY_BUTTON_MENU_11_Y            DISPLAY_BUTTON_MENU_ROW_3_Y
#define DISPLAY_BUTTON_MENU_12_X            DISPLAY_BUTTON_MENU_COL_4_X
#define DISPLAY_BUTTON_MENU_12_Y            DISPLAY_BUTTON_MENU_ROW_3_Y

#define DISPLAY_CONTROLLER_STATUS_Y         DISPLAY_LCD_HEIGHT - DISPLAY_FONT_HEIGHT
#define DISPLAY_STATUS_VALUE_OFFSET_Y       1
#define DISPLAY_CONTROLLER_STATUS_VAL_Y     DISPLAY_CONTROLLER_STATUS_Y + DISPLAY_STATUS_VALUE_OFFSET_Y


// ####################################################################################################
// Constants
// ####################################################################################################

const char displayValueDash[]     = "-";
const char displayValueOpen[]     = "Open";
const char displayButtonAck[]     = "Ack";
const char displayValueFault[]    = "Fault";
const char displayValueNone[]     = "None";
const char displayValueOnline[]   = "Online";
const char displayValueOffline[]  = "Offline";

const char displayButtonSave[]    = "Save";
const char displayButtonReset[]   = "Reset";
const char displayButtonMenu[]    = "Menu";


// ####################################################################################################
// External Global Variables
// ####################################################################################################

extern TaskHandle_t displayPageTaskHndl;
extern TFT_eSprite  displayMenu;
extern TFT_eSprite  displayButton;
extern TFT_eSprite  displayTimeCorner;
extern TFT_eSprite  displayItemShort;
extern TFT_eSprite  displayItem;
extern bool         forceClockDisplay;
extern bool         displayPageTaskCreated;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void display_page_configure  (void);
void display_page_task_create(void);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif