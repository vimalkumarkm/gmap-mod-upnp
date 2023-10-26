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

#ifndef __DUMMY_H__
#define __DUMMY_H__

#include <amxc/amxc.h>
#include <amxp/amxp.h>

#include <amxd/amxd_types.h>
#include <amxo/amxo.h>

#include <amxb/amxb.h>

int test_register_dummy(void);
int test_unregister_dummy(void);
int test_load_dummy_remote(const char* odl);
amxo_parser_t* test_get_parser(void);
amxd_dm_t* test_get_dm(void);
void handle_events(void);

#endif  /* __DUMMY_H__ */
