#include <string.h>
#include <stdio.h>
#include "./APP/app_task_display.h"
#include "./APP/app_event.h"
#include "./APP/app_config.h"
#include "./BSP/LCD/lcd.h"

#define APP_DISPLAY_CACHE_LINE_COUNT         8U
#define APP_DISPLAY_CACHE_TEXT_LEN           96U

typedef struct
{
    uint16_t margin_x;
    uint16_t title_y;
    uint16_t title_size;
    uint16_t status_y;
    uint16_t content_y;
    uint16_t text_size;
    uint16_t line_step;
    uint16_t footer_y;
    uint16_t footer_size;
    uint16_t content_width;
} AppDisplayLayout_t;

typedef struct
{
    char text[APP_DISPLAY_CACHE_LINE_COUNT][APP_DISPLAY_CACHE_TEXT_LEN];
    uint16_t color[APP_DISPLAY_CACHE_LINE_COUNT];
    uint8_t valid[APP_DISPLAY_CACHE_LINE_COUNT];
} AppDisplayCache_t;

static void App_DisplayGetLayout(AppDisplayLayout_t *layout)
{
    if (layout == NULL)
    {
        return;
    }

    if ((lcddev.width >= 480U) || (lcddev.height >= 480U))
    {
        layout->margin_x = 28U;
        layout->title_size = 32U;
        layout->text_size = 24U;
        layout->line_step = 34U;
        layout->footer_size = 20U;
    }
    else
    {
        layout->margin_x = 16U;
        layout->title_size = 24U;
        layout->text_size = 16U;
        layout->line_step = 24U;
        layout->footer_size = 16U;
    }

    layout->title_y = layout->margin_x;
    layout->status_y = (uint16_t)(layout->title_y + layout->title_size + layout->text_size + 16U);
    layout->content_y = (uint16_t)(layout->status_y + layout->line_step + 4U);
    layout->footer_y = (uint16_t)(lcddev.height - layout->footer_size * 2U - 16U);
    layout->content_width = (uint16_t)(lcddev.width - layout->margin_x * 2U);
}

static void App_DisplayClearLine(const AppDisplayLayout_t *layout, uint16_t y)
{
    uint16_t line_height;

    line_height = (uint16_t)(layout->text_size + 8U);
    lcd_fill(layout->margin_x,
             y,
             (uint16_t)(lcddev.width - layout->margin_x - 1U),
             (uint16_t)(y + line_height),
             WHITE);
}

static void App_DisplayInvalidateCache(AppDisplayCache_t *cache)
{
    if (cache == NULL)
    {
        return;
    }

    (void)memset(cache, 0, sizeof(*cache));
}

static void App_DisplayUpdateCachedLine(const AppDisplayLayout_t *layout,
                                        AppDisplayCache_t *cache,
                                        uint8_t slot_index,
                                        uint16_t y,
                                        const char *text,
                                        uint16_t color)
{
    if ((layout == NULL) || (cache == NULL) || (text == NULL) || (slot_index >= APP_DISPLAY_CACHE_LINE_COUNT))
    {
        return;
    }

    if ((cache->valid[slot_index] != 0U) &&
        (cache->color[slot_index] == color) &&
        (strcmp(cache->text[slot_index], text) == 0))
    {
        return;
    }

    App_DisplayClearLine(layout, y);
    lcd_show_string(layout->margin_x,
                    y,
                    layout->content_width,
                    (uint16_t)(layout->text_size + 8U),
                    layout->text_size,
                    (char *)text,
                    color);

    (void)snprintf(cache->text[slot_index], APP_DISPLAY_CACHE_TEXT_LEN, "%s", text);
    cache->color[slot_index] = color;
    cache->valid[slot_index] = 1U;
}

static void App_DisplayWriteLine(const AppDisplayLayout_t *layout,
                                 AppDisplayCache_t *cache,
                                 uint8_t line_index,
                                 const char *text,
                                 uint16_t color)
{
    uint16_t y;

    y = (uint16_t)(layout->content_y + (uint16_t)line_index * layout->line_step);
    App_DisplayUpdateCachedLine(layout, cache, (uint8_t)(line_index + 1U), y, text, color);
}

static const char *App_DisplayGetLightLevel(const EnvData_t *data)
{
    if (data->light >= 70.0f)
    {
        return "BRIGHT";
    }

    if (data->light >= 35.0f)
    {
        return "NORMAL";
    }

    return "DARK";
}

