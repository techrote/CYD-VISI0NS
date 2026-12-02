
.pio/build/cyd-retro-pfx-o3/firmware.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.vectors:

Disassembly of section .iram0.text:

Disassembly of section .flash.text:

400ea3a8 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)>:
400ea3a8:	012136        	entry	a1, 144
400ea3ab:	a159      	s32i.n	a5, a1, 40
400ea3ad:	a188      	l32i.n	a8, a1, 40
400ea3af:	07ad      	mov.n	a10, a7
400ea3b1:	550b      	addi.n	a5, a5, -1
400ea3b3:	760b      	addi.n	a7, a6, -1
400ea3b5:	205850        	or	a5, a8, a5
400ea3b8:	207670        	or	a7, a6, a7
400ea3bb:	207750        	or	a7, a7, a5
400ea3be:	166162        	s32i	a6, a1, 88
400ea3c1:	057f70        	extui	a7, a7, 31, 1
400ea3c4:	d139      	s32i.n	a3, a1, 52
400ea3c6:	176142        	s32i	a4, a1, 92
400ea3c9:	02cd      	mov.n	a12, a2
400ea3cb:	242122        	l32i	a2, a1, 144
400ea3ce:	29b756        	bnez	a7, 400ea66d <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2c5>
400ea3d1:	160c      	movi.n	a6, 1
400ea3d3:	8376c0        	moveqz	a7, a6, a12
400ea3d6:	293756        	bnez	a7, 400ea66d <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2c5>
400ea3d9:	021292        	l16ui	a9, a2, 4
400ea3dc:	060272        	l8ui	a7, a2, 6
400ea3df:	6199      	s32i.n	a9, a1, 24
400ea3e1:	61b8      	l32i.n	a11, a1, 24
400ea3e3:	00a492        	movi	a9, 0x400
400ea3e6:	43bb90        	min	a11, a11, a9
400ea3e9:	61b9      	s32i.n	a11, a1, 24
400ea3eb:	020252        	l8ui	a5, a2, 2
400ea3ee:	880c      	movi.n	a8, 8
400ea3f0:	61d8      	l32i.n	a13, a1, 24
400ea3f2:	070232        	l8ui	a3, a2, 7
400ea3f5:	439780        	min	a9, a7, a8
400ea3f8:	080242        	l8ui	a4, a2, 8
400ea3fb:	0012b2        	l16ui	a11, a2, 0
400ea3fe:	435580        	min	a5, a5, a8
400ea401:	030282        	l8ui	a8, a2, 3
400ea404:	024c      	movi.n	a2, 64
400ea406:	53dd20        	max	a13, a13, a2
400ea409:	839670        	moveqz	a9, a6, a7
400ea40c:	320c      	movi.n	a2, 3
400ea40e:	61d9      	s32i.n	a13, a1, 24
400ea410:	b199      	s32i.n	a9, a1, 44
400ea412:	433320        	min	a3, a3, a2
400ea415:	2f5416        	beqz	a4, 400ea70e <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x366>
400ea418:	420c      	movi.n	a2, 4
400ea41a:	434420        	min	a4, a4, a2
400ea41d:	827940        	mull	a7, a9, a4
400ea420:	8225a0        	mull	a2, a5, a10
400ea423:	21b6b0        	srai	a11, a11, 6
400ea426:	2b2a      	add.n	a2, a11, a2
400ea428:	d198      	l32i.n	a9, a1, 52
400ea42a:	7129      	s32i.n	a2, a1, 28
400ea42c:	1162f0        	slli	a6, a2, 1
400ea42f:	60af22        	movi	a2, -160
400ea432:	292a      	add.n	a2, a9, a2
400ea434:	8222d0        	mull	a2, a2, a13
400ea437:	1721e2        	l32i	a14, a1, 92
400ea43a:	196122        	s32i	a2, a1, 100
400ea43d:	981421        	l32r	a2, 400d0490 <_stext+0x470>
400ea440:	71b8      	l32i.n	a11, a1, 28
400ea442:	d22270        	quos	a2, a2, a7
400ea445:	f129      	s32i.n	a2, a1, 60
400ea447:	80a022        	movi	a2, 128
400ea44a:	282a      	add.n	a2, a8, a2
400ea44c:	106122        	s32i	a2, a1, 64
400ea44f:	020c      	movi.n	a2, 0
400ea451:	88ce52        	addi	a5, a14, -120
400ea454:	136122        	s32i	a2, a1, 76
400ea457:	8ea022        	movi	a2, 142
400ea45a:	8255d0        	mull	a5, a5, a13
400ea45d:	2b2a      	add.n	a2, a11, a2
400ea45f:	a1e8      	l32i.n	a14, a1, 40
400ea461:	66ba      	add.n	a6, a6, a11
400ea463:	1a6122        	s32i	a2, a1, 104
400ea466:	e2a022        	movi	a2, 226
400ea469:	156152        	s32i	a5, a1, 84
400ea46c:	11eef0        	slli	a14, a14, 1
400ea46f:	262a      	add.n	a2, a6, a2
400ea471:	980a51        	l32r	a5, 400d049c <_stext+0x47c>
400ea474:	0c6162        	s32i	a6, a1, 48
400ea477:	1861e2        	s32i	a14, a1, 96
400ea47a:	1461c2        	s32i	a12, a1, 80
400ea47d:	1b6122        	s32i	a2, a1, 108
400ea480:	152162        	l32i	a6, a1, 84
400ea483:	132192        	l32i	a9, a1, 76
400ea486:	1721b2        	l32i	a11, a1, 92
400ea489:	216560        	srai	a6, a6, 5
400ea48c:	1186f0        	slli	a8, a6, 1
400ea48f:	29ba      	add.n	a2, a9, a11
400ea491:	1421e2        	l32i	a14, a1, 80
400ea494:	8169      	s32i.n	a6, a1, 32
400ea496:	9189      	s32i.n	a8, a1, 36
400ea498:	bfa0d2        	movi	a13, 191
400ea49b:	142020        	extui	a2, a2, 0, 2
400ea49e:	1122c0        	slli	a2, a2, 4
400ea4a1:	f8da      	add.n	a15, a8, a13
400ea4a3:	41e9      	s32i.n	a14, a1, 16
400ea4a5:	1a2192        	l32i	a9, a1, 104
400ea4a8:	1b21b2        	l32i	a11, a1, 108
400ea4ab:	91d8      	l32i.n	a13, a1, 36
400ea4ad:	81e8      	l32i.n	a14, a1, 32
400ea4af:	686a      	add.n	a6, a8, a6
400ea4b1:	e129      	s32i.n	a2, a1, 56
400ea4b3:	192122        	l32i	a2, a1, 100
400ea4b6:	080c      	movi.n	a8, 0
400ea4b8:	696a      	add.n	a6, a9, a6
400ea4ba:	bbda      	add.n	a11, a11, a13
400ea4bc:	47cee2        	addi	a14, a14, 71
400ea4bf:	5129      	s32i.n	a2, a1, 20
400ea4c1:	3189      	s32i.n	a8, a1, 12
400ea4c3:	116162        	s32i	a6, a1, 68
400ea4c6:	1261b2        	s32i	a11, a1, 72
400ea4c9:	0261e2        	s32i	a14, a1, 8
400ea4cc:	5128      	l32i.n	a2, a1, 20
400ea4ce:	8198      	l32i.n	a9, a1, 32
400ea4d0:	91b8      	l32i.n	a11, a1, 36
400ea4d2:	216520        	srai	a6, a2, 5
400ea4d5:	71d8      	l32i.n	a13, a1, 28
400ea4d7:	11c6f0        	slli	a12, a6, 1
400ea4da:	896a      	add.n	a8, a9, a6
400ea4dc:	c07b60        	sub	a7, a11, a6
400ea4df:	c1e8      	l32i.n	a14, a1, 48
400ea4e1:	1221b2        	l32i	a11, a1, 72
400ea4e4:	9c6a      	add.n	a9, a12, a6
400ea4e6:	112122        	l32i	a2, a1, 68
400ea4e9:	88da      	add.n	a8, a8, a13
400ea4eb:	71a0d2        	movi	a13, 113
400ea4ee:	77ea      	add.n	a7, a7, a14
400ea4f0:	c09b90        	sub	a9, a11, a9
400ea4f3:	c0ed60        	sub	a14, a13, a6
400ea4f6:	b1b8      	l32i.n	a11, a1, 44
400ea4f8:	a26a      	add.n	a10, a2, a6
400ea4fa:	7fccc2        	addi	a12, a12, 127
400ea4fd:	020c      	movi.n	a2, 0
400ea4ff:	01e9      	s32i.n	a14, a1, 0
400ea501:	d78b76        	loop	a11, 400ea5dc <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x234>
400ea504:	946080        	extui	a6, a8, 0, 10
400ea507:	94d070        	extui	a13, a7, 0, 10
400ea50a:	1166f0        	slli	a6, a6, 1
400ea50d:	11ddf0        	slli	a13, a13, 1
400ea510:	656a      	add.n	a6, a5, a6
400ea512:	d5da      	add.n	a13, a5, a13
400ea514:	009662        	l16si	a6, a6, 0
400ea517:	009dd2        	l16si	a13, a13, 0
400ea51a:	021366        	bnei	a3, 1, 400ea520 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x178>
400ea51d:	005b06        	j	400ea68d <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2e5>
400ea520:	022366        	bnei	a3, 2, 400ea526 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x17e>
400ea523:	005546        	j	400ea67c <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2d4>
400ea526:	146316        	beqz	a3, 400ea670 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2c8>
400ea529:	60e0d0        	neg	a14, a13
400ea52c:	a3de60        	movltz	a13, a14, a6
400ea52f:	22da      	add.n	a2, a2, a13
400ea531:	021466        	bnei	a4, 1, 400ea537 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x18f>
400ea534:	002706        	j	400ea5d4 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x22c>
400ea537:	2168      	l32i.n	a6, a1, 8
400ea539:	01e8      	l32i.n	a14, a1, 0
400ea53b:	d68a      	add.n	a13, a6, a8
400ea53d:	6e7a      	add.n	a6, a14, a7
400ea53f:	94d0d0        	extui	a13, a13, 0, 10
400ea542:	946060        	extui	a6, a6, 0, 10
400ea545:	11ddf0        	slli	a13, a13, 1
400ea548:	1166f0        	slli	a6, a6, 1
400ea54b:	d5da      	add.n	a13, a5, a13
400ea54d:	656a      	add.n	a6, a5, a6
400ea54f:	009dd2        	l16si	a13, a13, 0
400ea552:	009662        	l16si	a6, a6, 0
400ea555:	021366        	bnei	a3, 1, 400ea55b <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1b3>
400ea558:	005646        	j	400ea6b5 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x30d>
400ea55b:	022366        	bnei	a3, 2, 400ea561 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1b9>
400ea55e:	005086        	j	400ea6a4 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2fc>
400ea561:	133316        	beqz	a3, 400ea698 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2f0>
400ea564:	60e060        	neg	a14, a6
400ea567:	a36ed0        	movltz	a6, a14, a13
400ea56a:	226a      	add.n	a2, a2, a6
400ea56c:	642426        	beqi	a4, 2, 400ea5d4 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x22c>
400ea56f:	94d0a0        	extui	a13, a10, 0, 10
400ea572:	946090        	extui	a6, a9, 0, 10
400ea575:	11ddf0        	slli	a13, a13, 1
400ea578:	1166f0        	slli	a6, a6, 1
400ea57b:	d5da      	add.n	a13, a5, a13
400ea57d:	656a      	add.n	a6, a5, a6
400ea57f:	009dd2        	l16si	a13, a13, 0
400ea582:	009662        	l16si	a6, a6, 0
400ea585:	021366        	bnei	a3, 1, 400ea58b <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1e3>
400ea588:	005446        	j	400ea6dd <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x335>
400ea58b:	022366        	bnei	a3, 2, 400ea591 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1e9>
400ea58e:	004e86        	j	400ea6cc <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x324>
400ea591:	12b316        	beqz	a3, 400ea6c0 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x318>
400ea594:	60e060        	neg	a14, a6
400ea597:	a36ed0        	movltz	a6, a14, a13
400ea59a:	226a      	add.n	a2, a2, a6
400ea59c:	343426        	beqi	a4, 3, 400ea5d4 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x22c>
400ea59f:	2168      	l32i.n	a6, a1, 8
400ea5a1:	01e8      	l32i.n	a14, a1, 0
400ea5a3:	d6aa      	add.n	a13, a6, a10
400ea5a5:	6e9a      	add.n	a6, a14, a9
400ea5a7:	94d0d0        	extui	a13, a13, 0, 10
400ea5aa:	946060        	extui	a6, a6, 0, 10
400ea5ad:	11ddf0        	slli	a13, a13, 1
400ea5b0:	1166f0        	slli	a6, a6, 1
400ea5b3:	d5da      	add.n	a13, a5, a13
400ea5b5:	656a      	add.n	a6, a5, a6
400ea5b7:	009dd2        	l16si	a13, a13, 0
400ea5ba:	009662        	l16si	a6, a6, 0
400ea5bd:	021366        	bnei	a3, 1, 400ea5c3 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x21b>
400ea5c0:	004d46        	j	400ea6f9 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x351>
400ea5c3:	022366        	bnei	a3, 2, 400ea5c9 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x221>
400ea5c6:	004786        	j	400ea6e8 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x340>
400ea5c9:	137316        	beqz	a3, 400ea704 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x35c>
400ea5cc:	60e060        	neg	a14, a6
400ea5cf:	a36ed0        	movltz	a6, a14, a13
400ea5d2:	226a      	add.n	a2, a2, a6
400ea5d4:	88ca      	add.n	a8, a8, a12
400ea5d6:	77fa      	add.n	a7, a7, a15
400ea5d8:	aaca      	add.n	a10, a10, a12
400ea5da:	99fa      	add.n	a9, a9, a15
400ea5dc:	f168      	l32i.n	a6, a1, 60
400ea5de:	3188      	l32i.n	a8, a1, 12
400ea5e0:	822260        	mull	a2, a2, a6
400ea5e3:	d198      	l32i.n	a9, a1, 52
400ea5e5:	1021b2        	l32i	a11, a1, 64
400ea5e8:	689a      	add.n	a6, a8, a9
400ea5ea:	312120        	srai	a2, a2, 17
400ea5ed:	22ba      	add.n	a2, a2, a11
400ea5ef:	9795d1        	l32r	a13, 400d0444 <_stext+0x424>
400ea5f2:	146060        	extui	a6, a6, 0, 2
400ea5f5:	97cde1        	l32r	a14, 400d052c <_stext+0x50c>
400ea5f8:	e188      	l32i.n	a8, a1, 56
400ea5fa:	742020        	extui	a2, a2, 0, 8
400ea5fd:	1166e0        	slli	a6, a6, 2
400ea600:	6d6a      	add.n	a6, a13, a6
400ea602:	1122e0        	slli	a2, a2, 2
400ea605:	2e2a      	add.n	a2, a14, a2
400ea607:	668a      	add.n	a6, a6, a8
400ea609:	0228      	l32i.n	a2, a2, 0
400ea60b:	0668      	l32i.n	a6, a6, 0
400ea60d:	00a8b2        	movi	a11, 0xfffff800
400ea610:	626a      	add.n	a6, a2, a6
400ea612:	417d60        	srli	a7, a6, 13
400ea615:	412760        	srli	a2, a6, 7
400ea618:	e0a7d2        	movi	a13, 0x7e0
400ea61b:	1077b0        	and	a7, a7, a11
400ea61e:	1022d0        	and	a2, a2, a13
400ea621:	41e8      	l32i.n	a14, a1, 16
400ea623:	446360        	extui	a6, a6, 3, 5
400ea626:	202720        	or	a2, a7, a2
400ea629:	202260        	or	a2, a2, a6
400ea62c:	3198      	l32i.n	a9, a1, 12
400ea62e:	005e22        	s16i	a2, a14, 0
400ea631:	6168      	l32i.n	a6, a1, 24
400ea633:	5128      	l32i.n	a2, a1, 20
400ea635:	991b      	addi.n	a9, a9, 1
400ea637:	226a      	add.n	a2, a2, a6
400ea639:	ee2b      	addi.n	a14, a14, 2
400ea63b:	a188      	l32i.n	a8, a1, 40
400ea63d:	3199      	s32i.n	a9, a1, 12
400ea63f:	5129      	s32i.n	a2, a1, 20
400ea641:	41e9      	s32i.n	a14, a1, 16
400ea643:	02a987        	bge	a9, a8, 400ea649 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2a1>
400ea646:	ffa086        	j	400ea4cc <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x124>
400ea649:	132192        	l32i	a9, a1, 76
400ea64c:	1521b2        	l32i	a11, a1, 84
400ea64f:	1421d2        	l32i	a13, a1, 80
400ea652:	1821e2        	l32i	a14, a1, 96
400ea655:	bb6a      	add.n	a11, a11, a6
400ea657:	991b      	addi.n	a9, a9, 1
400ea659:	ddea      	add.n	a13, a13, a14
400ea65b:	162162        	l32i	a6, a1, 88
400ea65e:	136192        	s32i	a9, a1, 76
400ea661:	1561b2        	s32i	a11, a1, 84
400ea664:	1461d2        	s32i	a13, a1, 80
400ea667:	02a967        	bge	a9, a6, 400ea66d <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2c5>
400ea66a:	ff8486        	j	400ea480 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0xd8>
400ea66d:	f01d      	retw.n
400ea66f:	00          	.byte 00
400ea670:	6d6a      	add.n	a6, a13, a6
400ea672:	216160        	srai	a6, a6, 1
400ea675:	226a      	add.n	a2, a2, a6
400ea677:	ffad86        	j	400ea531 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x189>
400ea67a:	00          	.byte 00
400ea67b:	00          	.byte 00
400ea67c:	c066d0        	sub	a6, a6, a13
400ea67f:	606160        	abs	a6, a6
400ea682:	216160        	srai	a6, a6, 1
400ea685:	f8d662        	addmi	a6, a6, 0xfffff800
400ea688:	226a      	add.n	a2, a2, a6
400ea68a:	ffa8c6        	j	400ea531 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x189>
400ea68d:	826d60        	mull	a6, a13, a6
400ea690:	216c60        	srai	a6, a6, 12
400ea693:	226a      	add.n	a2, a2, a6
400ea695:	ffa606        	j	400ea531 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x189>
400ea698:	66da      	add.n	a6, a6, a13
400ea69a:	216160        	srai	a6, a6, 1
400ea69d:	226a      	add.n	a2, a2, a6
400ea69f:	ffb246        	j	400ea56c <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1c4>
400ea6a2:	00          	.byte 00
400ea6a3:	00          	.byte 00
400ea6a4:	c06d60        	sub	a6, a13, a6
400ea6a7:	606160        	abs	a6, a6
400ea6aa:	216160        	srai	a6, a6, 1
400ea6ad:	f8d662        	addmi	a6, a6, 0xfffff800
400ea6b0:	226a      	add.n	a2, a2, a6
400ea6b2:	ffad86        	j	400ea56c <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1c4>
400ea6b5:	8266d0        	mull	a6, a6, a13
400ea6b8:	216c60        	srai	a6, a6, 12
400ea6bb:	226a      	add.n	a2, a2, a6
400ea6bd:	ffaac6        	j	400ea56c <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1c4>
400ea6c0:	66da      	add.n	a6, a6, a13
400ea6c2:	216160        	srai	a6, a6, 1
400ea6c5:	226a      	add.n	a2, a2, a6
400ea6c7:	ffb446        	j	400ea59c <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1f4>
400ea6ca:	00          	.byte 00
400ea6cb:	00          	.byte 00
400ea6cc:	c06d60        	sub	a6, a13, a6
400ea6cf:	606160        	abs	a6, a6
400ea6d2:	216160        	srai	a6, a6, 1
400ea6d5:	f8d662        	addmi	a6, a6, 0xfffff800
400ea6d8:	226a      	add.n	a2, a2, a6
400ea6da:	ffaf86        	j	400ea59c <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1f4>
400ea6dd:	8266d0        	mull	a6, a6, a13
400ea6e0:	216c60        	srai	a6, a6, 12
400ea6e3:	226a      	add.n	a2, a2, a6
400ea6e5:	ffacc6        	j	400ea59c <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1f4>
400ea6e8:	c06d60        	sub	a6, a13, a6
400ea6eb:	606160        	abs	a6, a6
400ea6ee:	216160        	srai	a6, a6, 1
400ea6f1:	f8d662        	addmi	a6, a6, 0xfffff800
400ea6f4:	226a      	add.n	a2, a2, a6
400ea6f6:	ffb686        	j	400ea5d4 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x22c>
400ea6f9:	8266d0        	mull	a6, a6, a13
400ea6fc:	216c60        	srai	a6, a6, 12
400ea6ff:	226a      	add.n	a2, a2, a6
400ea701:	ffb3c6        	j	400ea5d4 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x22c>
400ea704:	66da      	add.n	a6, a6, a13
400ea706:	216160        	srai	a6, a6, 1
400ea709:	226a      	add.n	a2, a2, a6
400ea70b:	ffb146        	j	400ea5d4 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x22c>
400ea70e:	097d      	mov.n	a7, a9
400ea710:	064d      	mov.n	a4, a6
400ea712:	ff4286        	j	400ea420 <vl::renderRetroParamLab(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x78>
