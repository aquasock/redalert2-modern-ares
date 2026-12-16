// SPDX-License-Identifier: GPL-3.0-or-later
// Linux implementations of the port's operating-system services (os.hpp; os_apple.cpp is the
// macOS/iOS file). Native x86_64 Linux spike (LINUX-SPIKE.md).
#if defined(__linux__)
#include "os.hpp"
#include <mntent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statfs.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <sys/ucontext.h>
#include <unistd.h>

namespace ra2port {
namespace os {

uint64_t monotonic_ns()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

uint64_t thread_id() { return (uint64_t)syscall(SYS_gettid); }

// No portable way to ask another pthread for its kernel id: the pthread_t value is unique per process.
uint64_t thread_id(pthread_t thread) { return pthread_equal(thread, pthread_self()) ? thread_id() : (uint64_t)thread; }

FileTimes file_times(const struct stat &st)
{
    // Linux's struct stat has no birth time (statx does); the change time stands in.
    return FileTimes{st.st_atim, st.st_mtim, st.st_ctim};
}

bool volume(const char *path, Volume *out)
{
    struct statfs st;
    if (statfs(path, &st) != 0) return false;
    // The mount point and type: the longest /proc/self/mounts entry that is a prefix of the resolved path.
    char resolved[4096];
    if (!realpath(path, resolved)) snprintf(resolved, sizeof resolved, "%s", path);
    out->mount_point = "/";
    out->type = "unknown";
    if (FILE *f = setmntent("/proc/self/mounts", "r")) {
        size_t best = 0;
        while (struct mntent *m = getmntent(f)) {
            size_t n = strlen(m->mnt_dir);
            bool prefix = strncmp(resolved, m->mnt_dir, n) == 0 && (resolved[n] == '/' || resolved[n] == 0 || n == 1);
            if (prefix && n >= best) {
                best = n;
                out->mount_point = m->mnt_dir;
                out->type = m->mnt_type;
            }
        }
        endmntent(f);
    }
    int fsid[2];
    memcpy(fsid, &st.f_fsid, sizeof fsid);
    out->serial = (uint32_t)fsid[0] ^ (uint32_t)fsid[1];
    out->free_bytes = (uint64_t)st.f_bavail * st.f_bsize;
    out->total_bytes = (uint64_t)st.f_blocks * st.f_bsize;
    return true;
}

uint64_t physical_memory()
{
    struct sysinfo si;
    if (sysinfo(&si) != 0) return 0;
    return (uint64_t)si.totalram * si.mem_unit;
}

bool fault_registers(void *context, uintptr_t *pc, uintptr_t *lr, uintptr_t *fp)
{
#if defined(__x86_64__)
    if (!context) return false;
    const ucontext_t *uc = (const ucontext_t *)context;
    *pc = (uintptr_t)uc->uc_mcontext.gregs[REG_RIP];
    // x86_64 has no link register: the return address sits at the top of the stack at a call's entry.
    *lr = 0;
    *fp = (uintptr_t)uc->uc_mcontext.gregs[REG_RBP];
    return true;
#else
    (void)context; (void)pc; (void)lr; (void)fp;
    return false;
#endif
}

}  // namespace os
}  // namespace ra2port
#endif
