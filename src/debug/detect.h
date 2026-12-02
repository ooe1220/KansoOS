#ifndef ARCH_DETECT_H
#define ARCH_DETECT_H

// Detect whether the OS is running on physical hardware.
// Returns 0 for an emulator (tentative) and nonzero for physical hardware.
int is_bare_metal(void);

#endif
