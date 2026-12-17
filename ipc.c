// SPDX-License-Identifier: AGPL
// Copyright (c) 2026 Lucas Mior

#if !defined(IPC_C)
#define IPC_C

#include "cbase.h"
#include "clipsim.h"
#include "history.c"

#if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
#define TESTING_ipc 1
#elif !defined(TESTING_ipc)
#define TESTING_ipc 0
#endif

#define IPC_SOCKET_TIMEOUT_SECONDS 5

typedef struct IpcRequest {
    int32 command;
    int32 id;
} IpcRequest;

static char ipc_directory[PATH_MAX];
static char ipc_lock_name[PATH_MAX];
static char ipc_socket_name[PATH_MAX];
static int32 ipc_socket_name_len;
static File ipc_lock = {
    .file = NULL,
    .fd = -1,
    .name = ipc_lock_name,
};
static File ipc_socket = {
    .file = NULL,
    .fd = -1,
    .name = ipc_socket_name,
};

static void ipc_daemon_history_save(int32);
static void ipc_client_check_save(int32 *);
static void ipc_daemon_pipe_entries(int32);
static void ipc_daemon_pipe_id(int32 fd, int32 id);
static bool ipc_write_all(int32, void *, int64, char *);
static bool ipc_read_all(int32, void *, int64, char *);
static bool ipc_daemon_dprintf(int32, char *name, char *format, ...)
    __attribute__((format(printf, 3, 4)));
static void ipc_client_print_entries(int32 *);
static void ipc_resolve_socket_name(void);
static void ipc_make_directory(void);
static int32 ipc_lock_exclusive_nonblock(int32);
static void ipc_lock_daemon(void);
static bool ipc_set_close_on_exec(int32, char *);
static bool ipc_set_socket_timeout(int32, char *);
static void ipc_shutdown_response(int32, char *);
static int32 ipc_connect_socket(bool);
static void ipc_make_socket(void);
static void ipc_clean_socket(void);

static noreturn void *ipc_daemon_listen(void *);
static void ipc_client_speak(int32, int32);

void
ipc_resolve_socket_name(void) {
    static bool resolved = false;
    char *XDG_RUNTIME_DIR;
    int32 n;
    int32 socket_name_len;

    if (resolved) {
        return;
    }

    GETENV(XDG_RUNTIME_DIR);
    if (XDG_RUNTIME_DIR && (XDG_RUNTIME_DIR[0] != '\0')) {
        n = SNPRINTF(ipc_directory, "%s/clipsim", XDG_RUNTIME_DIR);
        if ((n > 0) && (n < (int32)SIZEOF(ipc_directory))) {
            socket_name_len = SNPRINTF(ipc_socket_name,
                                       "%s/daemon.sock", ipc_directory);
            if ((socket_name_len > 0)
                && (socket_name_len
                    < (int32)SIZEOF(((struct sockaddr_un *)0)->sun_path))) {
                n = SNPRINTF(ipc_lock_name, "%s/daemon.lock", ipc_directory);
                if ((n > 0) && (n < (int32)SIZEOF(ipc_lock_name))) {
                    ipc_socket_name_len = socket_name_len;
                    resolved = true;
                    return;
                }
            }
        }
    }

    n = SNPRINTF(ipc_directory, "/tmp/clipsim-%llu", (uint64)getuid());
    if ((n <= 0) || (n >= (int32)SIZEOF(ipc_directory))) {
        error("Error resolving ipc directory name.\n");
        fatal(EXIT_FAILURE);
    }

    n = SNPRINTF(ipc_socket_name, "%s/daemon.sock", ipc_directory);
    if ((n <= 0)
        || (n >= (int32)SIZEOF(((struct sockaddr_un *)0)->sun_path))) {
        error("Error resolving ipc socket name.\n");
        fatal(EXIT_FAILURE);
    }
    ipc_socket_name_len = n;

    n = SNPRINTF(ipc_lock_name, "%s/daemon.lock", ipc_directory);
    if ((n <= 0) || (n >= (int32)SIZEOF(ipc_lock_name))) {
        error("Error resolving ipc lock name.\n");
        fatal(EXIT_FAILURE);
    }

    resolved = true;
    return;
}

