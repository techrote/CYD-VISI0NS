
C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\research\radiance-packed-reconstruct-001\reconstruct_probe_xtensa.o:     file format elf32-xtensa-le


Disassembly of section .literal._ZN5exact11reconstructEPKhii:

00000000 <.literal._ZN5exact11reconstructEPKhii>:
   0:	c0 09 00 00 	
   4:	cd cc cc cc 	
   8:	ab aa aa aa 	
   c:	89 88 88 88 	

Disassembly of section .literal._ZN5exact12reconstructXEi:

00000000 <.literal._ZN5exact12reconstructXEi>:
   0:	cd cc cc cc 	

Disassembly of section .literal.probe_reference:

00000000 <.literal.probe_reference>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
   8:	89 88 88 88 	

Disassembly of section .literal.probe_packed_separable:

00000000 <.literal.probe_packed_separable>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
   8:	00 00 0f 00 	
   c:	0f 00 0f 00 	
  10:	89 88 88 88 	

Disassembly of section .literal.probe_scalar_direct_inline:

00000000 <.literal.probe_scalar_direct_inline>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
   8:	89 88 88 88 	

Disassembly of section .literal.probe_packed_direct_inline:

00000000 <.literal.probe_packed_direct_inline>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
   8:	00 00 0f 00 	
   c:	0f 00 0f 00 	
  10:	89 88 88 88 	

Disassembly of section .literal.probe_scalar_direct_lut:

00000000 <.literal.probe_scalar_direct_lut>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
   8:	00 00 00 00 	
   c:	89 88 88 88 	

Disassembly of section .literal.probe_packed_direct_lut:

00000000 <.literal.probe_packed_direct_lut>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
   8:	00 00 00 00 	
   c:	00 00 0f 00 	
  10:	0f 00 0f 00 	
  14:	89 88 88 88 	

Disassembly of section .literal.probe_packed9_direct_lut:

00000000 <.literal.probe_packed9_direct_lut>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
   8:	00 00 00 00 	
   c:	00 1e 00 00 	
  10:	0f 1e 00 00 	
  14:	89 88 88 88 	

Disassembly of section .literal.probe_packed9_quotient_lut:

00000000 <.literal.probe_packed9_quotient_lut>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
   8:	00 00 00 00 	
   c:	00 1e 00 00 	
  10:	0f 1e 00 00 	
  14:	00 00 00 00 	

Disassembly of section .literal.probe_packed9_expand_lut:

00000000 <.literal.probe_packed9_expand_lut>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
	...
  10:	0f 1e 00 00 	
  14:	89 88 88 88 	

Disassembly of section .literal.probe_packed9_expand_quotient_lut:

00000000 <.literal.probe_packed9_expand_quotient_lut>:
   0:	00 00 00 00 	
   4:	bf 09 00 00 	
	...
  10:	0f 1e 00 00 	
  14:	00 00 00 00 	

Disassembly of section .text._ZN5exact5clampEiii:

00000000 <exact::clamp(int, int, int)>:
   0:	004136        	entry	a1, 32
   3:	432420        	min	a2, a4, a2
   6:	532230        	max	a2, a2, a3
   9:	f01d      	retw.n

Disassembly of section .text._ZN5exact11reconstructEPKhii:

00000000 <exact::reconstruct(unsigned char const*, int, int)>:
   0:	004136        	entry	a1, 32
   3:	050c      	movi.n	a5, 0
   5:	fdc442        	addi	a4, a4, -3
   8:	fec332        	addi	a3, a3, -2
   b:	534450        	max	a4, a4, a5
   e:	eaa082        	movi	a8, 234
  11:	533350        	max	a3, a3, a5
  14:	000091        	l32r	a9, fffc0014 <exact::reconstruct(unsigned char const*, int, int)+0xfffc0014>
  17:	3ba152        	movi	a5, 0x13b
  1a:	0000b1        	l32r	a11, fffc001c <exact::reconstruct(unsigned char const*, int, int)+0xfffc001c>
  1d:	434480        	min	a4, a4, a8
  20:	433350        	min	a3, a3, a5
  23:	a29490        	muluh	a9, a4, a9
  26:	a2b3b0        	muluh	a11, a3, a11
  29:	419290        	srli	a9, a9, 2
  2c:	41b2b0        	srli	a11, a11, 2
  2f:	1189f0        	slli	a8, a9, 1
  32:	115be0        	slli	a5, a11, 2
  35:	55ba      	add.n	a5, a5, a11
  37:	889a      	add.n	a8, a8, a9
  39:	1188f0        	slli	a8, a8, 1
  3c:	ab1b      	addi.n	a10, a11, 1
  3e:	c1cbe2        	addi	a14, a11, -63
  41:	c03350        	sub	a3, a3, a5
  44:	c91b      	addi.n	a12, a9, 1
  46:	f53c      	movi.n	a5, 63
  48:	8d2c      	movi.n	a13, 40
  4a:	c04480        	sub	a4, a4, a8
  4d:	83a5e0        	moveqz	a10, a5, a14
  50:	000081        	l32r	a8, fffc0050 <exact::reconstruct(unsigned char const*, int, int)+0xfffc0050>
  53:	021cd7        	beq	a12, a13, 59 <exact::reconstruct(unsigned char const*, int, int)+0x59>
  56:	118ca0        	slli	a8, a12, 6
  59:	1199a0        	slli	a9, a9, 6
  5c:	529a      	add.n	a5, a2, a9
  5e:	a2aa      	add.n	a10, a2, a10
  60:	22ba      	add.n	a2, a2, a11
  62:	9a9a      	add.n	a9, a10, a9
  64:	b5ba      	add.n	a11, a5, a11
  66:	228a      	add.n	a2, a2, a8
  68:	aa8a      	add.n	a10, a10, a8
  6a:	000952        	l8ui	a5, a9, 0
  6d:	000b82        	l8ui	a8, a11, 0
  70:	0002f2        	l8ui	a15, a2, 0
  73:	000ac2        	l8ui	a12, a10, 0
  76:	5a0c      	movi.n	a10, 5
  78:	c0aa30        	sub	a10, a10, a3
  7b:	412480        	srli	a2, a8, 4
  7e:	41e450        	srli	a14, a5, 4
  81:	41b4f0        	srli	a11, a15, 4
  84:	41d4c0        	srli	a13, a12, 4
  87:	82ee30        	mull	a14, a14, a3
  8a:	82dd30        	mull	a13, a13, a3
  8d:	8222a0        	mull	a2, a2, a10
  90:	82bba0        	mull	a11, a11, a10
  93:	349080        	extui	a9, a8, 0, 4
  96:	34f0f0        	extui	a15, a15, 0, 4
  99:	348050        	extui	a8, a5, 0, 4
  9c:	34c0c0        	extui	a12, a12, 0, 4
  9f:	8299a0        	mull	a9, a9, a10
  a2:	828830        	mull	a8, a8, a3
  a5:	82afa0        	mull	a10, a15, a10
  a8:	823c30        	mull	a3, a12, a3
  ab:	6c0c      	movi.n	a12, 6
  ad:	c0cc40        	sub	a12, a12, a4
  b0:	22ea      	add.n	a2, a2, a14
  b2:	bbda      	add.n	a11, a11, a13
  b4:	82bb40        	mull	a11, a11, a4
  b7:	3a3a      	add.n	a3, a10, a3
  b9:	8222c0        	mull	a2, a2, a12
  bc:	898a      	add.n	a8, a9, a8
  be:	824340        	mull	a4, a3, a4
  c1:	8288c0        	mull	a8, a8, a12
  c4:	000031        	l32r	a3, fffc00c4 <exact::reconstruct(unsigned char const*, int, int)+0xfffc00c4>
  c7:	22ba      	add.n	a2, a2, a11
  c9:	884a      	add.n	a8, a8, a4
  cb:	22fb      	addi.n	a2, a2, 15
  cd:	a22230        	muluh	a2, a2, a3
  d0:	88fb      	addi.n	a8, a8, 15
  d2:	a28830        	muluh	a8, a8, a3
  d5:	412420        	srli	a2, a2, 4
  d8:	418480        	srli	a8, a8, 4
  db:	1122c0        	slli	a2, a2, 4
  de:	228a      	add.n	a2, a2, a8
  e0:	742020        	extui	a2, a2, 0, 8
  e3:	f01d      	retw.n

