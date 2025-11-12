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

#if !defined(__GMAP_MOD_UPNP_SERVICE_H__)
#define __GMAP_MOD_UPNP_SERVICE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <gmap/gmap_devices.h>
#include <gmap/gmap_device.h>
#include <gmap/gmap.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>

amxd_status_t _get(amxd_object_t* object,
                   amxd_function_t* func,
                   amxc_var_t* args,
                   amxc_var_t* ret);
amxd_status_t _createDevice(amxd_object_t* object,
                            amxd_function_t* func,
                            amxc_var_t* args,
                            amxc_var_t* ret);
amxd_status_t _destroyDevice(amxd_object_t* object,
                             amxd_function_t* func,
                             amxc_var_t* args,
                             amxc_var_t* ret);
amxd_status_t _linkAdd(amxd_object_t* object,
                       amxd_function_t* func,
                       amxc_var_t* args,
                       amxc_var_t* ret);
amxd_status_t _linkRemove(amxd_object_t* object,
                          amxd_function_t* func,
                          amxc_var_t* args,
                          amxc_var_t* ret);
amxd_status_t _topology(amxd_object_t* object,
                        amxd_function_t* func,
                        amxc_var_t* args,
                        amxc_var_t* ret);
amxd_status_t _find(amxd_object_t* object,
                    amxd_function_t* func,
                    amxc_var_t* args,
                    amxc_var_t* ret);
bool __wrap_gmap_query_open_ext_2(gmap_query_t** query,
                                  const char* expression,
                                  const char* name,
                                  gmap_query_flags_t flags,
                                  gmap_query_cb_t fn,
                                  void* user_data);

int test_mod_upnp_setup(void** state);
int test_mod_upnp_teardown(void** state);

void test_mod_upnp_adds_existing_devices(void** state);
void test_server_parameter_set_at_beginning(void** state);
void test_mod_upnp_add_second_service_instance(void** state);
void test_mod_upnp_add_device_with_non_existing_parent(void** state);
void test_mod_upnp_add_device_parent_later(void** state);
void test_mod_upnp_add_ip_device_later(void** state);
void test_mod_upnp_add_lower_linked_device(void** state);
void test_add_service_before_device_instance(void** state);
void test_server_parameter_set_later(void** state);
void test_server_parameter_set_in_between(void** state);
void test_mod_upnp_remove_service_instance(void** state);
void test_mod_upnp_remove_device_instance(void** state);
void test_mod_upnp_clean_up_service_twice(void** state);
void test_mod_upnp_remove_device_unlinks_linked_devices(void** state);

#ifdef __cplusplus
}
#endif

#endif  /* __GMAP_MOD_UPNP_SERVICE_H__ */
