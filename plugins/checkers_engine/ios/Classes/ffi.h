#ifndef CHECKERS_ENGINE_FFI_H
#define CHECKERS_ENGINE_FFI_H

#include <stdint.h>

#ifdef _WIN32
#include <BaseTsd.h>
typedef SSIZE_T ascent_ssize_t;
#else
#include <sys/types.h>
typedef ssize_t ascent_ssize_t;
#endif

#ifdef __cplusplus
extern "C" {
#endif

int64_t checkers_engine_create(void);
int checkers_engine_main(int64_t handle);
ascent_ssize_t checkers_engine_stdin_write(int64_t handle, char *data);
char *checkers_engine_stdout_read(int64_t handle);
int checkers_engine_dispose(int64_t handle);

#ifdef __cplusplus
}
#endif

#endif
