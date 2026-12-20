/* DDS-1 has no Bluetooth. These stubs implement the Bluetooth part of the
 * FM-1 SDK API (fm1.h) so that FM-1 applications build and run unchanged:
 * every command reports "not ready" and every status reads as off. */
#include <string.h>
#include "fm1.h"

int fm1_bluetooth_configure(unsigned features)
{
    return features ? -3 : 0;
}

void fm1_bluetooth_get_status(struct fm1_bluetooth_status *status)
{
    if (status) memset(status, 0, sizeof *status);
}

int fm1_ble_set_role(enum fm1_ble_role role) { (void)role; return -3; }
int fm1_ble_scan(void) { return -3; }
int fm1_ble_connect(unsigned index) { (void)index; return -3; }
int fm1_ble_disconnect(void) { return -3; }
int fm1_ble_forget_bonds(void) { return -3; }

void fm1_ble_get_status(struct fm1_ble_status *status)
{
    if (status) memset(status, 0, sizeof *status); /* FM1_BLE_OFF */
}

int fm1_ble_get_device(unsigned index, struct fm1_ble_device *device)
{
    (void)index;
    if (device) memset(device, 0, sizeof *device);
    return -1;
}

int fm1_bluetooth_audio_read(int16_t *pcm, unsigned frames)
{
    (void)pcm; (void)frames;
    return 0; /* inactive */
}