void
ipc_make_directory(void) {
    struct stat st;

    ipc_resolve_socket_name();

    if (mkdir(ipc_directory, 0700) < 0) {
        if (errno != EEXIST) {
            error("Error creating %s: %s\n", ipc_directory, strerror(errno));
            fatal(EXIT_FAILURE);
        }
    }

    if (stat(ipc_directory, &st) < 0) {
        error("Error checking %s: %s\n", ipc_directory, strerror(errno));
        fatal(EXIT_FAILURE);
    }
    if (!S_ISDIR(st.st_mode)) {
        error("%s is not a directory.\n", ipc_directory);
        fatal(EXIT_FAILURE);
    }
    if (chmod(ipc_directory, 0700) < 0) {
        error("Error setting permissions on %s: %s.\n",
              ipc_directory, strerror(errno));
    }

    return;
}

int32
ipc_lock_exclusive_nonblock(int32 fd) {
    struct flock fd_lock;

    memset64(&fd_lock, 0, SIZEOF(fd_lock));
    fd_lock.l_type = F_WRLCK;
    fd_lock.l_whence = SEEK_SET;

    return fcntl(fd, F_SETLK, &fd_lock);
}

void
ipc_lock_daemon(void) {
    DEBUG_PRINT("%s", ipc_lock.name)

    ipc_make_directory();

    if ((ipc_lock.fd = open(ipc_lock.name,
                            O_WRONLY | O_CREAT | O_CLOEXEC,
                            S_IRUSR | S_IWUSR)) < 0) {
        error("Error opening daemon lock %s: %s.\n",
              ipc_lock.name, strerror(errno));
        fatal(EXIT_FAILURE);
    }

    if (ipc_lock_exclusive_nonblock(ipc_lock.fd) < 0) {
        if ((errno == EACCES) || (errno == EAGAIN)
            || (errno == EWOULDBLOCK)) {
            error("clipsim --daemon is already running.\n");
        } else {
            error("Error locking daemon lock %s: %s.\n",
                  ipc_lock.name, strerror(errno));
        }
        XCLOSE(&ipc_lock.fd, ipc_lock.name);
        fatal(EXIT_FAILURE);
    }

    if (ftruncate(ipc_lock.fd, 0) < 0) {
        error("Error truncating daemon lock %s: %s.\n",
              ipc_lock.name, strerror(errno));
    }
    if (!ipc_daemon_dprintf(ipc_lock.fd, ipc_lock.name, "%d\n", getpid())) {
        error("Error writing daemon pid to %s.\n", ipc_lock.name);
    }

    return;
}

bool
ipc_set_close_on_exec(int32 fd, char *name) {
    int32 flags;

    flags = fcntl(fd, F_GETFD);
    if (flags < 0) {
        error("Error reading close-on-exec flag from %s: %s.\n",
              name, strerror(errno));
        return false;
    }
    if (fcntl(fd, F_SETFD, flags | FD_CLOEXEC) < 0) {
        error("Error setting close-on-exec flag on %s: %s.\n",
              name, strerror(errno));
        return false;
    }

    return true;
}

bool
ipc_set_socket_timeout(int32 fd, char *name) {
    struct timeval timeout;

    timeout.tv_sec = IPC_SOCKET_TIMEOUT_SECONDS;
    timeout.tv_usec = 0;

    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, SIZEOF(timeout)) < 0) {
        error("Error setting receive timeout on %s: %s.\n",
              name, strerror(errno));
        return false;
    }
    if (setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO,
                   &timeout, SIZEOF(timeout)) < 0) {
        error("Error setting send timeout on %s: %s.\n", name, strerror(errno));
        return false;
    }

    return true;
}

bool
ipc_write_all(int32 fd, void *data, int64 size, char *name) {
    int64 written = 0;

    if (size < 0) {
        error("Error writing negative length to %s.\n", name);
        return false;
    }

    while (written < size) {
        int64 w;

        errno = 0;
        w = write64(fd, (char *)data + written, size - written);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            if (errno == EPIPE) {
                error("Peer closed %s before clipsim finished writing.\n",
                      name);
            } else if ((errno == EAGAIN) || (errno == EWOULDBLOCK)) {
                error("Timed out writing to %s.\n", name);
            } else {
                error("Error writing to %s: %s.\n", name, strerror(errno));
            }
            return false;
        }
        if (w == 0) {
            error("Error writing to %s: short write.\n", name);
            return false;
        }
        written += w;
    }
    return true;
}

