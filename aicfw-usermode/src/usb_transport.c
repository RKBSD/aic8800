/*
 * usb_transport.c - libusb-based BULK transport for AIC8800
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libusb.h>

#include "usb_transport.h"

struct aic_usb_transport *aic_usb_open(uint16_t vid, uint16_t pid)
{
    struct aic_usb_transport *t;
    libusb_device **devs;
    libusb_device *dev = NULL;
    struct libusb_device_descriptor desc;
    struct libusb_config_descriptor *cfg;
    int r, i, j;

    t = calloc(1, sizeof(*t));
    if (!t) return NULL;

    r = libusb_init(&t->ctx);
    if (r < 0) { fprintf(stderr, "libusb_init: %s\n", libusb_error_name(r)); goto fail; }

    /* Find device by VID:PID */
    r = libusb_get_device_list(t->ctx, &devs);
    if (r < 0) goto fail;
    for (i = 0; (dev = devs[i]) != NULL; i++) {
        libusb_get_device_descriptor(dev, &desc);
        if (desc.idVendor == vid && desc.idProduct == pid) break;
    }
    if (!dev) { fprintf(stderr, "Device %04x:%04x not found\n", vid, pid); goto fail_devlist; }

    r = libusb_open(dev, &t->handle);
    if (r < 0) { fprintf(stderr, "libusb_open: %s\n", libusb_error_name(r)); goto fail_devlist; }
    libusb_free_device_list(devs, 1);
    devs = NULL;

    /* Detach kernel driver if any, then claim interface 0 */
    if (libusb_kernel_driver_active(t->handle, 0) == 1)
        libusb_detach_kernel_driver(t->handle, 0);
    r = libusb_claim_interface(t->handle, 0);
    if (r < 0) { fprintf(stderr, "claim interface: %s\n", libusb_error_name(r)); goto fail_handle; }
    t->claimed = 1;

    /* Find BULK IN/OUT endpoints */
    r = libusb_get_active_config_descriptor(dev, &cfg);
    if (r < 0) goto fail_handle;
    for (i = 0; i < cfg->bNumInterfaces; i++) {
        const struct libusb_interface *iface = &cfg->interface[i];
        for (j = 0; j < iface->num_altsetting; j++) {
            const struct libusb_interface_descriptor *altsetting = &iface->altsetting[j];
            for (int k = 0; k < altsetting->bNumEndpoints; k++) {
                const struct libusb_endpoint_descriptor *ep = &altsetting->endpoint[k];
                if ((ep->bmAttributes & 0x03) == LIBUSB_TRANSFER_TYPE_BULK) {
                    if (ep->bEndpointAddress & LIBUSB_ENDPOINT_IN)
                        t->ep_in = ep->bEndpointAddress;
                    else
                        t->ep_out = ep->bEndpointAddress;
                }
            }
        }
    }
    libusb_free_config_descriptor(cfg);
    fprintf(stderr, "aic_usb_open: ep_in=0x%02x ep_out=0x%02x\n", t->ep_in, t->ep_out);
    return t;

fail_handle:
    libusb_close(t->handle);
fail_devlist:
    if (devs) libusb_free_device_list(devs, 1);
fail:
    if (t->ctx) libusb_exit(t->ctx);
    free(t);
    return NULL;
}

void aic_usb_close(struct aic_usb_transport *t)
{
    if (!t) return;
    if (t->claimed) libusb_release_interface(t->handle, 0);
    if (t->handle) libusb_close(t->handle);
    if (t->ctx) libusb_exit(t->ctx);
    free(t);
}

int aic_usb_send(struct aic_usb_transport *t, const void *data, int len, int timeout_ms)
{
    int transferred = 0;
    int r = libusb_bulk_transfer(t->handle, t->ep_out, (unsigned char *)data, len, &transferred, timeout_ms);
    if (r < 0) return r;
    return transferred;
}

int aic_usb_recv(struct aic_usb_transport *t, void *buf, int max_len, int timeout_ms)
{
    int transferred = 0;
    int r = libusb_bulk_transfer(t->handle, t->ep_in, buf, max_len, &transferred, timeout_ms);
    if (r < 0) return r;
    return transferred;
}
