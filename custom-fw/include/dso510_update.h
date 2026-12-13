#ifndef DSO510_UPDATE_H
#define DSO510_UPDATE_H

#include <stdint.h>

#define DSO510_UPDATE_MAX_LEN 0x45480u
#define DSO510_UPDATE_STAGE   0x400000u

int dso510_update_begin(uint32_t length, uint32_t crc32);
int dso510_update_active(void);
void dso510_update_poll(void);

#endif /* DSO510_UPDATE_H */