Disassembly of section .text._ZN5exact12reconstructXEi:

00000000 <exact::reconstructX(int)>:
   0:	006136        	entry	a1, 48
   3:	0b0c      	movi.n	a11, 0
   5:	fec222        	addi	a2, a2, -2
   8:	5322b0        	max	a2, a2, a11
   b:	3ba182        	movi	a8, 0x13b
   e:	432280        	min	a2, a2, a8
  11:	000081        	l32r	a8, fffc0014 <exact::reconstructX(int)+0xfffc0014>
  14:	a28280        	muluh	a8, a2, a8
  17:	418280        	srli	a8, a8, 2
  1a:	11a8e0        	slli	a10, a8, 2
  1d:	aa8a      	add.n	a10, a10, a8
  1f:	089d      	mov.n	a9, a8
  21:	c082a0        	sub	a8, a2, a10
  24:	120c      	movi.n	a2, 1
  26:	749090        	extui	a9, a9, 0, 8
  29:	832b80        	moveqz	a2, a11, a8
  2c:	292a      	add.n	a2, a9, a2
  2e:	742020        	extui	a2, a2, 0, 8
  31:	112280        	slli	a2, a2, 8
  34:	748080        	extui	a8, a8, 0, 8
  37:	118800        	slli	a8, a8, 16
  3a:	202920        	or	a2, a9, a2
  3d:	202280        	or	a2, a2, a8
  40:	f01d      	retw.n

Disassembly of section .text.probe_reference:

00000000 <probe_reference>:
   0:	004136        	entry	a1, 32
   3:	000051        	l32r	a5, fffc0004 <probe_reference+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	554a      	add.n	a5, a5, a4
   b:	0015b2        	l16ui	a11, a5, 0
   e:	897c      	movi.n	a9, -8
  10:	000051        	l32r	a5, fffc0010 <probe_reference+0xfffc0010>
  13:	109b90        	and	a9, a11, a9
  16:	094d      	mov.n	a4, a9
  18:	24b0b0        	extui	a11, a11, 0, 3
  1b:	022597        	blt	a5, a9, 21 <probe_reference+0x21>
  1e:	40c942        	addi	a4, a9, 64
  21:	010352        	l8ui	a5, a3, 1
  24:	000382        	l8ui	a8, a3, 0
  27:	0203e2        	l8ui	a14, a3, 2
  2a:	828a      	add.n	a8, a2, a8
  2c:	225a      	add.n	a2, a2, a5
  2e:	589a      	add.n	a5, a8, a9
  30:	929a      	add.n	a9, a2, a9
  32:	884a      	add.n	a8, a8, a4
  34:	224a      	add.n	a2, a2, a4
  36:	000562        	l8ui	a6, a5, 0
  39:	000842        	l8ui	a4, a8, 0
  3c:	000952        	l8ui	a5, a9, 0
  3f:	0002d2        	l8ui	a13, a2, 0
  42:	520c      	movi.n	a2, 5
  44:	c022e0        	sub	a2, a2, a14
  47:	41a460        	srli	a10, a6, 4
  4a:	413450        	srli	a3, a5, 4
  4d:	41c440        	srli	a12, a4, 4
  50:	41f4d0        	srli	a15, a13, 4
  53:	8233e0        	mull	a3, a3, a14
  56:	82ffe0        	mull	a15, a15, a14
  59:	82aa20        	mull	a10, a10, a2
  5c:	82cc20        	mull	a12, a12, a2
  5f:	349060        	extui	a9, a6, 0, 4
  62:	348050        	extui	a8, a5, 0, 4
  65:	344040        	extui	a4, a4, 0, 4
  68:	34d0d0        	extui	a13, a13, 0, 4
  6b:	829920        	mull	a9, a9, a2
  6e:	c1dde0        	mul16u	a13, a13, a14
  71:	c188e0        	mul16u	a8, a8, a14
  74:	822420        	mull	a2, a4, a2
  77:	6e0c      	movi.n	a14, 6
  79:	c0eeb0        	sub	a14, a14, a11
  7c:	aa3a      	add.n	a10, a10, a3
  7e:	ccfa      	add.n	a12, a12, a15
  80:	82ccb0        	mull	a12, a12, a11
  83:	82aae0        	mull	a10, a10, a14
  86:	898a      	add.n	a8, a9, a8
  88:	22da      	add.n	a2, a2, a13
  8a:	8222b0        	mull	a2, a2, a11
  8d:	8288e0        	mull	a8, a8, a14
  90:	0000b1        	l32r	a11, fffc0090 <probe_reference+0xfffc0090>
  93:	9aca      	add.n	a9, a10, a12
  95:	99fb      	addi.n	a9, a9, 15
  97:	882a      	add.n	a8, a8, a2
  99:	88fb      	addi.n	a8, a8, 15
  9b:	b229b0        	mulsh	a2, a9, a11
  9e:	b2b8b0        	mulsh	a11, a8, a11
  a1:	292a      	add.n	a2, a9, a2
  a3:	212420        	srai	a2, a2, 4
  a6:	b8ba      	add.n	a11, a8, a11
  a8:	319f90        	srai	a9, a9, 31
  ab:	c09290        	sub	a9, a2, a9
  ae:	21b4b0        	srai	a11, a11, 4
  b1:	318f80        	srai	a8, a8, 31
  b4:	1129c0        	slli	a2, a9, 4
  b7:	c08b80        	sub	a8, a11, a8
  ba:	228a      	add.n	a2, a2, a8
  bc:	742020        	extui	a2, a2, 0, 8
  bf:	f01d      	retw.n

