// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/watchdog.
 *
 * Low-level watchdog HAL implementation.
 * Pure device wrapper — no threads, no state machine, no framework dependencies.
 */

#include <sys/ioctl.h>
#include <sys/reboot.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include "watchdog.h"
#include "log.h"

#define LOG_TAG "DEV_WDT"

#define DEV_WDT                  'W'
#define WATCHDOG_KEEP_ALIVE      _IOR(DEV_WDT, 5, int)
#define WATCHDOG_SET_TIME_OUT    _IOWR(DEV_WDT, 6, int)

#define WATCHDOG_DEV_PATH        "/dev/watchdog"

int dev_watchdog_open(int timeout_sec, int *fd)
{
    int tmp_fd;

    if (!fd || timeout_sec <= 0) {
        log_error("dev_watchdog_open: invalid param (fd=%p, timeout=%d)", (void *)fd, timeout_sec);
        return WATCHDOG_ERROR_INVALID_PARAM;
    }

    tmp_fd = open(WATCHDOG_DEV_PATH, O_RDWR);
    if (tmp_fd < 0) {
        log_error("dev_watchdog_open: open %s failed, errno=%d", WATCHDOG_DEV_PATH, errno);
        return WATCHDOG_ERROR_OPEN_FAILED;
    }

    if (ioctl(tmp_fd, WATCHDOG_SET_TIME_OUT, &timeout_sec) < 0) {
        log_error("dev_watchdog_open: set timeout=%d failed, errno=%d", timeout_sec, errno);
        close(tmp_fd);
        return WATCHDOG_ERROR_IO;
    }

    *fd = tmp_fd;
    log_info("dev_watchdog_open: fd=%d, timeout=%ds", tmp_fd, timeout_sec);
    return WATCHDOG_OK;
}

int dev_watchdog_close(int *fd)
{
    int feed_endless = -1;

    if (!fd || *fd < 0) {
        log_error("dev_watchdog_close: invalid fd");
        return WATCHDOG_ERROR_INVALID_PARAM;
    }

    /* Set timeout to "endless" (-1) before closing to prevent an unexpected reboot. */
    ioctl(*fd, WATCHDOG_SET_TIME_OUT, &feed_endless);

    if (close(*fd) < 0) {
        log_error("dev_watchdog_close: close fd=%d failed, errno=%d", *fd, errno);
        return WATCHDOG_ERROR_IO;
    }

    log_info("dev_watchdog_close: fd=%d closed", *fd);
    *fd = -1;
    return WATCHDOG_OK;
}

int dev_watchdog_feed(int fd)
{
    int alive = 0;

    if (fd < 0) {
        log_error("dev_watchdog_feed: invalid fd=%d", fd);
        return WATCHDOG_ERROR_INVALID_PARAM;
    }

    if (ioctl(fd, WATCHDOG_KEEP_ALIVE, &alive) < 0) {
        log_error("dev_watchdog_feed: ioctl failed, fd=%d, errno=%d", fd, errno);
        return WATCHDOG_ERROR_FEED_FAILED;
    }

    return WATCHDOG_OK;
}

int dev_watchdog_set_timeout(int fd, int timeout_sec)
{
    if (fd < 0 || timeout_sec <= 0) {
        log_error("dev_watchdog_set_timeout: invalid param (fd=%d, timeout=%d)", fd, timeout_sec);
        return WATCHDOG_ERROR_INVALID_PARAM;
    }

    if (ioctl(fd, WATCHDOG_SET_TIME_OUT, &timeout_sec) < 0) {
        log_error("dev_watchdog_set_timeout: ioctl failed, fd=%d, errno=%d", fd, errno);
        return WATCHDOG_ERROR_IO;
    }

    log_info("dev_watchdog_set_timeout: fd=%d, timeout=%ds", fd, timeout_sec);
    return WATCHDOG_OK;
}

void dev_watchdog_force_reboot(void)
{
    log_info("dev_watchdog_force_reboot: triggering immediate reboot");
    sync();
    reboot(RB_AUTOBOOT);
}
