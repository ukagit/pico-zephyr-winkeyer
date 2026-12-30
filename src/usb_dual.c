#include <zephyr/kernel.h>
#include <zephyr/usb/usbd.h>

/* RP2040 Full Speed, Zephyr-Testkennung nur für den Laboraufbau. */
USBD_DEVICE_DEFINE(ham_usb, DEVICE_DT_GET(DT_NODELABEL(zephyr_udc0)), 0x2fe3, 0x0004);
USBD_DESC_LANG_DEFINE(ham_lang);
USBD_DESC_MANUFACTURER_DEFINE(ham_mfr, "HamLab");
USBD_DESC_PRODUCT_DEFINE(ham_product, "HamLab WinKeyer DL2DBG");
USBD_DESC_SERIAL_NUMBER_DEFINE(ham_sn);
USBD_DESC_CONFIG_DEFINE(ham_desc, "Dual CDC");
USBD_CONFIGURATION_DEFINE(ham_fs, 0, 50, &ham_desc);

#define CHECK_USB(expr) do { int result = (expr); if (result) return result; } while (0)

extern void hamlab_usb_lost(void);
atomic_t br_valid_usb, br_lost;

static void bridge_usb_event(struct usbd_context *const ctx,const struct usbd_msg *const msg)
{
    (void)ctx;
    switch(msg->type) {
    case USBD_MSG_CDC_ACM_CONTROL_LINE_STATE:
        if(msg->dev==DEVICE_DT_GET(DT_NODELABEL(wk))) atomic_set(&br_valid_usb,1);
        break;
    case USBD_MSG_CONFIGURATION:
        if(msg->status) break;
        /* fall through */
    case USBD_MSG_SUSPEND:
    case USBD_MSG_RESET:
    case USBD_MSG_VBUS_REMOVED:
    case USBD_MSG_STACK_ERROR:
    case USBD_MSG_UDC_ERROR:
        hamlab_usb_lost();
        break;
    default: break;
    }
}

int hamlab_usb_start(void)
{
    CHECK_USB(usbd_add_descriptor(&ham_usb, &ham_lang));
    CHECK_USB(usbd_add_descriptor(&ham_usb, &ham_mfr));
    CHECK_USB(usbd_add_descriptor(&ham_usb, &ham_product));
    CHECK_USB(usbd_add_descriptor(&ham_usb, &ham_sn));
    CHECK_USB(usbd_add_configuration(&ham_usb, USBD_SPEED_FS, &ham_fs));
    /* Erst Echo, dann Shell. Beide gehören zur selben Konfiguration. */
    CHECK_USB(usbd_register_class(&ham_usb, "cdc_acm_0", USBD_SPEED_FS, 1));
    CHECK_USB(usbd_register_class(&ham_usb, "cdc_acm_1", USBD_SPEED_FS, 1));
    CHECK_USB(usbd_device_set_code_triple(&ham_usb, USBD_SPEED_FS, 0xef, 2, 1));
    CHECK_USB(usbd_msg_register_cb(&ham_usb,bridge_usb_event));
    CHECK_USB(usbd_init(&ham_usb));
    return usbd_enable(&ham_usb);
}
