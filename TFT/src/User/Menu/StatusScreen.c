#include "StatusScreen.h"
#include "includes.h"

#ifdef TFT70_V3_0
  #define KEY_DISABLE_STEPPERS  KEY_ICON_3
  #define KEY_FLOWMENU          (KEY_DISABLE_STEPPERS + 1)
  #define KEY_MAINMENU          (KEY_FLOWMENU + 1)
  #define SET_SPEEDMENUINDEX(x) setSpeedItemIndex(x)
#else
  #define KEY_DISABLE_STEPPERS  KEY_ICON_3
  #define KEY_MAINMENU          (KEY_DISABLE_STEPPERS + 1)
  #define SET_SPEEDMENUINDEX(x)
#endif

#ifdef PORTRAIT_MODE
  #define XYZ_STATUS "X:%.2f Y:%.2f Z:%.2f"
#else
  #define XYZ_STATUS "   X: %.2f   Y: %.2f   Z: %.2f   "
#endif

#define STATUS_UPDATE_INTERVAL 2000

// text position rectangles for Live icons
static const GUI_POINT ss_title_point   = {SS_ICON_WIDTH - BYTE_WIDTH / 2, SS_ICON_NAME_Y0};
static const GUI_POINT ss_val_point     = {SS_ICON_WIDTH / 2, SS_ICON_VAL_Y0};
#ifdef TFT70_V3_0
  static const GUI_POINT ss_val_point_2 = {SS_ICON_WIDTH / 2, SS_ICON_VAL_Y0_2};
#endif

// info box msg area
#ifdef PORTRAIT_MODE
  static const GUI_RECT msgRect = {START_X + 0.5 * ICON_WIDTH + 0 * SPACE_X + 2, ICON_START_Y + 0 * ICON_HEIGHT + 0 * SPACE_Y + STATUS_MSG_BODY_YOFFSET,
                                   START_X + 2.5 * ICON_WIDTH + 1 * SPACE_X - 2, ICON_START_Y + 1 * ICON_HEIGHT + 0 * SPACE_Y - STATUS_MSG_BODY_BOTTOM};

  static const GUI_RECT recGantry = {START_X - 3,                                SS_ICON_HEIGHT + ICON_START_Y + STATUS_GANTRY_YOFFSET,
                                     START_X + 3 + 3 * ICON_WIDTH + 2 * SPACE_X, ICON_HEIGHT + SPACE_Y + ICON_START_Y - STATUS_GANTRY_YOFFSET};
#else
  static const GUI_RECT msgRect = {START_X + 1 * ICON_WIDTH + 1 * SPACE_X + 2, ICON_START_Y + 1 * ICON_HEIGHT + 1 * SPACE_Y + STATUS_MSG_BODY_YOFFSET,
                                   START_X + 3 * ICON_WIDTH + 2 * SPACE_X - 2, ICON_START_Y + 2 * ICON_HEIGHT + 1 * SPACE_Y - STATUS_MSG_BODY_BOTTOM};

  static const GUI_RECT recGantry = {START_X,                                SS_ICON_HEIGHT + ICON_START_Y + STATUS_GANTRY_YOFFSET,
                                     START_X + 4 * ICON_WIDTH + 3 * SPACE_X, ICON_HEIGHT + SPACE_Y + ICON_START_Y - STATUS_GANTRY_YOFFSET};
#endif

static const MENUITEMS statusItems = {
  // title
  LABEL_READY,
  // icon                          label
  {
    {ICON_HOME,                    LABEL_HOME},
    {ICON_LOCALIZE,                LABEL_LOCALIZE},
    {ICON_MOVE,                    LABEL_MOVE},
    {ICON_DISABLE_STEPPERS,        LABEL_DISABLE_STEPPERS},
    #ifdef TFT70_V3_0
      {ICON_STATUS_FLOW,             LABEL_NULL},
      {ICON_MAINMENU,                LABEL_MAINMENU},
    #else
      {ICON_MAINMENU,                LABEL_MAINMENU},
      {ICON_NULL,                    LABEL_NULL},
    #endif
    {ICON_NULL,                    LABEL_NULL},
    {ICON_CARVING,                 LABEL_CARVING},
  }
};

