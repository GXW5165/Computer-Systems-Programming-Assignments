/* These two addressing-mode tests use absolute addresses through 0x49fff (including scaled EBX).
 * Describe their scratch space to the ELF loader only for paged runs. */
SECTIONS { .scratch 0 (NOLOAD) : { . += 0x4a000; } }
INSERT AFTER .bss;
