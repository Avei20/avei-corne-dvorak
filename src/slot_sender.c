/* Left half: tells the right half which Bluetooth slot is active. */

#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/byteorder.h>

#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/split/central.h>

#include "slot_info.h"

/* Resent so that a right half which has just woken or reconnected catches up. */
#define RESEND_INTERVAL K_SECONDS(3)

static void send_work_cb(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(send_work, send_work_cb);

static void send_work_cb(struct k_work *work) {
    struct zmk_behavior_binding binding = {.behavior_dev = SLOT_INFO_DEV};
    struct zmk_behavior_binding_event event = {.timestamp = k_uptime_get()};

    if (zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB) {
        binding.param1 = SLOT_USB << 8;
    } else {
        const uint8_t *addr = zmk_ble_active_profile_addr()->a.val;
        uint32_t status = zmk_ble_active_profile_is_open()        ? SLOT_OPEN
                          : zmk_ble_active_profile_is_connected() ? SLOT_CONNECTED
                                                                  : SLOT_DISCONNECTED;

        binding.param1 = (uint32_t)zmk_ble_active_profile_index() | (status << 8) |
                         ((uint32_t)sys_get_le16(&addr[4]) << 16);
        binding.param2 = sys_get_le32(addr);
    }

    for (int i = 0; i < ZMK_SPLIT_CENTRAL_PERIPHERAL_COUNT; i++) {
        zmk_split_central_invoke_behavior(i, &binding, event, true);
    }

    k_work_reschedule(&send_work, RESEND_INTERVAL);
}

static int slot_sender_listener(const zmk_event_t *eh) {
    k_work_reschedule(&send_work, K_NO_WAIT);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(slot_sender, slot_sender_listener);
ZMK_SUBSCRIPTION(slot_sender, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(slot_sender, zmk_ble_active_profile_changed);

static int slot_sender_init(void) {
    k_work_reschedule(&send_work, RESEND_INTERVAL);
    return 0;
}

SYS_INIT(slot_sender_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