Disassembly of section .text.probe_packed_separable:

00000000 <probe_packed_separable>:
   0:	004136        	entry	a1, 32
   3:	000081        	l32r	a8, fffc0004 <probe_packed_separable+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	884a      	add.n	a8, a8, a4
   b:	0018a2        	l16ui	a10, a8, 0
   e:	897c      	movi.n	a9, -8
  10:	000041        	l32r	a4, fffc0010 <probe_packed_separable+0xfffc0010>
  13:	109a90        	and	a9, a10, a9
  16:	09bd      	mov.n	a11, a9
  18:	24a0a0        	extui	a10, a10, 0, 3
  1b:	022497        	blt	a4, a9, 21 <probe_packed_separable+0x21>
  1e:	40c9b2        	addi	a11, a9, 64
  21:	010342        	l8ui	a4, a3, 1
  24:	000382        	l8ui	a8, a3, 0
  27:	929a      	add.n	a9, a2, a9
  29:	598a      	add.n	a5, a9, a8
  2b:	994a      	add.n	a9, a9, a4
  2d:	828a      	add.n	a8, a2, a8
  2f:	224a      	add.n	a2, a2, a4
  31:	0005f2        	l8ui	a15, a5, 0
  34:	000992        	l8ui	a9, a9, 0
  37:	88ba      	add.n	a8, a8, a11
  39:	b2ba      	add.n	a11, a2, a11
  3b:	000041        	l32r	a4, fffc003c <probe_packed_separable+0xfffc003c>
  3e:	0008c2        	l8ui	a12, a8, 0
  41:	000bb2        	l8ui	a11, a11, 0
  44:	0203e2        	l8ui	a14, a3, 2
  47:	11d940        	slli	a13, a9, 12
  4a:	118f40        	slli	a8, a15, 12
  4d:	103d40        	and	a3, a13, a4
  50:	3450f0        	extui	a5, a15, 0, 4
  53:	108840        	and	a8, a8, a4
  56:	34d090        	extui	a13, a9, 0, 4
  59:	112c40        	slli	a2, a12, 12
  5c:	119b40        	slli	a9, a11, 12
  5f:	5f0c      	movi.n	a15, 5
  61:	c0ffe0        	sub	a15, a15, a14
  64:	208850        	or	a8, a8, a5
  67:	20d3d0        	or	a13, a3, a13
  6a:	102240        	and	a2, a2, a4
  6d:	34c0c0        	extui	a12, a12, 0, 4
  70:	109940        	and	a9, a9, a4
  73:	34b0b0        	extui	a11, a11, 0, 4
  76:	8288f0        	mull	a8, a8, a15
  79:	82dde0        	mull	a13, a13, a14
  7c:	2022c0        	or	a2, a2, a12
  7f:	2099b0        	or	a9, a9, a11
  82:	8299e0        	mull	a9, a9, a14
  85:	8222f0        	mull	a2, a2, a15
  88:	6b0c      	movi.n	a11, 6
  8a:	88da      	add.n	a8, a8, a13
  8c:	c0bba0        	sub	a11, a11, a10
  8f:	000031        	l32r	a3, fffc0090 <probe_packed_separable+0xfffc0090>
  92:	8288b0        	mull	a8, a8, a11
  95:	229a      	add.n	a2, a2, a9
  97:	8222a0        	mull	a2, a2, a10
  9a:	883a      	add.n	a8, a8, a3
  9c:	882a      	add.n	a8, a8, a2
  9e:	000031        	l32r	a3, fffc00a0 <probe_packed_separable+0xfffc00a0>
  a1:	f59080        	extui	a9, a8, 16, 16
  a4:	a29930        	muluh	a9, a9, a3
  a7:	f42080        	extui	a2, a8, 0, 16
  aa:	a22230        	muluh	a2, a2, a3
  ad:	418490        	srli	a8, a9, 4
  b0:	1188c0        	slli	a8, a8, 4
  b3:	412420        	srli	a2, a2, 4
  b6:	202820        	or	a2, a8, a2
  b9:	742020        	extui	a2, a2, 0, 8
  bc:	f01d      	retw.n

Disassembly of section .text.probe_scalar_direct_inline:

