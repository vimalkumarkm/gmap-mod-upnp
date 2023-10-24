/****************************************************************************
**
** Copyright (c) 2021 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <ctype.h>

#include <gmap/gmap.h>
#include <gmap/gmap_devices.h>
#include <gmap/gmap_device.h>

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "gmap-mod-upnp.h"

#include "../test/common/dummy.h"
#include <amxo/amxo_mibs.h>

#define ME "upnpDev"
#define UPNP_DEVICE_PATH "UPnPDescription.DeviceInstance."
#define UPNP_SERVICE_PATH "UPnPDescription.ServiceInstance."
#define UPNP_PREFIX "UPnP-"

static amxd_status_t mod_upnp_link_devices(const amxc_var_t* const data);
static char* get_udn_from_parent_path(const char* parent_path);

/* The return char needs to be freed, as get_udn_from_parent_path allocates memory for it */
static char* get_gmap_name_from_udn(const char* udn) {
    char* gmap_name = NULL;
    amxb_bus_ctx_t* upnp_ctx = amxb_be_who_has(UPNP_DEVICE_PATH);
    amxc_var_t params;
    amxc_string_t path;

    when_str_empty(udn, exit);

    amxc_var_init(&params);
    amxc_string_init(&path, 0);
    amxc_string_setf(&path, "UPnPDescription.DeviceInstance.[UDN == '%s'].", udn);

    amxb_get(upnp_ctx, amxc_string_get(&path, 0), 0, &params, gmap_get_timeout());

    // amxb_get doesnt return the index, but returns the path with an index in the key
    gmap_name = get_udn_from_parent_path(amxc_var_key(GETI_ARG(GETI_ARG(&params, 0), 0)));

    amxc_var_clean(&params);
    amxc_string_clean(&path);

exit:
    return gmap_name;
}

/* The return char needs to be freed */
static char* get_udn_from_parent_path(const char* parent_path) {
    char* udn = NULL;
    amxc_string_t dev;
    amxc_string_t alias;

    amxc_string_init(&dev, 36);
    amxc_string_init(&alias, 0);
    when_str_empty(parent_path, exit);

    amxc_string_setf(&dev, "%s", parent_path);
    amxc_string_replace(&dev, UPNP_DEVICE_PATH, "", 1);
    amxc_string_replace(&dev, ".", "", 1);

    if(amxc_string_is_numeric(&dev)) {
        amxc_string_setf(&alias, "%s%s", UPNP_PREFIX, amxc_string_get(&dev, 0));
        udn = amxc_string_take_buffer(&alias);
    } else {
        udn = get_gmap_name_from_udn(amxc_string_get(&dev, 0));
    }

exit:
    amxc_string_clean(&dev);
    amxc_string_clean(&alias);
    return udn;
}

static amxs_status_t mod_upnp_sync_device_params(ctx_htable_device_entry_t* entry, const char* discovery_path) {
    amxs_status_t ret = amxs_status_ok;
    amxc_string_t upnp_device_path;
    amxc_string_t gmap_device_path;

    amxc_string_init(&upnp_device_path, 0);
    amxc_string_init(&gmap_device_path, 0);

    amxc_string_appendf(&upnp_device_path, "%s%d.", UPNP_DEVICE_PATH, entry->index);
    amxc_string_appendf(&gmap_device_path, "Devices.Device.%s.", entry->device_name);

    ret = amxs_sync_ctx_new(&entry->ctx_device, amxc_string_get(&upnp_device_path, 0), amxc_string_get(&gmap_device_path, 0), AMXS_SYNC_ONLY_A_TO_B);

    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "DeviceType",
                                            "Type",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "Manufacturer",
                                            "Manufacturer",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "ManufacturerURL",
                                            "ManufacturerURL",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "ModelName",
                                            "ModelName",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "ModelDescription",
                                            "ModelDescription",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "ModelNumber",
                                            "ModelNumber",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "ModelURL",
                                            "ModelURL",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "SerialNumber",
                                            "SerialNumber",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "UDN",
                                            "UDN",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "UPC",
                                            "UPC",
                                            AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_device,
                                            "PresentationURL",
                                            "PresentationURL",
                                            AMXS_SYNC_DEFAULT);

    ret |= amxs_sync_ctx_start_sync(entry->ctx_device);

    if((discovery_path != NULL) && (discovery_path[0] != '\0')) {
        ret |= amxs_sync_ctx_new(&entry->ctx_discovery, discovery_path, amxc_string_get(&gmap_device_path, 0), AMXS_SYNC_ONLY_A_TO_B);
        ret |= amxs_sync_ctx_add_new_copy_param(entry->ctx_discovery,
                                                "Server",
                                                "Server",
                                                AMXS_SYNC_DEFAULT);
        ret |= amxs_sync_ctx_start_sync(entry->ctx_discovery);
    }

    amxc_string_clean(&gmap_device_path);
    amxc_string_clean(&upnp_device_path);
    return ret;
}