static const char *App_DisplayGetSensorNote(const EnvData_t *data)
{
    (void)data;
    return "MCU DIE TEMP";
}

static const char *App_DisplayGetAlarmReason(const EnvData_t *data)
{
    switch (data->alarm_reason)
    {
        case APP_ALARM_REASON_NONE:
            return "NONE";

        case APP_ALARM_REASON_MANUAL:
            return "MANUAL";

        case APP_ALARM_REASON_TEMP_HIGH:
            return "TEMP HIGH";

        case APP_ALARM_REASON_LIGHT_LOW:
            return "LIGHT LOW";

        case (APP_ALARM_REASON_MANUAL | APP_ALARM_REASON_TEMP_HIGH):
            return "MANUAL+TEMP";

        case (APP_ALARM_REASON_MANUAL | APP_ALARM_REASON_LIGHT_LOW):
            return "MANUAL+LIGHT";

        case (APP_ALARM_REASON_TEMP_HIGH | APP_ALARM_REASON_LIGHT_LOW):
            return "TEMP+LIGHT";

        case (APP_ALARM_REASON_MANUAL | APP_ALARM_REASON_TEMP_HIGH | APP_ALARM_REASON_LIGHT_LOW):
            return "MANUAL+T+L";

        default:
            return "UNKNOWN";
    }
}

static const char *App_DisplayGetMenuMode(const EnvData_t *data)
{
    return (data->menu_active != 0U) ? "EDIT" : "VIEW";
}

static const char *App_DisplayGetMenuItemName(const EnvData_t *data)
{
    switch (data->menu_item)
    {
        case APP_MENU_ITEM_LIGHT_LOW:
            return "LIGHT LOW";

        case APP_MENU_ITEM_TEMP_HIGH:
        default:
            return "TEMP HIGH";
    }
}

static void App_DisplayRenderFrame(const EnvData_t *data,
                                   const AppDisplayLayout_t *layout,
                                   AppDisplayCache_t *cache)
{
    uint8_t page;

    page = data->page;
    lcd_clear(WHITE);
    App_DisplayInvalidateCache(cache);
    lcd_show_string(layout->margin_x,
                    layout->title_y,
                    layout->content_width,
                    layout->title_size + 6U,
                    layout->title_size,
                    "Env Monitor F407",
                    RED);

    if (page == 0U)
    {
        lcd_show_string(layout->margin_x,
                        (uint16_t)(layout->title_y + layout->title_size + 2U),
                        layout->content_width,
                        layout->text_size + 6U,
                        layout->text_size,
                        "MCU Temp + Light",
                        BLUE);
    }
    else if (page == 1U)
    {
        lcd_show_string(layout->margin_x,
                        (uint16_t)(layout->title_y + layout->title_size + 2U),
                        layout->content_width,
                        layout->text_size + 6U,
                        layout->text_size,
                        "Temp Source",
                        BLUE);
    }
    else
    {
        lcd_show_string(layout->margin_x,
                        (uint16_t)(layout->title_y + layout->title_size + 2U),
                        layout->content_width,
                        layout->text_size + 6U,
                        layout->text_size,
                        "Config Menu",
                        BLUE);
    }

    App_DisplayClearLine(layout, layout->footer_y);
    App_DisplayClearLine(layout, (uint16_t)(layout->footer_y + layout->footer_size + 4U));

    if (page == APP_DISPLAY_PAGE_CONFIG)
    {
        if (data->menu_active != 0U)
        {
            if (lcddev.width >= 480U)
            {
                lcd_show_string(layout->margin_x,
                                layout->footer_y,
                                layout->content_width,
                                layout->footer_size + 4U,
                                layout->footer_size,
                                "CFG: KEY1 ITEM  KEY2 +  KEY0 -  WKUP SAVE",
                                GRAY);
            }
            else
            {
                lcd_show_string(layout->margin_x,
                                layout->footer_y,
                                layout->content_width,
                                layout->footer_size + 4U,
                                layout->footer_size,
                                "KEY1:ITEM  KEY2:+",
                                GRAY);
                lcd_show_string(layout->margin_x,
                                (uint16_t)(layout->footer_y + layout->footer_size + 4U),
                                layout->content_width,
                                layout->footer_size + 4U,
                                layout->footer_size,
                                "KEY0:-  WKUP:SAVE",
                                GRAY);
            }
        }
        else
        {
            if (lcddev.width >= 480U)
            {
                lcd_show_string(layout->margin_x,
                                layout->footer_y,
                                layout->content_width,
                                layout->footer_size + 4U,
                                layout->footer_size,
                                "PAGE2: KEY1 EDIT  KEY2 AUTO  KEY0 NEXT  WKUP HOME",
                                GRAY);
            }
            else
            {
                lcd_show_string(layout->margin_x,
                                layout->footer_y,
                                layout->content_width,
                                layout->footer_size + 4U,
                                layout->footer_size,
                                "KEY1:EDIT  KEY2:AUTO",
                                GRAY);
                lcd_show_string(layout->margin_x,
                                (uint16_t)(layout->footer_y + layout->footer_size + 4U),
                                layout->content_width,
                                layout->footer_size + 4U,
                                layout->footer_size,
                                "KEY0:NEXT  WKUP:HOME",
                                GRAY);
            }
        }
    }
    else
    {
        if (lcddev.width >= 480U)
        {
            lcd_show_string(layout->margin_x,
                            layout->footer_y,
                            layout->content_width,
                            layout->footer_size + 4U,
                            layout->footer_size,
                            "KEY0:NEXT  KEY1:MANUAL  KEY2:AUTO  WKUP:HOME",
                            GRAY);
        }
        else
        {
            lcd_show_string(layout->margin_x,
                            layout->footer_y,
                            layout->content_width,
                            layout->footer_size + 4U,
                            layout->footer_size,
                            "KEY0:NEXT  KEY1:MANUAL",
                            GRAY);
            lcd_show_string(layout->margin_x,
                            (uint16_t)(layout->footer_y + layout->footer_size + 4U),
                            layout->content_width,
                            layout->footer_size + 4U,
                            layout->footer_size,
                            "KEY2:AUTO  WKUP:HOME",
                            GRAY);
        }
    }
}

