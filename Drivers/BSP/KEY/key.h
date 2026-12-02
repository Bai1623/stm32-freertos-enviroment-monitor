#ifndef __KEY_H
#define __KEY_H

#include "./SYSTEM/sys/sys.h"

typedef enum
{
    KEY_EVENT_NONE = 0,
    KEY_EVENT_KEY0_PRESS,
    KEY_EVENT_KEY1_PRESS,
    KEY_EVENT_KEY2_PRESS,
    KEY_EVENT_WKUP_PRESS
} KeyEvent_t;

void key_init(void);
KeyEvent_t key_get_pending_event(void);
void key_set_pending_event(KeyEvent_t key_event);
void key_set_pending_event_from_isr(KeyEvent_t key_event);
uint8_t key_is_event_active(KeyEvent_t key_event);

#endif
