#include <stdio.h>
#include "esp_log.h"
#include "esp_check.h"
#include "http_server.h"
#include "cmd_parser.h"
#include "wifi_driver.h"

#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define EXAMPLE_HTTP_QUERY_KEY_MAX_LEN  (64)
static const char *TAG = "HTTP";
static httpd_handle_t server = NULL;        //置空esp_http_server实例的句柄

// 简单的HTML头部
static const char* html_header = 
    "<!DOCTYPE html>"
    "<html><head>"
    "<meta charset=\"UTF-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
    "<title>ESP32控制</title>"
    "<style>"
    "body { font-family: Arial, sans-serif; max-width: 500px; margin: 0 auto; padding: 20px; }"
    "h1 { color: #333; }"
    "form { margin: 20px 0; }"
    "input[type=text], input[type=password] { width: 100%; padding: 10px; margin: 5px 0; }"
    "input[type=submit] { padding: 10px 20px; background: #4CAF50; color: white; border: none; cursor: pointer; }"
    "input[type=submit]:hover { background: #45a049; }"
    ".status { padding: 10px; background: #f0f0f0; margin: 10px 0; }"
    "</style>"
    "</head><body>";

// 简单的HTML尾部
static const char* html_footer = "</body></html>";

// 配网页面
static const char* html_form = 
    "<h1>WiFi配置</h1>"
    "<form action='/config'>"
    "<label for='ssid'>WiFi名称:</label>"
    "<input type='text' id='ssid' name='ssid' required><br>"
    "<label for='password'>密码:</label>"
    "<input type='password' id='password' name='password'><br>"
    // "<h3>静态IP (可选)</h3>"
    // "<label for='ip'>IP地址:</label>"
    // "<input type='text' id='ip' name='ip'><br>"
    // "<label for='gw'>网关:</label>"
    // "<input type='text' id='gw' name='gw'><br>"
    // "<label for='netmask'>子网掩码:</label>"
    // "<input type='text' id='netmask' name='netmask'><br>"
    "<input type='submit' value='连接'>"
    "</form>";

// 配置成功页面
static const char* html_success = 
    "<h1>配置成功!</h1>"
    "<div class='status'>"
    "<p>正在连接网络...</p>"
    "<p><a href='/device'>下一步</a></p>"
    "</div>";

//配置错误
static const char* html_error = 
    "<h1>配置错误</h1>"
    "<div class='status'>"
    "<p>请输入有效的WiFi名称</p>"
    "<p><a href='/'>返回配置页面</a></p>"
    "</div>";

// 连接页面
static const char* html_device = 
    "<h1>设备控制</h1>"
    "<div class='status'>"
    "<p>设备已连接</p>"
    "<p>IP地址: %s</p>"
    "<p><a href='http://%s/command'>访问设备</a></p>"
    "</div>"
    "<p><a href='http://%s/closeap'>关闭AP模式</a></p>";

// AP关闭页面
static const char* html_ap_off = 
    "<h1>AP模式已关闭</h1>"
    "<div class='status'>"
    "<p>使用ip地址<a href=http://%s/command>访问设备</a></p>"
    "</div>";

static const char* html_control = 
    "<h1 style='text-align:center'>机器人控制</h1>"
    "<div style='margin:20px auto;text-align:center'>"
    "<label>速度值：<input type='number' id='speed' min='1' max='100' value='70' style='width:80px'></label>"
    "</div>"
    "<div style='display:flex;flex-direction:column;align-items:center;gap:12px'>"
    "<button style='padding:12px 24px;font-size:18px;min-width:60px' onclick='sendCmd(\"forward\")'>↑</button>"
    "<div style='display:flex;gap:8px'>"
    "<button style='padding:12px 24px;font-size:18px;min-width:60px' onclick='sendCmd(\"left\")'>←</button>"
    "<button style='padding:12px 24px;font-size:18px;min-width:60px' onclick='sendCmd(\"right\")'>→</button>"
    "</div>"
    "<button style='padding:12px 24px;font-size:18px;min-width:60px' onclick='sendCmd(\"backward\")'>↓</button>"
    "<button style='padding:12px 24px;font-size:18px;background:#ff4444' onclick='sendCmd(\"stop\")'>紧急停止</button>"
    "</div>"
    "<script>"
    "function sendCmd(cmd){"
    "  let speed=document.getElementById('speed').value;"
    "  fetch(`http://%s/command?cmd=${cmd}&speed=${speed}`);"
    "}"
    "</script>";



