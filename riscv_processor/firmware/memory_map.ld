MEMORY
{
    boot  (rwx) : ORIGIN = 0x00000000, LENGTH = 16K
    app   (rwx) : ORIGIN = 0x00004000, LENGTH = 232K
    stack (rw)  : ORIGIN = 0x0003E000, LENGTH = 8K
}

__boot_start = ORIGIN(boot);
__boot_size  = LENGTH(boot);

__app_start = ORIGIN(app);
__app_size  = LENGTH(app);
__app_end   = __app_start + __app_size;

__stack_bottom = ORIGIN(stack);
__stack_size   = LENGTH(stack);
__stack_top    = ORIGIN(stack) + LENGTH(stack);
