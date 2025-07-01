idf_component_register(SRCS "gait_controller.c"
                    INCLUDE_DIRS "include"
                    REQUIRES 
                            "servo_driver"
                            "cmd_parser")
