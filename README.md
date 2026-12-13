# Lightweight Linux Container Runtime (`nbox`)

Minimal OS-level virtualization runtime built in C using Linux kernel namespaces, `chroot` filesystem isolation, and `cgroups v2` resource limits.

## Kernel Primitives Used
- **PID Namespace (`CLONE_NEWPID`):** Isolates the process tree so the container initializes as `PID 1` with a private `/proc` mount.
- **UTS Namespace (`CLONE_NEWUTS`):** Decouples container hostname (`nbox-container`) from the host kernel.
- **Mount Namespace (`CLONE_NEWNS` + `MS_PRIVATE`):** Prevents container mounts from propagating back to the host filesystem.
- **Filesystem Jail (`chroot`):** Confines process root directory to an isolated Alpine Linux rootfs.
- **Control Groups (`cgroups v2`):** Writes to `/sys/fs/cgroup/` to enforce hard `memory.max` limits on container processes.

## Build & Run (Linux / Codespaces)

    make

    # Download minimal Alpine rootfs (~3 MB)
    mkdir -p rootfs
    curl -sL https://dl-cdn.alpinelinux.org/alpine/v3.20/releases/x86_64/alpine-minirootfs-3.20.3-x86_64.tar.gz | tar -xz -C rootfs

    # Launch isolated shell with 64 MB RAM ceiling
    sudo ./nbox ./rootfs 67108864 /bin/sh

## Sample Output

    / # hostname
    nbox-container
    / # ps aux
    PID   USER     TIME  COMMAND
        1 root      0:00 /bin/sh
        2 root      0:00 ps aux
    / # exit
