#include "mlibc/tcb.hpp"
#include <abi-bits/errno.h>
#include <bits/ensure.h>
#include <bits/syscall.h>
#include <mlibc/all-sysdeps.hpp>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <fcntl.h>

#define STUB()                                                                                     \
    ({                                                                                             \
        __ensure(!"STUB function was called");                                                     \
        for(;;);                                                                   \
        __builtin_unreachable(); \
    })

#define SYS_READ			0
#define SYS_WRITE			1
#define SYS_ANON_ALLOCATE	2
#define SYS_EXIT			3
#define SYS_ANON_FREE		4
#define SYS_FORK			5
#define SYS_EXECVE			6
#define SYS_WAITPID			7
#define SYS_LIST_PROG		8
#define SYS_PS				9
#define SYS_SLEEP			10
#define SYS_FDFLAGS			11
#define SYS_FB_INFO			12
#define SYS_FB_BLIT			13
#define SYS_KB_SET_RAW		14
#define SYS_OPEN			15
#define SYS_SEEK			16
#define SYS_CLOSE			17
#define SYS_GET_MS			18

#define PS_CMD_MAX	32

typedef struct {
	uint64_t pid;
	uint64_t tty;
	uint64_t time;
	char s;
	char _pad[7];
	char cmd[PS_CMD_MAX];
} ps_proc_t;

typedef struct {
	uint64_t width;
	uint64_t height;
	uint64_t bpp;
	uint64_t pitch;
} fb_info_t;

namespace mlibc {
	int sys_mkdir(const char *path, mode_t mode) {
		(void)path;
		(void)mode;
		return EROFS;
	}
	uint64_t sys_get_ms(void) {
		auto result = syscall(SYS_GET_MS);
		return result;
	}
	int sys_close(int fd) {
		auto result = syscall(SYS_CLOSE, fd);
		if (result != 0) {
			return (int)result;
		}

		return 0;
	}
	int sys_seek(int fd, off_t off, int whence, off_t *out) {
		auto result = syscall(SYS_SEEK, fd, off, whence, out);
		if (result != 0) {
			return result;
		}

		return 0;
	}

	int sys_open(const char *path, int flags, mode_t mode, int *fd) {
		(void)mode;
		uint64_t out = 0;
		auto result = syscall(SYS_OPEN, path, (uint64_t)flags, &out);
		if (result != 0) { return (int)result; }
		*fd = (int)out;
		return 0;
	}

	int sys_kb_set_raw(uint64_t raw) {
		auto result = syscall(SYS_KB_SET_RAW, raw);
		if (result != 0) {
			return result;
		}

		return 0;
	}

	int sys_fb_info(fb_info_t *i) {
		auto result = syscall(SYS_FB_INFO, i);
		if (result != 0) {
			return result;
		}

		return 0;
	}

	int sys_fb_blit(uint32_t *out, uint64_t x, uint64_t y, uint64_t w, uint64_t h) {
		auto result = syscall(SYS_FB_BLIT, out, x, y, w, h);
		if (result != 0) {
			return result;
		}

		return 0;
	}

	int sys_fcntl(int fd, int request, va_list args, int *result) {
		uint64_t out = 0;

		switch (request) {
		case F_GETFL: {
			uint64_t r = syscall(SYS_FDFLAGS, fd, 0, 0, &out);
			if (r) { return (int)r; }
			*result = (int)out;
			return 0;
			}
		case F_SETFL: {
			int val = va_arg(args, int);
			uint64_t r = syscall(SYS_FDFLAGS, fd, 1, val, &out);
			if (r) { return (int)r; }
			*result = 0;
			return 0;
			}
		case F_GETFD: {
			*result = 0;
			return 0;
			}
		case F_SETFD: {
			*result = 0;
			return 0;
			}
		default:
			return EINVAL;
		}
	}


	int sys_sleep(time_t *secs, long *nanos) {
		uint64_t ms = (uint64_t)(*secs) * 1000 + (uint64_t)(*nanos) / 1000000;
		if (ms == 0 && (*secs > 0 || *nanos > 0)) { ms == 1; }
		uint64_t result = syscall(SYS_SLEEP, ms);
		*secs = 0;
		*nanos = 0;
		return (int)result;
	}