bool
ipc_read_all(int32 fd, void *data, int64 size, char *name) {
    int64 bytes_read = 0;

    if (size < 0) {
        error("Error reading negative length from %s.\n", name);
        return false;
    }

    while (bytes_read < size) {
        int64 r;

        errno = 0;
        r = read64(fd, (char *)data + bytes_read, size - bytes_read);
        if (r < 0) {
            if (errno == EINTR) {
                continue;
            }
            if ((errno == EAGAIN) || (errno == EWOULDBLOCK)) {
                error("Timed out reading from %s.\n", name);
            } else {
                error("Error reading from %s: %s.\n", name, strerror(errno));
            }
            return false;
        }
        if (r == 0) {
            error("Peer closed %s before sending a complete request.\n", name);
            return false;
        }
        bytes_read += r;
    }
    return true;
}

void
ipc_shutdown_response(int32 fd, char *name) {
    if (shutdown(fd, SHUT_WR) < 0) {
        if ((errno != ENOTCONN) && (errno != EPIPE)) {
            error("Error shutting down response on %s: %s.\n",
                  name, strerror(errno));
        }
    }
    return;
}

bool
ipc_daemon_dprintf(int32 fd, char *name, char *format, ...) {
    char buffer[BUFSIZ];
    int32 n;
    va_list args;

    va_start(args, format);
    n = fmt_vsnprintf(buffer, SIZEOF(buffer), format, args);
    va_end(args);

    if ((n < 0) || (n >= (int32)SIZEOF(buffer))) {
        error("Error formatting daemon ipc response.\n");
        return false;
    }

    return ipc_write_all(fd, buffer, n, name);
}

void *
ipc_daemon_listen(void *unused) {
    DEBUG_PRINT("%s", "void")
    int32 client_fd;

    (void)unused;
    ipc_make_socket();

    while (true) {
        IpcRequest request;
        socklen_t size;
        struct sockaddr_un client_addr;

        if (DEBUGGING) {
            error("ipc_daemon_listen loop...\n");
        }

        memset64(&client_addr, 0, SIZEOF(client_addr));
        size = SIZEOF(client_addr);
        client_fd = accept(ipc_socket.fd, (struct sockaddr *)&client_addr,
                           &size);
        if (client_fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            error("Error accepting connection on %s: %s.\n",
                  ipc_socket.name, strerror(errno));
            continue;
        }

        ipc_set_close_on_exec(client_fd, ipc_socket.name);
        ipc_set_socket_timeout(client_fd, ipc_socket.name);
        if (!ipc_read_all(client_fd, &request, SIZEOF(request),
                          ipc_socket.name)) {
            XCLOSE(&client_fd, ipc_socket.name);
            continue;
        }

        xpthread_mutex_lock(&clipsim_lock);

        switch (request.command) {
        case CMD_PRINT:
            ipc_daemon_pipe_entries(client_fd);
            break;
        case CMD_SAVE:
            ipc_daemon_history_save(client_fd);
            break;
        case CMD_COPY:
            history_recover(request.id);
            break;
        case CMD_REMOVE:
            history_remove(request.id);
            break;
        case CMD_INFO:
            ipc_daemon_pipe_id(client_fd, request.id);
            break;
        default:
            error("Invalid command received: '%c'\n", request.command);
            break;
        }

        xpthread_mutex_unlock(&clipsim_lock);
        XCLOSE(&client_fd, ipc_socket.name);
    }
}

void
ipc_client_speak(int32 command, int32 id) {
    DEBUG_PRINT("%d, %d", command, id)
    IpcRequest request;
    int32 fd;

    if ((fd = ipc_connect_socket(false)) < 0) {
        fatal(EXIT_FAILURE);
    }
    if (!ipc_set_socket_timeout(fd, ipc_socket.name)) {
        XCLOSE(&fd, ipc_socket.name);
        fatal(EXIT_FAILURE);
    }

    request.command = command;
    request.id = id;
    if (!ipc_write_all(fd, &request, SIZEOF(request), ipc_socket.name)) {
        XCLOSE(&fd, ipc_socket.name);
        fatal(EXIT_FAILURE);
    }

    switch (command) {
    case CMD_PRINT:
        ipc_client_print_entries(&fd);
        break;
    case CMD_SAVE:
        ipc_client_check_save(&fd);
        break;
    case CMD_COPY:
    case CMD_REMOVE:
        break;
    case CMD_INFO:
        ipc_client_print_entries(&fd);
        break;
    default:
        error("Invalid command: %d\n", command);
        XCLOSE(&fd, ipc_socket.name);
        exit(EXIT_FAILURE);
    }

    XCLOSE(&fd, ipc_socket.name);
    return;
}