static void App_DisplayRenderHeader(const EnvData_t *data,
                                    const AppDisplayLayout_t *layout,
                                    AppDisplayCache_t *cache)
{
    char line_buf[96];

    snprintf(line_buf,
             sizeof(line_buf),
             "Alarm:%s  Manual:%s  Auto:%s",
             (data->alarm_flag != 0U) ? "ON" : "OFF",
             (data->alarm_manual != 0U) ? "ON" : "OFF",
             (data->alarm_auto_enable != 0U) ? "ON" : "OFF");
    App_DisplayUpdateCachedLine(layout, cache, 0U, layout->status_y, line_buf, BLUE);
}

static void App_DisplayRenderPage0(const EnvData_t *data,
                                   const AppDisplayLayout_t *layout,
                                   AppDisplayCache_t *cache)
{
    char line_buf[96];
    uint32_t uptime_s;

    App_DisplayWriteLine(layout, cache, 0U, "Page 0 : Temp/Light", RED);

    uptime_s = (uint32_t)((uint32_t)data->tick / (uint32_t)configTICK_RATE_HZ);
    snprintf(line_buf, sizeof(line_buf), "Uptime : %lu s", (unsigned long)uptime_s);
    App_DisplayWriteLine(layout, cache, 1U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Source : %s %s",
             env_bsp_get_sensor_name(data->sensor_type),
             (data->sensor_online != 0U) ? "ONLINE" : "OFFLINE");
    App_DisplayWriteLine(layout, cache, 2U, line_buf, BLACK);

    if (data->temperature_valid == 0U)
    {
        snprintf(line_buf, sizeof(line_buf), "Temp   : N/A");
    }
    else
    {
        snprintf(line_buf, sizeof(line_buf), "Temp   : %.1f C", data->temperature);
    }
    App_DisplayWriteLine(layout, cache, 3U, line_buf, BLACK);

    if (data->light_valid != 0U)
    {
        snprintf(line_buf,
                 sizeof(line_buf),
                 "Light  : %.0f %% %s",
                 data->light,
                 App_DisplayGetLightLevel(data));
    }
    else
    {
        snprintf(line_buf, sizeof(line_buf), "Light  : N/A");
    }
    App_DisplayWriteLine(layout, cache, 4U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Alarm  : %s",
             App_DisplayGetAlarmReason(data));
    App_DisplayWriteLine(layout, cache, 5U, line_buf, (data->alarm_flag != 0U) ? RED : BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Note   : %s",
             App_DisplayGetSensorNote(data));
    App_DisplayWriteLine(layout, cache, 6U, line_buf, BLACK);
}

