// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "pageDisplayUtilities.h"
#include "fire.h"
#include "pageDisplay.h"
#include "engine.h"
#include "pageConfigEngine.h"
#include "pageMenu.h"
#include <TFT_eSPI.h>

// ####################################################################################################
// Definitions
// ####################################################################################################


// ####################################################################################################
// Constants
// ####################################################################################################

static unsigned char configEngineBitmapDownArrow[] = {
 0x80,0x80,0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,
 0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,
 0xc0,0x81,0xc0,0x81,0xc1,0xc1,0xc3,0xe1,0xff,0xff,0xfe,0xbf,
 0xfc,0x9f,0xf8,0x8f,0xf0,0x87,0xe0,0x83,0xc0,0x81,0x80,0x80};

const unsigned char configEngineBitmapUpArrow[] = {
 0x80,0x80,0xc0,0x81,0xe0,0x83,0xf0,0x87,0xf8,0x8f,0xfc,0x9f,
 0xfe,0xbf,0xff,0xff,0xc3,0xe1,0xc1,0xc1,0xc0,0x81,0xc0,0x81,
 0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,
 0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,0xc0,0x81,0x80,0x80};
 
// ####################################################################################################
// Type Definitions
// ####################################################################################################


// ####################################################################################################
// External Global Variables
// ####################################################################################################


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void display_draw_button_raw(const char *text, const uint16_t x, const uint16_t y, const buttonState_t state,
                             const uint16_t h, const uint16_t w, const bool large);
void display_draw_button2_raw(const char *text1, const char *text2, const uint16_t x, const uint16_t y,
                              const buttonState_t state, const uint16_t h, const uint16_t w, const bool large);
void display_draw_button3_raw(const char *text1, const char *text2, const char *text3, const uint16_t x,
                              const uint16_t y,  const buttonState_t state, const uint16_t h, const uint16_t w, const bool large);
void display_draw_button_raw_colour (const char *text,  const uint16_t x,  const uint16_t y,
                                     const uint16_t h,  const uint16_t w,  const uint16_t colour, const bool large);
void display_draw_button2_raw_colour(const char *text1, const char *text2, const uint16_t x,      const uint16_t y,
                                     const uint16_t h,  const  uint16_t w, const uint16_t colour, const bool large);
void display_draw_button3_raw_colour(const char *text1, const char *text2, const char *text3,     const uint16_t x,
                                     const uint16_t y,  const uint16_t h,  const uint16_t w,      const uint16_t colour,
                                     const bool large);
void tab_draw(const uint16_t x1, const uint16_t x2, const uint16_t colour);
void tab_one_select(const bool select);
void tab_two_select(const bool select);
void tab_three_select(const bool select);


// ####################################################################################################
// Draw page header
// ####################################################################################################

void display_draw_header(const char *text) {

    tft.setTextDatum(TL_DATUM);
    tft.setFreeFont(DISPLAY_FONT_PAGE_HEADER);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString(text, DISPLAY_HEADER_X, DISPLAY_HEADER_Y);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawLine(DISPLAY_HEADER_LINE_START_X, DISPLAY_HEADER_LINE_Y, DISPLAY_HEADER_LINE_END_X, DISPLAY_HEADER_LINE_Y, TFT_WHITE);

}

// ####################################################################################################
// Draw button - Single Text Line
// ####################################################################################################

void display_draw_button(const char *text, const uint16_t x, const uint16_t y,const buttonState_t state) {

  display_draw_button_raw(text,x,y,state,DISPLAY_BUTTON_HEIGHT,DISPLAY_BUTTON_WIDTH,false);

}


// ####################################################################################################
// Draw button - Two Text Lines
// ####################################################################################################

void display_draw_button2(const char *text1, const char *text2, const uint16_t x,
                          const uint16_t y,  const buttonState_t state) {

  display_draw_button2_raw(text1,text2,x,y,state,DISPLAY_BUTTON_HEIGHT,DISPLAY_BUTTON_WIDTH,false);

}

// ####################################################################################################
// Draw button - Page - Single Text Line
// ####################################################################################################

void display_draw_button_page(const char *text, const uint16_t x, const uint16_t y,const buttonState_t state) {

  display_draw_button_raw(text,x,y,state,DISPLAY_BUTTON_MENU_HEIGHT,DISPLAY_BUTTON_MENU_WIDTH,true);

}


// ####################################################################################################
// Draw button - Page - Two Text Lines
// ####################################################################################################

