# CI fixture for the custom-LVGL build hook (CMAKE_PROJECT_INCLUDE).
#
# Injected exactly like the documented zephyr-with-custom-lvgl.cmake at the
# repository root, but with one concrete customization active: forcing LVGL's
# default theme to dark mode. tests/self_test.c then checks that the screen
# background is dark:
#
#   west build -b native_sim/native/64 -- -DEXTRA_CONF_FILE=tests/self_test.conf \
#     -DCMAKE_PROJECT_INCLUDE=$PWD/tests/dark-theme.cmake
#   LV_Z_EXPECT_DARK=1 ./build/zephyr/zephyr.exe
#
# The dark check is turned on at run time (env var), not here, on purpose: if
# this hook ever stopped applying, the check would still run and fail.

if(NOT TARGET modules__lvgl)
  return()
endif()

# LV_THEME_DEFAULT_DARK is read both by the LVGL library (lv_display.c) and by
# the widgets demo, which is compiled into `app` -- so apply it to both targets.
foreach(_tgt modules__lvgl app)
  if(TARGET ${_tgt})
    target_compile_definitions(${_tgt} PRIVATE LV_THEME_DEFAULT_DARK=1)
  endif()
endforeach()

message(STATUS "[dark-theme] forced LV_THEME_DEFAULT_DARK=1")
