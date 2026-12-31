#pragma once

#include <furi.h>
#include <dialogs/dialogs.h>
#include <gui/gui.h>
#include <gui/modules/dialog_ex.h>
#include <gui/modules/submenu.h>
#include <gui/modules/variable_item_list.h>
#include <gui/modules/widget.h>
#include <gui/scene_manager.h>
#include <gui/view_dispatcher.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>

#include "radio/xc_calib_tx.h"
#include "radio/xc_discovery.h"
#include "radio/xc_radio.h"
#include "radio/xc_worker.h"
#include "xc_capture_file.h"
#include "xc_history.h"
#include "xc_settings.h"
#include "scenes/xcomfort_scene.h"
#include "views/xc_calib_view.h"
#include "views/xc_device_view.h"
#include "views/xc_sniff_view.h"

typedef enum {
    XcViewSubmenu,
    XcViewSniff,
    XcViewWidget,
    XcViewSettings,
    XcViewDialog,
    XcViewDevice,
    XcViewCalibration,
} XcView;

/* Menu items use their index as event, so other events start higher. */
typedef enum {
    XcEventFrame = 100,
    XcEventToggle,
    XcEventSend,
    XcEventPrev,
    XcEventNext,
    XcEventDiscovery,
    XcEventRetry,
    XcEventMore,
    XcEventTxStart,
    XcEventTxStop,
    XcEventTxResult,
    XcEventDialog = 200, /* plus DialogExResult */
} XcEvent;

typedef struct {
    Gui* gui;
    NotificationApp* notifications;
    Storage* storage;
    DialogsApp* dialogs;
    ViewDispatcher* view_dispatcher;
    SceneManager* scene_manager;
    Submenu* submenu;
    Widget* widget;
    XcSniffView* sniff_view;
    VariableItemList* settings_list;
    VariableItem* calibration_item;
    DialogEx* dialog;

    XcDeviceView* device_view;
    XcCalibView* calib_view;
    XcCalibTx* calib_tx;
    volatile bool calib_pending;

    XcSettings settings;

    /* Discover scenes. */
    XcDiscovery* discovery; /* keeps the results after a scan */
    size_t device_index;
    volatile bool discovery_pending;
    XcAction pending_action;

    /* Sniffer and Saved scenes, GUI thread only except frame_pending. */
    XcWorker* worker;
    XcHistory history;
    FuriString* file_name; /* must outlive the dialog that shows it */
    char dialog_text[48];
    volatile bool frame_pending;
    bool capturing;
    bool browsing; /* showing a loaded file */
    bool saved; /* the capture was written, Save scene */
} XcApp;