#ifdef TFT70_V3_0
  static const char * const speedID[2] = SPEED_ID;
#endif

static int8_t lastConnectionStatus = -1;
static bool msgNeedRefresh = false;

static char msgTitle[20];
static char msgBody[MAX_MSG_LENGTH];

const GUI_RECT * statusGetMsgRect(void)
{
  return &msgRect;
}

void statusSetMsg(const char * title, const char * msg)
{
  strncpy_no_pad(msgTitle, title, sizeof(msgTitle));
  strncpy_no_pad(msgBody, msg, sizeof(msgBody));
  msgNeedRefresh = true;
}

void statusSetReady(void)
{
  strncpy_no_pad(msgTitle, textSelect(LABEL_STATUS), sizeof(msgTitle));

  if (infoHost.connected == false)
    strncpy_no_pad(msgBody, textSelect(LABEL_UNCONNECTED), sizeof(msgBody));
  else
    snprintf(msgBody, sizeof(msgBody), "%s %s", infoGetMachineType(), textSelect(LABEL_READY));

  msgNeedRefresh = true;
}

static void statusDraw(void)
{
  // icons and their values are updated one by one to reduce flicker/clipping
  char tempstr[45];
  LIVE_INFO lvIcon;

  lvIcon.enabled[0] = true;
  lvIcon.lines[0].h_align = RIGHT;
  lvIcon.lines[0].v_align = TOP;
  lvIcon.lines[0].pos = ss_title_point;
  lvIcon.lines[0].font = SS_ICON_TITLE_FONT_SIZE;
  lvIcon.lines[0].fn_color = SS_NAME_COLOR;
  lvIcon.lines[0].text_mode = GUI_TEXTMODE_TRANS;  // default value

  lvIcon.enabled[1] = true;
  lvIcon.lines[1].h_align = CENTER;
  lvIcon.lines[1].v_align = CENTER;
  lvIcon.lines[1].pos = ss_val_point;
  lvIcon.lines[1].font = SS_ICON_VAL_FONT_SIZE;
  lvIcon.lines[1].fn_color = SS_VAL_COLOR;
  lvIcon.lines[1].text_mode = GUI_TEXTMODE_TRANS;  // default value

  #ifndef TFT70_V3_0
    lvIcon.enabled[2] = false;
  #else
    lvIcon.enabled[2] = true;
    lvIcon.lines[2].h_align = CENTER;
    lvIcon.lines[2].v_align = CENTER;
    lvIcon.lines[2].pos = ss_val_point_2;
    lvIcon.lines[2].font = SS_ICON_VAL_FONT_SIZE_2;
    lvIcon.lines[2].fn_color = SS_VAL_COLOR_2;
    lvIcon.lines[2].text_mode = GUI_TEXTMODE_TRANS;  // default value
  #endif

  #ifdef TFT70_V3_0
    lvIcon.enabled[2] = false;
  #endif

  #ifdef TFT70_V3_0
    // FLOW
    lvIcon.iconIndex = ICON_STATUS_FLOW;
    lvIcon.lines[0].text = speedID[1];
    sprintf(tempstr, "%3d%%", speedGetCurrentPercent(1));
    lvIcon.lines[1].text = tempstr;

    showLiveInfo(4, &lvIcon, false);
  #endif

  sprintf(tempstr, XYZ_STATUS, coordinateGetAxisActual(X_AXIS), coordinateGetAxisActual(Y_AXIS), coordinateGetAxisActual(Z_AXIS));

  #ifdef PORTRAIT_MODE
    int paddingWidth = ((recGantry.x1 - recGantry.x0) - (strlen(tempstr) * BYTE_WIDTH)) / 2;

    GUI_SetColor(GANTRY_XYZ_BG_COLOR);
    GUI_FillRect(recGantry.x0, recGantry.y0, recGantry.x0 + paddingWidth, recGantry.y1);  // left padding
    GUI_FillRect(recGantry.x1 - paddingWidth, recGantry.y0, recGantry.x1, recGantry.y1);  // right padding
  #endif

  GUI_SetTextMode(GUI_TEXTMODE_NORMAL);
  GUI_SetColor(GANTRY_XYZ_FONT_COLOR);
  GUI_SetBkColor(GANTRY_XYZ_BG_COLOR);
  GUI_DispStringInPrect(&recGantry, (uint8_t *) tempstr);

  GUI_RestoreColorDefault();
}

