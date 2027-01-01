/*
 * What the left half sends to the right one, in a behavior's two parameters:
 *   param1: slot from 0 (bits 0-7), status (bits 8-15), address bytes 4-5 (bits 16-31)
 *   param2: address bytes 0-3
 * The address is the paired device's, least significant byte first.
 */

#pragma once

/* Node name in the keymap. ZMK sends at most 8 characters of it. */
#define SLOT_INFO_DEV "slotinfo"

enum slot_status {
    SLOT_USB,
    SLOT_CONNECTED,
    SLOT_DISCONNECTED,
    SLOT_OPEN, /* nothing paired, so no address */
};