/* URI 处理函数，在客户端发起 GET /helloworld 请求时被调用 */
/* An HTTP GET handler */
static esp_err_t hello_world_handler(httpd_req_t *req)
{
	char *buf;
	size_t buf_len;

	/* Get header value string length and allocate memory for length + 1,
	 * extra byte for null termination */
	buf_len = httpd_req_get_hdr_value_len(req, "Host") + 1;
	if (buf_len > 1)
	{
		buf = malloc(buf_len);
		ESP_RETURN_ON_FALSE(buf, ESP_ERR_NO_MEM, TAG, "buffer alloc failed");
		/* Copy null terminated value string into buffer */
		if (httpd_req_get_hdr_value_str(req, "Host", buf, buf_len) == ESP_OK)
		{
			ESP_LOGI(TAG, "Found header => Host: %s", buf);
		}
		free(buf);
	}

	buf_len = httpd_req_get_hdr_value_len(req, "Test-Header-2") + 1;
	if (buf_len > 1)
	{
		buf = malloc(buf_len);
		ESP_RETURN_ON_FALSE(buf, ESP_ERR_NO_MEM, TAG, "buffer alloc failed");
		if (httpd_req_get_hdr_value_str(req, "Test-Header-2", buf, buf_len) == ESP_OK)
		{
			ESP_LOGI(TAG, "Found header => Test-Header-2: %s", buf);
		}
		free(buf);
	}

	buf_len = httpd_req_get_hdr_value_len(req, "Test-Header-1") + 1;
	if (buf_len > 1)
	{
		buf = malloc(buf_len);
		ESP_RETURN_ON_FALSE(buf, ESP_ERR_NO_MEM, TAG, "buffer alloc failed");
		if (httpd_req_get_hdr_value_str(req, "Test-Header-1", buf, buf_len) == ESP_OK)
		{
			ESP_LOGI(TAG, "Found header => Test-Header-1: %s", buf);
		}
		free(buf);
	}


	/* Set some custom headers */
	//设置自定义头
	httpd_resp_set_hdr(req, "Custom-Header-1", "Custom-Value-1");
	httpd_resp_set_hdr(req, "Custom-Header-2", "Custom-Value-2");

	/* Send response with custom headers and body set as the
	 * string passed in user context*/
	const char *resp_str = (const char *)req->user_ctx;		
	httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);	//发送resp_str字符串内容

	/* After sending the HTTP response the old HTTP request
	 * headers are lost. Check if HTTP request headers can be read now. */
	//响应http旧请求后检查
	if (httpd_req_get_hdr_value_len(req, "Host") == 0)
	{
		ESP_LOGI(TAG, "Request headers lost");
	}
	return ESP_OK;
}

static const httpd_uri_t hello_world = {
    .uri = "/helloworld",
    .method = HTTP_GET,
    .handler = hello_world_handler,
    .user_ctx = "Hello World!",
};

// static esp_err_t get_status_handler(httpd_req_t *req){
// 	command_params_t get_status_handler;
// 	if(command_get_current_command(&get_status_handler)!=0){
// 		httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid command");
//         return ESP_OK;
// 	}
// 	char statusString[100];
// 	sprintf(statusString,"Command set: %s, Speed: %d%%, Continuous: %d",
// 			cmd_strings[get_status_handler.type], get_status_handler.speed, get_status_handler.is_continuous);
// 	httpd_resp_send(req, statusString, HTTPD_RESP_USE_STRLEN);
// 	return ESP_OK;
// }

