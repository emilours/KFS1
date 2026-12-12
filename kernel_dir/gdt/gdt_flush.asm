bits 32

section .text
global gdt_flush

; void gdt_flush(uint32_t gdt_ptr_address);
; Charge la nouvelle GDT et recharge tous les registres de segment.
gdt_flush:
        mov eax, [esp + 4]      ; 1er argument = adresse de la struct gdt_ptr
        lgdt [eax]              ; on donne la GDT au CPU

        ; Registres de donnees -> selecteur "Kernel data" (entree 2 = 0x10)
        mov ax, 0x10
        mov ds, ax
        mov es, ax
        mov fs, ax
        mov gs, ax

        ; Registre de pile -> selecteur "Kernel stack" (entree 3 = 0x18)
        mov ax, 0x18
        mov ss, ax

        ; CS ne peut pas etre change avec "mov" : on fait un "far jump"
        ; vers le selecteur "Kernel code" (entree 1 = 0x08)
        jmp 0x08:.flush
.flush:
        ret
