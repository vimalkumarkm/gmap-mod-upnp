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

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "gmap-mod-upnp.h"

#include "../test/common/dummy.h"
#include <amxo/amxo_mibs.h>

#define ME "upnpDev"
#define UPNP_DEVICE_PATH "UPnPDescription.DeviceInstance."
#define UPNP_SERVICE_PATH "UPnPDescription.ServiceInstance."


static amxs_status_t mod_upnp_sync_device_params(ctx_htable_device_entry_t* entry) {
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

static char* get_udn_from_parent_path(const char* parent_path) {
    amxc_string_t dev;
    char* udn = NULL;

    amxc_string_init(&dev, 36);
    amxc_string_set(&dev, parent_path);
    amxc_string_replace(&dev, UPNP_DEVICE_PATH, "", 1);
    amxc_string_replace(&dev, ".", "", 1);

    udn = amxc_string_take_buffer(&dev);

    amxc_string_clean(&dev);
    return udn;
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
        const char* child_udn = GET_CHAR(var, "UDN");
        const char* child_parent_path = GET_CHAR(var, "ParentDevice");
        char* child_parent = get_udn_from_parent_path(child_parent_path);

        gmap_parent = gmap_device_get(child_parent, GMAP_NO_DETAILS | GMAP_NO_ACTIONS);
        gmap_child = gmap_device_get(child_udn, GMAP_NO_DETAILS | GMAP_NO_ACTIONS);

        if((strcmp(udn, child_parent) == 0) && gmap_parent && gmap_child) {
            ret = gmap_devices_setLink(udn, child_udn, "upnp") == 1 ? amxd_status_ok : amxd_status_unknown_error;
        }

        free(child_parent);
        amxc_var_delete(&gmap_parent);
        amxc_var_delete(&gmap_child);
        when_failed(ret, exit);
    }

exit:
    amxc_var_clean(&devices);
    return ret;
}

