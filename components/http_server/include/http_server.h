#ifndef _HTTP_SERVER_H
#define _HTTP_SERVER_H

#include <stdint.h>
#include "esp_http_server.h"
#ifdef __cplusplus
extern "C" {
#endif

httpd_handle_t start_webserver(void);
void stop_webserver(void);

#ifdef _cplusplus
}
#endif

#endif
