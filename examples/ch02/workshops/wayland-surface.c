#define _POSIX_C_SOURCE 200809L

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>

#include "xdg-shell-client.h"

typedef struct {
    struct wl_compositor *compositor;
    struct xdg_wm_base *shell;
    struct wl_shm *shm;
    struct wl_surface *surface;
    struct wl_buffer *first;
    struct wl_buffer *second;
    struct wl_callback *frame;
    unsigned char *pixels;
    size_t mapped_size;
    int height;
    bool configured;
    bool closed;
    bool released;
    bool listener_failed;
} Lab;

static void ping(void *data, struct xdg_wm_base *shell, uint32_t serial)
{
    (void)data;
    printf("ping -> pong %u\n", serial);
    xdg_wm_base_pong(shell, serial);
}

static const struct xdg_wm_base_listener shell_listener = { .ping = ping };

static void global(void *data, struct wl_registry *registry, uint32_t name,
                   const char *interface, uint32_t version)
{
    Lab *lab = data;
    if (version < 1) return;
    if (!lab->compositor && strcmp(interface, "wl_compositor") == 0) {
        lab->compositor = wl_registry_bind(registry, name, &wl_compositor_interface, 1);
    } else if (!lab->shell && strcmp(interface, "xdg_wm_base") == 0) {
        lab->shell = wl_registry_bind(registry, name, &xdg_wm_base_interface, 1);
        if (lab->shell && xdg_wm_base_add_listener(lab->shell, &shell_listener, lab) < 0)
            lab->listener_failed = true;
    } else if (!lab->shm && strcmp(interface, "wl_shm") == 0) {
        lab->shm = wl_registry_bind(registry, name, &wl_shm_interface, 1);
    }
}

static void global_remove(void *data, struct wl_registry *registry, uint32_t name)
{
    (void)data;
    (void)registry;
    (void)name;
}

static const struct wl_registry_listener registry_listener = {
    .global = global, .global_remove = global_remove,
};

static void configure(void *data, struct xdg_surface *surface, uint32_t serial)
{
    Lab *lab = data;
    printf("configure %u -> ack %u\n", serial, serial);
    xdg_surface_ack_configure(surface, serial);
    lab->configured = true;
}

static const struct xdg_surface_listener surface_listener = { .configure = configure };

static void size_hint(void *data, struct xdg_toplevel *top, int32_t width,
                      int32_t height, struct wl_array *states)
{
    (void)data;
    (void)top;
    (void)states;
    printf("suggested size %d x %d\n", width, height);
}

static void close_requested(void *data, struct xdg_toplevel *top)
{
    (void)top;
    Lab *lab = data;
    lab->closed = true;
}

static const struct xdg_toplevel_listener toplevel_listener = {
    .configure = size_hint, .close = close_requested,
};

static void buffer_released(void *data, struct wl_buffer *buffer)
{
    Lab *lab = data;
    if (buffer == lab->first) {
        lab->released = true;
        puts("first buffer released: its storage may now be reused");
        lab->pixels[0] = 0x42;
        lab->pixels[1] = 0x8a;
        lab->pixels[2] = 0xbb;
        lab->pixels[3] = 255;
        puts("rewrote pixel (0, 0) only after release");
    }
}

static const struct wl_buffer_listener buffer_listener = { .release = buffer_released };

enum { WIDTH = 320, BYTES_PER_PIXEL = 4 };

static void pixel(unsigned char *out, unsigned char red, unsigned char green,
                  unsigned char blue)
{
    out[0] = blue;
    out[1] = green;
    out[2] = red;
    out[3] = 255;
}

