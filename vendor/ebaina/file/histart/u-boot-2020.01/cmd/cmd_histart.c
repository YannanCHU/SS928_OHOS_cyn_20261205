/*
 * Copyright (c) 2026 Nanjing Qinuo Information Technology Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <common.h>
#include <command.h>
#include <malloc.h>
#include <linux/ctype.h>
#include <mmc.h>

/* Configuration Constants */
#define HISTART_SCRIPT_MAX_SIZE   (32 * 1024)  /* 32KB Limit for script files */
#define HISTART_DEFAULT_FILE      "histart.txt"
#define HISTART_LOAD_ADDR         0x41000000
#define HISTART_MMC_DEV_ID        0            /* Default eMMC device ID */
#define RADIX_HEX                 16            /* Hexadecimal base for string conversion */

/**
 * detect_emmc_capacity - Detect total blocks of eMMC and set environment variable
 */
static void detect_emmc_capacity(void)
{
    struct mmc *mmc = find_mmc_device(HISTART_MMC_DEV_ID);
    if (mmc) {
        if (mmc_init(mmc) == 0) {
            char val[32];
            /* capacity is in bytes, convert to 512B blocks */
            snprintf(val, sizeof(val), "0x%llx", (unsigned long long)mmc->capacity_user / 512);
            env_set("emmc_total_blk", val);
        }
    }
}

/**
 * get_script_next_line - Extract the next valid command line from the buffer
 * @line_buf_ptr: Pointer to the current position in the script buffer
 * Handles \r, \n, skip comments (#), and terminates at EOF or '%'
 */
static char *get_script_next_line(char **line_buf_ptr)
{
    char *line_buf = *line_buf_ptr;
    char *next_line = NULL;

    if (!line_buf || *line_buf == '\0') {
        return NULL;
    }

    /* Skip leading whitespace and line breaks */
    while (1) {
        while (*line_buf && (isspace(*line_buf))) {
            line_buf++;
        }

        /* Check for EOF or end-of-script marker */
        if (*line_buf == '\0' || *line_buf == '%') {
            return NULL;
        }

        /* Handle comments: skip until end of line and continue searching */
        if (*line_buf == '#') {
            while (*line_buf && *line_buf != '\r' && *line_buf != '\n') {
                line_buf++;
            }
            continue;
        }

        break;
    }

    next_line = line_buf;

    /* Find the end of the current line */
    while (*line_buf && *line_buf != '\r' && *line_buf != '\n') {
        line_buf++;
    }

    /* Null-terminate the current line and advance the buffer pointer */
    if (*line_buf != '\0') {
        *line_buf = '\0';
        *line_buf_ptr = line_buf + 1;
    } else {
        *line_buf_ptr = line_buf;
    }

    /* Trim trailing spaces from the extracted line */
    char *end = next_line + strlen(next_line) - 1;
    while (end > next_line && isspace(*end)) {
        *end = '\0';
        end--;
    }

    return next_line;
}

/**
 * do_histart - The main histart command handler
 */
static int do_histart(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
    const char *script_name = (argc > 1) ? argv[1] : HISTART_DEFAULT_FILE;
    char cmd[128];
    char *script_heap_buf = NULL;
    char *script_ptr = NULL;
    char *next_line = NULL;
    const char *filesize_str;
    unsigned long filesize = 0;
    int ret = CMD_RET_SUCCESS;

    /* Automatically detect eMMC capacity for dynamic partitions */
    detect_emmc_capacity();

    /* 1. Fetch script from TFTP to temporary staging area */
    printf("histart: Fetching script [%s] to 0x%08x...\n", script_name, HISTART_LOAD_ADDR);
    snprintf(cmd, sizeof(cmd), "tftp 0x%08x %s", HISTART_LOAD_ADDR, script_name);
    if (run_command(cmd, 0) != 0) {
        printf("histart: Error - TFTP failed for %s\n", script_name);
        return CMD_RET_FAILURE;
    }

    /* 2. Validate script size */
    filesize_str = env_get("filesize");
    if (!filesize_str) {
        printf("histart: Error - 'filesize' env not found after TFTP\n");
        return CMD_RET_FAILURE;
    }
    filesize = simple_strtoul(filesize_str, NULL, RADIX_HEX);
    if (filesize == 0 || filesize > HISTART_SCRIPT_MAX_SIZE) {
        printf("histart: Error - Script too large (%lu bytes, max %d)\n",
               filesize, HISTART_SCRIPT_MAX_SIZE);
        return CMD_RET_FAILURE;
    }

    /* 3. Clone script to heap to prevent overwrite by subsequent image downloads */
    script_heap_buf = malloc(filesize + 1);
    if (!script_heap_buf) {
        printf("histart: Error - Memory allocation failed\n");
        return CMD_RET_FAILURE;
    }
    memcpy(script_heap_buf, (void *)HISTART_LOAD_ADDR, filesize);
    script_heap_buf[filesize] = '\0';

    /* 4. Parse and Execute Line-by-Line */
    script_ptr = script_heap_buf;
    while ((next_line = get_script_next_line(&script_ptr)) != NULL) {
        if (strlen(next_line) == 0) {
            continue;
        }

        printf("\n[histart] %s\n", next_line);
        if (run_command(next_line, 0) != 0) {
            printf("histart: Error - Command failed. Aborting script execution.\n");
            ret = CMD_RET_FAILURE;
            break;
        }
    }

    free(script_heap_buf);
    return ret;
}

U_BOOT_CMD(
    histart, 2, 1, do_histart,
    "HiSilicon automatic firmware update system",
    "[script_name] - Load and execute a flash script from TFTP"
);