00000000 <probe_scalar_direct_inline>:
   0:	004136        	entry	a1, 32
   3:	000051        	l32r	a5, fffc0004 <probe_scalar_direct_inline+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	554a      	add.n	a5, a5, a4
   b:	001542        	l16ui	a4, a5, 0
   e:	897c      	movi.n	a9, -8
  10:	000051        	l32r	a5, fffc0010 <probe_scalar_direct_inline+0xfffc0010>
  13:	109490        	and	a9, a4, a9
  16:	09cd      	mov.n	a12, a9
  18:	244040        	extui	a4, a4, 0, 3
  1b:	022597        	blt	a5, a9, 21 <probe_scalar_direct_inline+0x21>
  1e:	40c9c2        	addi	a12, a9, 64
  21:	0203b2        	l8ui	a11, a3, 2
  24:	0003d2        	l8ui	a13, a3, 0
  27:	5f0c      	movi.n	a15, 5
  29:	010332        	l8ui	a3, a3, 1
  2c:	6a0c      	movi.n	a10, 6
  2e:	929a      	add.n	a9, a2, a9
  30:	c0ffb0        	sub	a15, a15, a11
  33:	c0aa40        	sub	a10, a10, a4
  36:	59da      	add.n	a5, a9, a13
  38:	74f0f0        	extui	a15, a15, 0, 8
  3b:	993a      	add.n	a9, a9, a3
  3d:	74a0a0        	extui	a10, a10, 0, 8
  40:	000582        	l8ui	a8, a5, 0
  43:	0009e2        	l8ui	a14, a9, 0
  46:	c15fa0        	mul16u	a5, a15, a10
  49:	323a      	add.n	a3, a2, a3
  4b:	c1aba0        	mul16u	a10, a11, a10
  4e:	749040        	extui	a9, a4, 0, 8
  51:	22da      	add.n	a2, a2, a13
  53:	33ca      	add.n	a3, a3, a12
  55:	0003d2        	l8ui	a13, a3, 0
  58:	74a0a0        	extui	a10, a10, 0, 8
  5b:	743050        	extui	a3, a5, 0, 8
  5e:	c2ca      	add.n	a12, a2, a12
  60:	c1bb90        	mul16u	a11, a11, a9
  63:	212480        	srai	a2, a8, 4
  66:	2144e0        	srai	a4, a14, 4
  69:	000cc2        	l8ui	a12, a12, 0
  6c:	8244a0        	mull	a4, a4, a10
  6f:	c19f90        	mul16u	a9, a15, a9
  72:	822230        	mull	a2, a2, a3
  75:	34e0e0        	extui	a14, a14, 0, 4
  78:	348080        	extui	a8, a8, 0, 4
  7b:	74b0b0        	extui	a11, a11, 0, 8
  7e:	c1aea0        	mul16u	a10, a14, a10
  81:	21f4d0        	srai	a15, a13, 4
  84:	c18830        	mul16u	a8, a8, a3
  87:	749090        	extui	a9, a9, 0, 8
  8a:	224a      	add.n	a2, a2, a4
  8c:	82ffb0        	mull	a15, a15, a11
  8f:	2134c0        	srai	a3, a12, 4
  92:	34d0d0        	extui	a13, a13, 0, 4
  95:	823390        	mull	a3, a3, a9
  98:	88aa      	add.n	a8, a8, a10
  9a:	c1ddb0        	mul16u	a13, a13, a11
  9d:	34c0c0        	extui	a12, a12, 0, 4
  a0:	22fb      	addi.n	a2, a2, 15
  a2:	0000a1        	l32r	a10, fffc00a4 <probe_scalar_direct_inline+0xfffc00a4>
  a5:	22fa      	add.n	a2, a2, a15
  a7:	c19c90        	mul16u	a9, a12, a9
  aa:	88fb      	addi.n	a8, a8, 15
  ac:	223a      	add.n	a2, a2, a3
  ae:	88da      	add.n	a8, a8, a13
  b0:	a222a0        	muluh	a2, a2, a10
  b3:	889a      	add.n	a8, a8, a9
  b5:	a288a0        	muluh	a8, a8, a10
  b8:	412420        	srli	a2, a2, 4
  bb:	418480        	srli	a8, a8, 4
  be:	1122c0        	slli	a2, a2, 4
  c1:	202280        	or	a2, a2, a8
  c4:	742020        	extui	a2, a2, 0, 8
  c7:	f01d      	retw.n

Disassembly of section .text.probe_packed_direct_inline:

00000000 <probe_packed_direct_inline>:
   0:	004136        	entry	a1, 32
   3:	000051        	l32r	a5, fffc0004 <probe_packed_direct_inline+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	554a      	add.n	a5, a5, a4
   b:	0015a2        	l16ui	a10, a5, 0
   e:	897c      	movi.n	a9, -8
  10:	000041        	l32r	a4, fffc0010 <probe_packed_direct_inline+0xfffc0010>
  13:	109a90        	and	a9, a10, a9
  16:	09fd      	mov.n	a15, a9
  18:	24a0a0        	extui	a10, a10, 0, 3
  1b:	022497        	blt	a4, a9, 21 <probe_packed_direct_inline+0x21>
  1e:	40c9f2        	addi	a15, a9, 64
  21:	010352        	l8ui	a5, a3, 1
  24:	000342        	l8ui	a4, a3, 0
  27:	0203e2        	l8ui	a14, a3, 2
  2a:	929a      	add.n	a9, a2, a9
  2c:	394a      	add.n	a3, a9, a4
  2e:	5b0c      	movi.n	a11, 5
  30:	995a      	add.n	a9, a9, a5
  32:	6c0c      	movi.n	a12, 6
  34:	0003d2        	l8ui	a13, a3, 0
  37:	000982        	l8ui	a8, a9, 0
  3a:	424a      	add.n	a4, a2, a4
  3c:	c0bbe0        	sub	a11, a11, a14
  3f:	c0cca0        	sub	a12, a12, a10
  42:	000031        	l32r	a3, fffc0044 <probe_packed_direct_inline+0xfffc0044>
  45:	225a      	add.n	a2, a2, a5
  47:	74b0b0        	extui	a11, a11, 0, 8
  4a:	74c0c0        	extui	a12, a12, 0, 8
  4d:	44fa      	add.n	a4, a4, a15
  4f:	000442        	l8ui	a4, a4, 0
  52:	c15bc0        	mul16u	a5, a11, a12
  55:	f2fa      	add.n	a15, a2, a15
  57:	116d40        	slli	a6, a13, 12
  5a:	119840        	slli	a9, a8, 12
  5d:	c1cec0        	mul16u	a12, a14, a12
  60:	000ff2        	l8ui	a15, a15, 0
  63:	106630        	and	a6, a6, a3
  66:	109930        	and	a9, a9, a3
  69:	74a0a0        	extui	a10, a10, 0, 8
  6c:	348080        	extui	a8, a8, 0, 4
  6f:	34d0d0        	extui	a13, a13, 0, 4
  72:	202980        	or	a2, a9, a8
  75:	20d6d0        	or	a13, a6, a13
  78:	745050        	extui	a5, a5, 0, 8
  7b:	74c0c0        	extui	a12, a12, 0, 8
  7e:	119440        	slli	a9, a4, 12
  81:	c1bba0        	mul16u	a11, a11, a10
  84:	82dd50        	mull	a13, a13, a5
  87:	8222c0        	mull	a2, a2, a12
  8a:	109930        	and	a9, a9, a3
  8d:	344040        	extui	a4, a4, 0, 4
  90:	118f40        	slli	a8, a15, 12
  93:	c1aea0        	mul16u	a10, a14, a10
  96:	209940        	or	a9, a9, a4
  99:	108830        	and	a8, a8, a3
  9c:	34f0f0        	extui	a15, a15, 0, 4
  9f:	000031        	l32r	a3, fffc00a0 <probe_packed_direct_inline+0xfffc00a0>
  a2:	74b0b0        	extui	a11, a11, 0, 8
  a5:	82b9b0        	mull	a11, a9, a11
  a8:	22da      	add.n	a2, a2, a13
  aa:	2088f0        	or	a8, a8, a15
  ad:	74a0a0        	extui	a10, a10, 0, 8
  b0:	223a      	add.n	a2, a2, a3
  b2:	8288a0        	mull	a8, a8, a10
  b5:	22ba      	add.n	a2, a2, a11
  b7:	882a      	add.n	a8, a8, a2
  b9:	000031        	l32r	a3, fffc00bc <probe_packed_direct_inline+0xfffc00bc>
  bc:	f59080        	extui	a9, a8, 16, 16
  bf:	a29930        	muluh	a9, a9, a3
  c2:	f42080        	extui	a2, a8, 0, 16
  c5:	a22230        	muluh	a2, a2, a3
  c8:	418490        	srli	a8, a9, 4
  cb:	1188c0        	slli	a8, a8, 4
  ce:	412420        	srli	a2, a2, 4
  d1:	202820        	or	a2, a8, a2
  d4:	742020        	extui	a2, a2, 0, 8
  d7:	f01d      	retw.n

