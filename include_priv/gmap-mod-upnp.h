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
#ifndef UPNP_RESOLVE_H
#define UPNP_RESOLVE_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <amxc/amxc.h>
#include <amxc/amxc_string.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxo/amxo.h>
#include <amxb/amxb.h>
#include <amxs/amxs.h>

#include <gmap/gmap.h>
#include <gmap/extensions/ip/gmap_ext_ip_devices.h>
#include <gmap/gmap_devices.h>
#include <gmap/gmap_devices_flags.h>
#include <gmap/gmap_device.h>

#define ME "gmap_upnp"
#define PRIO 1

typedef struct _ctx_htable_entry {
    amxc_htable_it_t it;
    amxs_sync_ctx_t* ctx_device;
    amxs_sync_ctx_t* ctx_discovery;
    amxb_subscription_t* discover_device_subscription;
    amxc_llist_t ctx_services_llist;
    char* device_name;
    int32_t index;
} ctx_htable_device_entry_t;

typedef struct _sync_ctx_htable_entry {
    amxc_llist_it_t it;
    amxs_sync_ctx_t* ctx_service;
    char* device_name;
    int32_t gmap_index;
    int32_t upnp_index;
} sync_ctx_service_llist_entry_t;

typedef struct _query_htable_entry {
    amxc_htable_it_t it;
    gmap_query_t* query;
} query_htable_entry_t;

int _gmap_upnp_main(int reason, amxd_dm_t* dm, amxo_parser_t* parser);

void PRIVATE mod_upnp_clean_device_entry(const char* key, amxc_htable_it_t* it);

void PRIVATE mod_upnp_clean_sync_entry(amxc_llist_it_t* it);

void PRIVATE mod_upnp_clean_query_entry(const char* key, amxc_htable_it_t* it);

amxc_htable_t* PRIVATE mod_upnp_get_entry_table(void);

amxc_htable_t* PRIVATE mod_upnp_get_query_table(void);

void PRIVATE upnp_add_device_instance(const char* const sig_name,
                                      const amxc_var_t* const data,
                                      void* const priv);

void PRIVATE upnp_add_service_instance(const char* const sig_name,
                                       const amxc_var_t* const data,
                                       void* const priv);

void PRIVATE upnp_remove_deviceinstance(const char* const sig_name,
                                        const amxc_var_t* const data,
                                        void* const priv);

void PRIVATE upnp_remove_serviceinstance(const char* const sig_name,
                                         const amxc_var_t* const data,
                                         void* const priv);

#ifdef __cplusplus
}
#endif

#endif  /* UPNP_RESOLVE_H */
