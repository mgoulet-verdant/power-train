#ifndef DIAG_H
#define DIAG_H

#include <LibPrintf.h>

#include "diag_lvl.h"

#ifndef DIAG_PREFIX
#define DIAG_PREFIX ""
#endif // DIAG_PREFIX

#ifndef DIAG_LVL
#define DIAG_LVL DIAG_LVL_INVO
#endif  // DIAG_LVL

#if DIAG_LVL == DIAG_LVL_NONE
#define DIAG_MSG_ERR()
#define DIAG_MSG_WARN()
#define DIAG_MSG_INFO()
#define DIAG_MSG_DBG()
#endif

#if DIAG_LVL >= DIAG_LVL_ERR
#define DIAG_MSG_ERR(fmt, ...) printf(DIAG_PREFIX fmt "\n", ##__VA_ARGS__)
#else
#define DIAG_MSG_ERR(fmt, ...)
#endif  // DIAG_LVL >= ERR

#if DIAG_LVL >= DIAG_LVL_WARN
#define DIAG_MSG_WARN(fmt, ...) printf(DIAG_PREFIX fmt "\n", ##__VA_ARGS__)
#else
#define DIAG_MSG_WARN(fmt, ...)
#endif  // DIAG_LVL >= WARN

#if DIAG_LVL >= DIAG_LVL_INFO
#define DIAG_MSG_INFO(fmt, ...) printf(DIAG_PREFIX fmt "\n", ##__VA_ARGS__)
#else
#define DIAG_MSG_INFO(fmt, ...)
#endif  // DIAG_LVL >= INFO

#if DIAG_LVL >= DIAG_LVL_DBG
#define DIAG_MSG_DBG(fmt, ...) printf(DIAG_PREFIX fmt "\n", ##__VA_ARGS__)
#else
#define DIAG_MSG_DBG(fmt, ...)
#endif  // DIAG_LVL >= DBG

#if DIAG_LVL >= DIAG_LVL_DBG2
#define DIAG_MSG_DBG2(fmt, ...) printf(DIAG_PREFIX fmt "\n", ##__VA_ARGS__)
#else
#define DIAG_MSG_DBG2(fmt, ...)
#endif  // DIAG_LVL >= DBG2

#endif  // DIAG_H