if(CONFIG_BOARD_UCONSOLE_KEYBOARD)
  zephyr_library()
  zephyr_library_sources(src/trackball.c)
endif()