static amxs_status_t mod_upnp_sync_device_service(sync_ctx_service_llist_entry_t* sync_entry) {
    amxs_status_t ret = amxs_status_unknown_error;
    amxc_string_t gmap_service_path;
    amxc_string_t upnp_service_path;
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();
    amxc_htable_it_t* it = amxc_htable_get(entry_table, sync_entry->device_name);
    ctx_htable_device_entry_t* entry = amxc_htable_it_get_data(it, ctx_htable_device_entry_t, it);

    when_null(entry, exit);

    amxc_string_init(&gmap_service_path, 0);
    amxc_string_init(&upnp_service_path, 0);

    amxc_string_appendf(&gmap_service_path, "Devices.Device.%s.Service.%d.", sync_entry->device_name, sync_entry->gmap_index);
    amxc_string_appendf(&upnp_service_path, "%s%d.", UPNP_SERVICE_PATH, sync_entry->upnp_index);

    ret = amxs_sync_ctx_new(&sync_entry->ctx_service, amxc_string_get(&upnp_service_path, 0), amxc_string_get(&gmap_service_path, 0), AMXS_SYNC_ONLY_A_TO_B);
    ret |= amxs_sync_ctx_add_new_copy_param(sync_entry->ctx_service, "ServiceId", "ServiceId", AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(sync_entry->ctx_service, "ServiceType", "ServiceType", AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(sync_entry->ctx_service, "SCPDURL", "SCPDURL", AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(sync_entry->ctx_service, "ControlURL", "ControlURL", AMXS_SYNC_DEFAULT);
    ret |= amxs_sync_ctx_add_new_copy_param(sync_entry->ctx_service, "EventSubURL", "EventSubURL", AMXS_SYNC_DEFAULT);

    ret |= amxs_sync_ctx_start_sync(sync_entry->ctx_service);

    amxc_llist_append(&entry->ctx_services_llist, &sync_entry->it);

    amxc_string_clean(&gmap_service_path);
    amxc_string_clean(&upnp_service_path);

exit:
    return ret;
}

static amxd_status_t get_all_upnp_devices(amxc_var_t* devices) {
    int ret = 0;
    amxb_bus_ctx_t* upnp_ctx = amxb_be_who_has(UPNP_DEVICE_PATH);
    amxc_string_t expr;

    amxc_string_init(&expr, 0);
    amxc_string_appendf(&expr, "%s*.", UPNP_DEVICE_PATH);

    ret = amxb_get(upnp_ctx, amxc_string_get(&expr, 0), 0, devices, gmap_get_timeout());

    amxc_string_clean(&expr);
    return ret;
}

static amxd_status_t link_all_lower_devices(const char* udn) {
    int ret = 0;
    amxc_var_t devices;

    amxc_var_init(&devices);

    // loop over existing devices to check if there are lower ones
    ret = get_all_upnp_devices(&devices);
    when_failed_trace(ret, exit, ERROR, "Could not fetch %s*.", UPNP_DEVICE_PATH);

    amxc_htable_for_each(it, amxc_var_constcast(amxc_htable_t, GETI_ARG(&devices, 0))) {
        amxc_var_t* var = amxc_htable_it_get_data(it, amxc_var_t, hit);
        amxc_var_t* gmap_parent = NULL;
        amxc_var_t* gmap_child = NULL;
        char* child_udn = get_gmap_name_from_udn(GET_CHAR(var, "UDN"));
        char* child_parent = get_udn_from_parent_path(GET_CHAR(var, "ParentDevice"));

        if((child_parent == NULL) || (child_parent[0] == '\0')) {
            free(child_udn);
            free(child_parent);
            continue;
        }

        gmap_parent = gmap_device_get(child_parent, GMAP_NO_DETAILS | GMAP_NO_ACTIONS);
        gmap_child = gmap_device_get(child_udn, GMAP_NO_DETAILS | GMAP_NO_ACTIONS);

        if((strcmp(udn, child_parent) == 0) && gmap_parent && gmap_child) {
            ret = gmap_devices_setLink(udn, child_udn, "upnp") == 1 ? amxd_status_ok : amxd_status_unknown_error;
        }

        free(child_parent);
        free(child_udn);
        amxc_var_delete(&gmap_parent);
        amxc_var_delete(&gmap_child);
        when_failed(ret, exit);
    }

exit:
    amxc_var_clean(&devices);
    return ret;
}

/** @implements gmap_query_cb_t */
static void upnp_cb(UNUSED gmap_query_t* query, UNUSED const char* dev_key, UNUSED amxc_var_t* dev_fields, UNUSED gmap_query_action_t action) {
    const char* name = gmap_query_name(query);
    amxc_htable_t* query_table = mod_upnp_get_query_table();
    amxc_htable_it_t* hit = amxc_htable_get(query_table, name);
    query_htable_entry_t* entry = amxc_container_of(hit, query_htable_entry_t, it);
    amxc_var_t data;
    amxc_htable_t* ht = query->data;

    amxc_var_init(&data);
    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(amxc_htable_t, &data, "Data", ht);

    when_null(ht, exit);
    mod_upnp_link_devices(amxc_var_get_key(&data, "Data", AMXC_VAR_FLAG_DEFAULT));

    when_null(hit, exit);
    when_null(entry, exit);
    amxc_htable_it_clean(hit, mod_upnp_clean_query_entry);

exit:
    amxc_htable_delete(&ht, variant_htable_it_free);
    amxc_var_clean(&data);
    return;
}

static amxd_status_t mod_upnp_link_devices(const amxc_var_t* const data) {
    int ret = 0;
    const char* parent_path = GETP_CHAR(data, "parameters.ParentDevice");
    const char* udn = NULL;
    amxc_string_t udn_string;

    amxc_string_init(&udn_string, 0);
    amxc_string_setf(&udn_string, "%s%d", UPNP_PREFIX, GET_INT32(data, "index"));
    udn = amxc_string_get(&udn_string, 0);

    // Check if the ParentDevice param is filled in. If not the device is a root device.
    // In that case the UDevice will be the gmap device that contains the same IP address.
    if((parent_path == NULL) || (parent_path[0] == '\0')) {
        const char* ip = GETP_CHAR(data, "parameters.IPAddress");
        when_str_empty(ip, exit);
        char* ip_dev = gmap_devices_findByIp(GETP_CHAR(data, "parameters.IPAddress"));

        if(((ip_dev == NULL) || (ip_dev[0] == '\0')) &&
           ((ip != NULL) || (ip[0] != '\0'))) {
            const char* ip_family = gmap_ip_family_id2string(gmap_ip_family(ip));
            const char* ip_object = gmap_ip_family_id_to_objname(gmap_ip_family(ip));
            query_htable_entry_t* entry = calloc(1, sizeof(query_htable_entry_t));
            amxc_htable_t* query_table = mod_upnp_get_query_table();
            amxc_htable_t* data_copy = amxc_var_dyncast(amxc_htable_t, data);
            amxc_string_t name;
            amxc_string_t expr;

            amxc_string_init(&name, 0);
            amxc_string_setf(&name, "parent_%s", udn);

            amxc_string_init(&expr, 0);
            amxc_string_setf(&expr, "%s && has_instance(\"%s\", \".Address == '%s' && .Status == 'reachable'\")", ip_family, ip_object, ip);

            entry->query = gmap_query_open_ext(amxc_string_get(&expr, 0), amxc_string_get(&name, 0), upnp_cb, data_copy);
            amxc_htable_insert(query_table, amxc_string_get(&name, 0), &entry->it);

            amxc_string_clean(&name);
            amxc_string_clean(&expr);
        } else {
            ret = gmap_devices_setLink(ip_dev, udn, "upnp") == 1 ? amxd_status_ok : amxd_status_unknown_error;
        }

        free(ip_dev);
        when_failed(ret, exit);

    } else {
        char* parent = get_udn_from_parent_path(parent_path);
        amxc_var_t* gmap_parent = gmap_device_get(parent, GMAP_NO_DETAILS | GMAP_NO_ACTIONS);

        if(gmap_parent) {
            ret = gmap_devices_setLink(parent, udn, "upnp") == 1 ? amxd_status_ok : amxd_status_unknown_error;
        }

        free(parent);
        amxc_var_delete(&gmap_parent);
        when_failed(ret, exit);
    }

exit:
    ret = link_all_lower_devices(udn);
    amxc_string_clean(&udn_string);
    return ret;
}

static bool service_already_present(UNUSED const char* device_name, const char* service_id) {
    bool ret = false;
    amxc_string_t path;
    amxc_var_t list;

    amxc_string_init(&path, 0);
    amxc_var_init(&list);

    amxc_var_set_type(&list, AMXC_VAR_ID_LIST);

    amxc_string_setf(&path, ".Key == \"%s\" and has_instance(\"Service\", \".ServiceId == '%s'\")", device_name, service_id);
    when_false(gmap_devices_find(amxc_string_get(&path, 0), GMAP_NO_DETAILS, &list), exit);

    if(amxc_llist_size(amxc_var_constcast(amxc_llist_t, GETI_ARG(&list, 0))) != 0) {
        ret = true;
    }

exit:
    amxc_string_clean(&path);
    amxc_var_clean(&list);
    return ret;
}

static int add_already_present_services(const char* udn) {
    int ret = 1;
    amxc_string_t expr;
    amxc_var_t services;
    amxb_bus_ctx_t* upnp_ctx = amxb_be_who_has(UPNP_SERVICE_PATH);

    amxc_var_init(&services);
    amxc_string_init(&expr, 0);

    amxc_string_appendf(&expr, "%s[ParentDevice == '%s%s.'].", UPNP_SERVICE_PATH, UPNP_DEVICE_PATH, udn);

    ret = amxb_get(upnp_ctx, amxc_string_get(&expr, 0), 0, &services, gmap_get_timeout());
    when_failed_trace(ret, exit, ERROR, "Could not fetch %s*.", UPNP_SERVICE_PATH);

    amxc_htable_for_each(it, amxc_var_constcast(amxc_htable_t, GETI_ARG(&services, 0))) {
        int32_t index = 0;
        amxc_var_t event_params;
        amxc_var_t list;
        amxc_var_t* service = NULL;
        amxc_string_t path;

        amxc_var_init(&event_params);
        amxc_var_init(&list);
        amxc_string_init(&path, 0);

        amxc_var_set_type(&event_params, AMXC_VAR_ID_HTABLE);
        amxc_var_set_type(&list, AMXC_VAR_ID_LIST);
        amxc_string_set(&path, amxc_htable_it_get_key(it));

        amxc_string_replace(&path, UPNP_SERVICE_PATH, "", 1);
        amxc_string_replace(&path, ".", "", 1);

        index = atoi(amxc_string_get(&path, 0));
        service = amxc_htable_it_get_data(it, amxc_var_t, hit);

        amxc_var_add_key(int32_t, &event_params, "index", index);
        amxc_var_add_key(amxc_htable_t, &event_params, "parameters", amxc_var_constcast(amxc_htable_t, service));
        upnp_add_service_instance(NULL, &event_params, NULL);

        amxc_var_clean(&event_params);
        amxc_var_clean(&list);
        amxc_string_clean(&path);
    }

exit:
    amxc_string_clean(&expr);
    amxc_var_clean(&services);

    return ret;
}

void upnp_add_device_instance(UNUSED const char* const sig_name,
                              const amxc_var_t* const data,
                              UNUSED void* const priv) {

    ctx_htable_device_entry_t* entry = NULL;
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();
    amxc_string_t udn_string;
    amxc_var_t* gmap_dev = NULL;
    const char* udn = NULL;

    amxc_string_init(&udn_string, 0);
    amxc_string_setf(&udn_string, "%s%d", UPNP_PREFIX, GET_INT32(data, "index"));

    udn = amxc_string_get(&udn_string, 0);
    when_str_empty(udn, exit);

    entry = calloc(1, sizeof(ctx_htable_device_entry_t));
    amxc_htable_it_init(&entry->it);
    amxc_llist_init(&entry->ctx_services_llist);

    entry->device_name = strdup(udn);
    entry->index = GET_INT32(data, "index");

    gmap_dev = gmap_device_get(udn, GMAP_NO_DETAILS | GMAP_NO_ACTIONS);

    if(!gmap_dev) {
        const char* upnp_name = GETP_CHAR(data, "parameters.ModelName");

        if(!upnp_name || !(*upnp_name)) {
            upnp_name = GETP_CHAR(data, "parameters.FriendlyName");
        }

        if(!gmap_devices_createDevice(udn, ME, "upnp logical", false, upnp_name)) {
            amxc_htable_it_clean(&entry->it, mod_upnp_clean_device_entry);
            goto exit;
        }
    }

    amxc_htable_insert(entry_table, udn, &entry->it);

    // Sync the gmap device with the parameters from the UPNP datamodel
    when_failed_trace(mod_upnp_sync_device_params(entry, GETP_CHAR(data, "parameters.DiscoveryDevice")), exit, ERROR, "Could not sync the %s device object", udn);

    // link device with upper device
    mod_upnp_link_devices(data);

    // add services that match with the device but already exist
    add_already_present_services(GETP_CHAR(data, "parameters.UDN"));

exit:
    amxc_string_clean(&udn_string);
    amxc_var_delete(&gmap_dev);
    return;
}

void upnp_add_service_instance(UNUSED const char* const sig_name,
                               const amxc_var_t* const data,
                               UNUSED void* const priv) {
    char* dev = get_udn_from_parent_path(GETP_CHAR(data, "parameters.ParentDevice"));
    sync_ctx_service_llist_entry_t* sync_entry = NULL;
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();

    if(service_already_present(dev, GETP_CHAR(data, "parameters.ServiceId")) ||
       (amxc_htable_get(entry_table, dev) == NULL)) {
        free(dev);
        goto exit;
    }

    sync_entry = calloc(1, sizeof(sync_ctx_service_llist_entry_t));
    amxc_llist_it_init(&sync_entry->it);

    sync_entry->device_name = dev;
    sync_entry->upnp_index = GET_INT32(data, "index");
    sync_entry->gmap_index = gmap_add_instance(sync_entry->device_name, "Service.", NULL);

    when_failed_trace(mod_upnp_sync_device_service(sync_entry), exit, ERROR,
                      "Could not sync the service object '%s' for the %s device", GETP_CHAR(data, "parameters.ServiceId"), sync_entry->device_name);

exit:
    return;
}

void upnp_remove_deviceinstance(UNUSED const char* const sig_name,
                                UNUSED const amxc_var_t* const data,
                                UNUSED void* const priv) {
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();
    amxc_string_t name;
    amxc_string_init(&name, 0);
    amxc_string_setf(&name, "%s%d", UPNP_PREFIX, GET_INT32(data, "index"));

    amxc_htable_it_t* hit = amxc_htable_get(entry_table, amxc_string_get(&name, 0));
    ctx_htable_device_entry_t* entry = amxc_container_of(hit, ctx_htable_device_entry_t, it);
    amxc_var_t* topo = gmap_device_topology(amxc_string_get(&name, 0), "", 0, "");
    amxc_var_t* udevs = amxc_var_get_path(topo, "UDevice", AMXC_VAR_FLAG_DEFAULT);
    amxc_var_t* ldevs = amxc_var_get_path(topo, "LDevice", AMXC_VAR_FLAG_DEFAULT);

    // unlink the linked devices
    amxc_var_for_each(var, udevs) {
        gmap_devices_unlink(GET_CHAR(var, "Alias"), amxc_string_get(&name, 0));
    }

    amxc_var_for_each(var, ldevs) {
        gmap_devices_unlink(amxc_string_get(&name, 0), GET_CHAR(var, "Alias"));
    }

    // remove the device
    gmap_devices_destroyDevice(amxc_string_get(&name, 0));

    // clean op the amxs_sync_ctx_t params
    when_null(hit, exit);
    when_null(entry, exit);
    amxc_llist_clean(&entry->ctx_services_llist, mod_upnp_clean_sync_entry);
    amxc_htable_it_clean(hit, mod_upnp_clean_device_entry);

exit:
    amxc_string_clean(&name);
    amxc_var_clean(udevs);
    amxc_var_clean(ldevs);
    amxc_var_delete(&topo);
    return;
}

void upnp_remove_serviceinstance(UNUSED const char* const sig_name,
                                 UNUSED const amxc_var_t* const data,
                                 UNUSED void* const priv) {
    int32_t upnp_index = GET_INT32(data, "index");
    int32_t gmap_index = 0;
    char* dev = get_udn_from_parent_path(GETP_CHAR(data, "parameters.ParentDevice"));
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();
    amxc_htable_it_t* it = NULL;
    ctx_htable_device_entry_t* entry = NULL;
    amxc_var_t* gmap_dev = NULL;

    it = amxc_htable_get(entry_table, dev);

    if(it != NULL) {
        entry = amxc_htable_it_get_data(it, ctx_htable_device_entry_t, it);

        amxc_llist_for_each(lit, &entry->ctx_services_llist) {
            sync_ctx_service_llist_entry_t* sync_entry = amxc_llist_it_get_data(lit, sync_ctx_service_llist_entry_t, it);

            if(sync_entry->upnp_index == upnp_index) {
                gmap_index = sync_entry->gmap_index;
                amxc_llist_it_clean(lit, mod_upnp_clean_sync_entry);
                break;
            }
        }

        gmap_delete_instance(dev, "Service", gmap_index);
    }

    free(dev);
    amxc_var_delete(&gmap_dev);
}
