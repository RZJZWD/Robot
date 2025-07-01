idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES 
                        "servo_driver"
                        "wifi_driver"
                        "http_server"
                        "cmd_parser"
                        "gait_controller"
                        "nvs_flash")