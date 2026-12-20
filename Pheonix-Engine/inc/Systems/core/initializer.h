#pragma once
#include <Common/func-export.h>

#include <Common/err-codes.h>
#include <Common/application_connector.h>

// Exported Functions
__PFUNC t_err_codes px_initialize(ConnectionInterface connection_interface);
__PFUNC t_err_codes px_update_connection_interface(ConnectionInterface new_connection_interface);

// Local functions
ConnectionInterface* px_get_connection_interface(void);