Disassembly of section .text.probe_scalar_direct_lut:

00000000 <probe_scalar_direct_lut>:
   0:	004136        	entry	a1, 32
   3:	000081        	l32r	a8, fffc0004 <probe_scalar_direct_lut+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	884a      	add.n	a8, a8, a4
   b:	001892        	l16ui	a9, a8, 0
   e:	000041        	l32r	a4, fffc0010 <probe_scalar_direct_lut+0xfffc0010>
  11:	887c      	movi.n	a8, -8
  13:	108980        	and	a8, a9, a8
  16:	24a090        	extui	a10, a9, 0, 3
  19:	08cd      	mov.n	a12, a8
  1b:	022487        	blt	a4, a8, 21 <probe_scalar_direct_lut+0x21>
  1e:	40c8c2        	addi	a12, a8, 64
  21:	0003b2        	l8ui	a11, a3, 0
  24:	020342        	l8ui	a4, a3, 2
  27:	119ae0        	slli	a9, a10, 2
  2a:	010332        	l8ui	a3, a3, 1
  2d:	828a      	add.n	a8, a2, a8
  2f:	99aa      	add.n	a9, a9, a10
  31:	994a      	add.n	a9, a9, a4
  33:	a83a      	add.n	a10, a8, a3
  35:	48ba      	add.n	a4, a8, a11
  37:	000081        	l32r	a8, fffc0038 <probe_scalar_direct_lut+0xfffc0038>
  3a:	1199e0        	slli	a9, a9, 2
  3d:	998a      	add.n	a9, a9, a8
  3f:	000af2        	l8ui	a15, a10, 0
  42:	000482        	l8ui	a8, a4, 0
  45:	323a      	add.n	a3, a2, a3
  47:	0009e2        	l8ui	a14, a9, 0
  4a:	0109d2        	l8ui	a13, a9, 1
  4d:	a2ba      	add.n	a10, a2, a11
  4f:	33ca      	add.n	a3, a3, a12
  51:	0003b2        	l8ui	a11, a3, 0
  54:	aaca      	add.n	a10, a10, a12
  56:	212480        	srai	a2, a8, 4
  59:	2144f0        	srai	a4, a15, 4
  5c:	0309c2        	l8ui	a12, a9, 3
  5f:	000aa2        	l8ui	a10, a10, 0
  62:	8244d0        	mull	a4, a4, a13
  65:	8222e0        	mull	a2, a2, a14
  68:	34f0f0        	extui	a15, a15, 0, 4
  6b:	348080        	extui	a8, a8, 0, 4
  6e:	020992        	l8ui	a9, a9, 2
  71:	2134b0        	srai	a3, a11, 4
  74:	c188e0        	mul16u	a8, a8, a14
  77:	c1dfd0        	mul16u	a13, a15, a13
  7a:	8233c0        	mull	a3, a3, a12
  7d:	224a      	add.n	a2, a2, a4
  7f:	21e4a0        	srai	a14, a10, 4
  82:	34b0b0        	extui	a11, a11, 0, 4
  85:	c1bbc0        	mul16u	a11, a11, a12
  88:	82ee90        	mull	a14, a14, a9
  8b:	88da      	add.n	a8, a8, a13
  8d:	22fb      	addi.n	a2, a2, 15
  8f:	34a0a0        	extui	a10, a10, 0, 4
  92:	0000c1        	l32r	a12, fffc0094 <probe_scalar_direct_lut+0xfffc0094>
  95:	223a      	add.n	a2, a2, a3
  97:	c1aa90        	mul16u	a10, a10, a9
  9a:	88fb      	addi.n	a8, a8, 15
  9c:	22ea      	add.n	a2, a2, a14
  9e:	88ba      	add.n	a8, a8, a11
  a0:	a222c0        	muluh	a2, a2, a12
  a3:	88aa      	add.n	a8, a8, a10
  a5:	a288c0        	muluh	a8, a8, a12
  a8:	412420        	srli	a2, a2, 4
  ab:	418480        	srli	a8, a8, 4
  ae:	1122c0        	slli	a2, a2, 4
  b1:	202280        	or	a2, a2, a8
  b4:	742020        	extui	a2, a2, 0, 8
  b7:	f01d      	retw.n

Disassembly of section .text.probe_packed_direct_lut:

