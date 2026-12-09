/*
 * pmem helpers that MediaTek added to KitKat's libcutils.
 *
 * libdpframework.so (the stock display-path blob, pulled in by the Mali EGL driver, surfaceflinger,
 * zygote and the media servers) links against them. LineageOS 14.1's libcutils has none of them, so
 * without these stubs every one of those processes fails to load.
 *
 * The stock kernel has no /dev/pmem_multimedia, so on stock KitKat pmem_alloc_sync() already fails to
 * open it, logs, and returns NULL; libdpframework then uses ion/m4u. These stubs fail the same way.
 */
#include <stddef.h>
#include <sys/mman.h>
#include <unistd.h>

void *pmem_alloc(size_t size, int *pfd) {
    (void)size;
    if (pfd)
        *pfd = -1;
    return NULL;
}

void *pmem_alloc_sync(size_t size, int *pfd) {
    return pmem_alloc(size, pfd);
}

int pmem_free(void *ptr, size_t size, int fd) {
    if (fd < 0)
        return -1;
    if (ptr)
        munmap(ptr, size);
    close(fd);
    return 0;
}

unsigned long pmem_get_phys(int fd) {
    (void)fd;
    return 0;
}
