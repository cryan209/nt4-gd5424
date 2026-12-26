.code16
.text
.globl _start
_start:
 cli
 xor %ax,%ax
 mov %ax,%ds
 mov %ax,%es
 mov %ax,%ss
 mov $0x7b00,%sp
 sti
 cld
 movl $0x56475043,0x7000
 mov $0x7200,%di
 mov $0x4f00,%ax
 int $0x10
 mov %ax,0x7004
 mov $0x7400,%di
 mov $0x0103,%cx
 mov $0x4f01,%ax
 int $0x10
 mov %ax,0x7006
 mov $0x0103,%bx
 mov $0x4f02,%ax
 int $0x10
 mov %ax,0x7008
 cmp $0x004f,%ax
 je vbe
 mov $0x005c,%ax
 int $0x10
 mov $0x0f00,%ax
 int $0x10
 mov %ax,0x700a
 jmp done
vbe:
 mov $0x4f03,%ax
 int $0x10
 mov %ax,0x700a
 mov %bx,0x700c
 # Fill eight consecutive 64KiB banks (only 7.33 are visible at 800x600)
 # Use VBE reported window granularity, test through real VGA bank aperture.
 movw 0x7404,%cx
 cmp $0,%cx
 je done
 mov $64,%ax
 xor %dx,%dx
 div %cx
 mov %ax,0x7010
 movw $0,0x7012
bank:
 mov 0x7012,%dx
 imul 0x7010,%dx
 xor %bx,%bx
 mov $0x4f05,%ax
 int $0x10
 cmp $0x004f,%ax
 jne done
 mov 0x7408,%ax
 mov %ax,%es
 xor %di,%di
 mov 0x7012,%ax
 add $1,%al
 mov %al,%ah
 mov $32768,%cx
 rep stosw
 incw 0x7012
 cmpw $8,0x7012
 jb bank
 movw $0x600d,0x700e
done:
 cli
1: hlt
 jmp 1b
.org 510
.word 0xaa55
