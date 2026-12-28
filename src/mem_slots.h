#ifndef MEM_SLOTS_H
#define MEM_SLOTS_H

#include <arch/zxn.h>

#define slot2_set(page) ZXN_NEXTREGA(REG_MMU2, (page))
#define slot3_set(page) ZXN_NEXTREGA(REG_MMU3, (page))
#define slot3_get() ZXN_READ_REG(REG_MMU3)

#endif
