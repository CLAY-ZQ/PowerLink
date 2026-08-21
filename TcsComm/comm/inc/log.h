/**
 * Copyright (c) 2020 rxi
 *
 * This library is free software; you can redistribute it and/or modify it
 * under the terms of the MIT license. See `log.c` for details.
 */

#ifndef LOG_H
#define LOG_H

#include <stdio.h>
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

#define LOG_VERSION "0.1.0"

/* 剥离编译路径前缀，仅保留源文件名，防止日志泄露目录结构 */
static inline const char *log_basename(const char *path) {
    const char *p = strrchr(path, '/');
    if (p) return p + 1;
    p = strrchr(path, '\\');
    if (p) return p + 1;
    return path;
}

typedef struct {
  va_list ap;
  const char *fmt;
  const char *file;
  struct tm *time;
  void *udata;
  int line;
  int level;
} log_Event;

typedef void (*log_LogFn)(log_Event *ev);
typedef void (*log_LockFn)(bool lock, void *udata);

enum { LOG_TRACE, LOG_DEBUG, LOG_INFO, LOG_WARN, LOG_ERROR, LOG_FATAL };

#define log_trace(...) log_log(LOG_TRACE, log_basename(__FILE__), __LINE__, __VA_ARGS__)
#define log_debug(...) log_log(LOG_DEBUG, log_basename(__FILE__), __LINE__, __VA_ARGS__)
#define log_info(...)  log_log(LOG_INFO,  log_basename(__FILE__), __LINE__, __VA_ARGS__)
#define log_warn(...)  log_log(LOG_WARN,  log_basename(__FILE__), __LINE__, __VA_ARGS__)
#define log_error(...) log_log(LOG_ERROR, log_basename(__FILE__), __LINE__, __VA_ARGS__)
#define log_fatal(...) log_log(LOG_FATAL, log_basename(__FILE__), __LINE__, __VA_ARGS__)

const char* log_level_string(int level);
void log_set_lock(log_LockFn fn, void *udata);
void log_set_level(int level);
void log_set_quiet(bool enable);
int log_add_callback(log_LogFn fn, void *udata, int level);
int log_add_fp(FILE *fp, int level);

void log_log(int level, const char *file, int line, const char *fmt, ...);

/* 异步信号安全的原始日志写入，仅使用 write() 系统调用。
 * 崩溃信号 handler 中可安全使用。内容写入 stderr（已被 agndog 重定向到日志文件）。
 * 会自动追加换行。len 为 buf 实际内容长度（不含 '\0'）。 */
void log_write_raw(const char *buf, int len);

#endif
