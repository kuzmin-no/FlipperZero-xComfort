#include "../xcomfort_app.h"

/* Index of "Freq calib." in the list below: OK on it opens the TX test. */
#define XC_SETTINGS_CALIBRATION_INDEX 1

static const char* const xc_module_names[XC_MODULE_COUNT] = {"Internal", "External"};

/* Shows the calibration of the selected module. */
static void xc_settings_show_calibration(XcApp* app) {
    const XcModule module = app->settings.module;
    const uint32_t frequency = xc_settings_frequency(&app->settings, module);

    char text[12];
    snprintf(
        text,
        sizeof(text),
        "%lu.%02lu",
        frequency / 1000000UL,
        (frequency % 1000000UL) / 10000UL);
    variable_item_set_current_value_index(
        app->calibration_item, app->settings.calibration[module] + XC_CALIBRATION_MAX_STEPS);
    variable_item_set_current_value_text(app->calibration_item, text);
}

static void xc_settings_calibration_changed(VariableItem* item) {
    XcApp* app = variable_item_get_context(item);
    app->settings.calibration[app->settings.module] =
        (int8_t)(variable_item_get_current_value_index(item) - XC_CALIBRATION_MAX_STEPS);
    xc_settings_show_calibration(app);
}

/* One value means the module cannot be changed. */
static void xc_settings_show_module(VariableItem* item, XcModule module, bool external) {
    variable_item_set_values_count(item, external ? XC_MODULE_COUNT : 1);
    variable_item_set_current_value_index(item, module);
    variable_item_set_current_value_text(item, xc_module_names[module]);
}

static void xc_settings_module_changed(VariableItem* item) {
    XcApp* app = variable_item_get_context(item);
    XcModule module = variable_item_get_current_value_index(item);
    bool external = true;

    /* It may have been unplugged since the screen was opened. */
    if(module == XcModuleExternal && !xc_radio_external_connected()) {
        module = XcModuleInternal;
        external = false;
    }
    app->settings.module = module;
    xc_settings_show_module(item, module, external);
    xc_settings_show_calibration(app);
}

/* OK on "Freq calib." opens the hold-to-transmit TX test for calibrating
 * against an external SDR; OK on any other item does nothing. */
static void xc_settings_enter_callback(void* context, uint32_t index) {
    XcApp* app = context;
    if(index == XC_SETTINGS_CALIBRATION_INDEX) {
        scene_manager_next_scene(app->scene_manager, XcSceneCalibrationTx);
    }
}

void xcomfort_scene_settings_on_enter(void* context) {
    XcApp* app = context;
    const bool external = xc_radio_external_connected();
    if(!external) app->settings.module = XcModuleInternal;

    VariableItem* item = variable_item_list_add(
        app->settings_list, "Module", XC_MODULE_COUNT, xc_settings_module_changed, app);
    xc_settings_show_module(item, app->settings.module, external);

    app->calibration_item = variable_item_list_add(
        app->settings_list,
        "Freq calib.",
        2 * XC_CALIBRATION_MAX_STEPS + 1,
        xc_settings_calibration_changed,
        app);
    xc_settings_show_calibration(app);
    variable_item_list_set_enter_callback(app->settings_list, xc_settings_enter_callback, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, XcViewSettings);
}

bool xcomfort_scene_settings_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void xcomfort_scene_settings_on_exit(void* context) {
    XcApp* app = context;
    if(!xc_settings_save(&app->settings)) {
        FURI_LOG_W("XcSettings", "Could not save settings");
    }
    variable_item_list_reset(app->settings_list);
}
