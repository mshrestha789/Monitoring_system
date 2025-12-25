file(GLOB_RECURSE SRC_FILES 
     "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.c"
     "${CMAKE_CURRENT_SOURCE_DIR}/../lib/**/*.c"
)

idf_component_register(
    SRCS 
        "main.c"
        ${SRC_FILES}
    INCLUDE_DIRS 
        ""
        "../src"
        "../lib/ds18b20"
        "../lib/onewire"
		"../lib/aes"
)
