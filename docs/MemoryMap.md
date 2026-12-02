| Physical address | Size | Purpose and description |
| ------------------- | ----- | -------------------------------------------------------- |
| **0x0000–0x03FF** | 1KB | **IVT (Interrupt Vector Table)** |
| **0x0600–0x7BFF** | 512B | **MBR relocation area** <br>The MBR relocates here after the BIOS loads it at 0x7C00 |
| **Through 0x7BFF** | Approx. 30KB | **Stack area** <br>Used during the transition to protected mode |
| **0x7C00–0x7DFF** | 512B | **VBR (bootloader)** |
| **0x8000 onward** | Variable | **Kernel area** <br>Holds the 32-bit kernel and early OS code |
| **0x10000 onward** | Variable | **User program area** <br>Holds loaded user applications |
| **0xF0000–0xFFFFF** | 64KB | **BIOS ROM** <br>See the origin and padding directives in the custom BIOS source for the layout |


