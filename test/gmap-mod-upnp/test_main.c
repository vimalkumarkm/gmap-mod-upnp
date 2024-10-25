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
#include "gmap-mod-upnp.h"
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <cmocka.h>

#include "test_upnp_service.h"


int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_mod_upnp_adds_existing_devices),
        cmocka_unit_test(test_server_parameter_set_at_beginning),
        cmocka_unit_test(test_mod_upnp_add_second_service_instance),
        cmocka_unit_test(test_mod_upnp_add_device_with_non_existing_parent),
        cmocka_unit_test(test_mod_upnp_add_device_parent_later),
        cmocka_unit_test(test_mod_upnp_add_ip_device_later),
        cmocka_unit_test(test_mod_upnp_add_lower_linked_device),
        cmocka_unit_test(test_add_service_before_device_instance),
        cmocka_unit_test(test_server_parameter_set_later),
        cmocka_unit_test(test_server_parameter_set_in_between),
        cmocka_unit_test(test_mod_upnp_remove_service_instance),
        cmocka_unit_test(test_mod_upnp_remove_device_instance),
        cmocka_unit_test(test_mod_upnp_remove_device_unlinks_linked_devices),
    };

    return cmocka_run_group_tests(tests, test_mod_upnp_setup, test_mod_upnp_teardown);
}
