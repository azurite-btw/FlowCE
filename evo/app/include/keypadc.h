// giac's stop check reads kb_Data[6] for the clear key (64)
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C"
#endif
const uint8_t * evo_stop_keys(void); // evo/app/sys.c
#undef kb_Data
#define kb_Data evo_stop_keys()
