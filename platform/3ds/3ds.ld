/* Reused verbatim from ~/workspace/3ds-game (proven layout). */
/* 3ds.ld -- linker script for XiaoXiaoYingJie (CIA + 3dsx, one ELF)
 *
 * Root-cause fix vs. the old script: it merged *(.tbss) into .bss.
 * libctru has real __thread variables (path_buf.c:
 * __ctru_dev_path_buf[1025], __ctru_dev_utf16_buf[2050]), so the
 * merged .bss output section inherited the SHF_TLS flag. GNU ld
 * then excluded .bss from the data PT_LOAD entirely
 * (MemSiz == FileSiz == 0x728, .bss 0x5e868 bytes unmapped in the
 * exheader) and the TLS symbol offsets became offsets into .bss
 * (~0x5e460), so every archive/romfs path access also landed far
 * outside the TLS block. Instant crash either way.
 *
 * Layout now: .bss is a plain NOBITS section inside the data
 * PT_LOAD; .tdata/.tbss live in their own TLS sections right
 * after it (offsets start at 0), and a plain .tls_space NOBITS
 * section covering the same range keeps the main-thread TLS
 * block inside the data segment MemSiz so the kernel/loader
 * actually maps (and zeroes) it. __tls_start/__tls_end and
 * __tdata_lma/__tdata_lma_end/__tdata_align are the symbols
 * libctru's syscalls.c/thread.c expect.
 */
ENTRY(_start)
PHDRS {
  text   PT_LOAD FLAGS(5);  /* R+X */
  rodata PT_LOAD FLAGS(4);  /* R   */
  data   PT_LOAD FLAGS(6);  /* R+W */
}
SECTIONS {
  . = 0x100000;

  .text : {
    *(.crt0)
    *(.text.unlikely .text.*_unlikely)
    *(.text .stub .text.* .gnu.linkonce.t.*)
    *(.glue_7t) *(.glue_7)
    . = ALIGN(0x1000);
  } :text

  .rodata : {
    *(.rodata .rodata.* .gnu.linkonce.r.*)
    . = ALIGN(8);
    __exidx_start = .;
    *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    __exidx_end = .;
    . = ALIGN(0x1000);
  } :rodata

  .data : {
    __data_start = .;
    *(.data .data.* .gnu.linkonce.d.*)
    *(.got .got.plt)
    . = ALIGN(8);
    __preinit_array_start = .;
    KEEP(*(.preinit_array .preinit_array.*))
    __preinit_array_end = .;
    __init_array_start = .;
    KEEP(*(.init_array .init_array.*))
    __init_array_end = .;
    . = ALIGN(8);
    __data_end = .;
  } :data

  /* Plain NOBITS, no TLS inputs: stays in the data PT_LOAD,
   * MemSiz includes it, exheader bss size covers it. */
  .bss : {
    __bss_start = .;
    *(.bss .bss.* .gnu.linkonce.b.*)
    *(COMMON)
    . = ALIGN(8);
    __bss_end = .;
  } :data

  /* Main-thread TLS block. tp = __tls_start - 8 (ARM TLS ABI,
   * see libctru initThreadVars); __thread offsets are relative
   * to __tls_start. TLS sections do not advance the location
   * counter and are not put in a PT_LOAD by GNU ld, hence the
   * explicit __tls_end and the .tls_space reservation below. */
  . = ALIGN(8);
  __tls_start = .;
  .tdata : {
    *(.tdata .tdata.* .gnu.linkonce.td.*)
  }
  .tbss : {
    *(.tbss .tbss.* .gnu.linkonce.tb.*)
  }
  __tls_end = ALIGN(__tls_start + SIZEOF(.tdata) + SIZEOF(.tbss), 8);
  .tls_space __tls_start (NOLOAD) : {
    . += SIZEOF(.tdata) + SIZEOF(.tbss);
    . = ALIGN(8);
  } :data
  . = __tls_end;

  __tdata_lma     = LOADADDR(.tdata);
  __tdata_lma_end = __tdata_lma + SIZEOF(.tdata);
  __tdata_align   = 8;
  __tbss_size     = SIZEOF(.tbss);
  __end__         = .;

  /DISCARD/ : { *(.note*) *(.comment*) *(.eh_frame*) }
}
