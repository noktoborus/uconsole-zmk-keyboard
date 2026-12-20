if(CONFIG_BOARD_UCONSOLE_KEYBOARD)
  target_include_directories(app PRIVATE include)
  target_sources(app PRIVATE src/trackball.c src/trackball_hid.c src/gamepad.c src/lock.c src/volume.c)
  zephyr_link_libraries(-Wl,--wrap=raise_zmk_position_state_changed)
  if(CONFIG_LTO)
    # GCC can emit memset calls after the linker reads the libraries.
    zephyr_link_libraries(-Wl,-u,memset)
    # Keep combo before keymap so it can consume the original key presses.
    set_source_files_properties(${APPLICATION_SOURCE_DIR}/src/combo.c
      ${APPLICATION_SOURCE_DIR}/src/keymap.c TARGET_DIRECTORY app
      PROPERTIES COMPILE_OPTIONS -fno-lto)
    # Keep the position event call visible to the linker for --wrap.
    set_source_files_properties(${APPLICATION_SOURCE_DIR}/src/physical_layouts.c
      ${CMAKE_CURRENT_SOURCE_DIR}/src/lock.c TARGET_DIRECTORY app
      PROPERTIES COMPILE_OPTIONS -fno-lto)
  endif()
  target_sources_ifdef(CONFIG_ZMK_BACKLIGHT app PRIVATE src/backlight.c)
  target_sources_ifdef(CONFIG_REBOOT app PRIVATE src/reboot.c)
endif()
