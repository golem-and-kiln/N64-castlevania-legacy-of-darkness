#ifndef CVL_PORT_SAVESTATE_H
#define CVL_PORT_SAVESTATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void CvlSaveState_Init(const char *savestate_dir);
void CvlSaveState_RequestSave(void);
void CvlSaveState_RequestLoad(void);
void CvlSaveState_PollPending(uint8_t *rdram, uint32_t current_sp);
bool CvlSaveState_QuickSaveNow(uint8_t *rdram, char *err_buf, size_t err_cap);
bool CvlSaveState_QuickLoadNow(uint8_t *rdram, uint32_t current_sp, char *err_buf, size_t err_cap);
bool CvlSaveState_HasSaved(void);
bool CvlSaveState_HasLoaded(void);
const char *CvlSaveState_GetPath(void);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_SAVESTATE_H */