void
ipc_daemon_history_save(int32 fd) {
    DEBUG_PRINT("%d", fd)
    char saved;
    int64 saved_size = SIZEOF(*(&saved));

    error("Trying to save history...\n");
    saved = (char)history_save();

    ipc_write_all(fd, &saved, saved_size, ipc_socket.name);
    ipc_shutdown_response(fd, ipc_socket.name);
    return;
}

void
ipc_client_check_save(int32 *fd) {
    DEBUG_PRINT("%d", *fd)
    char saved = 0;

    error("Trying to save history...\n");

    if (ipc_read_all(*fd, &saved, SIZEOF(*(&saved)), ipc_socket.name)) {
        if (saved) {
            error("History saved to disk.\n");
        } else {
            error("Error saving history to disk.\n");
        }
    } else {
        error("Error reading saving result from daemon.\n");
    }

    XCLOSE(fd, ipc_socket.name);
    if (!saved) {
        exit(EXIT_FAILURE);
    }
    return;
}

void
ipc_daemon_pipe_entries(int32 fd) {
    DEBUG_PRINT("%d", fd)

    if (history_length <= 0) {
        error("Clipboard history empty. Start copying text.\n");
        ipc_shutdown_response(fd, ipc_socket.name);
        return;
    }

    for (int32 i = history_length - 1; i >= 0; i -= 1) {
        Entry *e = &clipsim_entries[i];
        int64 size = e->trimmed_length + 1;
        char *trimmed = &e->content[e->trimmed];

        if (!ipc_daemon_dprintf(fd, ipc_socket.name,
                                "%.*d ", PRINT_DIGITS, i)) {
            break;
        }
        if (!ipc_write_all(fd, trimmed, size, ipc_socket.name)) {
            break;
        }
    }

    ipc_shutdown_response(fd, ipc_socket.name);
    return;
}

void
ipc_daemon_pipe_id(int32 fd, int32 id) {
    DEBUG_PRINT("%d, %d", fd, id)
    Entry *e;
    int64 tag_size = SIZEOF(*(&IMAGE_TAG));

    if (history_length <= -1) {
        error("Clipboard history empty. Start copying text.\n");
        ipc_daemon_dprintf(fd, ipc_socket.name,
                           "000 Clipboard history empty. "
                           "Start copying text.\n");
        ipc_shutdown_response(fd, ipc_socket.name);
        return;
    }

    if (id < 0) {
        id = history_length + id;
    }
    if ((id >= history_length) || (id < 0)) {
        error("Invalid index: %d\n", id);
        ipc_shutdown_response(fd, ipc_socket.name);
        return;
    }

    e = &clipsim_entries[id];
    if (is_image[id]) {
        if (!ipc_write_all(fd, &IMAGE_TAG, tag_size, ipc_socket.name)) {
            return;
        }
    } else {
        if (!ipc_daemon_dprintf(fd, ipc_socket.name,
                                "Length: \033[31;1m%d\n\033[0;m",
                                e->content_length)) {
            return;
        }
    }
    ipc_write_all(fd, e->content, e->content_length, ipc_socket.name);
    ipc_shutdown_response(fd, ipc_socket.name);
    return;
}

void
ipc_client_print_entries(int32 *fd) {
    DEBUG_PRINT("%d", *fd)
    static char buffer[BUFSIZ];
    int64 r;

    r = read64(*fd, buffer, SIZEOF(buffer));
    if (r <= 0) {
        error("Error reading data from %s", ipc_socket.name);
        if (r < 0) {
            error(": %s", strerror(errno));
        }
        error(".\n");

        XCLOSE(fd, ipc_socket.name);
        exit(EXIT_FAILURE);
    }

    if (buffer[0] != IMAGE_TAG) {
        do {
            fwrite64(buffer, 1, r, stdout);
        } while ((r = read64(*fd, buffer, SIZEOF(buffer))) > 0);
        if (r < 0) {
            error("Error reading data from %s: %s.\n",
                  ipc_socket.name, strerror(errno));
            XCLOSE(fd, ipc_socket.name);
            exit(EXIT_FAILURE);
        }
    } else {
        int32 test;
        int64 image_path_length = r - 1;
        char *CLIPSIM_IMAGE_PREVIEW;
        int32 image_preview_len;

        if (r == 1) {
            r = read64(*fd, buffer + 1, SIZEOF(buffer) - 1);
            if (r <= 0) {
                error("Error reading image name from %s.\n", ipc_socket.name);
                goto close;
            }
            image_path_length = r;
        }
        if (image_path_length >= (SIZEOF(buffer) - 1)) {
            error("Image path from %s is too long.\n", ipc_socket.name);
            goto close;
        }
        buffer[image_path_length + 1] = '\0';

        XCLOSE(fd, ipc_socket.name);
        if ((test = open(buffer + 1, O_RDONLY)) >= 0) {
            XCLOSE(&test, buffer + 1);
        } else {
            error("Error opening %s: %s\n", buffer + 1, strerror(errno));
            return;
        }

        CLIPSIM_IMAGE_PREVIEW = getenv("CLIPSIM_IMAGE_PREVIEW");
        if (CLIPSIM_IMAGE_PREVIEW == NULL) {
            CLIPSIM_IMAGE_PREVIEW = "chafa";
        }
        image_preview_len = strlen32(CLIPSIM_IMAGE_PREVIEW);
        if (STREQUAL(CLIPSIM_IMAGE_PREVIEW, image_preview_len, "stiv_draw")) {
            execlp("stiv_draw", "stiv_draw", buffer + 1, "30", "15", NULL);
            error("Error executing stiv_draw: %s.\n", strerror(errno));
        } else {
            execlp("chafa", "chafa", buffer + 1, "-s", "40x", NULL);
            error("Error executing chafa: %s.\n", strerror(errno));
        }
    }

close:
    XCLOSE(fd, ipc_socket.name);
    return;
}