00000000 <probe_packed_direct_lut>:
   0:	004136        	entry	a1, 32
   3:	000081        	l32r	a8, fffc0004 <probe_packed_direct_lut+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	884a      	add.n	a8, a8, a4
   b:	001892        	l16ui	a9, a8, 0
   e:	0000a1        	l32r	a10, fffc0010 <probe_packed_direct_lut+0xfffc0010>
  11:	887c      	movi.n	a8, -8
  13:	108980        	and	a8, a9, a8
  16:	24c090        	extui	a12, a9, 0, 3
  19:	08dd      	mov.n	a13, a8
  1b:	022a87        	blt	a10, a8, 21 <probe_packed_direct_lut+0x21>
  1e:	40c8d2        	addi	a13, a8, 64
  21:	0003a2        	l8ui	a10, a3, 0
  24:	0103b2        	l8ui	a11, a3, 1
  27:	828a      	add.n	a8, a2, a8
  29:	020332        	l8ui	a3, a3, 2
  2c:	119ce0        	slli	a9, a12, 2
  2f:	e8aa      	add.n	a14, a8, a10
  31:	99ca      	add.n	a9, a9, a12
  33:	88ba      	add.n	a8, a8, a11
  35:	000ef2        	l8ui	a15, a14, 0
  38:	a2aa      	add.n	a10, a2, a10
  3a:	0008e2        	l8ui	a14, a8, 0
  3d:	993a      	add.n	a9, a9, a3
  3f:	b2ba      	add.n	a11, a2, a11
  41:	000021        	l32r	a2, fffc0044 <probe_packed_direct_lut+0xfffc0044>
  44:	0000c1        	l32r	a12, fffc0044 <probe_packed_direct_lut+0xfffc0044>
  47:	aada      	add.n	a10, a10, a13
  49:	1199e0        	slli	a9, a9, 2
  4c:	992a      	add.n	a9, a9, a2
  4e:	000a82        	l8ui	a8, a10, 0
  51:	112e40        	slli	a2, a14, 12
  54:	11af40        	slli	a10, a15, 12
  57:	10aac0        	and	a10, a10, a12
  5a:	bbda      	add.n	a11, a11, a13
  5c:	1022c0        	and	a2, a2, a12
  5f:	0109d2        	l8ui	a13, a9, 1
  62:	34e0e0        	extui	a14, a14, 0, 4
  65:	34f0f0        	extui	a15, a15, 0, 4
  68:	000932        	l8ui	a3, a9, 0
  6b:	000bb2        	l8ui	a11, a11, 0
  6e:	20faf0        	or	a15, a10, a15
  71:	2022e0        	or	a2, a2, a14
  74:	11a840        	slli	a10, a8, 12
  77:	8222d0        	mull	a2, a2, a13
  7a:	10aac0        	and	a10, a10, a12
  7d:	34d080        	extui	a13, a8, 0, 4
  80:	0209e2        	l8ui	a14, a9, 2
  83:	82ff30        	mull	a15, a15, a3
  86:	20aad0        	or	a10, a10, a13
  89:	118b40        	slli	a8, a11, 12
  8c:	030932        	l8ui	a3, a9, 3
  8f:	1088c0        	and	a8, a8, a12
  92:	829ae0        	mull	a9, a10, a14
  95:	34b0b0        	extui	a11, a11, 0, 4
  98:	0000a1        	l32r	a10, fffc0098 <probe_packed_direct_lut+0xfffc0098>
  9b:	22fa      	add.n	a2, a2, a15
  9d:	2088b0        	or	a8, a8, a11
  a0:	22aa      	add.n	a2, a2, a10
  a2:	828830        	mull	a8, a8, a3
  a5:	229a      	add.n	a2, a2, a9
  a7:	882a      	add.n	a8, a8, a2
  a9:	000031        	l32r	a3, fffc00ac <probe_packed_direct_lut+0xfffc00ac>
  ac:	f59080        	extui	a9, a8, 16, 16
  af:	a29930        	muluh	a9, a9, a3
  b2:	f42080        	extui	a2, a8, 0, 16
  b5:	a22230        	muluh	a2, a2, a3
  b8:	418490        	srli	a8, a9, 4
  bb:	1188c0        	slli	a8, a8, 4
  be:	412420        	srli	a2, a2, 4
  c1:	202820        	or	a2, a8, a2
  c4:	742020        	extui	a2, a2, 0, 8
  c7:	f01d      	retw.n

Disassembly of section .text.probe_packed9_direct_lut:

00000000 <probe_packed9_direct_lut>:
   0:	004136        	entry	a1, 32
   3:	000081        	l32r	a8, fffc0004 <probe_packed9_direct_lut+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	884a      	add.n	a8, a8, a4
   b:	001892        	l16ui	a9, a8, 0
   e:	0000a1        	l32r	a10, fffc0010 <probe_packed9_direct_lut+0xfffc0010>
  11:	887c      	movi.n	a8, -8
  13:	108980        	and	a8, a9, a8
  16:	24b090        	extui	a11, a9, 0, 3
  19:	08dd      	mov.n	a13, a8
  1b:	022a87        	blt	a10, a8, 21 <probe_packed9_direct_lut+0x21>
  1e:	40c8d2        	addi	a13, a8, 64
  21:	0103f2        	l8ui	a15, a3, 1
  24:	0003a2        	l8ui	a10, a3, 0
  27:	828a      	add.n	a8, a2, a8
  29:	020332        	l8ui	a3, a3, 2
  2c:	119be0        	slli	a9, a11, 2
  2f:	c8aa      	add.n	a12, a8, a10
  31:	99ba      	add.n	a9, a9, a11
  33:	88fa      	add.n	a8, a8, a15
  35:	000ce2        	l8ui	a14, a12, 0
  38:	0008b2        	l8ui	a11, a8, 0
  3b:	a2aa      	add.n	a10, a2, a10
  3d:	993a      	add.n	a9, a9, a3
  3f:	000031        	l32r	a3, fffc0040 <probe_packed9_direct_lut+0xfffc0040>
  42:	0000c1        	l32r	a12, fffc0044 <probe_packed9_direct_lut+0xfffc0044>
  45:	aada      	add.n	a10, a10, a13
  47:	22fa      	add.n	a2, a2, a15
  49:	1199e0        	slli	a9, a9, 2
  4c:	993a      	add.n	a9, a9, a3
  4e:	000aa2        	l8ui	a10, a10, 0
  51:	22da      	add.n	a2, a2, a13
  53:	11feb0        	slli	a15, a14, 5
  56:	11dbb0        	slli	a13, a11, 5
  59:	000932        	l8ui	a3, a9, 0
  5c:	000222        	l8ui	a2, a2, 0
  5f:	10ffc0        	and	a15, a15, a12
  62:	10ddc0        	and	a13, a13, a12
  65:	010982        	l8ui	a8, a9, 1
  68:	34e0e0        	extui	a14, a14, 0, 4
  6b:	34b0b0        	extui	a11, a11, 0, 4
  6e:	20bbd0        	or	a11, a11, a13
  71:	20eef0        	or	a14, a14, a15
  74:	11fab0        	slli	a15, a10, 5
  77:	c1e3e0        	mul16u	a14, a3, a14
  7a:	10ffc0        	and	a15, a15, a12
  7d:	11d2b0        	slli	a13, a2, 5
  80:	c188b0        	mul16u	a8, a8, a11
  83:	34a0a0        	extui	a10, a10, 0, 4
  86:	0209b2        	l8ui	a11, a9, 2
  89:	000031        	l32r	a3, fffc008c <probe_packed9_direct_lut+0xfffc008c>
  8c:	030992        	l8ui	a9, a9, 3
  8f:	20aaf0        	or	a10, a10, a15
  92:	10cdc0        	and	a12, a13, a12
  95:	342020        	extui	a2, a2, 0, 4
  98:	88ea      	add.n	a8, a8, a14
  9a:	c1aba0        	mul16u	a10, a11, a10
  9d:	2022c0        	or	a2, a2, a12
  a0:	c12920        	mul16u	a2, a9, a2
  a3:	883a      	add.n	a8, a8, a3
  a5:	88aa      	add.n	a8, a8, a10
  a7:	882a      	add.n	a8, a8, a2
  a9:	000031        	l32r	a3, fffc00ac <probe_packed9_direct_lut+0xfffc00ac>
  ac:	849980        	extui	a9, a8, 9, 9
  af:	a29930        	muluh	a9, a9, a3
  b2:	842080        	extui	a2, a8, 0, 9
  b5:	a22230        	muluh	a2, a2, a3
  b8:	418490        	srli	a8, a9, 4
  bb:	1188c0        	slli	a8, a8, 4
  be:	412420        	srli	a2, a2, 4
  c1:	202820        	or	a2, a8, a2
  c4:	742020        	extui	a2, a2, 0, 8
  c7:	f01d      	retw.n