static void statusDrawMsg(void)
{
  GUI_SetTextMode(GUI_TEXTMODE_TRANS);

  IMAGE_ReadDisplay(rect_of_keySS[KEY_INFOBOX].x0, rect_of_keySS[KEY_INFOBOX].y0, INFOBOX_ADDR);
  GUI_SetColor(INFOMSG_BG_COLOR);
  GUI_DispString(rect_of_keySS[KEY_INFOBOX].x0 + STATUS_MSG_ICON_XOFFSET,
                 rect_of_keySS[KEY_INFOBOX].y0 + STATUS_MSG_ICON_YOFFSET,
                 IconCharSelect(CHARICON_INFO));

  GUI_DispString(rect_of_keySS[KEY_INFOBOX].x0 + BYTE_HEIGHT + STATUS_MSG_TITLE_XOFFSET,
                 rect_of_keySS[KEY_INFOBOX].y0 + STATUS_MSG_ICON_YOFFSET,
                 (uint8_t *) msgTitle);

  GUI_SetBkColor(INFOMSG_BG_COLOR);
  GUI_FillPrect(&msgRect);
  Scroll_CreatePara(&scrollLine, (uint8_t *) msgBody, &msgRect);
  GUI_RestoreColorDefault();

  msgNeedRefresh = false;
}

static inline void statusScrollMsg(void)
{
  GUI_SetBkColor(INFOMSG_BG_COLOR);
  GUI_SetColor(INFOMSG_FONT_COLOR);
  Scroll_DispString(&scrollLine, CENTER);
  GUI_RestoreColorDefault();
}

static inline void statusCycleInfo(void)
{
  if (nextScreenUpdate(STATUS_UPDATE_INTERVAL))
  {
    statusDraw();

    // gcode queries must be call after drawStatus
    coordinateQuery(MS_TO_SEC(STATUS_UPDATE_INTERVAL));
    speedQuery();
    ctrlFanQuery();
  }
}

void menuStatus(void)
{
  KEY_VALUES key_num = KEY_IDLE;

  GUI_SetBkColor(infoSettings.bg_color);
  menuDrawPage(&statusItems);
  GUI_SetColor(GANTRY_XYZ_BG_COLOR);
  GUI_FillPrect(&recGantry);

  statusDraw();
  statusDrawMsg();

  while (MENU_IS(menuStatus))
  {
    if (infoHost.connected != lastConnectionStatus)
    {
      statusSetReady();
      lastConnectionStatus = infoHost.connected;
    }

    if (msgNeedRefresh)
      statusDrawMsg();

    statusScrollMsg();

    key_num = menuKeyGetValue();

    switch (key_num)
    {
      case KEY_ICON_0:
        OPEN_MENU(menuHome);
        break;

      case KEY_ICON_1:
        storeCmd("G92 X0Y0Z0\n");
        break;

      case KEY_ICON_2:
        OPEN_MENU(menuMove);
        break;

      case KEY_DISABLE_STEPPERS:
        storeCmd("M84\n");
        break;

      #ifdef TFT70_V3_0
        case KEY_FLOWMENU:
          SET_SPEEDMENUINDEX(1);

          OPEN_MENU(menuSpeed);
          break;
      #endif

      case KEY_MAINMENU:
        OPEN_MENU(menuMain);
        break;

      case KEY_ICON_7:
        OPEN_MENU(menuPrint);
        break;

      case KEY_INFOBOX:
        OPEN_MENU(menuNotification);
      default:
        break;
    }

    statusCycleInfo();

    loopProcess();
  }

  coordinateQueryTurnOff();  // disable position auto report, if any
}
