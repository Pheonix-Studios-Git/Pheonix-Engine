#include <pstdlib.h>

#include <Common/err-codes.h>
#include <Common/application_connector.h>

#include <Systems/core/initializer.h>

static ConnectionInterface active_connection_interface = {0};
static bool initialized = false;

__PFUNC t_err_codes px_initialize(ConnectionInterface connection_interface) {
	if (initialized) return ERR_ALREADY_INITIALIZED;
	
	active_connection_interface = connection_interface;
	initialized = true;

	return ERR_SUCCESS;
}

__PFUNC t_err_codes px_update_connection_interface(ConnectionInterface new_connection_interface) {
	if (!initialized) return ERR_NOT_INITIALIZED;

	active_connection_interface = new_connection_interface;
	return ERR_SUCCESS;
}

ConnectionInterface* px_get_connection_interface(void) {
	if (!initialized) return NULL;
	return &active_connection_interface;
}