static amxd_status_t mod_upnp_link_devices(const amxc_var_t* const data) {
    int ret = 0;
    const char* parent_path = GETP_CHAR(data, "parameters.ParentDevice");
    const char* udn = GETP_CHAR(data, "parameters.UDN");

    // Check if the ParentDevice param is filled in. If not the device is a root device.
    // In that case the UDevice will be the gmap device that contains the same IP address.
    if((parent_path == NULL) || (parent_path[0] == '\0')) {
        char* ip_dev = gmap_devices_findByIp(GETP_CHAR(data, "parameters.IPAddress"));

        // Check that there are no lower devices not yet linked, but already present in gmap
        ret = link_all_lower_devices(udn);
        when_failed(ret, exit);

        // Use the IP address to get the device key of the gmap parent device
        when_str_empty(ip_dev, exit);
        ret = gmap_devices_setLink(ip_dev, udn, "upnp") == 1 ? amxd_status_ok : amxd_status_unknown_error;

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

static int add_already_present_services(ctx_htable_device_entry_t* entry) {
    int ret = 1;
    amxc_string_t expr;
    amxc_var_t services;
    amxb_bus_ctx_t* upnp_ctx = amxb_be_who_has(UPNP_SERVICE_PATH);

    amxc_var_init(&services);
    amxc_string_init(&expr, 0);

    amxc_string_appendf(&expr, "%s[ParentDevice == '%s%s.'].", UPNP_SERVICE_PATH, UPNP_DEVICE_PATH, entry->device_name);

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

    // check that device exists first???
    ctx_htable_device_entry_t* entry = calloc(1, sizeof(ctx_htable_device_entry_t));
    amxc_var_t* gmap_dev = NULL;
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();

    amxc_llist_init(&entry->ctx_services_llist);

    const char* udn = GETP_CHAR(data, "parameters.UDN");
    entry->index = GET_INT32(data, "index");

    when_str_empty(udn, exit);
    entry->device_name = strdup(udn);

    amxc_htable_it_init(&entry->it);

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
    when_failed_trace(mod_upnp_sync_device_params(entry), exit, ERROR, "Could not sync the %s device object", udn);

    // link device with upper device
    mod_upnp_link_devices(data);

    // add services that match with the device but already exist
    add_already_present_services(entry);

exit:
    amxc_var_delete(&gmap_dev);
    return;
}

void upnp_add_service_instance(UNUSED const char* const sig_name,
                               const amxc_var_t* const data,
                               UNUSED void* const priv) {
    amxc_string_t dev;
    sync_ctx_service_llist_entry_t* sync_entry = NULL;
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();

    amxc_string_init(&dev, 36);
    amxc_string_set(&dev, GETP_CHAR(data, "parameters.ParentDevice"));

    amxc_string_replace(&dev, UPNP_DEVICE_PATH, "", 1);
    amxc_string_replace(&dev, ".", "", 1);
    when_str_empty(amxc_string_get(&dev, 0), exit);

    when_true(
        (service_already_present(amxc_string_get(&dev, 0), GETP_CHAR(data, "parameters.ServiceId")) ||
         amxc_htable_get(entry_table, amxc_string_get(&dev, 0)) == NULL),
        exit
        );

    sync_entry = calloc(1, sizeof(sync_ctx_service_llist_entry_t));
    amxc_llist_it_init(&sync_entry->it);

    sync_entry->device_name = amxc_string_take_buffer(&dev);
    sync_entry->upnp_index = GET_INT32(data, "index");

    sync_entry->gmap_index = gmap_add_instance(sync_entry->device_name, "Service.", NULL);
    when_failed_trace(mod_upnp_sync_device_service(sync_entry), exit, ERROR,
                      "Could not sync the service object '%s' for the %s device", GETP_CHAR(data, "parameters.ServiceId"), sync_entry->device_name);

exit:
    amxc_string_clean(&dev);
}

/* void upnp_add_service_instance(UNUSED const char* const sig_name,
                               const amxc_var_t* const data,
                               UNUSED void* const priv) {
    amxc_string_t dev;
    sync_ctx_service_llist_entry_t* sync_entry = calloc(1, sizeof(sync_ctx_service_llist_entry_t));
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();

    amxc_string_init(&dev, 36);
    amxc_llist_it_init(&sync_entry->it);

    amxc_string_set(&dev, GETP_CHAR(data, "parameters.ParentDevice"));

    amxc_string_replace(&dev, UPNP_DEVICE_PATH, "", 1);
    amxc_string_replace(&dev, ".", "", 1);

    when_str_empty(amxc_string_get(&dev, 0), exit)

    sync_entry->device_name = amxc_string_take_buffer(&dev);
    sync_entry->upnp_index = GET_INT32(data, "index");

    if(service_already_present(sync_entry->device_name, GETP_CHAR(data, "parameters.ServiceId")) ||
       (amxc_htable_get(entry_table, sync_entry->device_name) == NULL)) {
        free(sync_entry->device_name);
        amxc_llist_it_clean(&sync_entry->it, NULL);
        free(sync_entry);
        goto exit;
    }

    sync_entry->gmap_index = gmap_add_instance(sync_entry->device_name, "Service.", NULL);
    when_failed_trace(mod_upnp_sync_device_service(sync_entry), exit, ERROR,
                      "Could not sync the service object '%s' for the %s device", GETP_CHAR(data, "parameters.ServiceId"), sync_entry->device_name);

   exit:
    amxc_string_clean(&dev);
   } */

void upnp_remove_deviceinstance(UNUSED const char* const sig_name,
                                UNUSED const amxc_var_t* const data,
                                UNUSED void* const priv) {
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();
    const char* udn = GETP_CHAR(data, "parameters.UDN");
    amxc_htable_it_t* hit = amxc_htable_get(entry_table, udn);
    ctx_htable_device_entry_t* entry = amxc_container_of(hit, ctx_htable_device_entry_t, it);
    amxc_var_t* topo = gmap_device_topology(udn, "", 0, "");
    amxc_var_t* udevs = amxc_var_get_path(topo, "UDevice", AMXC_VAR_FLAG_DEFAULT);
    amxc_var_t* ldevs = amxc_var_get_path(topo, "LDevice", AMXC_VAR_FLAG_DEFAULT);


    // unlink the linked devices
    amxc_var_for_each(var, udevs) {
        gmap_devices_unlink(GET_CHAR(var, "Alias"), udn);
    }

    amxc_var_for_each(var, ldevs) {
        gmap_devices_unlink(udn, GET_CHAR(var, "Alias"));
    }

    // remove the device
    gmap_devices_destroyDevice(entry->device_name);

    // clean op the amxs_sync_ctx_t params
    when_null(hit, exit);
    when_null(entry, exit);
    amxc_llist_clean(&entry->ctx_services_llist, mod_upnp_clean_sync_entry);
    amxc_htable_it_clean(hit, mod_upnp_clean_device_entry);

exit:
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
    amxc_string_t dev;
    amxc_htable_t* entry_table = mod_upnp_get_entry_table();
    amxc_htable_it_t* it = NULL;
    ctx_htable_device_entry_t* entry = NULL;
    amxc_var_t* gmap_dev = NULL;

    amxc_string_init(&dev, 36);
    amxc_string_set(&dev, GETP_CHAR(data, "parameters.ParentDevice"));

    amxc_string_replace(&dev, UPNP_DEVICE_PATH, "", 1);
    amxc_string_replace(&dev, ".", "", 1);

    it = amxc_htable_get(entry_table, amxc_string_get(&dev, 0));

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

        gmap_delete_instance(amxc_string_get(&dev, 0), "Service", gmap_index);
    }

    amxc_var_delete(&gmap_dev);
    amxc_string_clean(&dev);
}