Disassembly of section .text.probe_packed9_quotient_lut:

00000000 <probe_packed9_quotient_lut>:
   0:	004136        	entry	a1, 32
   3:	000081        	l32r	a8, fffc0004 <probe_packed9_quotient_lut+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	884a      	add.n	a8, a8, a4
   b:	001892        	l16ui	a9, a8, 0
   e:	0000a1        	l32r	a10, fffc0010 <probe_packed9_quotient_lut+0xfffc0010>
  11:	887c      	movi.n	a8, -8
  13:	108980        	and	a8, a9, a8
  16:	24b090        	extui	a11, a9, 0, 3
  19:	08dd      	mov.n	a13, a8
  1b:	022a87        	blt	a10, a8, 21 <probe_packed9_quotient_lut+0x21>
  1e:	40c8d2        	addi	a13, a8, 64
  21:	0103f2        	l8ui	a15, a3, 1
  24:	0003a2        	l8ui	a10, a3, 0
  27:	828a      	add.n	a8, a2, a8
  29:	020332        	l8ui	a3, a3, 2
  2c:	119be0        	slli	a9, a11, 2
  2f:	c8aa      	add.n	a12, a8, a10
  31:	99ba      	add.n	a9, a9, a11
  33:	88fa      	add.n	a8, a8, a15
  35:	000ce2        	l8ui	a14, a12, 0
  38:	0008b2        	l8ui	a11, a8, 0
  3b:	a2aa      	add.n	a10, a2, a10
  3d:	993a      	add.n	a9, a9, a3
  3f:	000031        	l32r	a3, fffc0040 <probe_packed9_quotient_lut+0xfffc0040>
  42:	0000c1        	l32r	a12, fffc0044 <probe_packed9_quotient_lut+0xfffc0044>
  45:	aada      	add.n	a10, a10, a13
  47:	22fa      	add.n	a2, a2, a15
  49:	1199e0        	slli	a9, a9, 2
  4c:	993a      	add.n	a9, a9, a3
  4e:	000aa2        	l8ui	a10, a10, 0
  51:	22da      	add.n	a2, a2, a13
  53:	11feb0        	slli	a15, a14, 5
  56:	11dbb0        	slli	a13, a11, 5
  59:	000932        	l8ui	a3, a9, 0
  5c:	000222        	l8ui	a2, a2, 0
  5f:	10ffc0        	and	a15, a15, a12
  62:	10ddc0        	and	a13, a13, a12
  65:	010982        	l8ui	a8, a9, 1
  68:	34e0e0        	extui	a14, a14, 0, 4
  6b:	34b0b0        	extui	a11, a11, 0, 4
  6e:	20bbd0        	or	a11, a11, a13
  71:	20eef0        	or	a14, a14, a15
  74:	11fab0        	slli	a15, a10, 5
  77:	c1e3e0        	mul16u	a14, a3, a14
  7a:	10ffc0        	and	a15, a15, a12
  7d:	11d2b0        	slli	a13, a2, 5
  80:	c188b0        	mul16u	a8, a8, a11
  83:	34a0a0        	extui	a10, a10, 0, 4
  86:	0209b2        	l8ui	a11, a9, 2
  89:	000031        	l32r	a3, fffc008c <probe_packed9_quotient_lut+0xfffc008c>
  8c:	030992        	l8ui	a9, a9, 3
  8f:	20aaf0        	or	a10, a10, a15
  92:	10cdc0        	and	a12, a13, a12
  95:	342020        	extui	a2, a2, 0, 4
  98:	88ea      	add.n	a8, a8, a14
  9a:	c1aba0        	mul16u	a10, a11, a10
  9d:	2022c0        	or	a2, a2, a12
  a0:	c12920        	mul16u	a2, a9, a2
  a3:	883a      	add.n	a8, a8, a3
  a5:	88aa      	add.n	a8, a8, a10
  a7:	000091        	l32r	a9, fffc00a8 <probe_packed9_quotient_lut+0xfffc00a8>
  aa:	882a      	add.n	a8, a8, a2
  ac:	842980        	extui	a2, a8, 9, 9
  af:	292a      	add.n	a2, a9, a2
  b1:	848080        	extui	a8, a8, 0, 9
  b4:	000222        	l8ui	a2, a2, 0
  b7:	898a      	add.n	a8, a9, a8
  b9:	000832        	l8ui	a3, a8, 0
  bc:	1122c0        	slli	a2, a2, 4
  bf:	202230        	or	a2, a2, a3
  c2:	742020        	extui	a2, a2, 0, 8
  c5:	f01d      	retw.n

Disassembly of section .text.probe_packed9_expand_lut:

