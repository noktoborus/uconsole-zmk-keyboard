if(CONFIG_BOARD_UCONSOLE_KEYBOARD)
  target_include_directories(app PRIVATE include)
  target_sources(app PRIVATE src/trackball.c src/gamepad.c)
endif()