	int sys_listprog(const char *path, uint8_t *buf, uint64_t len, uint64_t *out) {
		auto result = syscall(SYS_LIST_PROG, path, buf, len, out);

		if (result != 0) {
			return result;
		}

		return 0;
	}


	int64_t sys_listprocs(ps_proc_t *buf, uint64_t max) {
		auto result = syscall(SYS_PS, buf, max);

		if (result < 0) {
			return -result;
		}

		return result;
	}

    int sys_write(int fd, const void *buffer, size_t count, ssize_t *written) {
        auto result = syscall(SYS_WRITE, fd, buffer, count, (uint64_t)written);

        if (result != 0) {
            return result;
        }
    
        return 0;
    }

    int sys_isatty(int) { return 0; }

    int sys_read(int fd, void *buf, size_t count, ssize_t *bytes_read) {
        auto result = syscall(SYS_READ, fd, buf, count, (uint64_t)bytes_read);
    
        if (result < 0) {
            *bytes_read = 0;
            return -result;
        }
    
        return 0;
    }

    [[noreturn]] void sys_exit(int status) {
        syscall(SYS_EXIT, status);
    }

    int sys_clock_get(int, long*, long*) {
        STUB();
    }

    int sys_futex_wait(int*, int, timespec const*) { STUB(); }

    int sys_futex_wake(int*) { STUB(); }

    void sys_libc_log(char const* msg) {
        ssize_t unused;
        sys_write(1, msg, strlen(msg), &unused);
    }

    int sys_vm_map(void*, unsigned long, int, int, int, long, void**) { STUB(); }

    int sys_tcb_set(void*) { return 0; }

    void sys_libc_panic(void) {
        sys_libc_log("!!! mlibc panic !!!");
        sys_exit(-1);
        __builtin_trap();
    }

    int sys_anon_free(void* ptr, unsigned long size) {
		/* could be return syscall(...) but im too lazy to change rn */
		auto result = syscall(SYS_ANON_FREE, (uint64_t)ptr, size);
		if (result != 0) {
			return result;
		}

		return 0;
	}

    int sys_anon_allocate(unsigned long size, void** ptr) { 
        auto result = syscall(SYS_ANON_ALLOCATE, size, (uint64_t)ptr);
        if (result != 0) {
			return result;
		}

		return 0;
    }

    int sys_fork(pid_t *child) {
        auto res = syscall(SYS_FORK);
    
        if (res < 0)
            return -res;

        *child = res;
        return 0;
    }

    int sys_execve(const char *path, char *const argv[], char *const envp[]) {
        auto res = syscall(SYS_EXECVE, path, argv, envp);

        if (res < 0)
            return -res;

        return 0;
    }


    int sys_waitpid(pid_t pid, int *status, int flags, struct rusage *siginfo, pid_t *ret_pid) {
        (void)siginfo;

        int res = syscall(SYS_WAITPID, pid, status, flags);

        if (res < 0)
            return -res;

        *ret_pid = static_cast<pid_t>(res);
        return 0;
    }
}

extern "C" int listprog(const char *path, uint8_t *buf, uint64_t len, uint64_t *out) {
	return mlibc::sys_listprog(path, buf, len, out);
}

extern "C" uint64_t listprocs(ps_proc_t *buf, uint64_t max) {
	return mlibc::sys_listprocs(buf, max);
}

extern "C" int fb_info(fb_info_t *i) {
	return mlibc::sys_fb_info(i);
}

extern "C" int fb_blit(uint32_t *out, uint64_t x, uint64_t y, uint64_t w, uint64_t h) {
	return mlibc::sys_fb_blit(out, x, y, w, h);
}

extern "C" int kb_set_raw(uint64_t raw) {
	return mlibc::sys_kb_set_raw(raw);
}

extern "C" uint64_t ticks_ms(void) {
	return mlibc::sys_get_ms();
}
