#pragma once
#ifdef __cplusplus
extern "C"
#endif
unsigned evo_seconds(void); // since midnight (evo/app/sys.c)
#define rtc_Days 0
#define rtc_Hours (evo_seconds()/3600)
#define rtc_Minutes (evo_seconds()/60%60)
#define rtc_Seconds (evo_seconds()%60)
