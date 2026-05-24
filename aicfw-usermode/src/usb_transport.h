/*
 * usb_transport.h - libusb-based USB transport for AIC8800 userspace driver
 */
#ifndef USB_TRANSPORT_H
#define USB_TRANSPORT_H

#include <libusb.h>

#define AIC8800_VID  0xA69C
#define AIC8800_PID  0x8800

struct aic_usb_transport {
    libusb_context       *ctx;
    libusb_device_handle *handle;
    uint8_t               ep_in;       /* BULK IN endpoint address */
    uint8_t               ep_out;      /* BULK OUT endpoint address */
    int                   claimed;     /* interface claimed? */
};

/* Initialize USB transport: find device, claim interface, discover endpoints */
struct aic_usb_transport *aic_usb_open(uint16_t vid, uint16_t pid);

/* Close USB transport */
void aic_usb_close(struct aic_usb_transport *t);

/* Send data via BULK OUT. Returns bytes sent or negative on error. */
int aic_usb_send(struct aic_usb_transport *t, const void *data, int len, int timeout_ms);

/* Receive data via BULK IN. Returns bytes received or negative on error. */
int aic_usb_recv(struct aic_usb_transport *t, void *buf, int max_len, int timeout_ms);

#endif
