/* SPDX-License-Identifier: Apache-2.0 */
#define _POSIX_C_SOURCE 200809L
#include <unicode/ucal.h>
#include <unicode/ustring.h>
#include <stdint.h>
#include <stddef.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif
#include <errno.h>
#include <string.h>

/* Real IANA timezone offset from ICU's system timezone database. */
int32_t nq_zone_offset(const char *zone,int64_t epoch_ms,void *out){
    if(!zone||!out||strlen(zone)>255||epoch_ms<-62135596800000LL||epoch_ms>253402300799999LL)return -1;
    UErrorCode status=U_ZERO_ERROR;UChar id[256],canonical[256];int32_t len=0;
    u_strFromUTF8(id,256,&len,zone,-1,&status);
    if(U_FAILURE(status))return -1;
    UBool system_id=0;
    int32_t cn=ucal_getCanonicalTimeZoneID(id,len,canonical,256,&system_id,&status);
    if(U_FAILURE(status)||!system_id||cn<=0)return -1;
    UCalendar *calendar=ucal_open(canonical,cn,"en_US",UCAL_GREGORIAN,&status);
    if(U_FAILURE(status)||!calendar){if(calendar)ucal_close(calendar);return -2;}
    ucal_setMillis(calendar,(UDate)epoch_ms,&status);
    int32_t raw=ucal_get(calendar,UCAL_ZONE_OFFSET,&status);
    int32_t dst=ucal_get(calendar,UCAL_DST_OFFSET,&status);
    ucal_close(calendar);
    if(U_FAILURE(status))return -2;
    *(int64_t*)out=((int64_t)raw+dst)/1000;return 0;
}
int32_t nq_sleep_millis(int64_t ms){
    if(ms<0||ms>86400000)return -1;
    #if defined(_WIN32)
    Sleep((DWORD)ms);
    #else
    struct timespec delay={(time_t)(ms/1000),(long)(ms%1000)*1000000};
    while(nanosleep(&delay,&delay)!=0){if(errno!=EINTR)return -2;}
    #endif
    return 0;
}
