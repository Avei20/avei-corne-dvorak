# Repo-local ZMK module: the active Bluetooth slot on the right half's OLED.
if(CONFIG_PROFILE_NAMES)
  if(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    # Left half: sends the active slot across.
    zephyr_library()
    zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
    zephyr_library_sources(src/slot_sender.c)
  elseif(CONFIG_ZMK_DISPLAY_STATUS_SCREEN_BUILT_IN)
    # Right half: receives it and shows it.
    zephyr_library()
    zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
    zephyr_library_sources(src/slot_display.c)
  endif()
endif()
