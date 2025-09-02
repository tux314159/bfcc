#define _GNU_SOURCE

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>

#include "config.h"

/* We are only going to bother loading code segment into process img */

Elf64_Ehdr linux_exec_elf_hdr = {
	.e_ident =
	    { ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3, ELFCLASS64, ELFDATA2LSB,
	     EV_CURRENT, ELFOSABI_LINUX, 0, 0, 0, 0, 0, 0, 0, 0 },
	.e_type = ET_EXEC,
	.e_machine = EM_X86_64,
	.e_version = EV_CURRENT,
	.e_entry = LOAD_BASE + CODE_OFFSET,
	.e_phoff = sizeof(Elf64_Ehdr),
	.e_shoff = 0,
	.e_flags = 0,
	.e_ehsize = sizeof(Elf64_Ehdr),
	.e_phentsize = sizeof(Elf64_Phdr),
	.e_phnum = 2,
	.e_shentsize = 0,
	.e_shnum = 0,
	.e_shstrndx = 0,
};

Elf64_Phdr code_prog_hdr = {
	.p_type = PT_LOAD,
	.p_offset = CODE_OFFSET,
	.p_vaddr = LOAD_BASE + CODE_OFFSET,
	.p_paddr = 0,
	.p_filesz = MAX_CODE_SIZE,
	.p_memsz = MAX_CODE_SIZE,
	.p_flags = PF_R | PF_X,
	.p_align = CODE_ALIGN,
};

/* Gadgets for commands */

uint8_t gadget_init[] = {
#embed "gadgets/init.bin"
};

uint8_t gadget_ptr_next[] = {
#embed "gadgets/ptr_next.bin"
};

uint8_t gadget_ptr_prev[] = {
#embed "gadgets/ptr_prev.bin"
};

uint8_t gadget_ptr_incr[] = {
#embed "gadgets/ptr_incr.bin"
};

uint8_t gadget_ptr_decr[] = {
#embed "gadgets/ptr_decr.bin"
};

uint8_t gadget_ptr_input[] = {
#embed "gadgets/input.bin"
};

uint8_t gadget_ptr_output[] = {
#embed "gadgets/output.bin"
};

uint8_t gadget_jz[] = {
#embed "gadgets/jz.bin"
};

uint8_t gadget_jnz[] = {
#embed "gadgets/jnz.bin"
};

uint8_t gadget_exit[] = {
#embed "gadgets/exit.bin"
};
uint8_t compiled[MAX_CODE_SIZE];
uint8_t image[IMAGE_SIZE];

#define COMPILE_APPEND(dest, gadget) do { dest = mempcpy(dest, gadget, sizeof(gadget)); } while (0)

void compile(char *src, uint8_t *dest)
{
	size_t len = strlen(src);
	uint8_t *p = dest;
	size_t br_open_n = 0;
	uint8_t **br_open_stk = malloc((sizeof(*br_open_stk) * len));	/* sz / 2 * 2 */

	memset(p, 0, MAX_CODE_SIZE);
	p = mempcpy(p, gadget_init, sizeof(gadget_init));

	for (size_t i = 0; i < len; i++) {
		switch (src[i]) {
		case '>':
			COMPILE_APPEND(p, gadget_ptr_next);
			break;
		case '<':
			COMPILE_APPEND(p, gadget_ptr_prev);
			break;
		case '+':
			COMPILE_APPEND(p, gadget_ptr_incr);
			break;
		case '-':
			COMPILE_APPEND(p, gadget_ptr_decr);
			break;
		case '.':
			COMPILE_APPEND(p, gadget_ptr_output);
			break;
		case ',':
			COMPILE_APPEND(p, gadget_ptr_input);
			break;
		case '[':{
				br_open_stk[br_open_n++] = p;
				COMPILE_APPEND(p, gadget_jz);
				br_open_stk[br_open_n++] =
				    (uint8_t *) (LOAD_BASE + CODE_OFFSET + p -
					      dest);
				break;
			}
		case ']':{
				uint8_t **addr;
				COMPILE_APPEND(p, gadget_jnz);
				addr =
				    memmem(p - sizeof(gadget_jnz),
					   sizeof(gadget_jnz),
					   "\xde\xad\xbe\xef\xca\xfe\xba\xbe",
					   8);
				*addr = br_open_stk[--br_open_n];

				addr =
				    memmem(br_open_stk[--br_open_n],
					   sizeof(gadget_jz),
					   "\xde\xad\xbe\xef\xca\xfe\xba\xbe",
					   8);
				*addr = (uint8_t *) (LOAD_BASE + CODE_OFFSET + p - dest);
				break;
			}
		default:
			break;
		}
	}

	p = mempcpy(p, gadget_exit, sizeof(gadget_exit));
	free(br_open_stk);
}

int main(int argc, char **argv)
{
	FILE *srcf;
	size_t srcf_sz;
	FILE *destf;
	char *src;
	uint8_t *p;

	srcf = fopen(argv[1], "r");
	fseek(srcf, 0, SEEK_END);
	srcf_sz = ftell(srcf);
	fseek(srcf, 0, SEEK_SET);

	src = malloc(srcf_sz + 1);
	fread(src, srcf_sz, 1, srcf);
	src[srcf_sz] = '\0';
	fclose(srcf);

	p = image;
	memset(image, 0, IMAGE_SIZE);
	p = mempcpy(p, &linux_exec_elf_hdr, sizeof(linux_exec_elf_hdr));
	p = mempcpy(p, &code_prog_hdr, sizeof(code_prog_hdr));
	p = image + CODE_OFFSET;
	compile(src, compiled);
	p = mempcpy(p, compiled, MAX_CODE_SIZE);

	destf = fopen(argv[2], "wb");
	fwrite(image, sizeof(image), 1, destf);
	fclose(destf);
	free(src);
}
