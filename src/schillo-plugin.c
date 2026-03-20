/*
 * schillo-plugin.c
 * Plugin OBS Studio - Schillo Bible Display
 * Affiche des versets bibliques animés en overlay
 */

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/platform.h>
#include <util/dstr.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("schillo", "en-US")

#define SCHILLO_VERSION "1.0.0"
#define SCHILLO_OVERLAY_PORT 9876

/* ─── Forward declarations ─── */
static void schillo_open_main_window(void);
extern void schillo_start_overlay_server(int port);

/* ─── Module load / unload ─── */
bool obs_module_load(void)
{
    blog(LOG_INFO, "[Schillo] v%s loaded — Bible Display Plugin", SCHILLO_VERSION);

    /* Register menu entry in OBS Tools menu */
    obs_frontend_add_tools_menu_item(
        "Schillo — Affichage Biblique",
        schillo_open_main_window,
        NULL
    );

    /* Start embedded HTTP server for overlay */
    schillo_start_overlay_server(SCHILLO_OVERLAY_PORT);

    return true;
}

void obs_module_unload(void)
{
    blog(LOG_INFO, "[Schillo] unloaded");
}

/* ─── Open main control window (delegates to Qt UI) ─── */
static void schillo_open_main_window(void)
{
    /* The Qt window is implemented in schillo-ui.cpp */
    extern void schillo_show_control_panel(void);
    schillo_show_control_panel();
}
