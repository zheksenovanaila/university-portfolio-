#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include "gpio.h"
#include "lcd-binary.h"
#include "cw2-aux.h"

/* =========================================================
CODING STYLE REQUIREMENT:

- pointer arithmetic to access GPIO/I2C registers
- GPIO base address held in register R2
  ========================================================= */
static int i2c_fd = -1;

/* Call this once at startup to open /dev/i2c-1 */
void lcd_open_i2c(void) {
    i2c_fd = open("/dev/i2c-1", O_RDWR);
    if (i2c_fd < 0) {
        perror("open /dev/i2c-1");
        return;
    }
    if (ioctl(i2c_fd, I2C_SLAVE, 0x27) < 0) {
        perror("ioctl I2C_SLAVE");
    }
}

/*pin_mode: Set pin @pin@ to INPUT (0) or OUTPUT (1).
GPIO Function Select registers: each register covers 10 pins,
3 bits per pin. To set OUTPUT write 001 into those 3 bits.*/
void pin_mode(volatile uint32_t *gpio, int pin, int mode)
{
    int fSel = pin / 10;
    int shift = (pin % 10) *3;
    
__asm__ volatile(
    "MOV   R2, %[gpio]          \n\t"  /* R2 = gpio base */
    "MOV   R0, %[fsel]          \n\t"  /* R0 = register index */
    "MOV   R1, %[shift]         \n\t"  /* R1 = bit shift */
    "MOV   R3, %[mode]          \n\t"  /* R3 = mode */
    /* load current GPFSEL register value */
    "LDR   R4, [R2, R0, LSL #2] \n\t"
    /* clear 3 bits at position shift */
    "MOV   R5, #7               \n\t"
    "LSL   R5, R5, R1           \n\t"
    "BIC   R4, R4, R5           \n\t"
    /* if OUTPUT, set bit 0 of those 3 bits */
    "CMP   R3, #1               \n\t"
    "MOVEQ R6, #1               \n\t"
    "LSLEQ R6, R6, R1           \n\t"
    "ORREQ R4, R4, R6           \n\t"
    /* write back */
    "STR   R4, [R2, R0, LSL #2] \n\t"
    :
    : [gpio] "r" (gpio), [fsel] "r" (fSel),
      [shift] "r" (shift), [mode] "r" (mode)
    : "r0","r1","r2","r3","r4","r5","r6","cc","memory"
  );
}

/*
digital_write: Write HIGH (1) or LOW (0) to @pin@.

- HIGH: write 1 to GPSET0 (offset 7) for pins 0-31
- LOW:  write 1 to GPCLR0 (offset 10) for pins 0-31
  */
  void digital_write(volatile uint32_t *gpio, int pin, int value)
  {
  __asm__ volatile(
  /* R2 = gpio base (coding style requirement) */
  "MOV   R2, %[gpio]        \n\t"
  "MOV   R0, %[pin]         \n\t"
  "MOV   R1, %[value]       \n\t"
  
  /* bit mask = 1 << pin */
  "MOV   R3, #1             \n\t"
  "LSL   R3, R3, R0         \n\t"   /* R3 = 1 << pin */
  
  /* if value == HIGH: store to GPSET0 (offset 7 words = 28 bytes) */
  /* if value == LOW:  store to GPCLR0 (offset 10 words = 40 bytes) */
  "CMP   R1, #1             \n\t"
  /* HIGH branch */
  "STREQ R3, [R2, #28]      \n\t"   /* GPSET0 = gpio[7] */
  /* LOW branch */
  "STRNE R3, [R2, #40]      \n\t"   /* GPCLR0 = gpio[10] */
  
  : /* no output operands */
  : [gpio] "r" (gpio), [pin] "r" (pin), [value] "r" (value)
  : "r0","r1","r2","r3","cc","memory"
  );
  }
  
  
/*
read_button: Read digital input from @button@ pin.
Uses GPLEV0 register (offset 13 words = 52 bytes).
Returns HIGH (1) if button is pressed, LOW (0) otherwise.
*/
int read_button(volatile uint32_t *gpio, int button)
{
int result = LOW;

__asm__ volatile(
/* R2 = gpio base (coding style requirement) */
"MOV   R2, %[gpio]        \n\t"
"MOV   R0, %[button]      \n\t"


/* Load GPLEV0 = gpio[13], offset = 13*4 = 52 bytes */
"LDR   R3, [R2, #52]      \n\t"

/* Extract bit for our pin: (GPLEV0 >> pin) & 1 */
"LSR   R3, R3, R0         \n\t"
"AND   R3, R3, #1         \n\t"

"MOV   %[result], R3      \n\t"

: [result] "=r" (result)
: [gpio] "r" (gpio), [button] "r" (button)
: "r0","r2","r3","cc","memory"


);

return result;
}

/*
i2c_send_byte: Send one byte to the I2C display.
Writes @byte@ to the I2C data register (DLEN then FIFO).
I2C register layout (BCM2835/BCM2711):
Offset 0x00  C    (Control)
Offset 0x04  S    (Status)
Offset 0x08  DLEN (Data Length)
Offset 0x0C  A    (Slave Address)  вЂ“ set before calling this
Offset 0x10  FIFO (Data FIFO)
Control bits: bit0=READ, bit4=CLEAR, bit7=ST (start), bit15=I2CEN
*/
void i2c_send_byte(volatile uint32_t *i2c, uint8_t byte)
{ 
  uint32_t addr = 0x27;
  uint32_t clrst = 0x302;
  uint32_t start = 0x8082;
  
  __asm__ volatile (
  "MOV R2, %[base]      \n\t"
  
  "MOV R0, %[addr]      \n\t"
  "ADD R3, R2, #0x0C    \n\t"
  "STR R0, [R3]         \n\t"
  
  "MOV R0, %[clrst]    \n\t"
  "ADD R3, R2, #0x04   \n\t"
  "STR R0, [R3]         \n\t"
  
  "MOV R0, #1    \n\t"
  "ADD R3, R2, #0x08   \n\t"  
  "STR R0, [R3]         \n\t"
  
  "MOV R0, %[byt]  \n\t"
 //ADD R0, #0xFF  \n\t"
  "ADD R3, R2, #0x10 \n\t"
  "STR R0, [R3]         \n\t"
  
  "MOV R0, %[strt]    \n\t"
  "ADD R3, R2, #0x00  \n\t"
  "STR R0, [R3]       \n\t"
  
  "wait_i2c:         \n\t"
  "ADD R3, R2, #0x04    \n\t"
  "LDR R0, [R3]        \n\t"
  "TST  R0, #0x2       \n\t"
  "BEQ wait_i2c        \n\t"
  
  "MOV R0, #0x2        \n\t"
  "STR  R0, [R3]        \n\t"
  :
  : [base]  "r" (i2c),
    [addr] "r" (addr),
    [clrst] "r" (clrst),
    [byt] "r" ((uint32_t)byte),
    [strt] "r" (start)
  : "r0","r1","r2","r3","memory"
  );
}
