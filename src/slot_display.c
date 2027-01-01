/* Right half: shows the active Bluetooth slot under the status line. */

#define DT_DRV_COMPAT avei_behavior_slot_info

#include <stdio.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/byteorder.h>
#include <lvgl.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/split_peripheral_status_changed.h>

#include "slot_info.h"

static const char *const profile_names[] = {
    CONFIG_PROFILE_NAME_1, CONFIG_PROFILE_NAME_2, CONFIG_PROFILE_NAME_3,
    CONFIG_PROFILE_NAME_4, CONFIG_PROFILE_NAME_5,
};

struct slot_state {
    bool known;
    uint32_t param1;
    uint32_t param2;
};

/* Written by the Bluetooth thread, read by the display thread. */
static struct slot_state received;
static struct k_spinlock lock;
static lv_obj_t *label;

static void draw(struct k_work *work) {
    char text[32] = {};

    k_spinlock_key_t key = k_spin_lock(&lock);
    struct slot_state state = received;
    k_spin_unlock(&lock, key);

    /* The default font, except for addresses, which need a small one to fit. */
    const lv_font_t *font = LV_FONT_DEFAULT;

    if (state.known) {
        int slot = state.param1 & 0xff;
        int status = (state.param1 >> 8) & 0xff;
        const char *suffix = status == SLOT_OPEN           ? " " LV_SYMBOL_SETTINGS
                             : status == SLOT_DISCONNECTED ? " " LV_SYMBOL_CLOSE
                                                           : "";

        if (status == SLOT_USB) {
            snprintf(text, sizeof(text), LV_SYMBOL_USB " USB");
        } else if (slot < ARRAY_SIZE(profile_names) && profile_names[slot][0] != '\0') {
            snprintf(text, sizeof(text), "%s%s", profile_names[slot], suffix);
        } else if (status == SLOT_OPEN) {
            snprintf(text, sizeof(text), "BT %i%s", slot + 1, suffix);
        } else {
            uint8_t addr[6];

            sys_put_le32(state.param2, addr);
            sys_put_le16(state.param1 >> 16, &addr[4]);
            snprintf(text, sizeof(text), "%02X:%02X:%02X:%02X:%02X:%02X%s", addr[5], addr[4],
                     addr[3], addr[2], addr[1], addr[0], suffix);
            font = &lv_font_montserrat_10;
        }
    }

    /*
     * Added to ZMK's status screen on first use. This runs on the display's work queue, so
     * the screen has been loaded by now.
     */
    if (label == NULL) {
        label = lv_label_create(lv_scr_act());
        lv_obj_align(label, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    }

    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_label_set_text(label, text);
}

static K_WORK_DEFINE(draw_work, draw);

static void set_received(struct slot_state state) {
    k_spinlock_key_t key = k_spin_lock(&lock);
    bool changed = state.known != received.known || state.param1 != received.param1 ||
                   state.param2 != received.param2;
    received = state;
    k_spin_unlock(&lock, key);

    if (changed && zmk_display_is_initialized()) {
        k_work_submit_to_queue(zmk_display_work_q(), &draw_work);
    }
}

static int on_slot_info(struct zmk_behavior_binding *binding,
                        struct zmk_behavior_binding_event event) {
    set_received((struct slot_state){
        .known = true, .param1 = binding->param1, .param2 = binding->param2});
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api slot_info_api = {
    .binding_pressed = on_slot_info,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &slot_info_api);

/* Without the left half the last slot may be out of date, so clear it. */
static int slot_link_listener(const zmk_event_t *eh) {
    const struct zmk_split_peripheral_status_changed *ev = as_zmk_split_peripheral_status_changed(eh);

    if (ev != NULL && !ev->connected) {
        set_received((struct slot_state){.known = false});
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(slot_link, slot_link_listener);
ZMK_SUBSCRIPTION(slot_link, zmk_split_peripheral_status_changed);