void display_draw_button2_page(const char *text1, const char *text2, const uint16_t x, const uint16_t y,
                               const buttonState_t state) {

  display_draw_button2_raw(text1,text2,x,y,state,DISPLAY_BUTTON_MENU_HEIGHT,DISPLAY_BUTTON_MENU_WIDTH,true);

}


// ####################################################################################################
// Draw button - Page - Three Text Lines
// ####################################################################################################

void display_draw_button3_page(const char *text1, const char *text2, const char *text3,
                               const uint16_t x, const uint16_t y,const buttonState_t state) {

  display_draw_button3_raw(text1,text2,text3,x,y,state,DISPLAY_BUTTON_MENU_HEIGHT,DISPLAY_BUTTON_MENU_WIDTH,true);

}



// ####################################################################################################
// Draw button - Single Text Line
// ####################################################################################################

void display_draw_button_raw(const char *text, const uint16_t x, const uint16_t y, const buttonState_t state,
                             const uint16_t h, const uint16_t w, const bool large) {

  switch (state) {

    case BUTTON_STATE_INACTIVE:
      display_draw_button_raw_colour(text,x,y,h,w,TFT_WHITE,large);
      break;

    case BUTTON_STATE_ACTIVE:
      if (large) {
        displayMenu.fillSprite(1);
        displayMenu.fillRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 0);
        displayMenu.setTextDatum(MC_DATUM);
        displayMenu.drawString(text, w / 2, h / 2);
        displayMenu.setBitmapColor(TFT_BLACK, TFT_WHITE);
        displayMenu.pushSprite(x, y);
      }
      else {
        displayButton.fillSprite(1);
        displayButton.fillRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 0);
        displayButton.setTextDatum(MC_DATUM);
        displayButton.drawString(text, w / 2, h / 2);
        displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
        displayButton.pushSprite(x, y);
      }
      break;

    case BUTTON_STATE_GREY:
      display_draw_button_raw_colour(text,x,y,h,w,DISPLAY_BUTTON_COLOUR_GREY,large);
      break;

    case BUTTON_STATE_GREEN:
      display_draw_button_raw_colour(text,x,y,h,w,TFT_GREEN,large);
      break;

    case BUTTON_STATE_ORANGE:
      display_draw_button_raw_colour(text,x,y,h,w,TFT_ORANGE,large);
      break;

    case BUTTON_STATE_RED:
      display_draw_button_raw_colour(text,x,y,h,w,TFT_RED,large);
      break;

    default:
      message_log(WARN,"display_draw_button_raw, unexpected state");

  }

}


// ####################################################################################################
// Draw button - Two Text Lines
// ####################################################################################################

void display_draw_button2_raw(const char *text1, const char *text2, const uint16_t x, const uint16_t y,
                              const buttonState_t state, const uint16_t h, const uint16_t w, const bool large) {

  switch (state) {

    case BUTTON_STATE_INACTIVE:
      display_draw_button2_raw_colour(text1,text2,x,y,h,w,TFT_WHITE,large);
      break;

    case BUTTON_STATE_ACTIVE:
      if (large) {
        displayMenu.fillSprite(1);
        displayMenu.fillRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 0);
        displayMenu.setTextDatum(MC_DATUM);
        displayMenu.drawString(text1, w / 2, h / 2 - DISPLAY_LINE_INTERVAL / 2);
        displayMenu.drawString(text2, w / 2, h / 2 + DISPLAY_LINE_INTERVAL / 2);
        displayMenu.setBitmapColor(TFT_BLACK, TFT_WHITE);
        displayMenu.pushSprite(x, y);
      }
      else {
        displayButton.fillSprite(1);
        displayButton.fillRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 0);
        displayButton.setTextDatum(MC_DATUM);
        displayButton.drawString(text1, w / 2, h / 2 - DISPLAY_LINE_INTERVAL / 2);
        displayButton.drawString(text2, w / 2, h / 2 + DISPLAY_LINE_INTERVAL / 2);
        displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
        displayButton.pushSprite(x, y);
      }
      break;

    case BUTTON_STATE_GREY:
      display_draw_button2_raw_colour(text1,text2,x,y,h,w,DISPLAY_BUTTON_COLOUR_GREY,large);
      break;

    case BUTTON_STATE_GREEN:
       display_draw_button2_raw_colour(text1,text2,x,y,h,w,TFT_GREEN,large);
      break;

    case BUTTON_STATE_ORANGE:
      display_draw_button2_raw_colour(text1,text2,x,y,h,w,TFT_ORANGE,large);
      break;

    case BUTTON_STATE_RED:
      display_draw_button2_raw_colour(text1,text2,x,y,h,w,TFT_RED,large);
      break;

    default:
      message_log(WARN,"Button 2 lines text, unexpected state");

  }

}