// static const httpd_uri_t uri_get_status = {
//     .uri = "/status",
//     .method = HTTP_GET,
//     .handler = get_status_handler,
//     .user_ctx = NULL,
// };


// HTTP请求处理函数
static esp_err_t root_handler(httpd_req_t *req)
{
    char *html_content = NULL;
    
    if (ap_active && !sta_connected) {
        // 显示配网页面
        size_t len = strlen(html_header) + strlen(html_form) + strlen(html_footer) + 1;
        html_content = malloc(len);
        if (html_content) {
            snprintf(html_content, len, "%s%s%s", html_header, html_form, html_footer);
            httpd_resp_send(req, html_content, HTTPD_RESP_USE_STRLEN);
            free(html_content);
            return ESP_OK;
        }
    } else if (sta_connected) {
        // 显示成功页面
        size_t len = strlen(html_header) + strlen(html_success) + strlen(html_footer) + 1;
        html_content = malloc(len);
        if (html_content) {
            snprintf(html_content, len, "%s%s%s", html_header, html_success, html_footer);
            httpd_resp_send(req, html_content, HTTPD_RESP_USE_STRLEN);
            free(html_content);
            return ESP_OK;
        }
    }
    
    // 默认响应
    httpd_resp_send(req, "设备状态未知", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}
static httpd_uri_t root_uri = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = root_handler
};


//配置函数
static esp_err_t config_handler(httpd_req_t *req)
{
    char query[200];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK) {
        httpd_resp_send(req, "无效请求", HTTPD_RESP_USE_STRLEN);
        return ESP_FAIL;
    }
    
    wifi_info_config_t config = {0};
    
    httpd_query_key_value(query, "ssid", config.ssid, sizeof(config.ssid));
    httpd_query_key_value(query, "password", config.password, sizeof(config.password));
    
    ESP_LOGI("HTTP", "收到配置: SSID=%s, PASSWORD=%s", config.ssid, config.password);

    // 保存配置到NVS
    wifi_save_config(&config);
    
    // 设置STA配置
    wifi_config_sta(&config);
    xSemaphoreTake(wifiStaConnectedHandle, pdTICKS_TO_MS(500));
    // 显示成功页面
    if(sta_connected == true){
        size_t len = strlen(html_header) + strlen(html_success) + strlen(html_footer) + 1;
        char *html_content = malloc(len);
        if (html_content)
        {
            snprintf(html_content, len, "%s%s%s", html_header, html_success, html_footer);
            httpd_resp_send(req, html_content, HTTPD_RESP_USE_STRLEN);
            free(html_content);
            return ESP_OK;
        }
        httpd_resp_send(req, "配置已保存", HTTPD_RESP_USE_STRLEN);
    }
    else if(sta_connected == false){
        wifi_clear_config();
        // 显示错误页面
        size_t len = strlen(html_header) + strlen(html_error) + strlen(html_footer) + 1;
        char *html_content = malloc(len);
        if (html_content) {
            snprintf(html_content, len, "%s%s%s", html_header, html_error, html_footer);
            httpd_resp_send(req, html_content, HTTPD_RESP_USE_STRLEN);
            free(html_content);
            return ESP_OK;
        }
        httpd_resp_send(req, "配置已删除", HTTPD_RESP_USE_STRLEN);
    }
    
    return ESP_OK;
}
static httpd_uri_t config_uri = {
            .uri = "/config",
            .method = HTTP_GET,
            .handler = config_handler
};