00000000 <probe_packed9_expand_lut>:
   0:	004136        	entry	a1, 32
   3:	000081        	l32r	a8, fffc0004 <probe_packed9_expand_lut+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	884a      	add.n	a8, a8, a4
   b:	001892        	l16ui	a9, a8, 0
   e:	000041        	l32r	a4, fffc0010 <probe_packed9_expand_lut+0xfffc0010>
  11:	887c      	movi.n	a8, -8
  13:	108980        	and	a8, a9, a8
  16:	24c090        	extui	a12, a9, 0, 3
  19:	08bd      	mov.n	a11, a8
  1b:	022487        	blt	a4, a8, 21 <probe_packed9_expand_lut+0x21>
  1e:	40c8b2        	addi	a11, a8, 64
  21:	0003a2        	l8ui	a10, a3, 0
  24:	0103d2        	l8ui	a13, a3, 1
  27:	828a      	add.n	a8, a2, a8
  29:	48aa      	add.n	a4, a8, a10
  2b:	020332        	l8ui	a3, a3, 2
  2e:	88da      	add.n	a8, a8, a13
  30:	119ce0        	slli	a9, a12, 2
  33:	0004e2        	l8ui	a14, a4, 0
  36:	99ca      	add.n	a9, a9, a12
  38:	0008c2        	l8ui	a12, a8, 0
  3b:	82aa      	add.n	a8, a2, a10
  3d:	88ba      	add.n	a8, a8, a11
  3f:	0000a1        	l32r	a10, fffc0040 <probe_packed9_expand_lut+0xfffc0040>
  42:	993a      	add.n	a9, a9, a3
  44:	22da      	add.n	a2, a2, a13
  46:	000031        	l32r	a3, fffc0048 <probe_packed9_expand_lut+0xfffc0048>
  49:	11dcf0        	slli	a13, a12, 1
  4c:	22ba      	add.n	a2, a2, a11
  4e:	0008c2        	l8ui	a12, a8, 0
  51:	1199e0        	slli	a9, a9, 2
  54:	11eef0        	slli	a14, a14, 1
  57:	993a      	add.n	a9, a9, a3
  59:	bada      	add.n	a11, a10, a13
  5b:	eaea      	add.n	a14, a10, a14
  5d:	0002f2        	l8ui	a15, a2, 0
  60:	0009d2        	l8ui	a13, a9, 0
  63:	001b32        	l16ui	a3, a11, 0
  66:	001e42        	l16ui	a4, a14, 0
  69:	010982        	l8ui	a8, a9, 1
  6c:	112cf0        	slli	a2, a12, 1
  6f:	2a2a      	add.n	a2, a10, a2
  71:	11eff0        	slli	a14, a15, 1
  74:	c1cd40        	mul16u	a12, a13, a4
  77:	aaea      	add.n	a10, a10, a14
  79:	0012d2        	l16ui	a13, a2, 0
  7c:	c18830        	mul16u	a8, a8, a3
  7f:	0209b2        	l8ui	a11, a9, 2
  82:	001a32        	l16ui	a3, a10, 0
  85:	030922        	l8ui	a2, a9, 3
  88:	0000a1        	l32r	a10, fffc0088 <probe_packed9_expand_lut+0xfffc0088>
  8b:	c19bd0        	mul16u	a9, a11, a13
  8e:	88ca      	add.n	a8, a8, a12
  90:	c12230        	mul16u	a2, a2, a3
  93:	88aa      	add.n	a8, a8, a10
  95:	889a      	add.n	a8, a8, a9
  97:	882a      	add.n	a8, a8, a2
  99:	000031        	l32r	a3, fffc009c <probe_packed9_expand_lut+0xfffc009c>
  9c:	849980        	extui	a9, a8, 9, 9
  9f:	a29930        	muluh	a9, a9, a3
  a2:	842080        	extui	a2, a8, 0, 9
  a5:	a22230        	muluh	a2, a2, a3
  a8:	418490        	srli	a8, a9, 4
  ab:	1188c0        	slli	a8, a8, 4
  ae:	412420        	srli	a2, a2, 4
  b1:	202820        	or	a2, a8, a2
  b4:	742020        	extui	a2, a2, 0, 8
  b7:	f01d      	retw.n

Disassembly of section .text.probe_packed9_expand_quotient_lut:

00000000 <probe_packed9_expand_quotient_lut>:
   0:	004136        	entry	a1, 32
   3:	000081        	l32r	a8, fffc0004 <probe_packed9_expand_quotient_lut+0xfffc0004>
   6:	1144f0        	slli	a4, a4, 1
   9:	884a      	add.n	a8, a8, a4
   b:	001892        	l16ui	a9, a8, 0
   e:	000041        	l32r	a4, fffc0010 <probe_packed9_expand_quotient_lut+0xfffc0010>
  11:	887c      	movi.n	a8, -8
  13:	108980        	and	a8, a9, a8
  16:	24c090        	extui	a12, a9, 0, 3
  19:	08bd      	mov.n	a11, a8
  1b:	022487        	blt	a4, a8, 21 <probe_packed9_expand_quotient_lut+0x21>
  1e:	40c8b2        	addi	a11, a8, 64
  21:	0003a2        	l8ui	a10, a3, 0
  24:	0103d2        	l8ui	a13, a3, 1
  27:	828a      	add.n	a8, a2, a8
  29:	48aa      	add.n	a4, a8, a10
  2b:	020332        	l8ui	a3, a3, 2
  2e:	88da      	add.n	a8, a8, a13
  30:	119ce0        	slli	a9, a12, 2
  33:	0004e2        	l8ui	a14, a4, 0
  36:	99ca      	add.n	a9, a9, a12
  38:	0008c2        	l8ui	a12, a8, 0
  3b:	82aa      	add.n	a8, a2, a10
  3d:	88ba      	add.n	a8, a8, a11
  3f:	0000a1        	l32r	a10, fffc0040 <probe_packed9_expand_quotient_lut+0xfffc0040>
  42:	993a      	add.n	a9, a9, a3
  44:	22da      	add.n	a2, a2, a13
  46:	000031        	l32r	a3, fffc0048 <probe_packed9_expand_quotient_lut+0xfffc0048>
  49:	11dcf0        	slli	a13, a12, 1
  4c:	22ba      	add.n	a2, a2, a11
  4e:	0008c2        	l8ui	a12, a8, 0
  51:	1199e0        	slli	a9, a9, 2
  54:	11eef0        	slli	a14, a14, 1
  57:	993a      	add.n	a9, a9, a3
  59:	bada      	add.n	a11, a10, a13
  5b:	eaea      	add.n	a14, a10, a14
  5d:	0002f2        	l8ui	a15, a2, 0
  60:	0009d2        	l8ui	a13, a9, 0
  63:	001b32        	l16ui	a3, a11, 0
  66:	001e42        	l16ui	a4, a14, 0
  69:	010982        	l8ui	a8, a9, 1
  6c:	112cf0        	slli	a2, a12, 1
  6f:	2a2a      	add.n	a2, a10, a2
  71:	11eff0        	slli	a14, a15, 1
  74:	c1cd40        	mul16u	a12, a13, a4
  77:	aaea      	add.n	a10, a10, a14
  79:	0012d2        	l16ui	a13, a2, 0
  7c:	c18830        	mul16u	a8, a8, a3
  7f:	0209b2        	l8ui	a11, a9, 2
  82:	001a32        	l16ui	a3, a10, 0
  85:	030922        	l8ui	a2, a9, 3
  88:	0000a1        	l32r	a10, fffc0088 <probe_packed9_expand_quotient_lut+0xfffc0088>
  8b:	c19bd0        	mul16u	a9, a11, a13
  8e:	88ca      	add.n	a8, a8, a12
  90:	c12230        	mul16u	a2, a2, a3
  93:	88aa      	add.n	a8, a8, a10
  95:	889a      	add.n	a8, a8, a9
  97:	882a      	add.n	a8, a8, a2
  99:	000091        	l32r	a9, fffc009c <probe_packed9_expand_quotient_lut+0xfffc009c>
  9c:	842980        	extui	a2, a8, 9, 9
  9f:	292a      	add.n	a2, a9, a2
  a1:	848080        	extui	a8, a8, 0, 9
  a4:	000222        	l8ui	a2, a2, 0
  a7:	898a      	add.n	a8, a9, a8
  a9:	000832        	l8ui	a3, a8, 0
  ac:	1122c0        	slli	a2, a2, 4
  af:	202230        	or	a2, a2, a3
  b2:	742020        	extui	a2, a2, 0, 8
  b5:	f01d      	retw.n