// ####################################################################################################
// Draw button - Three Text Lines
// ####################################################################################################

void display_draw_button3_raw(const char *text1, const char *text2, const char *text3, const uint16_t x,
                              const uint16_t y,  const buttonState_t state, const uint16_t h, const uint16_t w, const bool large) {

  switch (state) {

    case BUTTON_STATE_INACTIVE:
      display_draw_button3_raw_colour(text1,text2,text3,x,y,h,w,TFT_WHITE,large);
      break;

    case BUTTON_STATE_ACTIVE:
      if (large) {
        displayMenu.fillSprite(1);
        displayMenu.fillRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 0);
        displayMenu.setTextDatum(MC_DATUM);
        displayMenu.drawString(text1, w / 2, h / 2 - DISPLAY_LINE_INTERVAL);
        displayMenu.drawString(text2, w / 2, h / 2);
        displayMenu.drawString(text3, w / 2, h / 2 + DISPLAY_LINE_INTERVAL);
        displayMenu.setBitmapColor(TFT_BLACK, TFT_WHITE);
        displayMenu.pushSprite(x, y);
      }
      else {
        displayButton.fillSprite(1);
        displayButton.fillRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 0);
        displayButton.setTextDatum(MC_DATUM);
        displayButton.drawString(text1, w / 2, h / 2 - DISPLAY_LINE_INTERVAL);
        displayButton.drawString(text2, w / 2, h / 2);
        displayButton.drawString(text3, w / 2, h / 2 + DISPLAY_LINE_INTERVAL);
        displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
        displayButton.pushSprite(x, y);
      }
      break;

    case BUTTON_STATE_GREY:
      display_draw_button3_raw_colour(text1,text2,text3,x,y,h,w,DISPLAY_BUTTON_COLOUR_GREY,large);
      break;

    case BUTTON_STATE_GREEN:
       display_draw_button3_raw_colour(text1,text2,text3,x,y,h,w,TFT_GREEN,large);
      break;

    case BUTTON_STATE_ORANGE:
      display_draw_button3_raw_colour(text1,text2,text3,x,y,h,w,TFT_ORANGE,large);
      break;

    case BUTTON_STATE_RED:
      display_draw_button3_raw_colour(text1,text2,text3,x,y,h,w,TFT_RED,large);
      break;

    default:
      message_log(WARN,"Button 3 lines text, unexpected state");

  }

}


// ####################################################################################################
// Draw button - Raw - Colour - Single Text Line
// ####################################################################################################

void display_draw_button_raw_colour(const char *text, const uint16_t x, const uint16_t y,
                                    const uint16_t h, const uint16_t w, const uint16_t colour, const bool large) {

  if (large) {
    displayMenu.fillSprite(0);
    displayMenu.drawRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 1);
    displayMenu.drawString(text, w / 2, h / 2);
    displayMenu.setBitmapColor(colour, TFT_BLACK);
    displayMenu.pushSprite(x, y);
  }
  else {
    displayButton.fillSprite(0);
    displayButton.drawRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 1);
    displayButton.drawString(text, w / 2, h / 2);
    displayButton.setBitmapColor(colour, TFT_BLACK);
    displayButton.pushSprite(x, y);
  }

}

// ####################################################################################################
// Draw button - Raw - Colour - Two Text Lines
// ####################################################################################################

void display_draw_button2_raw_colour(const char *text1, const char *text2, const uint16_t x, const uint16_t y,
                                     const uint16_t h,const  uint16_t w,const uint16_t colour,const bool large) {

  if (large) {
    displayMenu.fillSprite(0);
    displayMenu.drawRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 1);
    displayMenu.drawString(text1, w / 2, h / 2 - DISPLAY_LINE_INTERVAL / 2);
    displayMenu.drawString(text2, w / 2, h / 2 + DISPLAY_LINE_INTERVAL / 2);
    displayMenu.setBitmapColor(colour, TFT_BLACK);
    displayMenu.pushSprite(x, y);
  }
  else {
    displayButton.fillSprite(0);
    displayButton.drawRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 1);
    displayButton.drawString(text1, w / 2, h / 2 - DISPLAY_LINE_INTERVAL / 2);
    displayButton.drawString(text2, w / 2, h / 2 + DISPLAY_LINE_INTERVAL / 2);
    displayButton.setBitmapColor(colour, TFT_BLACK);
    displayButton.pushSprite(x, y);
  }

}


