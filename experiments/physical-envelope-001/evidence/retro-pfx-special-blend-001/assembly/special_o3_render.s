
.pio/build/cyd-retro-pfx-special-o3/firmware.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.vectors:

Disassembly of section .iram0.text:

Disassembly of section .flash.text:

400ea3cc <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)>:
400ea3cc:	012136        	entry	a1, 144
400ea3cf:	c159      	s32i.n	a5, a1, 48
400ea3d1:	c188      	l32i.n	a8, a1, 48
400ea3d3:	d169      	s32i.n	a6, a1, 52
400ea3d5:	d1a8      	l32i.n	a10, a1, 52
400ea3d7:	980b      	addi.n	a9, a8, -1
400ea3d9:	242152        	l32i	a5, a1, 144
400ea3dc:	660b      	addi.n	a6, a6, -1
400ea3de:	206a60        	or	a6, a10, a6
400ea3e1:	209890        	or	a9, a8, a9
400ea3e4:	209690        	or	a9, a6, a9
400ea3e7:	180c      	movi.n	a8, 1
400ea3e9:	00a0a2        	movi	a10, 0
400ea3ec:	070562        	l8ui	a6, a5, 7
400ea3ef:	059f90        	extui	a9, a9, 31, 1
400ea3f2:	83a820        	moveqz	a10, a8, a2
400ea3f5:	0f6132        	s32i	a3, a1, 60
400ea3f8:	106142        	s32i	a4, a1, 64
400ea3fb:	209a90        	or	a9, a10, a9
400ea3fe:	0646b6        	bltui	a6, 4, 400ea408 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x3c>
400ea401:	6c8916        	beqz	a9, 400eaacd <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x701>
400ea404:	f01d      	retw.n
400ea406:	00          	.byte 00
400ea407:	00          	.byte 00
400ea408:	029687        	bne	a6, a8, 400ea40e <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x42>
400ea40b:	012286        	j	400ea899 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x4cd>
400ea40e:	253616        	beqz	a6, 400ea665 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x299>
400ea411:	ec2666        	bnei	a6, 2, 400ea401 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x35>
400ea414:	fec956        	bnez	a9, 400ea404 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x38>
400ea417:	060562        	l8ui	a6, a5, 6
400ea41a:	0215c2        	l16ui	a12, a5, 4
400ea41d:	020532        	l8ui	a3, a5, 2
400ea420:	8b0c      	movi.n	a11, 8
400ea422:	00a442        	movi	a4, 0x400
400ea425:	43cc40        	min	a12, a12, a4
400ea428:	43a6b0        	min	a10, a6, a11
400ea42b:	4333b0        	min	a3, a3, a11
400ea42e:	0b4c      	movi.n	a11, 64
400ea430:	080592        	l8ui	a9, a5, 8
400ea433:	53ccb0        	max	a12, a12, a11
400ea436:	83a860        	moveqz	a10, a8, a6
400ea439:	61c9      	s32i.n	a12, a1, 24
400ea43b:	1261a2        	s32i	a10, a1, 72
400ea43e:	001542        	l16ui	a4, a5, 0
400ea441:	030552        	l8ui	a5, a5, 3
400ea444:	19cc      	bnez.n	a9, 400ea449 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x7d>
400ea446:	024fc6        	j	400ead89 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x9bd>
400ea449:	460c      	movi.n	a6, 4
400ea44b:	436960        	min	a6, a9, a6
400ea44e:	2169      	s32i.n	a6, a1, 8
400ea450:	826a60        	mull	a6, a10, a6
400ea453:	0cad      	mov.n	a10, a12
400ea455:	f188      	l32i.n	a8, a1, 60
400ea457:	827730        	mull	a7, a7, a3
400ea45a:	60af32        	movi	a3, -160
400ea45d:	383a      	add.n	a3, a8, a3
400ea45f:	1021e2        	l32i	a14, a1, 64
400ea462:	8233a0        	mull	a3, a3, a10
400ea465:	214640        	srai	a4, a4, 6
400ea468:	447a      	add.n	a4, a4, a7
400ea46a:	e149      	s32i.n	a4, a1, 56
400ea46c:	1174f0        	slli	a7, a4, 1
400ea46f:	186132        	s32i	a3, a1, 96
400ea472:	88ce42        	addi	a4, a14, -120
400ea475:	980631        	l32r	a3, 400d0490 <_stext+0x470>
400ea478:	8244a0        	mull	a4, a4, a10
400ea47b:	d23360        	quos	a3, a3, a6
400ea47e:	4149      	s32i.n	a4, a1, 16
400ea480:	136132        	s32i	a3, a1, 76
400ea483:	e148      	l32i.n	a4, a1, 56
400ea485:	80a032        	movi	a3, 128
400ea488:	353a      	add.n	a3, a5, a3
400ea48a:	e198      	l32i.n	a9, a1, 56
400ea48c:	3129      	s32i.n	a2, a1, 12
400ea48e:	8ea022        	movi	a2, 142
400ea491:	9826c1        	l32r	a12, 400d052c <_stext+0x50c>
400ea494:	242a      	add.n	a2, a4, a2
400ea496:	166132        	s32i	a3, a1, 88
400ea499:	c138      	l32i.n	a3, a1, 48
400ea49b:	979a      	add.n	a9, a7, a9
400ea49d:	97e9e1        	l32r	a14, 400d0444 <_stext+0x424>
400ea4a0:	196122        	s32i	a2, a1, 100
400ea4a3:	e2a022        	movi	a2, 226
400ea4a6:	1461c2        	s32i	a12, a1, 80
400ea4a9:	1133f0        	slli	a3, a3, 1
400ea4ac:	0c0c      	movi.n	a12, 0
400ea4ae:	292a      	add.n	a2, a9, a2
400ea4b0:	97fbf1        	l32r	a15, 400d049c <_stext+0x47c>
400ea4b3:	116192        	s32i	a9, a1, 68
400ea4b6:	1561e2        	s32i	a14, a1, 84
400ea4b9:	176132        	s32i	a3, a1, 92
400ea4bc:	1a6122        	s32i	a2, a1, 104
400ea4bf:	0cdd      	mov.n	a13, a12
400ea4c1:	4158      	l32i.n	a5, a1, 16
400ea4c3:	102162        	l32i	a6, a1, 64
400ea4c6:	21a550        	srai	a10, a5, 5
400ea4c9:	11baf0        	slli	a11, a10, 1
400ea4cc:	1921e2        	l32i	a14, a1, 100
400ea4cf:	2baa      	add.n	a2, a11, a10
400ea4d1:	2e2a      	add.n	a2, a14, a2
400ea4d3:	3d6a      	add.n	a3, a13, a6
400ea4d5:	143030        	extui	a3, a3, 0, 2
400ea4d8:	9129      	s32i.n	a2, a1, 36
400ea4da:	1a2122        	l32i	a2, a1, 104
400ea4dd:	1133c0        	slli	a3, a3, 4
400ea4e0:	3198      	l32i.n	a9, a1, 12
400ea4e2:	bfa082        	movi	a8, 191
400ea4e5:	1821c2        	l32i	a12, a1, 96
400ea4e8:	8139      	s32i.n	a3, a1, 32
400ea4ea:	8b8a      	add.n	a8, a11, a8
400ea4ec:	22ba      	add.n	a2, a2, a11
400ea4ee:	47ca32        	addi	a3, a10, 71
400ea4f1:	0199      	s32i.n	a9, a1, 0
400ea4f3:	5189      	s32i.n	a8, a1, 20
400ea4f5:	11c9      	s32i.n	a12, a1, 4
400ea4f7:	090c      	movi.n	a9, 0
400ea4f9:	a129      	s32i.n	a2, a1, 40
400ea4fb:	7139      	s32i.n	a3, a1, 28
400ea4fd:	b1a9      	s32i.n	a10, a1, 44
400ea4ff:	001d86        	j	400ea579 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1ad>
400ea502:	5138      	l32i.n	a3, a1, 20
400ea504:	668a      	add.n	a6, a6, a8
400ea506:	553a      	add.n	a5, a5, a3
400ea508:	aa8a      	add.n	a10, a10, a8
400ea50a:	773a      	add.n	a7, a7, a3
400ea50c:	cc0b      	addi.n	a12, a12, -1
400ea50e:	09ac56        	bnez	a12, 400ea5ac <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1e0>
400ea511:	132132        	l32i	a3, a1, 76
400ea514:	f158      	l32i.n	a5, a1, 60
400ea516:	822320        	mull	a2, a3, a2
400ea519:	162162        	l32i	a6, a1, 88
400ea51c:	395a      	add.n	a3, a9, a5
400ea51e:	312120        	srai	a2, a2, 17
400ea521:	226a      	add.n	a2, a2, a6
400ea523:	152182        	l32i	a8, a1, 84
400ea526:	143030        	extui	a3, a3, 0, 2
400ea529:	1421a2        	l32i	a10, a1, 80
400ea52c:	81c8      	l32i.n	a12, a1, 32
400ea52e:	742020        	extui	a2, a2, 0, 8
400ea531:	1133e0        	slli	a3, a3, 2
400ea534:	383a      	add.n	a3, a8, a3
400ea536:	1122e0        	slli	a2, a2, 2
400ea539:	2a2a      	add.n	a2, a10, a2
400ea53b:	33ca      	add.n	a3, a3, a12
400ea53d:	0228      	l32i.n	a2, a2, 0
400ea53f:	0338      	l32i.n	a3, a3, 0
400ea541:	00a8e2        	movi	a14, 0xfffff800
400ea544:	323a      	add.n	a3, a2, a3
400ea546:	414d30        	srli	a4, a3, 13
400ea549:	412730        	srli	a2, a3, 7
400ea54c:	e0a752        	movi	a5, 0x7e0
400ea54f:	1044e0        	and	a4, a4, a14
400ea552:	102250        	and	a2, a2, a5
400ea555:	0168      	l32i.n	a6, a1, 0
400ea557:	1188      	l32i.n	a8, a1, 4
400ea559:	202420        	or	a2, a4, a2
400ea55c:	443330        	extui	a3, a3, 3, 5
400ea55f:	61a8      	l32i.n	a10, a1, 24
400ea561:	202230        	or	a2, a2, a3
400ea564:	005622        	s16i	a2, a6, 0
400ea567:	88aa      	add.n	a8, a8, a10
400ea569:	662b      	addi.n	a6, a6, 2
400ea56b:	c1c8      	l32i.n	a12, a1, 48
400ea56d:	991b      	addi.n	a9, a9, 1
400ea56f:	1189      	s32i.n	a8, a1, 4
400ea571:	0169      	s32i.n	a6, a1, 0
400ea573:	0229c7        	blt	a9, a12, 400ea579 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x1ad>
400ea576:	01fa86        	j	400ead64 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x998>
400ea579:	1158      	l32i.n	a5, a1, 4
400ea57b:	b1a8      	l32i.n	a10, a1, 44
400ea57d:	214550        	srai	a4, a5, 5
400ea580:	e1c8      	l32i.n	a12, a1, 56
400ea582:	6a4a      	add.n	a6, a10, a4
400ea584:	9128      	l32i.n	a2, a1, 36
400ea586:	1184f0        	slli	a8, a4, 1
400ea589:	66ca      	add.n	a6, a6, a12
400ea58b:	1121e2        	l32i	a14, a1, 68
400ea58e:	71a0c2        	movi	a12, 113
400ea591:	a138      	l32i.n	a3, a1, 40
400ea593:	784a      	add.n	a7, a8, a4
400ea595:	c05b40        	sub	a5, a11, a4
400ea598:	a24a      	add.n	a10, a2, a4
400ea59a:	c04c40        	sub	a4, a12, a4
400ea59d:	1221c2        	l32i	a12, a1, 72
400ea5a0:	7fc882        	addi	a8, a8, 127
400ea5a3:	8055e0        	add	a5, a5, a14
400ea5a6:	c07370        	sub	a7, a3, a7
400ea5a9:	00a022        	movi	a2, 0
400ea5ac:	943060        	extui	a3, a6, 0, 10
400ea5af:	94e050        	extui	a14, a5, 0, 10
400ea5b2:	1133f0        	slli	a3, a3, 1
400ea5b5:	11eef0        	slli	a14, a14, 1
400ea5b8:	3f3a      	add.n	a3, a15, a3
400ea5ba:	efea      	add.n	a14, a15, a14
400ea5bc:	009ee2        	l16si	a14, a14, 0
400ea5bf:	009332        	l16si	a3, a3, 0
400ea5c2:	c033e0        	sub	a3, a3, a14
400ea5c5:	603130        	abs	a3, a3
400ea5c8:	213130        	srai	a3, a3, 1
400ea5cb:	21e8      	l32i.n	a14, a1, 8
400ea5cd:	f8d332        	addmi	a3, a3, 0xfffff800
400ea5d0:	223a      	add.n	a2, a2, a3
400ea5d2:	021e66        	bnei	a14, 1, 400ea5d8 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x20c>
400ea5d5:	ffca46        	j	400ea502 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x136>
400ea5d8:	71e8      	l32i.n	a14, a1, 28
400ea5da:	3e6a      	add.n	a3, a14, a6
400ea5dc:	e54a      	add.n	a14, a5, a4
400ea5de:	943030        	extui	a3, a3, 0, 10
400ea5e1:	94e0e0        	extui	a14, a14, 0, 10
400ea5e4:	1133f0        	slli	a3, a3, 1
400ea5e7:	11eef0        	slli	a14, a14, 1
400ea5ea:	3f3a      	add.n	a3, a15, a3
400ea5ec:	efea      	add.n	a14, a15, a14
400ea5ee:	009332        	l16si	a3, a3, 0
400ea5f1:	009ee2        	l16si	a14, a14, 0
400ea5f4:	c033e0        	sub	a3, a3, a14
400ea5f7:	603130        	abs	a3, a3
400ea5fa:	213130        	srai	a3, a3, 1
400ea5fd:	f8d332        	addmi	a3, a3, 0xfffff800
400ea600:	223a      	add.n	a2, a2, a3
400ea602:	2138      	l32i.n	a3, a1, 8
400ea604:	022366        	bnei	a3, 2, 400ea60a <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x23e>
400ea607:	ffbdc6        	j	400ea502 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x136>
400ea60a:	9430a0        	extui	a3, a10, 0, 10
400ea60d:	94e070        	extui	a14, a7, 0, 10
400ea610:	1133f0        	slli	a3, a3, 1
400ea613:	11eef0        	slli	a14, a14, 1
400ea616:	3f3a      	add.n	a3, a15, a3
400ea618:	efea      	add.n	a14, a15, a14
400ea61a:	009ee2        	l16si	a14, a14, 0
400ea61d:	009332        	l16si	a3, a3, 0
400ea620:	c033e0        	sub	a3, a3, a14
400ea623:	603130        	abs	a3, a3
400ea626:	213130        	srai	a3, a3, 1
400ea629:	21e8      	l32i.n	a14, a1, 8
400ea62b:	f8d332        	addmi	a3, a3, 0xfffff800
400ea62e:	223a      	add.n	a2, a2, a3
400ea630:	023e66        	bnei	a14, 3, 400ea636 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x26a>
400ea633:	ffb2c6        	j	400ea502 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x136>
400ea636:	71e8      	l32i.n	a14, a1, 28
400ea638:	3eaa      	add.n	a3, a14, a10
400ea63a:	e74a      	add.n	a14, a7, a4
400ea63c:	943030        	extui	a3, a3, 0, 10
400ea63f:	94e0e0        	extui	a14, a14, 0, 10
400ea642:	1133f0        	slli	a3, a3, 1
400ea645:	11eef0        	slli	a14, a14, 1
400ea648:	3f3a      	add.n	a3, a15, a3
400ea64a:	efea      	add.n	a14, a15, a14
400ea64c:	009332        	l16si	a3, a3, 0
400ea64f:	009ee2        	l16si	a14, a14, 0
400ea652:	c033e0        	sub	a3, a3, a14
400ea655:	603130        	abs	a3, a3
400ea658:	213130        	srai	a3, a3, 1
400ea65b:	f8d332        	addmi	a3, a3, 0xfffff800
400ea65e:	223a      	add.n	a2, a2, a3
400ea660:	ffa786        	j	400ea502 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x136>
400ea663:	00          	.byte 00
400ea664:	00          	.byte 00
400ea665:	d9b956        	bnez	a9, 400ea404 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x38>
400ea668:	060562        	l8ui	a6, a5, 6
400ea66b:	0215c2        	l16ui	a12, a5, 4
400ea66e:	020532        	l8ui	a3, a5, 2
400ea671:	8b0c      	movi.n	a11, 8
400ea673:	00a442        	movi	a4, 0x400
400ea676:	43cc40        	min	a12, a12, a4
400ea679:	43a6b0        	min	a10, a6, a11
400ea67c:	4333b0        	min	a3, a3, a11
400ea67f:	0b4c      	movi.n	a11, 64
400ea681:	080592        	l8ui	a9, a5, 8
400ea684:	53ccb0        	max	a12, a12, a11
400ea687:	83a860        	moveqz	a10, a8, a6
400ea68a:	61c9      	s32i.n	a12, a1, 24
400ea68c:	1261a2        	s32i	a10, a1, 72
400ea68f:	001542        	l16ui	a4, a5, 0
400ea692:	030552        	l8ui	a5, a5, 3
400ea695:	6f9916        	beqz	a9, 400ead92 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x9c6>
400ea698:	460c      	movi.n	a6, 4
400ea69a:	436960        	min	a6, a9, a6
400ea69d:	2169      	s32i.n	a6, a1, 8
400ea69f:	826a60        	mull	a6, a10, a6
400ea6a2:	0cad      	mov.n	a10, a12
400ea6a4:	f188      	l32i.n	a8, a1, 60
400ea6a6:	827730        	mull	a7, a7, a3
400ea6a9:	60af32        	movi	a3, -160
400ea6ac:	383a      	add.n	a3, a8, a3
400ea6ae:	1021e2        	l32i	a14, a1, 64
400ea6b1:	8233a0        	mull	a3, a3, a10
400ea6b4:	214640        	srai	a4, a4, 6
400ea6b7:	447a      	add.n	a4, a4, a7
400ea6b9:	e149      	s32i.n	a4, a1, 56
400ea6bb:	1174f0        	slli	a7, a4, 1
400ea6be:	186132        	s32i	a3, a1, 96
400ea6c1:	88ce42        	addi	a4, a14, -120
400ea6c4:	977331        	l32r	a3, 400d0490 <_stext+0x470>
400ea6c7:	8244a0        	mull	a4, a4, a10
400ea6ca:	d23360        	quos	a3, a3, a6
400ea6cd:	4149      	s32i.n	a4, a1, 16
400ea6cf:	136132        	s32i	a3, a1, 76
400ea6d2:	e148      	l32i.n	a4, a1, 56
400ea6d4:	80a032        	movi	a3, 128
400ea6d7:	353a      	add.n	a3, a5, a3
400ea6d9:	e198      	l32i.n	a9, a1, 56
400ea6db:	3129      	s32i.n	a2, a1, 12
400ea6dd:	8ea022        	movi	a2, 142
400ea6e0:	9793c1        	l32r	a12, 400d052c <_stext+0x50c>
400ea6e3:	242a      	add.n	a2, a4, a2
400ea6e5:	166132        	s32i	a3, a1, 88
400ea6e8:	c138      	l32i.n	a3, a1, 48
400ea6ea:	979a      	add.n	a9, a7, a9
400ea6ec:	9756e1        	l32r	a14, 400d0444 <_stext+0x424>
400ea6ef:	196122        	s32i	a2, a1, 100
400ea6f2:	e2a022        	movi	a2, 226
400ea6f5:	1461c2        	s32i	a12, a1, 80
400ea6f8:	1133f0        	slli	a3, a3, 1
400ea6fb:	0c0c      	movi.n	a12, 0
400ea6fd:	292a      	add.n	a2, a9, a2
400ea6ff:	9767f1        	l32r	a15, 400d049c <_stext+0x47c>
400ea702:	1561e2        	s32i	a14, a1, 84
400ea705:	116192        	s32i	a9, a1, 68
400ea708:	176132        	s32i	a3, a1, 92
400ea70b:	1a6122        	s32i	a2, a1, 104
400ea70e:	0ced      	mov.n	a14, a12
400ea710:	102162        	l32i	a6, a1, 64
400ea713:	4158      	l32i.n	a5, a1, 16
400ea715:	3e6a      	add.n	a3, a14, a6
400ea717:	143030        	extui	a3, a3, 0, 2
400ea71a:	21b550        	srai	a11, a5, 5
400ea71d:	1133c0        	slli	a3, a3, 4
400ea720:	11cbf0        	slli	a12, a11, 1
400ea723:	8139      	s32i.n	a3, a1, 32
400ea725:	1a2142        	l32i	a4, a1, 104
400ea728:	192132        	l32i	a3, a1, 100
400ea72b:	1821a2        	l32i	a10, a1, 96
400ea72e:	2cba      	add.n	a2, a12, a11
400ea730:	bfa082        	movi	a8, 191
400ea733:	3198      	l32i.n	a9, a1, 12
400ea735:	8c8a      	add.n	a8, a12, a8
400ea737:	232a      	add.n	a2, a3, a2
400ea739:	44ca      	add.n	a4, a4, a12
400ea73b:	47cb52        	addi	a5, a11, 71
400ea73e:	11a9      	s32i.n	a10, a1, 4
400ea740:	5189      	s32i.n	a8, a1, 20
400ea742:	0199      	s32i.n	a9, a1, 0
400ea744:	0a0c      	movi.n	a10, 0
400ea746:	9129      	s32i.n	a2, a1, 36
400ea748:	a149      	s32i.n	a4, a1, 40
400ea74a:	7159      	s32i.n	a5, a1, 28
400ea74c:	b1b9      	s32i.n	a11, a1, 44
400ea74e:	001e86        	j	400ea7cc <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x400>
400ea751:	00          	.byte 00
400ea752:	51a8      	l32i.n	a10, a1, 20
400ea754:	779a      	add.n	a7, a7, a9
400ea756:	66aa      	add.n	a6, a6, a10
400ea758:	bb9a      	add.n	a11, a11, a9
400ea75a:	88aa      	add.n	a8, a8, a10
400ea75c:	dd0b      	addi.n	a13, a13, -1
400ea75e:	09ed56        	bnez	a13, 400ea800 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x434>
400ea761:	132142        	l32i	a4, a1, 76
400ea764:	1b21a2        	l32i	a10, a1, 108
400ea767:	822240        	mull	a2, a2, a4
400ea76a:	f158      	l32i.n	a5, a1, 60
400ea76c:	162162        	l32i	a6, a1, 88
400ea76f:	3a5a      	add.n	a3, a10, a5
400ea771:	312120        	srai	a2, a2, 17
400ea774:	226a      	add.n	a2, a2, a6
400ea776:	152182        	l32i	a8, a1, 84
400ea779:	143030        	extui	a3, a3, 0, 2
400ea77c:	142192        	l32i	a9, a1, 80
400ea77f:	8148      	l32i.n	a4, a1, 32
400ea781:	742020        	extui	a2, a2, 0, 8
400ea784:	1133e0        	slli	a3, a3, 2
400ea787:	383a      	add.n	a3, a8, a3
400ea789:	1122e0        	slli	a2, a2, 2
400ea78c:	292a      	add.n	a2, a9, a2
400ea78e:	334a      	add.n	a3, a3, a4
400ea790:	0228      	l32i.n	a2, a2, 0
400ea792:	0338      	l32i.n	a3, a3, 0
400ea794:	00a852        	movi	a5, 0xfffff800
400ea797:	323a      	add.n	a3, a2, a3
400ea799:	414d30        	srli	a4, a3, 13
400ea79c:	412730        	srli	a2, a3, 7
400ea79f:	e0a762        	movi	a6, 0x7e0
400ea7a2:	104450        	and	a4, a4, a5
400ea7a5:	102260        	and	a2, a2, a6
400ea7a8:	0188      	l32i.n	a8, a1, 0
400ea7aa:	202420        	or	a2, a4, a2
400ea7ad:	443330        	extui	a3, a3, 3, 5
400ea7b0:	202230        	or	a2, a2, a3
400ea7b3:	005822        	s16i	a2, a8, 0
400ea7b6:	1198      	l32i.n	a9, a1, 4
400ea7b8:	6128      	l32i.n	a2, a1, 24
400ea7ba:	882b      	addi.n	a8, a8, 2
400ea7bc:	992a      	add.n	a9, a9, a2
400ea7be:	c158      	l32i.n	a5, a1, 48
400ea7c0:	aa1b      	addi.n	a10, a10, 1
400ea7c2:	1199      	s32i.n	a9, a1, 4
400ea7c4:	0189      	s32i.n	a8, a1, 0
400ea7c6:	022a57        	blt	a10, a5, 400ea7cc <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x400>
400ea7c9:	014fc6        	j	400ead0c <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x940>
400ea7cc:	1168      	l32i.n	a6, a1, 4
400ea7ce:	b188      	l32i.n	a8, a1, 44
400ea7d0:	215560        	srai	a5, a6, 5
400ea7d3:	e128      	l32i.n	a2, a1, 56
400ea7d5:	785a      	add.n	a7, a8, a5
400ea7d7:	112132        	l32i	a3, a1, 68
400ea7da:	1195f0        	slli	a9, a5, 1
400ea7dd:	c06c50        	sub	a6, a12, a5
400ea7e0:	772a      	add.n	a7, a7, a2
400ea7e2:	9148      	l32i.n	a4, a1, 36
400ea7e4:	a128      	l32i.n	a2, a1, 40
400ea7e6:	895a      	add.n	a8, a9, a5
400ea7e8:	663a      	add.n	a6, a6, a3
400ea7ea:	1221d2        	l32i	a13, a1, 72
400ea7ed:	71a032        	movi	a3, 113
400ea7f0:	b45a      	add.n	a11, a4, a5
400ea7f2:	c08280        	sub	a8, a2, a8
400ea7f5:	7fc992        	addi	a9, a9, 127
400ea7f8:	020c      	movi.n	a2, 0
400ea7fa:	c05350        	sub	a5, a3, a5
400ea7fd:	1b61a2        	s32i	a10, a1, 108
400ea800:	944060        	extui	a4, a6, 0, 10
400ea803:	943070        	extui	a3, a7, 0, 10
400ea806:	1144f0        	slli	a4, a4, 1
400ea809:	1133f0        	slli	a3, a3, 1
400ea80c:	4f4a      	add.n	a4, a15, a4
400ea80e:	3f3a      	add.n	a3, a15, a3
400ea810:	009442        	l16si	a4, a4, 0
400ea813:	009332        	l16si	a3, a3, 0
400ea816:	443a      	add.n	a4, a4, a3
400ea818:	214140        	srai	a4, a4, 1
400ea81b:	224a      	add.n	a2, a2, a4
400ea81d:	2148      	l32i.n	a4, a1, 8
400ea81f:	021466        	bnei	a4, 1, 400ea825 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x459>
400ea822:	ffcb06        	j	400ea752 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x386>
400ea825:	71a8      	l32i.n	a10, a1, 28
400ea827:	456a      	add.n	a4, a5, a6
400ea829:	3a7a      	add.n	a3, a10, a7
400ea82b:	944040        	extui	a4, a4, 0, 10
400ea82e:	943030        	extui	a3, a3, 0, 10
400ea831:	1144f0        	slli	a4, a4, 1
400ea834:	1133f0        	slli	a3, a3, 1
400ea837:	4f4a      	add.n	a4, a15, a4
400ea839:	3f3a      	add.n	a3, a15, a3
400ea83b:	009332        	l16si	a3, a3, 0
400ea83e:	009442        	l16si	a4, a4, 0
400ea841:	443a      	add.n	a4, a4, a3
400ea843:	2138      	l32i.n	a3, a1, 8
400ea845:	214140        	srai	a4, a4, 1
400ea848:	224a      	add.n	a2, a2, a4
400ea84a:	022366        	bnei	a3, 2, 400ea850 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x484>
400ea84d:	ffc046        	j	400ea752 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x386>
400ea850:	944080        	extui	a4, a8, 0, 10
400ea853:	9430b0        	extui	a3, a11, 0, 10
400ea856:	1144f0        	slli	a4, a4, 1
400ea859:	1133f0        	slli	a3, a3, 1
400ea85c:	4f4a      	add.n	a4, a15, a4
400ea85e:	3f3a      	add.n	a3, a15, a3
400ea860:	009442        	l16si	a4, a4, 0
400ea863:	009332        	l16si	a3, a3, 0
400ea866:	443a      	add.n	a4, a4, a3
400ea868:	214140        	srai	a4, a4, 1
400ea86b:	224a      	add.n	a2, a2, a4
400ea86d:	2148      	l32i.n	a4, a1, 8
400ea86f:	023466        	bnei	a4, 3, 400ea875 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x4a9>
400ea872:	ffb706        	j	400ea752 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x386>
400ea875:	4aba      	add.n	a4, a10, a11
400ea877:	358a      	add.n	a3, a5, a8
400ea879:	944040        	extui	a4, a4, 0, 10
400ea87c:	943030        	extui	a3, a3, 0, 10
400ea87f:	1144f0        	slli	a4, a4, 1
400ea882:	1133f0        	slli	a3, a3, 1
400ea885:	4f4a      	add.n	a4, a15, a4
400ea887:	3f3a      	add.n	a3, a15, a3
400ea889:	009442        	l16si	a4, a4, 0
400ea88c:	009332        	l16si	a3, a3, 0
400ea88f:	443a      	add.n	a4, a4, a3
400ea891:	214140        	srai	a4, a4, 1
400ea894:	224a      	add.n	a2, a2, a4
400ea896:	ffae06        	j	400ea752 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x386>
400ea899:	b67956        	bnez	a9, 400ea404 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x38>
400ea89c:	060582        	l8ui	a8, a5, 6
400ea89f:	0215c2        	l16ui	a12, a5, 4
400ea8a2:	020532        	l8ui	a3, a5, 2
400ea8a5:	8b0c      	movi.n	a11, 8
400ea8a7:	00a442        	movi	a4, 0x400
400ea8aa:	43cc40        	min	a12, a12, a4
400ea8ad:	43a8b0        	min	a10, a8, a11
400ea8b0:	4333b0        	min	a3, a3, a11
400ea8b3:	0b4c      	movi.n	a11, 64
400ea8b5:	080592        	l8ui	a9, a5, 8
400ea8b8:	53ccb0        	max	a12, a12, a11
400ea8bb:	83a680        	moveqz	a10, a6, a8
400ea8be:	61c9      	s32i.n	a12, a1, 24
400ea8c0:	1261a2        	s32i	a10, a1, 72
400ea8c3:	001542        	l16ui	a4, a5, 0
400ea8c6:	030552        	l8ui	a5, a5, 3
400ea8c9:	4cf916        	beqz	a9, 400ead9c <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x9d0>
400ea8cc:	460c      	movi.n	a6, 4
400ea8ce:	436960        	min	a6, a9, a6
400ea8d1:	828a60        	mull	a8, a10, a6
400ea8d4:	2169      	s32i.n	a6, a1, 8
400ea8d6:	f198      	l32i.n	a9, a1, 60
400ea8d8:	827730        	mull	a7, a7, a3
400ea8db:	60af32        	movi	a3, -160
400ea8de:	393a      	add.n	a3, a9, a3
400ea8e0:	8233c0        	mull	a3, a3, a12
400ea8e3:	1021e2        	l32i	a14, a1, 64
400ea8e6:	214640        	srai	a4, a4, 6
400ea8e9:	447a      	add.n	a4, a4, a7
400ea8eb:	186132        	s32i	a3, a1, 96
400ea8ee:	96d531        	l32r	a3, 400d0444 <_stext+0x424>
400ea8f1:	e149      	s32i.n	a4, a1, 56
400ea8f3:	1164f0        	slli	a6, a4, 1
400ea8f6:	88ce42        	addi	a4, a14, -120
400ea8f9:	8244c0        	mull	a4, a4, a12
400ea8fc:	e1a8      	l32i.n	a10, a1, 56
400ea8fe:	156132        	s32i	a3, a1, 84
400ea901:	96e331        	l32r	a3, 400d0490 <_stext+0x470>
400ea904:	3129      	s32i.n	a2, a1, 12
400ea906:	8ea022        	movi	a2, 142
400ea909:	d23380        	quos	a3, a3, a8
400ea90c:	2a2a      	add.n	a2, a10, a2
400ea90e:	4149      	s32i.n	a4, a1, 16
400ea910:	c148      	l32i.n	a4, a1, 48
400ea912:	66aa      	add.n	a6, a6, a10
400ea914:	9706e1        	l32r	a14, 400d052c <_stext+0x50c>
400ea917:	136132        	s32i	a3, a1, 76
400ea91a:	196122        	s32i	a2, a1, 100
400ea91d:	80a032        	movi	a3, 128
400ea920:	e2a022        	movi	a2, 226
400ea923:	353a      	add.n	a3, a5, a3
400ea925:	1144f0        	slli	a4, a4, 1
400ea928:	0c0c      	movi.n	a12, 0
400ea92a:	262a      	add.n	a2, a6, a2
400ea92c:	96dcf1        	l32r	a15, 400d049c <_stext+0x47c>
400ea92f:	1461e2        	s32i	a14, a1, 80
400ea932:	116162        	s32i	a6, a1, 68
400ea935:	166132        	s32i	a3, a1, 88
400ea938:	176142        	s32i	a4, a1, 92
400ea93b:	1a6122        	s32i	a2, a1, 104
400ea93e:	0ced      	mov.n	a14, a12
400ea940:	102162        	l32i	a6, a1, 64
400ea943:	4158      	l32i.n	a5, a1, 16
400ea945:	3e6a      	add.n	a3, a14, a6
400ea947:	143030        	extui	a3, a3, 0, 2
400ea94a:	21b550        	srai	a11, a5, 5
400ea94d:	1133c0        	slli	a3, a3, 4
400ea950:	11cbf0        	slli	a12, a11, 1
400ea953:	8139      	s32i.n	a3, a1, 32
400ea955:	1a2142        	l32i	a4, a1, 104
400ea958:	192132        	l32i	a3, a1, 100
400ea95b:	1821a2        	l32i	a10, a1, 96
400ea95e:	2cba      	add.n	a2, a12, a11
400ea960:	bfa082        	movi	a8, 191
400ea963:	3198      	l32i.n	a9, a1, 12
400ea965:	8c8a      	add.n	a8, a12, a8
400ea967:	232a      	add.n	a2, a3, a2
400ea969:	44ca      	add.n	a4, a4, a12
400ea96b:	47cb52        	addi	a5, a11, 71
400ea96e:	11a9      	s32i.n	a10, a1, 4
400ea970:	5189      	s32i.n	a8, a1, 20
400ea972:	0199      	s32i.n	a9, a1, 0
400ea974:	0a0c      	movi.n	a10, 0
400ea976:	9129      	s32i.n	a2, a1, 36
400ea978:	a149      	s32i.n	a4, a1, 40
400ea97a:	7159      	s32i.n	a5, a1, 28
400ea97c:	b1b9      	s32i.n	a11, a1, 44
400ea97e:	001e46        	j	400ea9fb <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x62f>
400ea981:	51a8      	l32i.n	a10, a1, 20
400ea983:	779a      	add.n	a7, a7, a9
400ea985:	66aa      	add.n	a6, a6, a10
400ea987:	bb9a      	add.n	a11, a11, a9
400ea989:	88aa      	add.n	a8, a8, a10
400ea98b:	dd0b      	addi.n	a13, a13, -1
400ea98d:	09fd56        	bnez	a13, 400eaa30 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x664>
400ea990:	132142        	l32i	a4, a1, 76
400ea993:	1b21a2        	l32i	a10, a1, 108
400ea996:	822420        	mull	a2, a4, a2
400ea999:	f158      	l32i.n	a5, a1, 60
400ea99b:	162162        	l32i	a6, a1, 88
400ea99e:	3a5a      	add.n	a3, a10, a5
400ea9a0:	312120        	srai	a2, a2, 17
400ea9a3:	226a      	add.n	a2, a2, a6
400ea9a5:	152182        	l32i	a8, a1, 84
400ea9a8:	143030        	extui	a3, a3, 0, 2
400ea9ab:	142192        	l32i	a9, a1, 80
400ea9ae:	8148      	l32i.n	a4, a1, 32
400ea9b0:	742020        	extui	a2, a2, 0, 8
400ea9b3:	1133e0        	slli	a3, a3, 2
400ea9b6:	383a      	add.n	a3, a8, a3
400ea9b8:	1122e0        	slli	a2, a2, 2
400ea9bb:	292a      	add.n	a2, a9, a2
400ea9bd:	334a      	add.n	a3, a3, a4
400ea9bf:	0228      	l32i.n	a2, a2, 0
400ea9c1:	0338      	l32i.n	a3, a3, 0
400ea9c3:	00a852        	movi	a5, 0xfffff800
400ea9c6:	323a      	add.n	a3, a2, a3
400ea9c8:	414d30        	srli	a4, a3, 13
400ea9cb:	412730        	srli	a2, a3, 7
400ea9ce:	e0a762        	movi	a6, 0x7e0
400ea9d1:	104450        	and	a4, a4, a5
400ea9d4:	102260        	and	a2, a2, a6
400ea9d7:	0188      	l32i.n	a8, a1, 0
400ea9d9:	202420        	or	a2, a4, a2
400ea9dc:	443330        	extui	a3, a3, 3, 5
400ea9df:	202230        	or	a2, a2, a3
400ea9e2:	005822        	s16i	a2, a8, 0
400ea9e5:	1198      	l32i.n	a9, a1, 4
400ea9e7:	6128      	l32i.n	a2, a1, 24
400ea9e9:	882b      	addi.n	a8, a8, 2
400ea9eb:	992a      	add.n	a9, a9, a2
400ea9ed:	c158      	l32i.n	a5, a1, 48
400ea9ef:	aa1b      	addi.n	a10, a10, 1
400ea9f1:	1199      	s32i.n	a9, a1, 4
400ea9f3:	0189      	s32i.n	a8, a1, 0
400ea9f5:	022a57        	blt	a10, a5, 400ea9fb <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x62f>
400ea9f8:	00d306        	j	400ead48 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x97c>
400ea9fb:	1168      	l32i.n	a6, a1, 4
400ea9fd:	b188      	l32i.n	a8, a1, 44
400ea9ff:	215560        	srai	a5, a6, 5
400eaa02:	e128      	l32i.n	a2, a1, 56
400eaa04:	785a      	add.n	a7, a8, a5
400eaa06:	112132        	l32i	a3, a1, 68
400eaa09:	1195f0        	slli	a9, a5, 1
400eaa0c:	c06c50        	sub	a6, a12, a5
400eaa0f:	772a      	add.n	a7, a7, a2
400eaa11:	9148      	l32i.n	a4, a1, 36
400eaa13:	a128      	l32i.n	a2, a1, 40
400eaa15:	895a      	add.n	a8, a9, a5
400eaa17:	663a      	add.n	a6, a6, a3
400eaa19:	1221d2        	l32i	a13, a1, 72
400eaa1c:	71a032        	movi	a3, 113
400eaa1f:	b45a      	add.n	a11, a4, a5
400eaa21:	c08280        	sub	a8, a2, a8
400eaa24:	7fc992        	addi	a9, a9, 127
400eaa27:	00a022        	movi	a2, 0
400eaa2a:	c05350        	sub	a5, a3, a5
400eaa2d:	1b61a2        	s32i	a10, a1, 108
400eaa30:	944060        	extui	a4, a6, 0, 10
400eaa33:	943070        	extui	a3, a7, 0, 10
400eaa36:	1144f0        	slli	a4, a4, 1
400eaa39:	1133f0        	slli	a3, a3, 1
400eaa3c:	4f4a      	add.n	a4, a15, a4
400eaa3e:	3f3a      	add.n	a3, a15, a3
400eaa40:	001442        	l16ui	a4, a4, 0
400eaa43:	001332        	l16ui	a3, a3, 0
400eaa46:	d14430        	mul16s	a4, a4, a3
400eaa49:	214c40        	srai	a4, a4, 12
400eaa4c:	224a      	add.n	a2, a2, a4
400eaa4e:	2148      	l32i.n	a4, a1, 8
400eaa50:	021466        	bnei	a4, 1, 400eaa56 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x68a>
400eaa53:	ffca86        	j	400ea981 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x5b5>
400eaa56:	71a8      	l32i.n	a10, a1, 28
400eaa58:	456a      	add.n	a4, a5, a6
400eaa5a:	3a7a      	add.n	a3, a10, a7
400eaa5c:	944040        	extui	a4, a4, 0, 10
400eaa5f:	943030        	extui	a3, a3, 0, 10
400eaa62:	1144f0        	slli	a4, a4, 1
400eaa65:	1133f0        	slli	a3, a3, 1
400eaa68:	4f4a      	add.n	a4, a15, a4
400eaa6a:	3f3a      	add.n	a3, a15, a3
400eaa6c:	001332        	l16ui	a3, a3, 0
400eaa6f:	001442        	l16ui	a4, a4, 0
400eaa72:	d14430        	mul16s	a4, a4, a3
400eaa75:	2138      	l32i.n	a3, a1, 8
400eaa77:	214c40        	srai	a4, a4, 12
400eaa7a:	224a      	add.n	a2, a2, a4
400eaa7c:	022366        	bnei	a3, 2, 400eaa82 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x6b6>
400eaa7f:	ffbf86        	j	400ea981 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x5b5>
400eaa82:	944080        	extui	a4, a8, 0, 10
400eaa85:	9430b0        	extui	a3, a11, 0, 10
400eaa88:	1144f0        	slli	a4, a4, 1
400eaa8b:	1133f0        	slli	a3, a3, 1
400eaa8e:	4f4a      	add.n	a4, a15, a4
400eaa90:	3f3a      	add.n	a3, a15, a3
400eaa92:	001442        	l16ui	a4, a4, 0
400eaa95:	001332        	l16ui	a3, a3, 0
400eaa98:	d14430        	mul16s	a4, a4, a3
400eaa9b:	214c40        	srai	a4, a4, 12
400eaa9e:	224a      	add.n	a2, a2, a4
400eaaa0:	2148      	l32i.n	a4, a1, 8
400eaaa2:	023466        	bnei	a4, 3, 400eaaa8 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x6dc>
400eaaa5:	ffb606        	j	400ea981 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x5b5>
400eaaa8:	4aba      	add.n	a4, a10, a11
400eaaaa:	358a      	add.n	a3, a5, a8
400eaaac:	944040        	extui	a4, a4, 0, 10
400eaaaf:	943030        	extui	a3, a3, 0, 10
400eaab2:	1144f0        	slli	a4, a4, 1
400eaab5:	1133f0        	slli	a3, a3, 1
400eaab8:	4f4a      	add.n	a4, a15, a4
400eaaba:	3f3a      	add.n	a3, a15, a3
400eaabc:	001442        	l16ui	a4, a4, 0
400eaabf:	001332        	l16ui	a3, a3, 0
400eaac2:	d14430        	mul16s	a4, a4, a3
400eaac5:	214c40        	srai	a4, a4, 12
400eaac8:	224a      	add.n	a2, a2, a4
400eaaca:	ffacc6        	j	400ea981 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x5b5>
400eaacd:	021582        	l16ui	a8, a5, 4
400eaad0:	00a432        	movi	a3, 0x400
400eaad3:	438830        	min	a8, a8, a3
400eaad6:	060562        	l8ui	a6, a5, 6
400eaad9:	7189      	s32i.n	a8, a1, 28
400eaadb:	020542        	l8ui	a4, a5, 2
400eaade:	8b0c      	movi.n	a11, 8
400eaae0:	71c8      	l32i.n	a12, a1, 28
400eaae2:	43a6b0        	min	a10, a6, a11
400eaae5:	180c      	movi.n	a8, 1
400eaae7:	4344b0        	min	a4, a4, a11
400eaaea:	0b4c      	movi.n	a11, 64
400eaaec:	080592        	l8ui	a9, a5, 8
400eaaef:	53ccb0        	max	a12, a12, a11
400eaaf2:	83a860        	moveqz	a10, a8, a6
400eaaf5:	71c9      	s32i.n	a12, a1, 28
400eaaf7:	1361a2        	s32i	a10, a1, 76
400eaafa:	001532        	l16ui	a3, a5, 0
400eaafd:	030552        	l8ui	a5, a5, 3
400eab00:	27c916        	beqz	a9, 400ead80 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x9b4>
400eab03:	460c      	movi.n	a6, 4
400eab05:	436960        	min	a6, a9, a6
400eab08:	3169      	s32i.n	a6, a1, 12
400eab0a:	8266a0        	mull	a6, a6, a10
400eab0d:	0cad      	mov.n	a10, a12
400eab0f:	827740        	mull	a7, a7, a4
400eab12:	213630        	srai	a3, a3, 6
400eab15:	337a      	add.n	a3, a3, a7
400eab17:	f188      	l32i.n	a8, a1, 60
400eab19:	116132        	s32i	a3, a1, 68
400eab1c:	1173f0        	slli	a7, a3, 1
400eab1f:	60af32        	movi	a3, -160
400eab22:	383a      	add.n	a3, a8, a3
400eab24:	8233a0        	mull	a3, a3, a10
400eab27:	1021e2        	l32i	a14, a1, 64
400eab2a:	196132        	s32i	a3, a1, 100
400eab2d:	965831        	l32r	a3, 400d0490 <_stext+0x470>
400eab30:	88ce42        	addi	a4, a14, -120
400eab33:	d23360        	quos	a3, a3, a6
400eab36:	166132        	s32i	a3, a1, 88
400eab39:	80a032        	movi	a3, 128
400eab3c:	353a      	add.n	a3, a5, a3
400eab3e:	112152        	l32i	a5, a1, 68
400eab41:	112192        	l32i	a9, a1, 68
400eab44:	4129      	s32i.n	a2, a1, 16
400eab46:	8ea022        	movi	a2, 142
400eab49:	8244a0        	mull	a4, a4, a10
400eab4c:	252a      	add.n	a2, a5, a2
400eab4e:	176132        	s32i	a3, a1, 92
400eab51:	c138      	l32i.n	a3, a1, 48
400eab53:	979a      	add.n	a9, a7, a9
400eab55:	9675c1        	l32r	a12, 400d052c <_stext+0x50c>
400eab58:	963be1        	l32r	a14, 400d0444 <_stext+0x424>
400eab5b:	1a6122        	s32i	a2, a1, 104
400eab5e:	e2a022        	movi	a2, 226
400eab61:	5149      	s32i.n	a4, a1, 20
400eab63:	1133f0        	slli	a3, a3, 1
400eab66:	040c      	movi.n	a4, 0
400eab68:	292a      	add.n	a2, a9, a2
400eab6a:	964cf1        	l32r	a15, 400d049c <_stext+0x47c>
400eab6d:	126192        	s32i	a9, a1, 72
400eab70:	1461c2        	s32i	a12, a1, 80
400eab73:	1561e2        	s32i	a14, a1, 84
400eab76:	186132        	s32i	a3, a1, 96
400eab79:	0149      	s32i.n	a4, a1, 0
400eab7b:	1b6122        	s32i	a2, a1, 108
400eab7e:	0188      	l32i.n	a8, a1, 0
400eab80:	1021c2        	l32i	a12, a1, 64
400eab83:	5168      	l32i.n	a6, a1, 20
400eab85:	38ca      	add.n	a3, a8, a12
400eab87:	219560        	srai	a9, a6, 5
400eab8a:	143030        	extui	a3, a3, 0, 2
400eab8d:	11a9f0        	slli	a10, a9, 1
400eab90:	1133c0        	slli	a3, a3, 4
400eab93:	1a2152        	l32i	a5, a1, 104
400eab96:	1b2162        	l32i	a6, a1, 108
400eab99:	2a9a      	add.n	a2, a10, a9
400eab9b:	9139      	s32i.n	a3, a1, 36
400eab9d:	bfa0e2        	movi	a14, 191
400eaba0:	4138      	l32i.n	a3, a1, 16
400eaba2:	192142        	l32i	a4, a1, 100
400eaba5:	eaea      	add.n	a14, a10, a14
400eaba7:	252a      	add.n	a2, a5, a2
400eaba9:	66aa      	add.n	a6, a6, a10
400eabab:	47c982        	addi	a8, a9, 71
400eabae:	61e9      	s32i.n	a14, a1, 24
400eabb0:	2139      	s32i.n	a3, a1, 8
400eabb2:	1149      	s32i.n	a4, a1, 4
400eabb4:	0c0c      	movi.n	a12, 0
400eabb6:	a129      	s32i.n	a2, a1, 40
400eabb8:	b169      	s32i.n	a6, a1, 44
400eabba:	8189      	s32i.n	a8, a1, 32
400eabbc:	e199      	s32i.n	a9, a1, 56
400eabbe:	001d86        	j	400eac38 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x86c>
400eabc1:	6188      	l32i.n	a8, a1, 24
400eabc3:	557a      	add.n	a5, a5, a7
400eabc5:	448a      	add.n	a4, a4, a8
400eabc7:	997a      	add.n	a9, a9, a7
400eabc9:	668a      	add.n	a6, a6, a8
400eabcb:	bb0b      	addi.n	a11, a11, -1
400eabcd:	09bb56        	bnez	a11, 400eac6c <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x8a0>
400eabd0:	162192        	l32i	a9, a1, 88
400eabd3:	f1e8      	l32i.n	a14, a1, 60
400eabd5:	822920        	mull	a2, a9, a2
400eabd8:	172142        	l32i	a4, a1, 92
400eabdb:	3eca      	add.n	a3, a14, a12
400eabdd:	312120        	srai	a2, a2, 17
400eabe0:	224a      	add.n	a2, a2, a4
400eabe2:	152152        	l32i	a5, a1, 84
400eabe5:	143030        	extui	a3, a3, 0, 2
400eabe8:	9188      	l32i.n	a8, a1, 36
400eabea:	742020        	extui	a2, a2, 0, 8
400eabed:	1133e0        	slli	a3, a3, 2
400eabf0:	142162        	l32i	a6, a1, 80
400eabf3:	353a      	add.n	a3, a5, a3
400eabf5:	1122e0        	slli	a2, a2, 2
400eabf8:	338a      	add.n	a3, a3, a8
400eabfa:	262a      	add.n	a2, a6, a2
400eabfc:	0228      	l32i.n	a2, a2, 0
400eabfe:	0338      	l32i.n	a3, a3, 0
400eac00:	00a892        	movi	a9, 0xfffff800
400eac03:	323a      	add.n	a3, a2, a3
400eac05:	414d30        	srli	a4, a3, 13
400eac08:	412730        	srli	a2, a3, 7
400eac0b:	e0a7e2        	movi	a14, 0x7e0
400eac0e:	104490        	and	a4, a4, a9
400eac11:	1022e0        	and	a2, a2, a14
400eac14:	202420        	or	a2, a4, a2
400eac17:	443330        	extui	a3, a3, 3, 5
400eac1a:	202230        	or	a2, a2, a3
400eac1d:	1148      	l32i.n	a4, a1, 4
400eac1f:	2138      	l32i.n	a3, a1, 8
400eac21:	7158      	l32i.n	a5, a1, 28
400eac23:	005322        	s16i	a2, a3, 0
400eac26:	445a      	add.n	a4, a4, a5
400eac28:	332b      	addi.n	a3, a3, 2
400eac2a:	c188      	l32i.n	a8, a1, 48
400eac2c:	cc1b      	addi.n	a12, a12, 1
400eac2e:	1149      	s32i.n	a4, a1, 4
400eac30:	2139      	s32i.n	a3, a1, 8
400eac32:	022c87        	blt	a12, a8, 400eac38 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x86c>
400eac35:	003bc6        	j	400ead28 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x95c>
400eac38:	1198      	l32i.n	a9, a1, 4
400eac3a:	e1e8      	l32i.n	a14, a1, 56
400eac3c:	213590        	srai	a3, a9, 5
400eac3f:	112122        	l32i	a2, a1, 68
400eac42:	5e3a      	add.n	a5, a14, a3
400eac44:	122182        	l32i	a8, a1, 72
400eac47:	1173f0        	slli	a7, a3, 1
400eac4a:	c04a30        	sub	a4, a10, a3
400eac4d:	552a      	add.n	a5, a5, a2
400eac4f:	a1e8      	l32i.n	a14, a1, 40
400eac51:	b128      	l32i.n	a2, a1, 44
400eac53:	673a      	add.n	a6, a7, a3
400eac55:	448a      	add.n	a4, a4, a8
400eac57:	1321b2        	l32i	a11, a1, 76
400eac5a:	71a082        	movi	a8, 113
400eac5d:	809e30        	add	a9, a14, a3
400eac60:	c06260        	sub	a6, a2, a6
400eac63:	7fc772        	addi	a7, a7, 127
400eac66:	00a022        	movi	a2, 0
400eac69:	c03830        	sub	a3, a8, a3
400eac6c:	948040        	extui	a8, a4, 0, 10
400eac6f:	94d050        	extui	a13, a5, 0, 10
400eac72:	1188f0        	slli	a8, a8, 1
400eac75:	8f8a      	add.n	a8, a15, a8
400eac77:	11ddf0        	slli	a13, a13, 1
400eac7a:	009882        	l16si	a8, a8, 0
400eac7d:	dfda      	add.n	a13, a15, a13
400eac7f:	009de2        	l16si	a14, a13, 0
400eac82:	60d080        	neg	a13, a8
400eac85:	a38de0        	movltz	a8, a13, a14
400eac88:	31e8      	l32i.n	a14, a1, 12
400eac8a:	228a      	add.n	a2, a2, a8
400eac8c:	021e66        	bnei	a14, 1, 400eac92 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x8c6>
400eac8f:	ffcb86        	j	400eabc1 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x7f5>
400eac92:	81e8      	l32i.n	a14, a1, 32
400eac94:	834a      	add.n	a8, a3, a4
400eac96:	de5a      	add.n	a13, a14, a5
400eac98:	948080        	extui	a8, a8, 0, 10
400eac9b:	1188f0        	slli	a8, a8, 1
400eac9e:	94d0d0        	extui	a13, a13, 0, 10
400eaca1:	8f8a      	add.n	a8, a15, a8
400eaca3:	11ddf0        	slli	a13, a13, 1
400eaca6:	009882        	l16si	a8, a8, 0
400eaca9:	dfda      	add.n	a13, a15, a13
400eacab:	009de2        	l16si	a14, a13, 0
400eacae:	60d080        	neg	a13, a8
400eacb1:	a38de0        	movltz	a8, a13, a14
400eacb4:	228a      	add.n	a2, a2, a8
400eacb6:	3188      	l32i.n	a8, a1, 12
400eacb8:	022866        	bnei	a8, 2, 400eacbe <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x8f2>
400eacbb:	ffc086        	j	400eabc1 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x7f5>
400eacbe:	948060        	extui	a8, a6, 0, 10
400eacc1:	94d090        	extui	a13, a9, 0, 10
400eacc4:	1188f0        	slli	a8, a8, 1
400eacc7:	8f8a      	add.n	a8, a15, a8
400eacc9:	11ddf0        	slli	a13, a13, 1
400eaccc:	009882        	l16si	a8, a8, 0
400eaccf:	dfda      	add.n	a13, a15, a13
400eacd1:	009de2        	l16si	a14, a13, 0
400eacd4:	60d080        	neg	a13, a8
400eacd7:	a38de0        	movltz	a8, a13, a14
400eacda:	31e8      	l32i.n	a14, a1, 12
400eacdc:	228a      	add.n	a2, a2, a8
400eacde:	023e66        	bnei	a14, 3, 400eace4 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x918>
400eace1:	ffb706        	j	400eabc1 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x7f5>
400eace4:	81e8      	l32i.n	a14, a1, 32
400eace6:	836a      	add.n	a8, a3, a6
400eace8:	de9a      	add.n	a13, a14, a9
400eacea:	948080        	extui	a8, a8, 0, 10
400eaced:	1188f0        	slli	a8, a8, 1
400eacf0:	94d0d0        	extui	a13, a13, 0, 10
400eacf3:	8f8a      	add.n	a8, a15, a8
400eacf5:	11ddf0        	slli	a13, a13, 1
400eacf8:	009882        	l16si	a8, a8, 0
400eacfb:	dfda      	add.n	a13, a15, a13
400eacfd:	009de2        	l16si	a14, a13, 0
400ead00:	60d080        	neg	a13, a8
400ead03:	a38de0        	movltz	a8, a13, a14
400ead06:	228a      	add.n	a2, a2, a8
400ead08:	ffad46        	j	400eabc1 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x7f5>
400ead0b:	00          	.byte 00
400ead0c:	4168      	l32i.n	a6, a1, 16
400ead0e:	3188      	l32i.n	a8, a1, 12
400ead10:	172192        	l32i	a9, a1, 92
400ead13:	662a      	add.n	a6, a6, a2
400ead15:	889a      	add.n	a8, a8, a9
400ead17:	d1a8      	l32i.n	a10, a1, 52
400ead19:	ee1b      	addi.n	a14, a14, 1
400ead1b:	4169      	s32i.n	a6, a1, 16
400ead1d:	3189      	s32i.n	a8, a1, 12
400ead1f:	02aea7        	bge	a14, a10, 400ead25 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x959>
400ead22:	fe7a86        	j	400ea710 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x344>
400ead25:	f01d      	retw.n
400ead27:	00          	.byte 00
400ead28:	0198      	l32i.n	a9, a1, 0
400ead2a:	51a8      	l32i.n	a10, a1, 20
400ead2c:	41c8      	l32i.n	a12, a1, 16
400ead2e:	1821e2        	l32i	a14, a1, 96
400ead31:	aa5a      	add.n	a10, a10, a5
400ead33:	991b      	addi.n	a9, a9, 1
400ead35:	ccea      	add.n	a12, a12, a14
400ead37:	d158      	l32i.n	a5, a1, 52
400ead39:	0199      	s32i.n	a9, a1, 0
400ead3b:	51a9      	s32i.n	a10, a1, 20
400ead3d:	41c9      	s32i.n	a12, a1, 16
400ead3f:	02a957        	bge	a9, a5, 400ead45 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x979>
400ead42:	ff8e06        	j	400eab7e <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x7b2>
400ead45:	f01d      	retw.n
400ead47:	00          	.byte 00
400ead48:	4168      	l32i.n	a6, a1, 16
400ead4a:	3188      	l32i.n	a8, a1, 12
400ead4c:	172192        	l32i	a9, a1, 92
400ead4f:	662a      	add.n	a6, a6, a2
400ead51:	889a      	add.n	a8, a8, a9
400ead53:	d1a8      	l32i.n	a10, a1, 52
400ead55:	ee1b      	addi.n	a14, a14, 1
400ead57:	4169      	s32i.n	a6, a1, 16
400ead59:	3189      	s32i.n	a8, a1, 12
400ead5b:	02aea7        	bge	a14, a10, 400ead61 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x995>
400ead5e:	fef786        	j	400ea940 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x574>
400ead61:	f01d      	retw.n
400ead63:	00          	.byte 00
400ead64:	41e8      	l32i.n	a14, a1, 16
400ead66:	3128      	l32i.n	a2, a1, 12
400ead68:	172132        	l32i	a3, a1, 92
400ead6b:	eeaa      	add.n	a14, a14, a10
400ead6d:	223a      	add.n	a2, a2, a3
400ead6f:	d158      	l32i.n	a5, a1, 52
400ead71:	dd1b      	addi.n	a13, a13, 1
400ead73:	41e9      	s32i.n	a14, a1, 16
400ead75:	3129      	s32i.n	a2, a1, 12
400ead77:	02ad57        	bge	a13, a5, 400ead7d <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x9b1>
400ead7a:	fdd0c6        	j	400ea4c1 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0xf5>
400ead7d:	f01d      	retw.n
400ead7f:	00          	.byte 00
400ead80:	0a6d      	mov.n	a6, a10
400ead82:	3189      	s32i.n	a8, a1, 12
400ead84:	0cad      	mov.n	a10, a12
400ead86:	ff6146        	j	400eab0f <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x743>
400ead89:	0a6d      	mov.n	a6, a10
400ead8b:	2189      	s32i.n	a8, a1, 8
400ead8d:	0cad      	mov.n	a10, a12
400ead8f:	fdb086        	j	400ea455 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x89>
400ead92:	0a6d      	mov.n	a6, a10
400ead94:	2189      	s32i.n	a8, a1, 8
400ead96:	0cad      	mov.n	a10, a12
400ead98:	fe4206        	j	400ea6a4 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x2d8>
400ead9b:	00          	.byte 00
400ead9c:	0a8d      	mov.n	a8, a10
400ead9e:	2169      	s32i.n	a6, a1, 8
400eada0:	fecc86        	j	400ea8d6 <vl::renderRetroParamLabSpecializedBlend(unsigned short*, int, int, int, int, unsigned int, vl::RetroParamLabParams const&)+0x50a>