int32
ipc_connect_socket(bool quiet) {
    struct sockaddr_un addr;
    int32 fd;

    ipc_resolve_socket_name();
    memset64(&addr, 0, SIZEOF(addr));
    addr.sun_family = AF_UNIX;
    memcpy64(addr.sun_path, ipc_socket.name, ipc_socket_name_len + 1);

    if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0) {
        if (!quiet) {
            error("Error creating ipc socket: %s.\n", strerror(errno));
        }
        return -1;
    }
    if (!ipc_set_close_on_exec(fd, ipc_socket.name)) {
        if (close(fd) < 0) {
            error("Error closing ipc socket %s: %s.\n",
                  ipc_socket.name, strerror(errno));
        }
        return -1;
    }

    if (connect(fd, (struct sockaddr *)&addr, SIZEOF(addr)) < 0) {
        if (!quiet) {
            error("Could not connect to clipsim daemon at %s. "
                  "Is `clipsim --daemon` running?\n", ipc_socket.name);
        }
        if (close(fd) < 0) {
            error("Error closing ipc socket %s: %s.\n",
                  ipc_socket.name, strerror(errno));
        }
        return -1;
    }

    return fd;
}

void
ipc_make_socket(void) {
    struct sockaddr_un addr;
    int32 existing;

    ipc_make_directory();

    existing = ipc_connect_socket(true);
    if (existing >= 0) {
        XCLOSE(&existing, ipc_socket.name);
        error("clipsim --daemon is already running at %s.\n", ipc_socket.name);
        fatal(EXIT_FAILURE);
    }

    ipc_clean_socket();

    if ((ipc_socket.fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0) {
        error("Error creating ipc socket: %s\n", strerror(errno));
        fatal(EXIT_FAILURE);
    }
    ipc_set_close_on_exec(ipc_socket.fd, ipc_socket.name);

    memset64(&addr, 0, SIZEOF(addr));
    addr.sun_family = AF_UNIX;
    memcpy64(addr.sun_path, ipc_socket.name, ipc_socket_name_len + 1);

    if (bind(ipc_socket.fd, (struct sockaddr *)&addr, SIZEOF(addr)) < 0) {
        error("Error binding ipc socket %s: %s\n",
              ipc_socket.name, strerror(errno));
        fatal(EXIT_FAILURE);
    }
    if (listen(ipc_socket.fd, 64) < 0) {
        error("Error listening on ipc socket %s: %s\n",
              ipc_socket.name, strerror(errno));
        fatal(EXIT_FAILURE);
    }

    return;
}

void
ipc_clean_socket(void) {
    DEBUG_PRINT("%s", ipc_socket.name)
    if (unlink(ipc_socket.name) < 0) {
        if (errno != ENOENT) {
            error("Error deleting %s: %s\n", ipc_socket.name, strerror(errno));
            fatal(EXIT_FAILURE);
        }
    }
    return;
}

#if TESTING_ipc
#define CBASE_IMPLEMENT
#include "cbase.h"

int
main(void) {
    ipc_resolve_socket_name();
    ipc_make_directory();
    ipc_clean_socket();
    (void)ipc_lock_daemon;
    (void)ipc_client_speak;
    (void)ipc_daemon_listen;
    return 0;
}
#endif

#endif /* IPC_C */
