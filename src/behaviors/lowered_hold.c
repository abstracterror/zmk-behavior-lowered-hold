/*
 * Copyright (c) 2026 The ZMK Contributors
 * Copyright (c) 2026 drew@abstracterror.com
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_behavior_lowered_hold

// Dependencies
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <drivers/behavior.h>

#include <zmk/keymap.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/behavior.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)

static const struct behavior_parameter_value_metadata param_values[] = {
    {
        .display_name = "Key",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_HID_USAGE,
    }
};

static const struct behavior_parameter_metadata_set param_metadata_set[] = {{
    .param1_values = param_values,
    .param1_values_len = ARRAY_SIZE(param_values),
}};

static const struct behavior_parameter_metadata metadata = {
    .sets_len = ARRAY_SIZE(param_metadata_set),
    .sets = param_metadata_set,
};

#endif

struct behavior_lowered_hold_data {
    zmk_keymap_layer_id_t layer;
};

struct behavior_lowered_hold_config {
    int layer;
};

static int on_lowered_hold_binding_pressed(struct zmk_behavior_binding *binding,
                                           struct zmk_behavior_binding_event event) {
    LOG_DBG("position %d keycode 0x%02X", event.position, binding->param1);

    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct behavior_lowered_hold_config *cfg = dev->config;
    struct behavior_lowered_hold_data *data = dev->data;

    zmk_keymap_layer_id_t layer;
    if (cfg->layer != 0) {
        LOG_DBG("deactivating layer %d (config)", cfg->layer);
        layer = cfg->layer;
    } else if (event.layer != 0) {
        LOG_DBG("deactivating layer %d (event)", event.layer);
        layer = event.layer;
    } else {
        zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
        layer = zmk_keymap_layer_index_to_id(index);
        if (layer == 0) {
            LOG_WRN("no layer found to deactivate");
        } else {
            LOG_DBG("deactivating layer %d (highest)", layer);
        }
    }

    data->layer = layer;

    if (layer > 0) {
        int ret = zmk_keymap_layer_deactivate(layer);
        if (ret != 0) {
            return ret;
        }
    }

    return raise_zmk_keycode_state_changed_from_encoded(binding->param1, true, event.timestamp);
}

static int on_lowered_hold_binding_released(struct zmk_behavior_binding *binding,
                                            struct zmk_behavior_binding_event event) {
    LOG_DBG("position %d keycode 0x%02X", event.position, binding->param1);
    int ret = raise_zmk_keycode_state_changed_from_encoded(binding->param1, false, event.timestamp);
    if (ret != 0) {
        return ret;
    }

    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    struct behavior_lowered_hold_data *data = dev->data;

    if (data->layer > 0) {
        LOG_DBG("reactivating layer %d", data->layer);
        return zmk_keymap_layer_activate(data->layer);
    }

    return ret;
}

// API struct
static const struct behavior_driver_api lowered_hold_driver_api = {
    .binding_pressed = on_lowered_hold_binding_pressed,
    .binding_released = on_lowered_hold_binding_released,
    .locality = BEHAVIOR_LOCALITY_CENTRAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .parameter_metadata = &metadata,
#endif
};

#define LOWERED_HOLD_INST(n)                                                                                \
    static struct behavior_lowered_hold_data behavior_lowered_hold_data_##n = {                       \
        .layer = 0                                                                                          \
    };                                                                                                      \
    static const struct behavior_lowered_hold_config behavior_lowered_hold_config_##n = {                   \
        .layer = DT_INST_PROP_OR(n, layer, 0),                                                              \
    };                                                                                                      \
    BEHAVIOR_DT_INST_DEFINE(n,                                      /* Instance Number */                   \
                            NULL,                                   /* Initialization Function */           \
                            NULL,                                   /* Power Management Device Pointer */   \
                            &behavior_lowered_hold_data_##n,        /* Behavior Data Pointer */             \
                            &behavior_lowered_hold_config_##n,      /* Behavior Configuration Pointer */    \
                            POST_KERNEL,                            /* Initialization Level */              \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,    /* Device Priority */                   \
                            &lowered_hold_driver_api);              /* API struct */                        \

DT_INST_FOREACH_STATUS_OKAY(LOWERED_HOLD_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */

