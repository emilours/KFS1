#include "../../includes/kfs1.h"

/*
 * La table elle-meme : on ne la declare PAS comme une variable normale
 * (le linker la mettrait vers 1 Mo, avec le reste du kernel).
 * On utilise un pointeur vers l'adresse exacte demandee : 0x800.
 * "volatile" = le compilateur doit vraiment ecrire en memoire.
 */
static volatile struct gdt_entry *gdt = (volatile struct gdt_entry *)GDT_ADDRESS;

/* Le "pointeur de GDT" passe a lgdt */
static struct gdt_ptr gp;

/*
 * Remplit l'entree numero "num" de la GDT.
 *  base   : adresse de debut du segment
 *  limit  : taille du segment (en unites de 4 Ko si granularite = 4K)
 *  access : droits (voir tableau dans gdt_init)
 *  gran   : flags (0xC0 = granularite 4 Ko + mode 32 bits)
 */
static void gdt_set_gate(int num, uint32_t base, uint32_t limit,
                         uint8_t access, uint8_t gran)
{
    gdt[num].base_low    = (base & 0xFFFF);
    gdt[num].base_middle = (base >> 16) & 0xFF;
    gdt[num].base_high   = (base >> 24) & 0xFF;

    gdt[num].limit_low   = (limit & 0xFFFF);
    gdt[num].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);

    gdt[num].access      = access;
}

void gdt_init(void)
{
    gp.limit = (sizeof(struct gdt_entry) * GDT_ENTRIES) - 1;
    gp.base  = GDT_ADDRESS;

    /*
     * Octet "access" :
     *   bit 7    P   : present (1 = segment valide)
     *   bits 6-5 DPL : niveau de privilege (00 = kernel, 11 = user)
     *   bit 4    S   : 1 = segment code/data
     *   bit 3    E   : 1 = code (executable), 0 = data
     *   bit 2    DC  : direction / conforming
     *   bit 1    RW  : code -> lisible, data -> ecrivable
     *   bit 0    A   : accessed (le CPU le met a 1 tout seul)
     *
     *   0x9A = 1001 1010 = present, ring 0, code, lisible
     *   0x92 = 1001 0010 = present, ring 0, data, ecrivable
     *   0xFA = 1111 1010 = present, ring 3, code, lisible
     *   0xF2 = 1111 0010 = present, ring 3, data, ecrivable
     *
     * Tous les segments couvrent toute la memoire (base 0, limite 4 Go) :
     * c'est le "flat model", utilise par Linux. La protection memoire
     * se fera plus tard avec la pagination.
     */
    gdt_set_gate(0, 0, 0,          0x00, 0x00); /* Null (obligatoire) */
    gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF); /* Kernel code  */
    gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF); /* Kernel data  */
    gdt_set_gate(3, 0, 0xFFFFFFFF, 0x92, 0xCF); /* Kernel stack */
    gdt_set_gate(4, 0, 0xFFFFFFFF, 0xFA, 0xCF); /* User code    */
    gdt_set_gate(5, 0, 0xFFFFFFFF, 0xF2, 0xCF); /* User data    */
    gdt_set_gate(6, 0, 0xFFFFFFFF, 0xF2, 0xCF); /* User stack   */

    /* On dit au CPU ou est la GDT, puis on recharge les registres de segment */
    gdt_flush((uint32_t)&gp);
}

/* Affiche la GDT a l'ecran (pratique pour verifier / pour la correction) */
void gdt_print(void)
{
    static const char *names[GDT_ENTRIES] = {
        "Null        ", "Kernel code ", "Kernel data ", "Kernel stack",
        "User code   ", "User data   ", "User stack  "
    };
    struct gdt_ptr current;

    /* "sgdt" relit ce que le CPU a vraiment en memoire : preuve que ca marche */
    __asm__ volatile ("sgdt %0" : "=m"(current));
    ft_printf("GDT loaded at 0x%x (size %d bytes)\n",
              current.base, current.limit + 1);

    for (int i = 0; i < GDT_ENTRIES; i++) {
        uint32_t base  = gdt[i].base_low | (gdt[i].base_middle << 16)
                       | (gdt[i].base_high << 24);
        uint32_t limit = gdt[i].limit_low | ((gdt[i].granularity & 0x0F) << 16);
        ft_printf("  [%d] sel 0x%x  %s  base 0x%x  limit 0x%x  access 0x%x\n",
                  i, i * 8, names[i], base, limit, gdt[i].access);
    }
}
