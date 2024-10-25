/****************************************************************************
**
** Copyright (c)  2023 SoftAtHome
**
** The information and source code contained herein is the exclusive
** property of SoftAtHome and may not be disclosed, examined, or
** reproduced in whole or in part without explicit written authorization
** of the copyright owner.
**
****************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <ctype.h>

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "gmap-mod-upnp.h"

#define UPNP_DEVICE_PATH "UPnPDescription.DeviceInstance."
#define UPNP_SERVICE_PATH "UPnPDescription.ServiceInstance."
#define UPNP_PREFIX "UPnP-"

typedef struct _mod_upnp {
    amxd_dm_t* dm;
    amxo_parser_t* parser;
    amxb_subscription_t* upnp_device_subscription_add;
    amxb_subscription_t* upnp_service_subscription_add;
    amxb_subscription_t* upnp_device_subscription_del;
    amxb_subscription_t* upnp_service_subscription_del;
    amxc_htable_t entry_table;
    amxc_htable_t query_table;
} mod_upnp_t;

static mod_upnp_t mod_upnp;

static int mod_upnp_sync_device_instance_list(amxb_bus_ctx_t* upnp_ctx) {
    int ret = 1;
    amxc_string_t expr;
    amxc_var_t devices;

    amxc_var_init(&devices);
    amxc_string_init(&expr, 0);

    amxc_string_appendf(&expr, "%s*.", UPNP_DEVICE_PATH);

    ret = amxb_get(upnp_ctx, amxc_string_get(&expr, 0), 0, &devices, gmap_get_timeout());
    when_failed_trace(ret, exit, ERROR, "Could not fetch %s*.", UPNP_DEVICE_PATH);

    amxc_htable_for_each(it, amxc_var_constcast(amxc_htable_t, GETI_ARG(&devices, 0))) {
        int32_t index = 0;
        amxc_var_t event_params;
        amxc_var_t* service = NULL;
        amxc_string_t path;

        amxc_var_init(&event_params);
        amxc_string_init(&path, 0);

        amxc_var_set_type(&event_params, AMXC_VAR_ID_HTABLE);
        amxc_string_set(&path, amxc_htable_it_get_key(it));

        amxc_string_replace(&path, UPNP_DEVICE_PATH, "", 1);
        amxc_string_replace(&path, ".", "", 1);

        index = atoi(amxc_string_get(&path, 0));
        service = amxc_htable_it_get_data(it, amxc_var_t, hit);

        amxc_var_add_key(int32_t, &event_params, "index", index);
        amxc_var_add_key(amxc_htable_t, &event_params, "parameters", amxc_var_constcast(amxc_htable_t, service));

        upnp_add_device_instance(NULL, &event_params, NULL);

        amxc_var_clean(&event_params);
        amxc_string_clean(&path);
    }

exit:
    amxc_string_clean(&expr);
    amxc_var_clean(&devices);

    return ret;
}

static int mod_upnp_init(amxd_dm_t* dm, amxo_parser_t* parser) {
    amxb_bus_ctx_t* upnp_ctx = NULL;
    amxb_bus_ctx_t* gmap_ctx = NULL;
    amxc_string_t expr;
    int ret = 0;

    mod_upnp.dm = dm;
    mod_upnp.parser = parser;

    amxc_string_init(&expr, 0);
    amxc_htable_init(&mod_upnp.entry_table, 100);
    amxc_htable_init(&mod_upnp.query_table, 100);

    upnp_ctx = amxb_be_who_has(UPNP_DEVICE_PATH);
    when_null_trace(upnp_ctx, exit, ERROR, "Could not find %s", UPNP_DEVICE_PATH);
    gmap_ctx = amxb_be_who_has("Devices.Device");
    when_null_trace(gmap_ctx, exit, ERROR, "Could not find Devices.Device");

    gmap_client_init(gmap_ctx);

    amxc_string_appendf(&expr, "notification == 'dm:instance-added' && path == '%s'", UPNP_DEVICE_PATH);

    ret = amxb_subscription_new(&mod_upnp.upnp_device_subscription_add,
                                upnp_ctx,
                                UPNP_DEVICE_PATH,
                                amxc_string_get(&expr, 0),
                                upnp_add_device_instance,
                                NULL);
    when_failed_trace(ret, exit, ERROR, "Could not subscribe to the %s object", UPNP_DEVICE_PATH);

    amxc_string_reset(&expr);
    amxc_string_appendf(&expr, "notification == 'dm:instance-added' && path == '%s'", UPNP_SERVICE_PATH);

    ret = amxb_subscription_new(&mod_upnp.upnp_service_subscription_add,
                                upnp_ctx,
                                UPNP_SERVICE_PATH,
                                amxc_string_get(&expr, 0),
                                upnp_add_service_instance,
                                NULL);
    when_failed_trace(ret, exit, ERROR, "Could not subscribe to the %s object", UPNP_SERVICE_PATH);

    amxc_string_reset(&expr);
    amxc_string_appendf(&expr, "notification == 'dm:instance-removed' && path == '%s'", UPNP_DEVICE_PATH);

    ret = amxb_subscription_new(&mod_upnp.upnp_device_subscription_del,
                                upnp_ctx,
                                UPNP_DEVICE_PATH,
                                amxc_string_get(&expr, 0),
                                upnp_remove_deviceinstance,
                                NULL);
    when_failed_trace(ret, exit, ERROR, "Could not subscribe to the %s object", UPNP_DEVICE_PATH);

    amxc_string_reset(&expr);
    amxc_string_appendf(&expr, "notification == 'dm:instance-removed' && path == '%s'", UPNP_SERVICE_PATH);

    ret = amxb_subscription_new(&mod_upnp.upnp_service_subscription_del,
                                upnp_ctx,
                                UPNP_SERVICE_PATH,
                                amxc_string_get(&expr, 0),
                                upnp_remove_serviceinstance,
                                NULL);
    when_failed_trace(ret, exit, ERROR, "Could not subscribe to the %s object", UPNP_SERVICE_PATH);

    ret = mod_upnp_sync_device_instance_list(upnp_ctx);
    when_failed_trace(ret, exit, ERROR, "Could not sync the already existing devices");

exit:
    amxc_string_clean(&expr);
    return ret;
}

static void mod_upnp_clean(void) {
    mod_upnp.dm = NULL;
    mod_upnp.parser = NULL;

    amxb_subscription_delete(&mod_upnp.upnp_device_subscription_add);
    amxb_subscription_delete(&mod_upnp.upnp_service_subscription_add);
    amxb_subscription_delete(&mod_upnp.upnp_service_subscription_del);
    amxb_subscription_delete(&mod_upnp.upnp_device_subscription_del);

    amxc_htable_clean(&mod_upnp.entry_table, mod_upnp_clean_device_entry);
    amxc_htable_clean(&mod_upnp.query_table, mod_upnp_clean_query_entry);
}

void mod_upnp_clean_device_entry(UNUSED const char* key, amxc_htable_it_t* it) {
    ctx_htable_device_entry_t* entry = amxc_container_of(it, ctx_htable_device_entry_t, it);

    amxc_llist_clean(&entry->ctx_services_llist, mod_upnp_clean_sync_entry);
    amxs_sync_ctx_stop_sync(entry->ctx_device);
    amxs_sync_ctx_stop_sync(entry->ctx_discovery);
    amxs_sync_ctx_delete(&entry->ctx_device);
    amxs_sync_ctx_delete(&entry->ctx_discovery);
    amxb_subscription_delete(&entry->discover_device_subscription);
    free(entry->device_name);

    free(entry);
}

void mod_upnp_clean_sync_entry(amxc_llist_it_t* it) {
    sync_ctx_service_llist_entry_t* entry = amxc_container_of(it, sync_ctx_service_llist_entry_t, it);

    amxs_sync_ctx_stop_sync(entry->ctx_service);
    amxs_sync_ctx_delete(&entry->ctx_service);
    free(entry->device_name);

    amxc_llist_it_clean(it, NULL);
    free(entry);
}

void mod_upnp_clean_query_entry(UNUSED const char* key, amxc_htable_it_t* it) {
    query_htable_entry_t* entry = amxc_container_of(it, query_htable_entry_t, it);
    amxc_var_t* data = (amxc_var_t*) entry->query->data;

    if(data) {
        amxc_var_delete(&data);
    }

    gmap_query_close(entry->query);
    free(entry);
}

amxc_htable_t* mod_upnp_get_entry_table(void) {
    return &mod_upnp.entry_table;
}

amxc_htable_t* mod_upnp_get_query_table(void) {
    return &mod_upnp.query_table;
}

int _gmap_upnp_main(int reason,
                    amxd_dm_t* datamodel,
                    UNUSED amxo_parser_t* parser) {
    int ret = 0;
    switch(reason) {
    case 0:;    /* START */
        ret = mod_upnp_init(datamodel, parser);
        break;

    case 1:     /* STOP */
        mod_upnp_clean();
    default:
        break;
    }

    return ret;
}
