#pragma once 

#include <stdint.h>

extern char __boot_start[];
extern char __boot_size[];
extern char __boot_end[];

extern char __app_start[];
extern char __app_size[];
extern char __app_end[];

extern char __stack_bottom[];
extern char __stack_size[];
extern char __stack_top[];

#define BOOT_START ((uintptr_t)__boot_start)
#define BOOT_SIZE  ((uintptr_t)__boot_size)
#define BOOT_END   ((uintptr_t)__boot_end)

#define APP_START  ((uintptr_t)__app_start)
#define APP_SIZE   ((uintptr_t)__app_size)
#define APP_END    ((uintptr_t)__app_end)

#define STACK_BOTTOM ((uintptr_t)__stack_bottom)
#define STACK_SIZE   ((uintptr_t)__stack_size)
#define STACK_TOP    ((uintptr_t)__stack_top)