static bool prepare_buffers(Lab *lab, int stride)
{
    const int bytes = stride * lab->height;
    char path[] = "/tmp/field-ledger-buffer-XXXXXX";
    int fd = mkstemp(path);
    if (fd < 0) return false;
    if (unlink(path) < 0 || ftruncate(fd, 2 * bytes) < 0) {
        close(fd);
        return false;
    }
    unsigned char *pixels = mmap(NULL, (size_t)(2 * bytes), PROT_READ | PROT_WRITE,
                                 MAP_SHARED, fd, 0);
    if (pixels == MAP_FAILED) {
        close(fd);
        return false;
    }
    lab->pixels = pixels;
    lab->mapped_size = (size_t)(2 * bytes);
    for (int y = 0; y < lab->height; ++y) {
        unsigned char *row_a = pixels + y * stride;
        unsigned char *row_b = pixels + bytes + y * stride;
        for (int x = 0; x < WIDTH; ++x) {
            pixel(row_a + x * BYTES_PER_PIXEL, 0x26, 0x7a, 0x72);
            if (x < WIDTH / 2) {
                pixel(row_b + x * BYTES_PER_PIXEL, 0x65, 0x41, 0x84);
            } else {
                pixel(row_b + x * BYTES_PER_PIXEL, 0xbb, 0x8a, 0x42);
            }
        }
    }
    struct wl_shm_pool *pool = wl_shm_create_pool(lab->shm, fd, 2 * bytes);
    close(fd);
    if (!pool) return false;
    lab->first = wl_shm_pool_create_buffer(pool, 0, WIDTH, lab->height, stride, WL_SHM_FORMAT_ARGB8888);
    lab->second = wl_shm_pool_create_buffer(pool, bytes, WIDTH, lab->height, stride, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    return lab->first && lab->second &&
           wl_buffer_add_listener(lab->first, &buffer_listener, lab) == 0;
}

static void commit_buffer(Lab *lab, struct wl_buffer *buffer)
{
    wl_surface_attach(lab->surface, buffer, 0, 0);
    wl_surface_damage(lab->surface, 0, 0, WIDTH, lab->height);
    wl_surface_commit(lab->surface);
}

static void first_frame(void *data, struct wl_callback *callback, uint32_t time)
{
    (void)time;
    Lab *lab = data;
    wl_callback_destroy(callback);
    lab->frame = NULL;
    commit_buffer(lab, lab->second);
    puts("second buffer committed");
}

static const struct wl_callback_listener frame_listener = { .done = first_frame };

int main(int argc, char **argv)
{
    const bool paint = argc == 2 &&
        (strcmp(argv[1], "--paint") == 0 || strcmp(argv[1], "--padded") == 0 ||
         strcmp(argv[1], "--short") == 0);
    if (argc != 1 && !paint) {
        fputs("usage: wayland-surface [--paint | --padded | --short]\n", stderr);
        return 2;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    Lab lab = { .height = paint && strcmp(argv[1], "--short") == 0 ? 120 : 200 };
    struct wl_display *display = wl_display_connect(NULL);
    if (!display) {
        perror("connect to Wayland");
        return 1;
    }
    struct wl_registry *registry = wl_display_get_registry(display);
    struct xdg_surface *shell_surface = NULL;
    struct xdg_toplevel *top = NULL;
    int status = 1;
    if (!registry || wl_registry_add_listener(registry, &registry_listener, &lab) < 0 ||
        wl_display_roundtrip(display) < 0 || lab.listener_failed || !lab.compositor || !lab.shell ||
        (paint && !lab.shm)) {
        fputs("registry exchange failed or a required global is missing\n", stderr);
        goto done;
    }
    lab.surface = wl_compositor_create_surface(lab.compositor);
    if (!lab.surface) goto done;
    shell_surface = xdg_wm_base_get_xdg_surface(lab.shell, lab.surface);
    if (!shell_surface || xdg_surface_add_listener(shell_surface, &surface_listener, &lab) < 0)
        goto done;
    top = xdg_surface_get_toplevel(shell_surface);
    if (!top || xdg_toplevel_add_listener(top, &toplevel_listener, &lab) < 0) goto done;
    xdg_toplevel_set_title(top, "Field Ledger: Wayland prerequisite");
    wl_surface_commit(lab.surface);
    puts("initial empty commit");
    while (!lab.configured && !lab.closed) {
        if (wl_display_dispatch(display) < 0) goto done;
    }
    if (!lab.configured || lab.closed) goto done;

    if (paint) {
        const int stride = WIDTH * BYTES_PER_PIXEL + (strcmp(argv[1], "--padded") == 0 ? 32 : 0);
        if (!prepare_buffers(&lab, stride)) {
            fputs("cannot prepare shared-memory buffers\n", stderr);
            goto done;
        }
        lab.frame = wl_surface_frame(lab.surface);
        if (!lab.frame || wl_callback_add_listener(lab.frame, &frame_listener, &lab) < 0)
            goto done;
        commit_buffer(&lab, lab.first);
        printf("first buffer committed: stride=%d\n", stride);
        printf("buffer dimensions: %d x %d\n", WIDTH, lab.height);
        while ((!lab.released || lab.frame) && !lab.closed) {
            if (wl_display_dispatch(display) < 0) goto done;
        }
        if (!lab.released || lab.frame) goto done;
    }
    if (wl_display_roundtrip(display) < 0) goto done;
    status = 0;

done:
    if (status != 0) fprintf(stderr, "lab stopped before its checkpoint (display error=%d)\n",
                             wl_display_get_error(display));
    if (lab.frame) wl_callback_destroy(lab.frame);
    if (lab.second) wl_buffer_destroy(lab.second);
    if (lab.first) wl_buffer_destroy(lab.first);
    if (top) xdg_toplevel_destroy(top);
    if (shell_surface) xdg_surface_destroy(shell_surface);
    if (lab.surface) wl_surface_destroy(lab.surface);
    if (lab.shm) wl_shm_destroy(lab.shm);
    if (lab.shell) xdg_wm_base_destroy(lab.shell);
    if (lab.compositor) wl_compositor_destroy(lab.compositor);
    if (registry) wl_registry_destroy(registry);
    if (status == 0 && wl_display_roundtrip(display) < 0) status = 1;
    wl_display_disconnect(display);
    if (lab.pixels) munmap(lab.pixels, lab.mapped_size);
    puts("disconnected");
    return status;
}