// ####################################################################################################
// Draw button - Raw - Colour - Three Text Lines
// ####################################################################################################

void display_draw_button3_raw_colour(const char *text1, const char *text2, const char *text3, const uint16_t x, const uint16_t y,
                                     const uint16_t h,const uint16_t w,const uint16_t colour,const bool large) {

  if (large) {
    displayMenu.fillSprite(0);
    displayMenu.drawRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 1);
    displayMenu.drawString(text1, w / 2, h / 2 - DISPLAY_LINE_INTERVAL);
    displayMenu.drawString(text2, w / 2, h / 2);
    displayMenu.drawString(text3, w / 2, h / 2 + DISPLAY_LINE_INTERVAL);
    displayMenu.setBitmapColor(colour, TFT_BLACK);
    displayMenu.pushSprite(x, y);
  }
  else {
    displayButton.fillSprite(0);
    displayButton.drawRoundRect(0, 0, w, h, DISPLAY_BUTTON_RADIUS, 1);
    displayButton.drawString(text1, w / 2, h / 2 - DISPLAY_LINE_INTERVAL);
    displayButton.drawString(text2, w / 2, h / 2);
    displayButton.drawString(text3, w / 2, h / 2 + DISPLAY_LINE_INTERVAL);
    displayButton.setBitmapColor(colour, TFT_BLACK);
    displayButton.pushSprite(x, y);
  }

}


// ####################################################################################################
// Draw tabs
// ####################################################################################################

void display_draw_tabs(const char *text1, const char *text2, const char *text3, const tabsButtonCount_t tabs) {

  tft.setFreeFont(DISPLAY_FONT);
  if (tabs == TABS_ONE_BUTTON) {
    tft.fillRect(DISPLAY_TAB_BKGRND_X,      DISPLAY_TAB_BKGRND_Y,
                 DISPLAY_TAB_BKGRND_WIDTH1, DISPLAY_TAB_BKGRND_HEIGHT, TFT_NAVY);
  }
  else {
    tft.fillRect(DISPLAY_TAB_BKGRND_X,      DISPLAY_TAB_BKGRND_Y,
                 DISPLAY_TAB_BKGRND_WIDTH2, DISPLAY_TAB_BKGRND_HEIGHT, TFT_NAVY);
  }
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(text1, DISPLAY_TAB_1_X, DISPLAY_TAB_Y);
  tft.drawString(text2, DISPLAY_TAB_2_X, DISPLAY_TAB_Y);
  tft.drawString(text3, DISPLAY_TAB_3_X, DISPLAY_TAB_Y);

}


// ####################################################################################################
// Table clear
// ####################################################################################################

void display_draw_tab_area_clear(void) {

  tft.fillRect(DISPLAY_TAB_AREA_START_X, DISPLAY_TAB_AREA_START_Y,
               DISPLAY_TAB_AREA_WIDTH,   DISPLAY_TAB_AREA_HEIGHT, TFT_BLACK);

}


// ####################################################################################################
// Draw menu button
// ####################################################################################################

void display_draw_button_menu_inactive(void) {

  display_draw_button(buttonMenuText,DISPLAY_BUTTON_MENU_X,DISPLAY_BUTTON_MENU_Y,BUTTON_STATE_INACTIVE);

}


// ####################################################################################################
// Draw menu button Active
// ####################################################################################################

void display_draw_button_menu_active(void) {

  if (!buttonActiveDisplay) {
    buttonActiveDisplay = true;
    display_draw_button(buttonMenuText,DISPLAY_BUTTON_MENU_X,DISPLAY_BUTTON_MENU_Y,BUTTON_STATE_ACTIVE);
  }
}


// ####################################################################################################
// Display configure button render
// ####################################################################################################

