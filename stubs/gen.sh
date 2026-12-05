#!/bin/sh
# Builds empty stub libraries so the mod gets the right DT_NEEDED entries.
# At runtime the launcher's own bionic linker provides the real symbols.
set -e
cd "$(dirname "$0")"
mk() { name=$1; shift; : > /tmp/ember_stub_$$.c; for f in "$@"; do echo "void $f(void){}" >> /tmp/ember_stub_$$.c; done
       gcc -shared -fPIC -nostdlib -fno-builtin -w -o $name -Wl,-soname,$name /tmp/ember_stub_$$.c; rm /tmp/ember_stub_$$.c; }
mk libc.so fopen fclose fgets fputs snprintf getenv clock_gettime time localtime_r memset memcpy memmove mkdir remove rename fread fwrite nanosleep setenv opendir readdir closedir
mk liblog.so __android_log_print
mk libEGL.so eglGetProcAddress eglQuerySurface
mk libmcpelauncher_gamewindow.so game_window_get_primary_window game_window_is_mouse_locked game_window_add_keyboard_callback \
   game_window_add_mouse_button_callback game_window_add_mouse_position_callback game_window_add_mouse_scroll_callback \
   game_window_add_window_creation_callback game_window_add_swap_buffers_callback
