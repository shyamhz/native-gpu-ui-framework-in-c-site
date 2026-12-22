#define _POSIX_C_SOURCE 200809L

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <wayland-client.h>

static int disconnect_probe(void)
{
    int peer[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, peer) < 0) {
        perror("socketpair");
        return 1;
    }
    struct wl_display *display = wl_display_connect_to_fd(peer[0]);
    close(peer[1]);
    if (!display) {
        perror("adopt local socket");
        return 1;
    }
    bool failed = wl_display_roundtrip(display) < 0;
    printf("round trip after peer closed: %s\n", failed ? "failed" : "unexpected success");
    wl_display_disconnect(display);
    puts("disconnected; not retrying");
    return failed ? 0 : 1;
}

static bool configured_commit(unsigned int serial, int width_hint, int height_hint,
                              int current_width, int current_height)
{
    const int width = width_hint == 0 ? current_width : width_hint;
    const int height = height_hint == 0 ? current_height : height_hint;
    printf("configure %u: %d x %d -> choose %d x %d\n",
           serial, width_hint, height_hint, width, height);
    printf("ack %u\n", serial);
    const size_t stride = (size_t)width * 4;
    const size_t bytes = stride * (size_t)height;
    unsigned char *buffer = malloc(bytes);
    if (!buffer) return false;
    memset(buffer, 0, bytes);
    printf("attach %d x %d (stride %zu, %zu bytes) -> commit\n",
           width, height, stride, bytes);
    free(buffer);
    return true;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--disconnect") == 0) return disconnect_probe();
    if (argc == 2 && strcmp(argv[1], "--transcript") == 0) {
        puts("model: ping 71 -> pong 71");
        puts("initial empty commit");
        return configured_commit(72, 480, 0, 320, 200) &&
               configured_commit(73, 0, 240, 480, 200) ? 0 : 1;
    }
    const bool wrong = argc == 2 && strcmp(argv[1], "--attach-early") == 0;
    if (argc != 1 && !wrong) {
        fputs("usage: wayland-order [--attach-early | --disconnect | --transcript]\n", stderr);
        return 2;
    }

    const char *sequence[] = {
        "empty commit", "configure", wrong ? "attach" : "ack",
        wrong ? "ack" : "attach", "content commit"
    };
    bool configured = false;
    bool acked = false;
    for (size_t i = 0; i < sizeof sequence / sizeof sequence[0]; ++i) {
        const char *step = sequence[i];
        puts(step);
        if (strcmp(step, "configure") == 0) configured = true;
        if (strcmp(step, "ack") == 0) acked = configured;
        if (strcmp(step, "attach") == 0 && !acked) {
            fputs("rejected: content queued before configure acknowledgment\n", stderr);
            return 3;
        }
    }
    return 0;
}
