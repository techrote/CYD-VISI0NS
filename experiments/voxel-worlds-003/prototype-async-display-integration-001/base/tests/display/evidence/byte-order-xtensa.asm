
/home/agent/visions-display-work/byte-order-target.o:     file format elf32-xtensa-le


Disassembly of section .literal._ZN7visions7display15swapRgb565PairsEPtj:

00000000 <.literal._ZN7visions7display15swapRgb565PairsEPtj>:
   0:	00 ff 00 ff 	
   4:	ff 00 ff 00 	

Disassembly of section .text._ZN7visions7display16swapRgb565ScalarEPtj:

00000000 <visions::display::swapRgb565Scalar(unsigned short*, unsigned int)>:
   0:	004136        	entry	a1, 32
   3:	e39c      	beqz.n	a3, 25 <visions::display::swapRgb565Scalar(unsigned short*, unsigned int)+0x25>
			3: R_XTENSA_SLOT0_OP	.text._ZN7visions7display16swapRgb565ScalarEPtj+0x25
   5:	1193f0        	slli	a9, a3, 1
   8:	fec992        	addi	a9, a9, -2
   b:	419190        	srli	a9, a9, 1
   e:	01c992        	addi	a9, a9, 1
  11:	108976        	loop	a9, 25 <visions::display::swapRgb565Scalar(unsigned short*, unsigned int)+0x25>
			11: R_XTENSA_SLOT0_OP	.text._ZN7visions7display16swapRgb565ScalarEPtj+0x25
  14:	001282        	l16ui	a8, a2, 0
  17:	113880        	slli	a3, a8, 8
  1a:	748880        	extui	a8, a8, 8, 8
  1d:	208380        	or	a8, a3, a8
  20:	005282        	s16i	a8, a2, 0
  23:	222b      	addi.n	a2, a2, 2
  25:	f01d      	retw.n

Disassembly of section .text._ZN7visions7display15swapRgb565PairsEPtj:

00000000 <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)>:
   0:	004136        	entry	a1, 32
   3:	075316        	beqz	a3, 7c <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0x7c>
			3: R_XTENSA_SLOT0_OP	.text._ZN7visions7display15swapRgb565PairsEPtj+0x7c
   6:	149020        	extui	a9, a2, 0, 2
   9:	028d      	mov.n	a8, a2
   b:	29ac      	beqz.n	a9, 31 <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0x31>
			b: R_XTENSA_SLOT0_OP	.text._ZN7visions7display15swapRgb565PairsEPtj+0x31
   d:	1193f0        	slli	a9, a3, 1
  10:	fec992        	addi	a9, a9, -2
  13:	419190        	srli	a9, a9, 1
  16:	01c992        	addi	a9, a9, 1
  19:	108976        	loop	a9, 2d <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0x2d>
			19: R_XTENSA_SLOT0_OP	.text._ZN7visions7display15swapRgb565PairsEPtj+0x2d
  1c:	001832        	l16ui	a3, a8, 0
  1f:	112380        	slli	a2, a3, 8
  22:	743830        	extui	a3, a3, 8, 8
  25:	203230        	or	a3, a2, a3
  28:	005832        	s16i	a3, a8, 0
  2b:	882b      	addi.n	a8, a8, 2
  2d:	0012c6        	j	7c <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0x7c>
			2d: R_XTENSA_SLOT0_OP	.text._ZN7visions7display15swapRgb565PairsEPtj+0x7c
  30:	00          	.byte 00
  31:	418130        	srli	a8, a3, 1
  34:	98ac      	beqz.n	a8, 61 <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0x61>
			34: R_XTENSA_SLOT0_OP	.text._ZN7visions7display15swapRgb565PairsEPtj+0x61
  36:	11a8e0        	slli	a10, a8, 2
  39:	fccaa2        	addi	a10, a10, -4
  3c:	41a2a0        	srli	a10, a10, 2
  3f:	0000d1        	l32r	a13, fffc0040 <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0xfffc0040>
			3f: R_XTENSA_SLOT0_OP	.literal._ZN7visions7display15swapRgb565PairsEPtj
  42:	0000c1        	l32r	a12, fffc0044 <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0xfffc0044>
			42: R_XTENSA_SLOT0_OP	.literal._ZN7visions7display15swapRgb565PairsEPtj+0x4
  45:	02bd      	mov.n	a11, a2
  47:	aa1b      	addi.n	a10, a10, 1
  49:	148a76        	loop	a10, 61 <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0x61>
			49: R_XTENSA_SLOT0_OP	.text._ZN7visions7display15swapRgb565PairsEPtj+0x61
  4c:	0b88      	l32i.n	a8, a11, 0
  4e:	119880        	slli	a9, a8, 8
  51:	418880        	srli	a8, a8, 8
  54:	1099d0        	and	a9, a9, a13
  57:	1088c0        	and	a8, a8, a12
  5a:	208980        	or	a8, a9, a8
  5d:	0b89      	s32i.n	a8, a11, 0
  5f:	bb4b      	addi.n	a11, a11, 4
  61:	176307        	bbci	a3, 0, 7c <visions::display::swapRgb565Pairs(unsigned short*, unsigned int)+0x7c>
			61: R_XTENSA_SLOT0_OP	.text._ZN7visions7display15swapRgb565PairsEPtj+0x7c
  64:	1133f0        	slli	a3, a3, 1
  67:	fec332        	addi	a3, a3, -2
  6a:	802230        	add	a2, a2, a3
  6d:	001232        	l16ui	a3, a2, 0
  70:	118380        	slli	a8, a3, 8
  73:	743830        	extui	a3, a3, 8, 8
  76:	203830        	or	a3, a8, a3
  79:	005232        	s16i	a3, a2, 0
  7c:	f01d      	retw.n
