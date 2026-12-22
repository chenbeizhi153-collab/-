	@ Reused verbatim from ~/workspace/3ds-game (proven boot path).
	@ crt0.s -- proper libctru startup for XiaoXiaoYingJie
	@
	@ The previous version called __libctru_init + main directly. That
	@ skips everything initSystem (libctru stack_adjust.s) does:
	@   __libctru_init     heaps, syscalls, argv
	@   move stack         onto fake_heap_start + __stacksize__
	@   __appInit          srvInit / aptInit / hidInit / fsInit /
	@                      archiveMountSdmc
	@   __libc_init_array  preinit/init arrays + _init
	@ Without __appInit, aptMainLoop/hid/gfx/romfs run against
	@ uninitialized services and the title dies instantly.
	@ Exit must go through __ctru_exit (__appExit + restore the
	@ loader stack + __libctru_exit), not __libctru_exit alone.
	.section .crt0, "ax"
	.arm
	.global _start
	.type _start, %function
_start:
	@ r0 = return address supplied by the homebrew loader
	@ (ignored for a CIA launch; __libctru_init only honours
	@ it when envIsHomebrew()).
	mov	r4, r0
	@ AAPCS: sp must be 8-byte aligned at every public call.
	@ initSystem saves this sp and __ctru_exit restores it.
	bic	sp, sp, #7

	@ Clear .bss (word loop; __bss_start/__bss_end are 8-aligned
	@ by 3ds.ld). The kernel/loader also zeroes the data segment
	@ tail, but do not rely on it: saved_stack, fake_heap_* and
	@ every libctru global must start at zero.
	ldr	r0, =__bss_start
	ldr	r1, =__bss_end
	mov	r2, #0
1:	cmp	r0, r1
	strlo	r2, [r0], #4
	blo	1b

	@ Clear the main-thread TLS block (.tbss: libctru path
	@ buffers). __system_initSyscalls then copies the .tdata
	@ template over its start.
	ldr	r0, =__tls_start
	ldr	r1, =__tls_end
2:	cmp	r0, r1
	strlo	r2, [r0], #4
	blo	2b

	@ Full libctru system init; switches to the heap stack.
	mov	r0, r4
	bl	initSystem

	@ main(argc, argv) from the loader argument list
	@ (game main takes no args; extra args are harmless).
	ldr	r0, =__system_argc
	ldr	r0, [r0]
	ldr	r1, =__system_argv
	ldr	r1, [r1]
	bl	main

	@ __appExit + restore loader stack + __libctru_exit(rc).
	bl	__ctru_exit
3:	b	3b
	.size _start, .-_start