//设备控制
static esp_err_t device_handler(httpd_req_t *req)
{
    char html_device_temp[256];
    snprintf(html_device_temp, sizeof(html_device_temp), html_device, sta_ip, sta_ip, sta_ip);
    size_t len = strlen(html_header) + strlen(html_device_temp) + strlen(html_footer) + 1;
    char *html_content = malloc(len);
    if (html_content) {
        snprintf(html_content, len, "%s%s%s", html_header, html_device_temp, html_footer);
        httpd_resp_send(req, html_content, HTTPD_RESP_USE_STRLEN);
        free(html_content);
        return ESP_OK;
    }
    // 重定向回根页面
    httpd_resp_set_status(req, "303 See Other");
    httpd_resp_set_hdr(req, "Location", "/");
    httpd_resp_send(req, NULL, 0);
    
    return ESP_OK;
}
static httpd_uri_t device_uri = {
            .uri = "/device",
            .method = HTTP_GET,
            .handler = device_handler
};


//关闭ap
static esp_err_t closeap_handler(httpd_req_t *req)
{
    wifi_close_ap();
    
    // 显示AP关闭页面
    char html_ap_off_temp[256];
    snprintf(html_ap_off_temp, sizeof(html_ap_off_temp), html_ap_off, sta_ip);
    
    size_t len = strlen(html_header) + strlen(html_ap_off_temp) + strlen(html_footer) + 1;
    char *html_content = malloc(len);
    if (html_content) {
        snprintf(html_content, len, "%s%s%s", html_header, html_ap_off_temp, html_footer);
        httpd_resp_send(req, html_content, HTTPD_RESP_USE_STRLEN);
        free(html_content);
        return ESP_OK;
    }
    
    httpd_resp_send(req, "AP模式已关闭", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}
static httpd_uri_t closeap_uri = {
            .uri = "/closeap",
            .method = HTTP_GET,
            .handler = closeap_handler
};

// favicon.ico 处理函数
static esp_err_t favicon_handler(httpd_req_t *req)
{
    // 直接返回空响应
    httpd_resp_set_status(req, "204 No Content");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}
// 添加 favicon.ico 处理
static httpd_uri_t favicon_uri = {
            .uri = "/favicon.ico",
            .method = HTTP_GET,
            .handler = favicon_handler
};

//指令解析函数
static esp_err_t set_cmd_handler(httpd_req_t *req){
    char html_control_temp[1024];
    snprintf(html_control_temp, sizeof(html_control_temp), html_control, sta_ip);
    size_t len = strlen(html_header) + strlen(html_control_temp) + strlen(html_footer) + 1;
    char *html_content = malloc(len);
    if (html_content) {
        snprintf(html_content, len, "%s%s%s", html_header, html_control_temp, html_footer);
        httpd_resp_send(req, html_content, HTTPD_RESP_USE_STRLEN);
        free(html_content);
    }

	if(command_parse_http_get(req->uri)!=0){
		httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid command");
        return ESP_OK;
	}
	httpd_resp_send(req, "OK", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static const httpd_uri_t cmdControl_uri = {
    .uri = "/command",
    .method = HTTP_GET,
    .handler = set_cmd_handler,
    .user_ctx = NULL,
};


httpd_handle_t start_webserver(void){
    //生成默认http配置参数
    httpd_config_t http_config = HTTPD_DEFAULT_CONFIG();
    http_config.max_uri_handlers = 8;       //最大uri数

    if (httpd_start(&server, &http_config) == ESP_OK) {
        /* 注册 URI 处理程序 */
        // httpd_register_uri_handler(server, &uri_get_status);
        httpd_register_uri_handler(server, &cmdControl_uri);
        httpd_register_uri_handler(server, &hello_world);
        httpd_register_uri_handler(server, &root_uri);
        httpd_register_uri_handler(server, &config_uri);
        httpd_register_uri_handler(server, &device_uri);
        httpd_register_uri_handler(server, &closeap_uri);
        httpd_register_uri_handler(server, &favicon_uri);
        ESP_LOGI(TAG, "Success starting server!");
        return server;
        
    }
    /* 如果服务器启动失败，返回的句柄是 NULL */
    ESP_LOGI(TAG, "Error starting server!");
    return NULL;
}

void stop_webserver(void){
    if (server) {
        httpd_stop(server);
        server = NULL;
        ESP_LOGI(TAG, "server stop");
    }
}

