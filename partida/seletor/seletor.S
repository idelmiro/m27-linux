/* Seletor de partida do M27 (RK3188). Vai no início da partição kernel, que o loader carrega em 0x60408000,
 * seguido do Linux (zImage + dtb). Ele arma o watchdog, acende os anéis, zera o diário e abre o Linux.
 *
 * O Linux vem sempre do cartão. A única exceção é para desenvolvimento: se PMU_SYS_REG1 vale MAGRAM e há uma imagem
 * na RAM, posta pelo m27atual, ela abre no lugar, uma vez só, sem gravar nada no cartão.
 * Se o Linux travar, o watchdog reinicia o console e o seletor abre o Linux do cartão de novo. */
	.syntax unified
	.arch armv7-a
	.arm
#ifdef TESTE			/* QEMU vexpress-a9: registradores trocados por RAM */
#define PMU   0x6e004000
#define GPIO0 0x6e00a000
#define CRU   0x6e000000
#define WDT   0x6e04c000
#else
#define PMU   0x20004000
#define GPIO0 0x2000a000
#define CRU   0x20000000
#define WDT   0x2004c000
#endif
#define MAGRAM 0x4d323752	/* há uma imagem na RAM */
#define TENTOU 0x4d323754	/* o Linux já foi aberto desde que ligou */
#define IMGRAM 0x7d800000	/* +0 MAGRAM, +4 tamanho, +0x1000 zImage+dtb */
#define DIARIO 0x7f000000	/* texto do kernel antes de haver console */
#define ALTO   0x6f000000	/* para onde o seletor se copia */
#define DEST   0x64000000	/* para onde vai o Linux */

	.globl _start
_start:	b	1f
	.ascii	"M27SELv2"
lin_off: .word	0		/* preenchidos pelo juntar.py */
lin_tam: .word	0
1:	cpsid	aif
	mov	r9, r0
	mov	r10, r1
	mov	r11, r2
	adr	r8, _start		/* onde o loader nos pôs */
	mov	r0, r8
	ldr	r1, =ALTO
	mov	r3, r1
	add	r2, r0, #(fim - _start)
2:	ldr	r4, [r0], #4
	str	r4, [r3], #4
	cmp	r0, r2
	blo	2b
	bl	limpa
	add	r1, r1, #(alto - _start)
	bx	r1

alto:	ldr	r0, =PMU
	ldr	r1, [r0, #0x44]
	ldr	r2, =MAGRAM
	cmp	r1, r2
	bne	cartao
	ldr	r0, =IMGRAM
	ldr	r1, [r0]
	cmp	r1, r2
	bne	cartao
	mov	r1, #0			/* vale uma vez só */
	str	r1, [r0]
	ldr	r2, [r0, #4]
	cmp	r2, #0x1700000
	bhi	cartao
	add	r0, r0, #0x1000
	b	copia

cartao:	ldr	r0, lin_off
	ldr	r2, lin_tam
	add	r0, r8, r0
copia:	add	r2, r0, r2
	ldr	r3, =DEST
	mov	r7, r3
3:	ldmia	r0!, {r1, r4, r5, r6}	/* a origem e o destino não se sobrepõem */
	stmia	r3!, {r1, r4, r5, r6}
	cmp	r0, r2
	blo	3b
	bl	prepara
	bl	limpa
	mov	r0, r9
	mov	r1, r10
	mov	r2, r11
	bx	r7

/* marca a tentativa, arma o watchdog, acende os anéis, zera o diário */
prepara:
	ldr	r0, =PMU
	ldr	r1, =TENTOU
	str	r1, [r0, #0x44]
	ldr	r0, =CRU
	mov	r1, #0x80000000		/* libera pclk_wdt: CLKGATE7, bit 15 */
	str	r1, [r0, #0xec]
	ldr	r0, =WDT
	mov	r1, #0xff
	str	r1, [r0, #4]		/* prazo máximo */
	mov	r1, #0x76
	str	r1, [r0, #0xc]
	mov	r1, #0x1d		/* liga, só reset; pulso longo */
	str	r1, [r0]
	mov	r1, #0x76
	str	r1, [r0, #0xc]
	ldr	r0, =GPIO0		/* anéis das alavancas = GPIO0_B1 */
	ldr	r1, [r0]
	orr	r1, r1, #(1 << 9)
	str	r1, [r0]
	ldr	r1, [r0, #4]
	orr	r1, r1, #(1 << 9)
	str	r1, [r0, #4]
	ldr	r0, =DIARIO
	add	r1, r0, #0x11000
	mov	r2, #0
4:	str	r2, [r0], #4
	cmp	r0, r1
	blo	4b
	bx	lr

limpa:	dsb
	mov	r4, #0
	mcr	p15, 0, r4, c7, c5, 0	/* ICIALLU */
	mcr	p15, 0, r4, c7, c5, 6	/* BPIALL */
	dsb
	isb
	bx	lr
	.ltorg
	.align	4
fim:
