#ifndef GDT_H
#define GDT_H

#include <stdint.h>

/*
 * La GDT doit etre placee a l'adresse 0x00000800 (demande du sujet).
 */
#define GDT_ADDRESS     0x00000800
#define GDT_ENTRIES     7

/*
 * Les "selecteurs" : c'est la position d'une entree dans la GDT, en octets.
 * Chaque entree fait 8 octets, donc entree n -> selecteur n * 8.
 * Pour le userland on ajoute 3 (= niveau de privilege 3, le "ring 3").
 */
#define GDT_NULL_SEL        0x00    /* entree 0 : obligatoirement vide */
#define GDT_KERNEL_CODE_SEL 0x08    /* entree 1 */
#define GDT_KERNEL_DATA_SEL 0x10    /* entree 2 */
#define GDT_KERNEL_STACK_SEL 0x18   /* entree 3 */
#define GDT_USER_CODE_SEL   (0x20 | 3) /* entree 4 */
#define GDT_USER_DATA_SEL   (0x28 | 3) /* entree 5 */
#define GDT_USER_STACK_SEL  (0x30 | 3) /* entree 6 */

/*
 * Une entree de la GDT (un "segment descriptor") = 8 octets.
 * Le format est bizarre (la base et la limite sont coupees en morceaux)
 * pour des raisons historiques (compatibilite avec le 286).
 *
 * __attribute__((packed)) = "compilateur, n'ajoute AUCUN octet de padding",
 * sinon le CPU lirait n'importe quoi.
 */
struct gdt_entry {
    uint16_t limit_low;     /* limite, bits 0-15   */
    uint16_t base_low;      /* base,   bits 0-15   */
    uint8_t  base_middle;   /* base,   bits 16-23  */
    uint8_t  access;        /* droits d'acces (present, ring, code/data...) */
    uint8_t  granularity;   /* limite bits 16-19 + flags (4K, 32 bits) */
    uint8_t  base_high;     /* base,   bits 24-31  */
} __attribute__((packed));

/*
 * Ce qu'on donne a l'instruction "lgdt" : la taille de la table - 1
 * et l'adresse de la table. 6 octets au total.
 */
struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

void gdt_init(void);
void gdt_print(void);

/* Defini en assembleur dans gdt_flush.asm */
extern void gdt_flush(uint32_t gdt_ptr_address);

#endif