void display_config_button(const char *text, const uint16_t x, const uint16_t y, const buttonMode_t mode, const engineArrowMode_t arrowMode) {

  switch (mode) {

  case BUTTON_MODE_INACTIVE:
    displayButtonOption.fillSprite(0);
    displayButtonOption.drawRoundRect(0, 0, DISPLAY_CONFIG_BUTTON_WIDTH, DISPLAY_CONFIG_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
    switch (arrowMode) {
      case ARROW_MODE_NONE:
        displayButtonOption.drawString(text, DISPLAY_CONFIG_BUTTON_WIDTH / 2, (DISPLAY_CONFIG_BUTTON_HEIGHT / 2) - 2);
        break;
      case ARROW_MODE_UP:
        displayButtonOption.drawString(text, (DISPLAY_CONFIG_BUTTON_WIDTH / 2) + 11, DISPLAY_CONFIG_BUTTON_HEIGHT / 2);
        displayButtonOption.drawXBitmap(DISPLAY_CONFIG_ENGINE_ARROW_X, DISPLAY_CONFIG_ENGINE_ARROW_Y, configEngineBitmapUpArrow, 15, 24, 1);
        break;
      case ARROW_MODE_DOWN:
        displayButtonOption.drawString(text, (DISPLAY_CONFIG_BUTTON_WIDTH / 2) + 11, DISPLAY_CONFIG_BUTTON_HEIGHT / 2);
        displayButtonOption.drawXBitmap(DISPLAY_CONFIG_ENGINE_ARROW_X, DISPLAY_CONFIG_ENGINE_ARROW_Y, configEngineBitmapDownArrow, 15, 24, 1);
        break;
    }
    displayButtonOption.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayButtonOption.pushSprite(x, y);
    break;

  case BUTTON_MODE_ACTIVE:
    displayButtonOption.fillSprite(1);
    displayButtonOption.fillRoundRect(0, 0, DISPLAY_CONFIG_BUTTON_WIDTH, DISPLAY_CONFIG_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
    displayButtonOption.drawString(text, DISPLAY_CONFIG_BUTTON_WIDTH / 2, DISPLAY_CONFIG_BUTTON_HEIGHT / 2);
    displayButtonOption.setBitmapColor(TFT_BLACK, DISPLAY_BUTTON_COLOUR_ACTIVE);
    displayButtonOption.pushSprite(x, y);
    break;

  case BUTTON_MODE_GREY:
    displayButtonOption.fillSprite(0);
    displayButtonOption.drawRoundRect(0, 0, DISPLAY_CONFIG_BUTTON_WIDTH, DISPLAY_CONFIG_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
    displayButtonOption.drawString(text, DISPLAY_CONFIG_BUTTON_WIDTH / 2, DISPLAY_CONFIG_BUTTON_HEIGHT / 2);
    displayButtonOption.setBitmapColor(DISPLAY_BUTTON_COLOUR_GREY, TFT_BLACK);
    displayButtonOption.pushSprite(x, y);
    break;

  case BUTTON_MODE_GREYHIGHLIGHT:
    displayButtonOption.fillSprite(0);
    displayButtonOption.drawRoundRect(0, 0, DISPLAY_CONFIG_BUTTON_WIDTH, DISPLAY_CONFIG_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
    displayButtonOption.setBitmapColor(DISPLAY_BUTTON_COLOUR_GREY, TFT_BLACK);
    displayButtonOption.pushSprite(x, y);
    displayButtonOption.fillSprite(0);
    displayButtonOption.drawString(text, DISPLAY_CONFIG_BUTTON_WIDTH / 2, DISPLAY_CONFIG_BUTTON_HEIGHT / 2);
    displayButtonOption.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayButtonOption.pushSprite(x, y, TFT_BLACK);
    break;

  case BUTTON_MODE_PRESSED:
    break;
  }

}


// ####################################################################################################
// Display Config button active pulse
// ####################################################################################################

void display_config_button_pulse(const char *text, const uint16_t x, const uint16_t y, bool *flag) {

  if (*flag) {
    message_log(INFO,"active button");
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_config_button(text,x,y,BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      display_config_button(text,x,y,BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      *flag = false;
    }

  }

}


// ####################################################################################################
// Display Config Horizontal Label - Two Text Lines
// ####################################################################################################

void display_config_labelh2(const char *text1,const char *text2,const uint16_t x, const uint16_t y) {

  uint8_t i;

  tft.setTextDatum(MC_DATUM);
  tft.drawString(text1, x, y);
  tft.drawString(text2, x, y + DISPLAY_LINE_INTERVAL);

  for (i=0;i<3;i++) {
    tft.drawLine(x - DISPLAY_CONFIG_BUTTON_WIDTH, y + (DISPLAY_FONT_HEIGHT * 2) + i,
                 x + DISPLAY_CONFIG_BUTTON_WIDTH, y + (DISPLAY_FONT_HEIGHT * 2) + i, DISPLAY_TAB_SELECT_COLOUR);
  }

}


// ####################################################################################################
// Display Config Label - One Text Line
// ####################################################################################################

void display_config_label(const char *text,const uint16_t x, const uint16_t y) {

  uint8_t i;

  tft.setTextDatum(MC_DATUM);
  tft.drawString(text, x / 2, y + (DISPLAY_CONFIG_BUTTON_HEIGHT/2));

  for (i=0;i<3;i++) {
    tft.drawLine(x + i, y, x + i, y + DISPLAY_CONFIG_BUTTON_HEIGHT, DISPLAY_TAB_SELECT_COLOUR);
  }

}


// ####################################################################################################
// Display Config Label - Two Text Lines
// ####################################################################################################

void display_config_label2(const char *text1,const char *text2,const uint16_t x, const uint16_t y) {

  uint8_t i;

  tft.setTextDatum(MC_DATUM);
  tft.drawString(text1, x / 2, y + (DISPLAY_CONFIG_BUTTON_HEIGHT/2) - (DISPLAY_LINE_INTERVAL/2));
  tft.drawString(text2, x / 2, y + (DISPLAY_CONFIG_BUTTON_HEIGHT/2) + (DISPLAY_LINE_INTERVAL/2));

  for (i=0;i<3;i++) {
    tft.drawLine(x + i, y, x + i, y + DISPLAY_CONFIG_BUTTON_HEIGHT, DISPLAY_TAB_SELECT_COLOUR);
  }

}


// ####################################################################################################
// Render tab highlighting of selected tab
// ####################################################################################################

void tab_select_render(void) {

  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      tab_one_select(true);
      tab_two_select(false);
      tab_three_select(false);
      break;
    case DISPLAY_PAGE_TAB_TWO:
      tab_one_select(false);
      tab_two_select(true);
      tab_three_select(false);
      break;
    case DISPLAY_PAGE_TAB_THREE:
      tab_one_select(false);
      tab_two_select(false);
      tab_three_select(true);
      break;
  }
}


// ####################################################################################################
// Draw tab one
// ####################################################################################################

void tab_one_select(const bool select) {
  if (select) {
    tab_draw(DISPLAY_TAB_1_START_X,DISPLAY_TAB_1_END_X,DISPLAY_TAB_SELECT_COLOUR);
  }
  else {
    tab_draw(DISPLAY_TAB_1_START_X,DISPLAY_TAB_1_END_X,TFT_BLACK);
  }
}


// ####################################################################################################
// Draw tab two
// ####################################################################################################

void tab_two_select(const bool select) {
  if (select) {
    tab_draw(DISPLAY_TAB_2_START_X,DISPLAY_TAB_2_END_X,DISPLAY_TAB_SELECT_COLOUR);
  }
  else {
    tab_draw(DISPLAY_TAB_2_START_X,DISPLAY_TAB_2_END_X,TFT_BLACK);
  }
}


// ####################################################################################################
// Draw tab three
// ####################################################################################################

void tab_three_select(const bool select) {
  if (select) {
    tab_draw(DISPLAY_TAB_3_START_X,DISPLAY_TAB_3_END_X,DISPLAY_TAB_SELECT_COLOUR);
  }
  else {
    tab_draw(DISPLAY_TAB_3_START_X,DISPLAY_TAB_3_END_X,TFT_BLACK);
  }
}


// ####################################################################################################
// Draw tab
// ####################################################################################################

void tab_draw(const uint16_t x1, const uint16_t x2, const uint16_t colour) {
  uint8_t i;
  for (i=0;i<3;i++) {
      tft.drawLine(x1, DISPLAY_TAB_LINE_Y + i, x2, DISPLAY_TAB_LINE_Y + i, colour);
  }
}


// ####################################################################################################
// Display full brightness
// ####################################################################################################

void display_full_brightness(void) {

  displayBacklite = LCD_BACKLITE_MAXIMUM;
  ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

}


// ####################################################################################################
// Format a duration of seconds into hours/minutes/seconds
// ####################################################################################################

void display_format_seconds(const uint32_t totalSeconds, char *timeFormatted, const uint8_t sizeString) {

  uint8_t  timeSeconds;
  uint8_t  timeMinutes;
  uint16_t timeHours;

  timeMinutes = int((totalSeconds / 60) % 60);
  timeHours   = int((totalSeconds / (60 * 60)) % 60);
  timeSeconds = int(totalSeconds % 60);

  snprintf(timeFormatted, sizeString, "%02d:%02d:%02d", timeHours, timeMinutes, timeSeconds);

}