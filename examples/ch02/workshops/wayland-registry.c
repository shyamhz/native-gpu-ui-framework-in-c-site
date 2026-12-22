#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wayland-client.h>

typedef struct {
    const char *required_interface;
    bool found;
} RegistryProbe;

static void note_global(void *context, struct wl_registry *registry,
                        uint32_t name, const char *interface, uint32_t version)
{
    (void)registry;
    (void)name;
    RegistryProbe *probe = context;
    printf("%s version %lu\n", interface, (unsigned long)version);
    if (strcmp(probe->required_interface, interface) == 0) {
        probe->found = true;
    }
}

static void note_removal(void *context, struct wl_registry *registry, uint32_t name)
{
    (void)context;
    (void)registry;
    (void)name;
}

int main(int argc, char **argv)
{
    if (argc > 2) {
        fputs("usage: wayland-registry [required-interface]\n", stderr);
        return 2;
    }

    RegistryProbe probe = {
        .required_interface = argc == 2 ? argv[1] : "xdg_wm_base",
        .found = false,
    };
    struct wl_display *display = wl_display_connect(NULL);
    if (!display) {
        perror("connect to Wayland");
        return 1;
    }

    struct wl_registry *registry = wl_display_get_registry(display);
    if (!registry) {
        perror("get Wayland registry");
        wl_display_disconnect(display);
        return 1;
    }

    const struct wl_registry_listener listener = {
        .global = note_global,
        .global_remove = note_removal,
    };
    int status = 1;
    if (wl_registry_add_listener(registry, &listener, &probe) < 0) {
        fputs("cannot install Wayland registry listener\n", stderr);
    } else if (wl_display_roundtrip(display) < 0) {
        perror("read Wayland registry");
    } else if (!probe.found) {
        fprintf(stderr, "global not advertised: %s\n", probe.required_interface);
        status = 3;
    } else {
        printf("found: %s\n", probe.required_interface);
        status = 0;
    }

    wl_registry_destroy(registry);
    wl_display_disconnect(display);
    return status;
}