static void App_DisplayRenderPage1(const EnvData_t *data,
                                   const AppDisplayLayout_t *layout,
                                   AppDisplayCache_t *cache)
{
    char line_buf[96];

    App_DisplayWriteLine(layout, cache, 0U, "Page 1 : Temp Source", RED);

    snprintf(line_buf,
             sizeof(line_buf),
             "Source  : %s",
             env_bsp_get_sensor_name(data->sensor_type));
    App_DisplayWriteLine(layout, cache, 1U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Status  : %s",
             (data->sensor_online != 0U) ? "ONLINE" : "OFFLINE");
    App_DisplayWriteLine(layout, cache, 2U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Temp OK : %s",
             (data->temperature_valid != 0U) ? "YES" : "NO");
    App_DisplayWriteLine(layout, cache, 3U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Light OK: %s",
             (data->light_valid != 0U) ? "YES" : "NO");
    App_DisplayWriteLine(layout, cache, 4U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Note    : %s",
             App_DisplayGetSensorNote(data));
    App_DisplayWriteLine(layout, cache, 5U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "AlarmMd : %s/%s",
             (data->alarm_auto_enable != 0U) ? "AUTO" : "MANUAL",
             (data->alarm_manual != 0U) ? "M-ON" : "M-OFF");
    App_DisplayWriteLine(layout, cache, 6U, line_buf, BLACK);
}

static void App_DisplayRenderPage2(const EnvData_t *data,
                                   const AppDisplayLayout_t *layout,
                                   AppDisplayCache_t *cache)
{
    char line_buf[96];
    uint16_t temp_color;
    uint16_t light_color;

    temp_color = ((data->menu_active != 0U) && (data->menu_item == APP_MENU_ITEM_TEMP_HIGH)) ? RED : BLACK;
    light_color = ((data->menu_active != 0U) && (data->menu_item == APP_MENU_ITEM_LIGHT_LOW)) ? RED : BLACK;

    App_DisplayWriteLine(layout, cache, 0U, "Page 2 : Config Menu", RED);

    snprintf(line_buf,
             sizeof(line_buf),
             "Screen  : %u x %u",
             lcddev.width,
             lcddev.height);
    App_DisplayWriteLine(layout, cache, 1U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "T High  : %.1f C",
             data->alarm_temp_high_c);
    App_DisplayWriteLine(layout, cache, 2U, line_buf, temp_color);

    snprintf(line_buf,
             sizeof(line_buf),
             "L Low   : %.0f %%",
             data->alarm_light_low_percent);
    App_DisplayWriteLine(layout, cache, 3U, line_buf, light_color);

    snprintf(line_buf,
             sizeof(line_buf),
             "Mode    : %s",
             App_DisplayGetMenuMode(data));
    App_DisplayWriteLine(layout, cache, 4U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Target  : %s",
             App_DisplayGetMenuItemName(data));
    App_DisplayWriteLine(layout, cache, 5U, line_buf, BLACK);

    snprintf(line_buf,
             sizeof(line_buf),
             "Apply   : flash save");
    App_DisplayWriteLine(layout, cache, 6U, line_buf, BLACK);
}

static void App_DisplayRender(const EnvData_t *data,
                              uint8_t *last_page,
                              uint8_t *last_menu_active,
                              AppDisplayLayout_t *layout,
                              AppDisplayCache_t *cache)
{
    if (((*last_page) != data->page) ||
        ((data->page == APP_DISPLAY_PAGE_CONFIG) && ((*last_menu_active) != data->menu_active)))
    {
        App_DisplayRenderFrame(data, layout, cache);
        *last_page = data->page;
        *last_menu_active = data->menu_active;
    }

    App_DisplayRenderHeader(data, layout, cache);

    if (data->page == 0U)
    {
        App_DisplayRenderPage0(data, layout, cache);
    }
    else if (data->page == 1U)
    {
        App_DisplayRenderPage1(data, layout, cache);
    }
    else
    {
        App_DisplayRenderPage2(data, layout, cache);
    }
}

void App_TaskDisplay(void *pv_parameters)
{
    EnvData_t recv_data;
    uint8_t last_page = 0xFFU;
    uint8_t last_menu_active = 0xFFU;
    AppDisplayLayout_t layout;
    AppDisplayCache_t cache;

    (void)pv_parameters;

    lcd_clear(WHITE);
    App_DisplayGetLayout(&layout);
    App_DisplayInvalidateCache(&cache);

    while (1)
    {
        if (xQueueReceive(g_xQueueSensorToDisplay, &recv_data, portMAX_DELAY) == pdTRUE)
        {
            App_DisplayRender(&recv_data, &last_page, &last_menu_active, &layout, &cache);
        }
    }
}
