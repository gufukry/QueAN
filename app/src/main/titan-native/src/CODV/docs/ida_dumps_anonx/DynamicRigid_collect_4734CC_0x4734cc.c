// DynamicRigid_collect_4734CC @ 0x4734cc
long double *__usercall sub_4734CC@<X0>(
        __int64 **a1@<X0>,
        _QWORD *a2@<X1>,
        _QWORD *n0xE35E60_1@<X2>,
        __int64 a4@<X3>,
        char *n208_42@<X8>)
{
  unsigned __int64 StatusReg; // x19
  char *n208_25; // x22
  char *n208_26; // x23
  unsigned __int64 v10; // x8
  unsigned __int64 n2_1; // x24
  unsigned __int64 n2_2; // x24
  unsigned __int64 v13; // x20
  _QWORD *v14; // x26
  _QWORD *v15; // x25
  _QWORD *v16; // x9
  unsigned __int64 v17; // x9
  _QWORD *v18; // x0
  int8x8_t v19; // x20
  bool v20; // cf
  unsigned __int64 n2_4; // x20
  unsigned __int64 n2_3; // x0
  uint8x8_t v23; // d0
  __int64 n2_7; // x8
  unsigned __int64 n2_5; // x0
  unsigned __int64 n2; // x0
  uint8x8_t v27; // d0
  __int64 n2_6; // x8
  _QWORD *i_1; // x27
  long double *n208_13; // x8
  __int64 v31; // x0
  __int128 v32; // q3
  __int128 v33; // q1
  __int128 v34; // q2
  __int128 v35; // q0
  __int128 v36; // q4
  __int128 v37; // q0
  __int128 v38; // q1
  int v39; // w8
  __int128 v40; // q0
  _QWORD *i_3; // x9
  _QWORD *i_2; // x8
  __int64 *n208_28; // x21
  __int64 *n208_27; // x24
  __int64 n208_14; // x8
  __int64 v46; // x0
  __int128 v47; // q0
  __int128 v48; // q1
  __int128 v49; // q0
  __int128 v50; // q0
  int v51; // s2
  __int128 v52; // q1
  __int128 v53; // q0
  __int128 v54; // q1
  __int128 v55; // q2
  __int128 v56; // q0
  __int64 *n208_31; // x25
  unsigned __int64 v58; // x8
  uint8x8_t v59; // d0
  __int64 v60; // x11
  float *v61; // x10
  unsigned __int64 v62; // x12
  __int64 v63; // x12
  unsigned __int64 v64; // x9
  uint8x8_t v65; // d0
  __int64 v66; // x12
  float **v67; // x14
  float *v68; // x28
  unsigned __int64 v69; // x13
  __int64 v70; // x13
  float v71; // s17
  float v72; // s5
  float v73; // s7
  float v74; // s16
  float v75; // s6
  float v76; // s3
  float v77; // s4
  float v78; // s22
  float v79; // s0
  float v80; // s1
  float v81; // s2
  float v82; // s18
  float v83; // s20
  float v84; // s21
  float v85; // s24
  float v86; // s16
  float v87; // s6
  float v88; // s21
  float v89; // s16
  float v90; // s25
  float v91; // s23
  float v92; // s24
  float v93; // s7
  float v94; // s22
  float v95; // s4
  float v96; // s20
  float v97; // s19
  float v98; // s6
  float v99; // s17
  float v100; // s21
  float v101; // s16
  float v102; // s5
  float v103; // s3
  float v104; // s23
  float v105; // s25
  float v106; // s27
  float v107; // s29
  float v108; // s28
  float v109; // s20
  float v110; // s30
  float v111; // s24
  float v112; // s18
  float v113; // s22
  float v114; // s23
  float v115; // s26
  float v116; // s31
  float v117; // s20
  float v118; // s19
  float v119; // s18
  float v120; // s24
  float v121; // s25
  float v122; // s17
  float v123; // s7
  float v124; // s27
  float v125; // s16
  int8x8_t v126; // x13
  float v127; // s10
  float v128; // s11
  float v129; // s12
  float v130; // s8
  float v131; // s13
  float v132; // s14
  float v133; // s15
  unsigned __int64 v134; // x11
  uint8x8_t v135; // d0
  __int64 v136; // x12
  float **v137; // x10
  float *v138; // x10
  unsigned __int64 v139; // x13
  unsigned __int64 v140; // x14
  __int64 v141; // x14
  float v142; // s0
  float *v144; // x0
  int8x8_t v145; // x11
  __int64 v146; // x8
  __int64 v147; // x9
  unsigned __int64 v148; // x10
  uint8x8_t v149; // d0
  __int64 v150; // x12
  _QWORD *v151; // x13
  _QWORD *v152; // x13
  unsigned __int64 v153; // x11
  unsigned __int64 v154; // x14
  __int64 v155; // x14
  __int64 v156; // x20
  _QWORD *n0xE35E60; // x21
  char *n208_29; // x1
  __int64 **v159; // x0
  _QWORD *v160; // x1
  _QWORD *v161; // x14
  unsigned __int64 v162; // x8
  unsigned __int64 v163; // x10
  _QWORD *v164; // x12
  unsigned __int64 v165; // x13
  unsigned __int64 v166; // x11
  _QWORD *v167; // x9
  bool v168; // zf
  _QWORD *v169; // x11
  char v170; // w13
  unsigned __int64 v171; // x12
  _QWORD *v172; // x14
  unsigned __int64 v173; // x14
  bool v174; // zf
  char v175; // w10
  unsigned __int64 v176; // x9
  bool v177; // zf
  char v178; // w8
  _QWORD *v179; // x8
  _QWORD *v180; // x19
  _QWORD *v181; // x1
  _QWORD *v182; // x14
  unsigned __int64 v183; // x8
  unsigned __int64 v184; // x10
  _QWORD *v185; // x12
  unsigned __int64 v186; // x13
  unsigned __int64 v187; // x11
  _QWORD *v188; // x9
  bool v189; // zf
  _QWORD *v190; // x11
  char v191; // w13
  unsigned __int64 v192; // x12
  _QWORD *v193; // x14
  unsigned __int64 v194; // x14
  bool v195; // zf
  char v196; // w10
  unsigned __int64 v197; // x9
  bool v198; // zf
  char v199; // w8
  _QWORD *v200; // x8
  _QWORD *v201; // x19
  __int64 *v202; // x21
  __int64 **v203; // x21
  __int64 *v204; // x23
  __int64 *n208_32; // x1
  __int64 *v206; // x14
  unsigned __int64 v207; // x9
  unsigned __int64 v208; // x8
  __int64 **v209; // x13
  unsigned __int64 v210; // x12
  unsigned __int64 v211; // x11
  __int64 *v212; // x10
  bool v213; // zf
  __int64 **v214; // x11
  char v215; // w12
  unsigned __int64 v216; // x13
  _QWORD *v217; // x13
  unsigned __int64 v218; // x13
  bool v219; // zf
  char v220; // w9
  _QWORD *v221; // x9
  unsigned __int64 v222; // x9
  bool v223; // zf
  char v224; // w8
  __int64 *n208_34; // x25
  __int64 *v226; // x26
  __int64 *n208_33; // x8
  __int64 n208_43; // x0
  __int128 v229; // q0
  __int64 v230; // x8
  __int64 *v231; // x9
  __int64 **v232; // x8
  __int64 *v233; // x10
  __int64 *v234; // x20
  __int64 *v235; // x23
  unsigned __int64 v236; // x8
  unsigned __int64 v237; // x9
  unsigned __int64 v238; // x10
  unsigned __int64 v239; // x11
  char v240; // w10
  __int64 v241; // x0
  __int128 v242; // q0
  __int64 *v243; // x24
  char *n208_15; // x26
  __int64 *v245; // x10
  unsigned __int64 v246; // x9
  unsigned __int64 v247; // x8
  unsigned __int64 v248; // x11
  char v249; // w12
  unsigned __int64 v250; // x11
  __int64 **v251; // x11
  unsigned __int64 v252; // x10
  bool v253; // zf
  char v254; // w9
  unsigned __int64 v255; // x9
  bool v256; // zf
  char v257; // w8
  __int64 *v258; // x9
  __int64 **v259; // x8
  __int64 *n208_36; // x20
  __int64 j; // x19
  long double *j_1; // x24
  unsigned __int8 v263; // w8
  long double *n208_19; // x0
  long double v265; // q0
  char *n999999999_1; // x20
  long double *n208_2; // x21
  long double *n208_3; // x23
  __int64 v269; // x8
  unsigned __int64 v270; // x19
  long double *n208_12; // x24
  __int64 *n208_44; // x9
  __int64 *n208_37; // x8
  long double *n208_16; // x25
  __int64 v275; // x19
  unsigned __int64 v276; // x8
  unsigned __int64 v277; // x20
  long double *n208_18; // x8
  long double *n208_17; // x9
  long double *v280; // x23
  _QWORD *v281; // x10
  unsigned __int64 v282; // x8
  unsigned __int64 v283; // x9
  unsigned __int64 v284; // x11
  unsigned __int64 v285; // x12
  char v286; // w11
  unsigned __int64 v287; // x10
  __int64 v288; // x11
  _QWORD *v289; // x13
  _QWORD *v290; // x13
  unsigned __int64 v291; // x14
  __int64 v292; // x14
  long double *n208_20; // x25
  __int64 v294; // x19
  unsigned __int64 v295; // x8
  unsigned __int64 v296; // x20
  long double *n208_38; // x8
  long double *n208_21; // x9
  long double *v299; // x9
  long double *v300; // x8
  __int64 *v301; // x25
  __int64 v302; // x8
  __int64 v303; // x9
  long double *v304; // x27
  unsigned __int64 v305; // x10
  uint8x8_t v306; // d0
  __int64 v307; // x12
  __int64 **v308; // x14
  __int64 *v309; // x26
  unsigned __int64 v310; // x13
  __int64 v311; // x13
  int n3; // w8
  __int64 n8748; // x8
  long double v314; // q0
  _QWORD *v315; // x26
  __int64 v316; // x0
  __int64 v317; // x8
  __int64 v318; // x0
  __int64 v319; // x8
  char *n208_9; // x21
  long double *n208_11; // x19
  long double *n208_6; // x26
  __int64 v323; // x19
  unsigned __int64 v324; // x8
  unsigned __int64 v325; // x20
  __int64 v326; // x0
  long double *n208_22; // x8
  long double *n208_10; // x9
  __int128 v329; // q0
  __int64 *v330; // x21
  __int64 *v331; // x10
  __int64 *v332; // x20
  unsigned __int64 v333; // x8
  unsigned __int64 v334; // x9
  unsigned __int64 v335; // x10
  unsigned __int64 v336; // x11
  char v337; // w10
  __int64 v338; // x0
  __int128 v339; // q0
  __int64 *v340; // x9
  __int64 **v341; // x8
  __int64 v342; // x21
  __int64 v343; // x24
  __int64 v344; // x0
  unsigned __int64 n516; // x8
  __int64 v346; // x28
  __int128 v347; // q0
  char *n208_39; // x19
  __int128 v349; // q0
  __int128 v350; // q2
  __int128 v351; // q1
  __int64 *v352; // x8
  unsigned __int64 v353; // x9
  unsigned __int64 v354; // x10
  char v355; // w11
  unsigned __int64 v356; // x11
  unsigned __int64 v357; // x12
  unsigned __int64 v358; // x27
  int n3_1; // w8
  __int64 n6192; // x8
  __int64 v361; // x19
  __int64 *v362; // x27
  _QWORD *v363; // x10
  unsigned __int64 v364; // x8
  unsigned __int64 v365; // x9
  unsigned __int64 v366; // x11
  unsigned __int64 v367; // x12
  char v368; // w11
  unsigned __int64 v369; // x10
  uint8x8_t v370; // d0
  __int64 v371; // x15
  _QWORD *v372; // x14
  _QWORD *v373; // x16
  __int64 v374; // x14
  __int64 v375; // x17
  __int64 v376; // x15
  unsigned __int64 v377; // x17
  __int64 **v378; // x12
  __int64 *v379; // x12
  __int64 v380; // x11
  int n5; // w8
  unsigned __int64 v382; // x13
  __int64 n8748_1; // x8
  __int64 v384; // x0
  unsigned __int64 v385; // x8
  unsigned __int64 v386; // x23
  __int64 v387; // x0
  __int64 v388; // x8
  __int64 *v389; // x9
  __int64 **v390; // x8
  __int64 v391; // x0
  __int64 v392; // x8
  __int64 v393; // x20
  __int64 v394; // x0
  __int64 v395; // x8
  __int64 v396; // x20
  __int64 v397; // x19
  __int64 v398; // x1
  __int64 v399; // x22
  __int64 v400; // x0
  __int64 v401; // x8
  __int64 v402; // x23
  __int64 v403; // x0
  __int64 v404; // x8
  __int64 *n208_40; // x21
  __int64 *n208_45; // x9
  __int64 *n208_41; // x8
  _QWORD *v408; // x0
  _QWORD *v409; // x19
  __int64 v410; // x0
  _QWORD *v411; // x0
  _QWORD *v412; // x19
  __int64 v413; // x0
  __int64 v414; // x20
  __int64 v415; // x0
  __int64 v416; // x1
  __int64 v417; // x2
  __int64 v418; // x3
  __int64 n999999999; // [xsp+10h] [xbp-2D0h]
  unsigned __int64 StatusReg_1; // [xsp+18h] [xbp-2C8h]
  __int64 **v422; // [xsp+30h] [xbp-2B0h]
  char *n208_35; // [xsp+40h] [xbp-2A0h]
  __int64 **v426; // [xsp+50h] [xbp-290h] BYREF
  __int64 *v427; // [xsp+58h] [xbp-288h] BYREF
  __int64 v428; // [xsp+60h] [xbp-280h]
  long double *n208_7; // [xsp+68h] [xbp-278h] BYREF
  long double *n208_4; // [xsp+70h] [xbp-270h]
  long double *n208_5; // [xsp+78h] [xbp-268h]
  __int64 **v432; // [xsp+80h] [xbp-260h] BYREF
  __int64 *v433; // [xsp+88h] [xbp-258h] BYREF
  __int64 v434; // [xsp+90h] [xbp-250h]
  char v435[8]; // [xsp+98h] [xbp-248h] BYREF
  _QWORD v436[2]; // [xsp+A0h] [xbp-240h] BYREF
  long double *n208_8; // [xsp+B0h] [xbp-230h] BYREF
  __int64 n208_1; // [xsp+B8h] [xbp-228h]
  __int64 v439; // [xsp+C0h] [xbp-220h]
  __int64 *n208_30; // [xsp+C8h] [xbp-218h] BYREF
  __int64 n208; // [xsp+D0h] [xbp-210h] BYREF
  __int64 v442; // [xsp+D8h] [xbp-208h]
  _QWORD *i; // [xsp+E0h] [xbp-200h] BYREF
  _QWORD *v444; // [xsp+E8h] [xbp-1F8h] BYREF
  __int64 v445; // [xsp+F0h] [xbp-1F0h]
  char *n208_23; // [xsp+F8h] [xbp-1E8h] BYREF
  char *n208_24; // [xsp+100h] [xbp-1E0h]
  __int64 v448; // [xsp+108h] [xbp-1D8h]
  char v449; // [xsp+117h] [xbp-1C9h] BYREF
  _QWORD *v450; // [xsp+118h] [xbp-1C8h] BYREF
  __int128 v451; // [xsp+120h] [xbp-1C0h] BYREF
  __int128 v452; // [xsp+130h] [xbp-1B0h]
  float v453; // [xsp+140h] [xbp-1A0h]
  __int128 v454; // [xsp+150h] [xbp-190h] BYREF
  __int128 v455; // [xsp+160h] [xbp-180h]
  float v456; // [xsp+170h] [xbp-170h]
  __int128 v457; // [xsp+180h] [xbp-160h] BYREF
  __int128 v458; // [xsp+190h] [xbp-150h]
  _OWORD v459[2]; // [xsp+1A0h] [xbp-140h] BYREF
  __int128 v460; // [xsp+1C0h] [xbp-120h]
  __int128 v461; // [xsp+1D0h] [xbp-110h]
  __int128 v462; // [xsp+1E0h] [xbp-100h]
  __int128 v463; // [xsp+1F0h] [xbp-F0h]
  _OWORD v464[7]; // [xsp+200h] [xbp-E0h] BYREF
  int v465; // [xsp+270h] [xbp-70h]
  __int64 v466; // [xsp+288h] [xbp-58h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v466 = *(_QWORD *)(StatusReg + 40);
  sub_472948(&n208_23, 6LL);
  n208_25 = n208_23;
  n208_26 = n208_24;
  v10 = 0LL;
  v444 = 0LL;
  v445 = 0LL;
  for ( i = &v444; n208_25 != n208_26; n208_25 += 16 )
  {
    v13 = *((_QWORD *)n208_25 + 1);
    v14 = &v444;
    v15 = &v444;
    if ( v444 )
    {
      v16 = v444;
      while ( 1 )
      {
        while ( 1 )
        {
          v15 = v16;
          v17 = v16[4];
          if ( v13 >= v17 )
            break;
          v16 = (_QWORD *)*v15;
          v14 = v15;
          if ( !*v15 )
            goto LABEL_16;
        }
        if ( v17 >= v13 )
          break;
        v16 = (_QWORD *)v15[1];
        if ( !v16 )
        {
          v14 = v15 + 1;
          goto LABEL_16;
        }
      }
    }
    else
    {
LABEL_16:
      v18 = (_QWORD *)sub_C83A84(40LL);
      v18[4] = v13;
      *v18 = 0LL;
      v18[1] = 0LL;
      v18[2] = v15;
      *v14 = v18;
      if ( *i )
        i = (_QWORD *)*i;
      sub_4E4750(v444);
      v10 = ++v445;
    }
  }
  v456 = 1.0;
  v453 = 1.0;
  n2_1 = (unsigned __int64)(float)v10;
  v451 = 0u;
  v452 = 0u;
  v454 = 0u;
  v455 = 0u;
  if ( n2_1 != 1 )
  {
    if ( (n2_1 & (n2_1 - 1)) != 0 )
    {
      n2_5 = sub_C41908(n2_1);
      v19.n64_u64[0] = *(_QWORD *)((unsigned __int64)&v454 + 8);
      n2_1 = n2_5;
      v20 = n2_5 >= *((_QWORD *)&v454 + 1);
      if ( n2_5 > *((_QWORD *)&v454 + 1) )
        goto LABEL_4;
    }
    else
    {
      v19.n64_u64[0] = 0LL;
      v20 = 1;
      if ( n2_1 )
        goto LABEL_4;
    }
    if ( v20 )
      goto LABEL_5;
    n2 = vcvtps_u32_f32((float)*((unsigned __int64 *)&v455 + 1) / v456);
    if ( v19.n64_u64[0] < 3
      || (v27.n64_u64[0] = vcnt_s8(v19).n64_u64[0], v27.n64_u16[0] = vaddlv_u8(v27), v27.n64_u32[0] > 1uLL) )
    {
      n2 = sub_C41908(n2);
    }
    else
    {
      n2_6 = 1LL << -(char)__clz(n2 - 1);
      if ( n2 >= 2 )
        n2 = n2_6;
    }
    if ( n2_1 <= n2 )
      n2_1 = n2;
    if ( n2_1 >= v19.n64_u64[0] )
      goto LABEL_5;
    goto LABEL_4;
  }
  n2_1 = 2LL;
LABEL_4:
  sub_527C88(&v454, n2_1);
LABEL_5:
  n2_2 = vcvtps_u32_f32((float)(unsigned __int64)((n208_24 - n208_23) >> 4) / v453);
  if ( n2_2 == 1 )
  {
    n2_2 = 2LL;
  }
  else if ( (n2_2 & (n2_2 - 1)) != 0 )
  {
    n2_2 = sub_C41908(n2_2);
  }
  n2_4 = *((_QWORD *)&v451 + 1);
  if ( n2_2 > *((_QWORD *)&v451 + 1) )
    goto LABEL_24;
  if ( n2_2 < *((_QWORD *)&v451 + 1) )
  {
    n2_3 = vcvtps_u32_f32((float)*((unsigned __int64 *)&v452 + 1) / v453);
    if ( *((_QWORD *)&v451 + 1) < 3uLL
      || (v23.n64_u64[0] = vcnt_s8(*(int8x8_t *)((char *)&v451 + 8)).n64_u64[0],
          v23.n64_u16[0] = vaddlv_u8(v23),
          v23.n64_u32[0] > 1uLL) )
    {
      n2_3 = sub_C41908(n2_3);
    }
    else
    {
      n2_7 = 1LL << -(char)__clz(n2_3 - 1);
      if ( n2_3 >= 2 )
        n2_3 = n2_7;
    }
    if ( n2_2 <= n2_3 )
      n2_2 = n2_3;
    if ( n2_2 < n2_4 )
LABEL_24:
      sub_527E64(&v451, n2_2);
  }
  v422 = a1;
  i_1 = i;
  if ( i != &v444 )
  {
    do
    {
      v464[0] = 0uLL;
      *(_QWORD *)&v463 = 0LL;
      n208_30 = (__int64 *)&v457;
      n208 = 208LL;
      v462 = 0u;
      v457 = 0u;
      v458 = 0u;
      memset(v459, 0, sizeof(v459));
      v460 = 0u;
      v461 = 0u;
      n208_13 = (long double *)i_1[4];
      HIDWORD(v464[2]) = 0;
      n208_8 = n208_13;
      n208_1 = 208LL;
      if ( sub_C89DD0(270LL, MEMORY[0xE353D0], &n208_30, 1LL, &n208_8, 1LL, 0LL) >= 1 )
      {
        n208_30 = i_1 + 4;
        v31 = sub_528040(&v454, i_1 + 4, &unk_33A939, &n208_30, &n208_8);
        v32 = v458;
        v34 = v459[0];
        v33 = v459[1];
        *(_OWORD *)(v31 + 32) = v457;
        v35 = v461;
        v36 = v462;
        *(_QWORD *)(v31 + 144) = v463;
        *(_OWORD *)(v31 + 112) = v35;
        *(_OWORD *)(v31 + 128) = v36;
        v37 = v460;
        *(_OWORD *)(v31 + 48) = v32;
        *(_OWORD *)(v31 + 64) = v34;
        *(_OWORD *)(v31 + 80) = v33;
        *(_OWORD *)(v31 + 96) = v37;
        v38 = v464[1];
        *(_OWORD *)(v31 + 160) = v464[0];
        *(_OWORD *)(v31 + 176) = v38;
        LODWORD(v38) = DWORD2(v464[2]);
        v39 = HIDWORD(v464[2]);
        *(_QWORD *)(v31 + 192) = *(_QWORD *)&v464[2];
        v40 = v464[3];
        *(_DWORD *)(v31 + 200) = v38;
        *(_QWORD *)&v38 = *(_QWORD *)&v464[4];
        *(_OWORD *)(v31 + 208) = v40;
        LODWORD(v40) = DWORD2(v464[4]);
        *(_DWORD *)(v31 + 204) = v39;
        *(_QWORD *)(v31 + 224) = v38;
        *(_DWORD *)(v31 + 232) = v40;
      }
      i_3 = (_QWORD *)i_1[1];
      if ( i_3 )
      {
        do
        {
          i_2 = i_3;
          i_3 = (_QWORD *)*i_3;
        }
        while ( i_3 );
      }
      else
      {
        do
        {
          i_2 = (_QWORD *)i_1[2];
          v168 = *i_2 == (_QWORD)i_1;
          i_1 = i_2;
        }
        while ( !v168 );
      }
      i_1 = i_2;
    }
    while ( i_2 != &v444 );
  }
  n208_27 = (__int64 *)n208_23;
  n208_28 = (__int64 *)n208_24;
  n208_35 = n208_42;
  if ( n208_23 == n208_24 )
  {
    n208 = 0LL;
    v442 = 0LL;
    n208_29 = n208_23;
    n208_8 = 0LL;
    n208_1 = 0LL;
    v439 = 0LL;
    n208_30 = &n208;
  }
  else
  {
    do
    {
      *(_QWORD *)&v460 = 0LL;
      v465 = 0;
      *(_QWORD *)((char *)v464 + 12) = 0LL;
      memset((char *)&v464[1] + 8, 0, 80);
      v457 = 0u;
      v458 = 0u;
      memset(v459, 0, 28);
      v461 = 0u;
      v462 = 0u;
      n208_14 = *n208_27;
      n208_30 = (__int64 *)&v457;
      n208 = 256LL;
      n208_8 = (long double *)n208_14;
      n208_1 = 256LL;
      if ( sub_C89DD0(270LL, MEMORY[0xE353D0], &n208_30, 1LL, &n208_8, 1LL, 0LL) >= 1 )
      {
        n208_30 = n208_27;
        v46 = sub_52838C(&v451, n208_27, &unk_33A939, &n208_30, &n208_8);
        v47 = v459[0];
        v48 = v459[1];
        *(_QWORD *)(v46 + 96) = v460;
        *(_OWORD *)(v46 + 64) = v47;
        *(_OWORD *)(v46 + 80) = v48;
        v49 = v458;
        *(_OWORD *)(v46 + 32) = v457;
        *(_OWORD *)(v46 + 48) = v49;
        v50 = v462;
        *(_OWORD *)(v46 + 112) = v461;
        *(_OWORD *)(v46 + 128) = v50;
        *(_QWORD *)&v48 = *(_QWORD *)&v464[0];
        v51 = DWORD2(v464[0]);
        *(_OWORD *)(v46 + 144) = v463;
        *(_QWORD *)(v46 + 160) = v48;
        v52 = *(_OWORD *)((char *)v464 + 12);
        *(_DWORD *)(v46 + 168) = v51;
        v53 = *(_OWORD *)((char *)&v464[1] + 12);
        *(_OWORD *)(v46 + 172) = v52;
        *(_OWORD *)(v46 + 188) = v53;
        v54 = *(_OWORD *)((char *)&v464[4] + 12);
        v55 = *(_OWORD *)((char *)&v464[3] + 12);
        *(_OWORD *)(v46 + 248) = *(_OWORD *)((char *)&v464[5] + 8);
        v56 = *(_OWORD *)((char *)&v464[2] + 12);
        *(_OWORD *)(v46 + 236) = v54;
        *(_OWORD *)(v46 + 220) = v55;
        *(_OWORD *)(v46 + 204) = v56;
        *(_DWORD *)(v46 + 272) = v465;
      }
      n208_27 += 2;
    }
    while ( n208_27 != n208_28 );
    n208_31 = (__int64 *)n208_23;
    n208_27 = (__int64 *)n208_24;
    n208 = 0LL;
    v442 = 0LL;
    v439 = 0LL;
    n208_30 = &n208;
    n208_8 = 0LL;
    n208_1 = 0LL;
    if ( n208_23 != n208_24 )
    {
      while ( 1 )
      {
        v58 = n208_31[1];
        if ( *((_QWORD *)&v454 + 1) )
        {
          v59.n64_u64[0] = vcnt_s8(*(int8x8_t *)((char *)&v454 + 8)).n64_u64[0];
          v59.n64_u16[0] = vaddlv_u8(v59);
          if ( v59.n64_u32[0] > 1uLL )
          {
            v60 = n208_31[1];
            if ( v58 >= *((_QWORD *)&v454 + 1) )
              v60 = v58 % *((_QWORD *)&v454 + 1);
          }
          else
          {
            v60 = (*((_QWORD *)&v454 + 1) - 1LL) & v58;
          }
          v61 = *(float **)(v454 + 8 * v60);
          if ( v61 )
          {
            v61 = *(float **)v61;
            if ( v61 )
            {
              if ( v59.n64_u32[0] < 2uLL )
              {
                while ( 1 )
                {
                  v63 = *((_QWORD *)v61 + 1);
                  if ( v63 == v58 )
                  {
                    if ( *((_QWORD *)v61 + 2) == v58 )
                      goto LABEL_79;
                  }
                  else if ( (v63 & (*((_QWORD *)&v454 + 1) - 1LL)) != v60 )
                  {
                    goto LABEL_78;
                  }
                  v61 = *(float **)v61;
                  if ( !v61 )
                    goto LABEL_79;
                }
              }
              do
              {
                v62 = *((_QWORD *)v61 + 1);
                if ( v62 == v58 )
                {
                  if ( *((_QWORD *)v61 + 2) == v58 )
                    break;
                }
                else
                {
                  if ( v62 >= *((_QWORD *)&v454 + 1) )
                    v62 %= *((_QWORD *)&v454 + 1);
                  if ( v62 != v60 )
                    goto LABEL_78;
                }
                v61 = *(float **)v61;
              }
              while ( v61 );
            }
          }
        }
        else
        {
LABEL_78:
          v61 = 0LL;
        }
LABEL_79:
        if ( !*((_QWORD *)&v451 + 1) )
          goto LABEL_57;
        v64 = *n208_31;
        v65.n64_u64[0] = vcnt_s8(*(int8x8_t *)((char *)&v451 + 8)).n64_u64[0];
        v65.n64_u16[0] = vaddlv_u8(v65);
        if ( v65.n64_u32[0] > 1uLL )
        {
          v66 = *n208_31;
          if ( v64 >= *((_QWORD *)&v451 + 1) )
            v66 = v64 % *((_QWORD *)&v451 + 1);
        }
        else
        {
          v66 = (*((_QWORD *)&v451 + 1) - 1LL) & v64;
        }
        v67 = *(float ***)(v451 + 8 * v66);
        if ( !v67 )
          goto LABEL_57;
        v68 = *v67;
        if ( !*v67 )
          goto LABEL_57;
        if ( v65.n64_u32[0] < 2uLL )
        {
          while ( 1 )
          {
            v70 = *((_QWORD *)v68 + 1);
            if ( v70 == v64 )
            {
              if ( *((_QWORD *)v68 + 2) == v64 )
                goto LABEL_100;
            }
            else if ( (v70 & (*((_QWORD *)&v451 + 1) - 1LL)) != v66 )
            {
              goto LABEL_57;
            }
            v68 = *(float **)v68;
            if ( !v68 )
              goto LABEL_57;
          }
        }
        while ( 1 )
        {
          v69 = *((_QWORD *)v68 + 1);
          if ( v69 == v64 )
            break;
          if ( v69 >= *((_QWORD *)&v451 + 1) )
            v69 %= *((_QWORD *)&v451 + 1);
          if ( v69 != v66 )
            goto LABEL_57;
LABEL_89:
          v68 = *(float **)v68;
          if ( !v68 )
            goto LABEL_57;
        }
        if ( *((_QWORD *)v68 + 2) != v64 )
          goto LABEL_89;
LABEL_100:
        if ( !v61 )
          goto LABEL_57;
        v71 = v61[55];
        v72 = v61[54];
        v73 = v61[58] * -2.0;
        v74 = v61[57] * -2.0;
        v75 = v61[56] * -2.0;
        v77 = v61[52];
        v76 = v61[53];
        v78 = (float)(v71 * v71) + -0.5;
        v79 = v61[46];
        v81 = v61[44];
        v80 = v61[45];
        v82 = v61[47];
        v83 = -(float)((float)((float)(v77 * v74) - (float)(v76 * v75)) * v71);
        v84 = -(float)((float)((float)(v76 * v73) - (float)(v72 * v74)) * v71);
        v85 = (float)((float)(v74 * v76) + (float)(v77 * v75)) + (float)(v72 * v73);
        v86 = (float)(v74 * v78) - (float)((float)((float)(v72 * v75) - (float)(v77 * v73)) * v71);
        v87 = v84 + (float)(v75 * v78);
        v88 = (float)(v71 * v81) - (float)(v82 * v77);
        v89 = v86 + (float)(v76 * v85);
        v90 = (float)((float)(v71 * v80) - (float)(v82 * v76)) - (float)(v79 * v77);
        v91 = (float)(v83 + (float)(v73 * v78)) + (float)(v72 * v85);
        v92 = v87 + (float)(v77 * v85);
        v93 = v68[41] + v68[41];
        v94 = (float)((float)(v77 * v81) + (float)(v82 * v71)) + (float)(v80 * v76);
        v95 = (float)((float)((float)(v71 * v79) - (float)(v82 * v72)) - (float)(v81 * v76)) + (float)(v77 * v80);
        v96 = v88 - (float)(v80 * v72);
        v97 = v89 + v89;
        v98 = v90 + (float)(v72 * v81);
        v99 = v91 + v91;
        v100 = v92 + v92;
        v101 = v68[42] + v68[42];
        v102 = v94 + (float)(v79 * v72);
        v103 = v96 + (float)(v76 * v79);
        v104 = v68[40] + v68[40];
        v105 = (float)(v82 * v82) + -0.5;
        v106 = (float)(v102 * v102) + -0.5;
        v107 = (float)(v98 * v93) + (float)(v103 * v104);
        v108 = (float)(v95 * v104) - (float)(v103 * v101);
        v109 = v82 * (float)((float)(v80 * v99) - (float)(v79 * v97));
        v110 = (float)(v103 * v93) - (float)(v98 * v104);
        v111 = v82 * (float)((float)(v79 * (float)(v92 + v92)) - (float)(v81 * v99));
        v112 = v82 * (float)((float)(v81 * v97) - (float)(v80 * v100));
        v113 = (float)(v102 * (float)((float)(v98 * v101) - (float)(v95 * v93))) + (float)(v104 * v106);
        v114 = (float)(v80 * v97) + (float)(v81 * v100);
        v115 = v68[36];
        v116 = v68[37];
        v117 = v109 + (float)(v100 * v105);
        v118 = v111 + (float)(v97 * v105);
        v119 = v112 + (float)(v99 * v105);
        v121 = v68[38];
        v120 = v68[39];
        v122 = v114 + (float)(v79 * v99);
        v123 = (float)(v102 * v108) + (float)(v93 * v106);
        v124 = (float)(v102 * v110) + (float)(v101 * v106);
        v125 = v107 + (float)(v95 * v101);
        v126.n64_u64[0] = a2[1];
        v127 = (float)(v61[48] + (float)(v117 + (float)(v81 * v122))) + (float)(v113 + (float)(v103 * v125));
        v128 = (float)(v61[49] + (float)(v118 + (float)(v80 * v122))) + (float)(v123 + (float)(v98 * v125));
        v129 = (float)(v61[50] + (float)(v119 + (float)(v79 * v122))) + (float)(v124 + (float)(v95 * v125));
        v130 = (float)((float)((float)(v102 * v120) - (float)(v103 * v115)) - (float)(v98 * v116)) - (float)(v95 * v121);
        v131 = (float)((float)((float)(v103 * v120) + (float)(v102 * v115)) + (float)(v98 * v121)) - (float)(v116 * v95);
        v132 = (float)((float)((float)(v98 * v120) + (float)(v102 * v116)) + (float)(v95 * v115)) - (float)(v121 * v103);
        v133 = (float)((float)((float)(v95 * v120) + (float)(v102 * v121)) + (float)(v103 * v116)) - (float)(v115 * v98);
        if ( v126.n64_u64[0] )
        {
          v134 = v64 ^ (2 * v58);
          v135.n64_u64[0] = vcnt_s8(v126).n64_u64[0];
          v135.n64_u16[0] = vaddlv_u8(v135);
          if ( v135.n64_u32[0] > 1uLL )
          {
            v136 = v64 ^ (2 * v58);
            if ( v134 >= v126.n64_u64[0] )
              v136 = v134 % v126.n64_u64[0];
          }
          else
          {
            v136 = (v126.n64_u64[0] - 1) & v134;
          }
          v137 = *(float ***)(*a2 + 8 * v136);
          if ( v137 )
          {
            v138 = *v137;
            if ( v138 )
            {
              if ( v135.n64_u32[0] < 2uLL )
              {
                v139 = v126.n64_u64[0] - 1;
                while ( 1 )
                {
                  v141 = *((_QWORD *)v138 + 1);
                  if ( v141 == v134 )
                  {
                    if ( *((_QWORD *)v138 + 2) == v64 && *((_QWORD *)v138 + 3) == v58 )
                      goto LABEL_123;
                  }
                  else if ( (v141 & v139) != v136 )
                  {
                    goto LABEL_129;
                  }
                  v138 = *(float **)v138;
                  if ( !v138 )
                    goto LABEL_129;
                }
              }
              do
              {
                v140 = *((_QWORD *)v138 + 1);
                if ( v140 == v134 )
                {
                  if ( *((_QWORD *)v138 + 2) == v64 && *((_QWORD *)v138 + 3) == v58 )
                  {
LABEL_123:
                    v142 = fabsf(
                             (float)((float)((float)(v132 * v138[9]) + (float)(v138[8] * v131))
                                   + (float)(v138[10] * v133))
                           + (float)(v138[11] * v130));
                    if ( (float)((float)((float)((float)(v138[13] - v128) * (float)(v138[13] - v128))
                                       + (float)((float)(v138[12] - v127) * (float)(v138[12] - v127)))
                               + (float)((float)(v138[14] - v129) * (float)(v138[14] - v129))) > 0.0001
                      || v142 < 0.99 )
                    {
                      sub_5286DC(v422, n208_31);
                      sub_527AFC(a4, n208_31, n208_31);
                    }
                    break;
                  }
                }
                else
                {
                  if ( v140 >= v126.n64_u64[0] )
                    v140 %= v126.n64_u64[0];
                  if ( v140 != v136 )
                    break;
                }
                v138 = *(float **)v138;
              }
              while ( v138 );
            }
          }
        }
LABEL_129:
        *(_QWORD *)&v457 = n208_31;
        v144 = (float *)sub_528840(a2, n208_31, &unk_33A939, &v457, v435);
        v144[8] = v131;
        v144[9] = v132;
        v144[10] = v133;
        v144[11] = v130;
        v144[12] = v127;
        v144[13] = v128;
        v144[14] = v129;
        v145.n64_u64[0] = n0xE35E60_1[1];
        if ( !v145.n64_u64[0] )
          goto LABEL_153;
        v146 = *n208_31;
        v147 = n208_31[1];
        v149.n64_u64[0] = vcnt_s8(v145).n64_u64[0];
        v148 = *n208_31 ^ (2 * v147);
        v149.n64_u16[0] = vaddlv_u8(v149);
        if ( v149.n64_u32[0] > 1uLL )
        {
          v150 = *n208_31 ^ (2 * v147);
          if ( v148 >= v145.n64_u64[0] )
            v150 = v148 % v145.n64_u64[0];
        }
        else
        {
          v150 = (v145.n64_u64[0] - 1) & v148;
        }
        v151 = *(_QWORD **)(*n0xE35E60_1 + 8 * v150);
        if ( !v151 || (v152 = (_QWORD *)*v151) == 0LL )
        {
LABEL_153:
          v156 = *((_QWORD *)v68 + 28);
          goto LABEL_154;
        }
        if ( v149.n64_u32[0] < 2uLL )
        {
          v153 = v145.n64_u64[0] - 1;
          while ( 1 )
          {
            v155 = v152[1];
            if ( v155 == v148 )
            {
              if ( v152[2] == v146 && v152[3] == v147 )
                goto LABEL_151;
            }
            else if ( (v155 & v153) != v150 )
            {
              goto LABEL_153;
            }
            v152 = (_QWORD *)*v152;
            if ( !v152 )
              goto LABEL_153;
          }
        }
        while ( 2 )
        {
          v154 = v152[1];
          if ( v154 != v148 )
          {
            if ( v154 >= v145.n64_u64[0] )
              v154 %= v145.n64_u64[0];
            if ( v154 != v150 )
              goto LABEL_153;
LABEL_139:
            v152 = (_QWORD *)*v152;
            if ( !v152 )
              goto LABEL_153;
            continue;
          }
          break;
        }
        if ( v152[2] != v146 || v152[3] != v147 )
          goto LABEL_139;
LABEL_151:
        v156 = *((_QWORD *)v68 + 28);
        if ( v152[4] != v156 )
        {
          sub_5286DC(v422, n208_31);
          n0xE35E60 = n0xE35E60_1;
          sub_527AFC(a4, n208_31, n208_31);
          goto LABEL_155;
        }
LABEL_154:
        n0xE35E60 = n0xE35E60_1;
LABEL_155:
        *(_QWORD *)&v457 = n208_31;
        *(_QWORD *)(sub_528D64(n0xE35E60) + 32) = v156;
LABEL_57:
        n208_31 += 2;
        if ( n208_31 == n208_27 )
        {
          n208_29 = n208_23;
          n208_27 = (__int64 *)n208_24;
          goto LABEL_159;
        }
      }
    }
    n208_29 = n208_24;
  }
LABEL_159:
  StatusReg_1 = StatusReg;
  v159 = (__int64 **)sub_475D40(v435, n208_29, n208_27, &v457);
  v160 = (_QWORD *)a2[2];
  if ( v160 )
  {
LABEL_162:
    v161 = (_QWORD *)v436[0];
    if ( !v436[0] )
      goto LABEL_198;
    v163 = v160[2];
    v162 = v160[3];
    v164 = v436;
    while ( 1 )
    {
      v166 = v161[4];
      v167 = v161;
      v20 = v166 >= v163;
      v168 = v166 == v163;
      v169 = v164;
      if ( v20 )
        v170 = 1;
      else
        v170 = -1;
      if ( !v168 )
        goto LABEL_175;
      v171 = v161[5];
      if ( v171 < v162 )
        break;
      v170 = 1;
      if ( v171 == v162 )
        goto LABEL_174;
LABEL_175:
      v164 = v161;
      if ( v170 < 0 )
        v164 = v169;
      v165 = (unsigned __int8)v170 & 0x80;
      v161 = *(_QWORD **)((char *)v161 + (v165 >> 4));
      if ( !v161 )
      {
        if ( v164 == v436 )
          goto LABEL_198;
        if ( v165 )
          v172 = v169;
        else
          v172 = v167;
        v173 = v172[4];
        v174 = v163 == v173;
        if ( v163 >= v173 )
          v175 = 1;
        else
          v175 = -1;
        if ( v174 )
        {
          if ( v165 )
            v167 = v169;
          v176 = v167[5];
          v177 = v162 == v176;
          if ( v162 >= v176 )
            v178 = 1;
          else
            v178 = -1;
          if ( v177 )
            v175 = 0;
          else
            v175 = v178;
        }
        v179 = v175 < 0 ? v436 : v164;
        if ( v436 == v179 )
        {
LABEL_198:
          v180 = (_QWORD *)*v160;
          sub_52928C(&v457, a2);
          v159 = (__int64 **)v457;
          *(_QWORD *)&v457 = 0LL;
          if ( v159 )
            v159 = (__int64 **)sub_C83B3C(v159, 64LL);
          v160 = v180;
          if ( !v180 )
            goto LABEL_201;
          goto LABEL_162;
        }
        v160 = (_QWORD *)*v160;
        if ( !v160 )
          goto LABEL_201;
        goto LABEL_162;
      }
    }
    v170 = -1;
    if ( v171 != v162 )
      goto LABEL_175;
LABEL_174:
    v170 = 0;
    goto LABEL_175;
  }
LABEL_201:
  v181 = (_QWORD *)n0xE35E60_1[2];
  if ( !v181 )
    goto LABEL_243;
  do
  {
LABEL_204:
    v182 = (_QWORD *)v436[0];
    if ( !v436[0] )
      goto LABEL_240;
    v184 = v181[2];
    v183 = v181[3];
    v185 = v436;
    do
    {
      v187 = v182[4];
      v188 = v182;
      v20 = v187 >= v184;
      v189 = v187 == v184;
      v190 = v185;
      if ( v20 )
        v191 = 1;
      else
        v191 = -1;
      if ( v189 )
      {
        v192 = v182[5];
        if ( v192 >= v183 )
        {
          v191 = 1;
          if ( v192 != v183 )
            goto LABEL_217;
LABEL_216:
          v191 = 0;
          goto LABEL_217;
        }
        v191 = -1;
        if ( v192 == v183 )
          goto LABEL_216;
      }
LABEL_217:
      v185 = v182;
      if ( v191 < 0 )
        v185 = v190;
      v186 = (unsigned __int8)v191 & 0x80;
      v182 = *(_QWORD **)((char *)v182 + (v186 >> 4));
    }
    while ( v182 );
    if ( v185 != v436 )
    {
      if ( v186 )
        v193 = v190;
      else
        v193 = v188;
      v194 = v193[4];
      v195 = v184 == v194;
      if ( v184 >= v194 )
        v196 = 1;
      else
        v196 = -1;
      if ( v195 )
      {
        if ( v186 )
          v188 = v190;
        v197 = v188[5];
        v198 = v183 == v197;
        if ( v183 >= v197 )
          v199 = 1;
        else
          v199 = -1;
        if ( v198 )
          v196 = 0;
        else
          v196 = v199;
      }
      v200 = v196 < 0 ? v436 : v185;
      if ( v436 != v200 )
      {
        v181 = (_QWORD *)*v181;
        if ( !v181 )
          break;
        goto LABEL_204;
      }
    }
LABEL_240:
    v201 = (_QWORD *)*v181;
    sub_5293C0(&v457, n0xE35E60_1);
    v159 = (__int64 **)v457;
    *(_QWORD *)&v457 = 0LL;
    if ( v159 )
      v159 = (__int64 **)sub_C83B3C(v159, 40LL);
    v181 = v201;
  }
  while ( v201 );
LABEL_243:
  v433 = 0LL;
  v434 = 0LL;
  v202 = (__int64 *)a2[2];
  v432 = &v433;
  if ( v202 )
  {
    while ( 1 )
    {
      v233 = v433;
      v234 = (__int64 *)&v433;
      v235 = (__int64 *)&v433;
      if ( v433 )
        break;
LABEL_314:
      v241 = sub_C83A84(48LL);
      v242 = *((_OWORD *)v202 + 1);
      *(_QWORD *)v241 = 0LL;
      *(_QWORD *)(v241 + 8) = 0LL;
      *(_QWORD *)(v241 + 16) = v235;
      *(_OWORD *)(v241 + 32) = v242;
      *v234 = v241;
      if ( *v432 )
        v432 = (__int64 **)*v432;
      v159 = (__int64 **)sub_4E4750(v433);
      ++v434;
LABEL_297:
      v202 = (__int64 *)*v202;
      if ( !v202 )
        goto LABEL_244;
    }
    v236 = v202[2];
    v237 = v202[3];
    while ( 1 )
    {
      v235 = v233;
      v238 = v233[4];
      if ( v236 == v238 )
      {
        v239 = v235[5];
        if ( v237 >= v239 )
        {
          if ( v239 >= v237 )
          {
            v240 = 1;
            if ( v239 != v237 )
              goto LABEL_311;
          }
          else
          {
            v240 = -1;
            if ( v239 != v237 )
            {
LABEL_311:
              if ( (v240 & 0x80) == 0 )
                goto LABEL_297;
              goto LABEL_312;
            }
          }
          v240 = 0;
          goto LABEL_311;
        }
LABEL_300:
        v233 = (__int64 *)*v235;
        v234 = v235;
        if ( !*v235 )
          goto LABEL_314;
      }
      else
      {
        if ( v236 < v238 )
          goto LABEL_300;
        if ( v238 >= v236 )
          goto LABEL_297;
LABEL_312:
        v233 = (__int64 *)v235[1];
        if ( !v233 )
        {
          v234 = v235 + 1;
          goto LABEL_314;
        }
      }
    }
  }
LABEL_244:
  v203 = v422 + 1;
  v204 = *v422;
  if ( *v422 != (__int64 *)(v422 + 1) )
  {
    n208_32 = n208_30;
    do
    {
      v206 = v433;
      v207 = v204[4];
      if ( !v433 )
        goto LABEL_281;
      v208 = v204[5];
      v209 = &v433;
      do
      {
        v211 = v206[4];
        v212 = v206;
        v20 = v211 >= v207;
        v213 = v211 == v207;
        v214 = v209;
        if ( v20 )
          v215 = 1;
        else
          v215 = -1;
        if ( v213 )
        {
          v216 = v206[5];
          if ( v216 >= v208 )
          {
            v215 = 1;
            if ( v216 != v208 )
              goto LABEL_260;
LABEL_259:
            v215 = 0;
            goto LABEL_260;
          }
          v215 = -1;
          if ( v216 == v208 )
            goto LABEL_259;
        }
LABEL_260:
        v209 = (__int64 **)v206;
        if ( v215 < 0 )
          v209 = v214;
        v210 = (unsigned __int8)v215 & 0x80;
        v206 = *(__int64 **)((char *)v206 + (v210 >> 4));
      }
      while ( v206 );
      if ( v209 == &v433 )
        goto LABEL_281;
      if ( v210 )
        v217 = v214;
      else
        v217 = v212;
      v218 = v217[4];
      v219 = v218 == v207;
      if ( v218 <= v207 )
        v220 = 1;
      else
        v220 = -1;
      if ( v219 )
      {
        if ( v210 )
          v221 = v214;
        else
          v221 = v212;
        v222 = v221[5];
        v223 = v222 == v208;
        if ( v222 <= v208 )
          v224 = 1;
        else
          v224 = -1;
        if ( v223 )
          v220 = 0;
        else
          v220 = v224;
      }
      if ( v220 < 0 )
      {
LABEL_281:
        v159 = (__int64 **)sub_4E4494(&n208_30, n208_32, &v457, &n208_7, v204 + 4);
        n208_34 = *v159;
        v226 = (__int64 *)v159;
        if ( *v159 )
        {
          n208_33 = (__int64 *)n208_34[1];
          if ( !n208_33 )
            goto LABEL_289;
          do
          {
LABEL_287:
            n208_32 = n208_33;
            n208_33 = (__int64 *)*n208_33;
          }
          while ( n208_33 );
        }
        else
        {
          n208_43 = sub_C83A84(48LL);
          v229 = *((_OWORD *)v204 + 2);
          v230 = v457;
          n208_34 = (__int64 *)n208_43;
          *(_QWORD *)n208_43 = 0LL;
          *(_QWORD *)(n208_43 + 8) = 0LL;
          *(_OWORD *)(n208_43 + 32) = v229;
          *(_QWORD *)(n208_43 + 16) = v230;
          *v226 = n208_43;
          if ( *n208_30 )
            n208_30 = (__int64 *)*n208_30;
          v159 = (__int64 **)sub_4E4750(n208);
          ++v442;
          n208_33 = (__int64 *)n208_34[1];
          if ( n208_33 )
            goto LABEL_287;
          do
          {
LABEL_289:
            n208_32 = (__int64 *)n208_34[2];
            v168 = *n208_32 == (_QWORD)n208_34;
            n208_34 = n208_32;
          }
          while ( !v168 );
        }
      }
      v231 = (__int64 *)v204[1];
      if ( v231 )
      {
        do
        {
          v232 = (__int64 **)v231;
          v231 = (__int64 *)*v231;
        }
        while ( v231 );
      }
      else
      {
        do
        {
          v232 = (__int64 **)v204[2];
          v168 = *v232 == v204;
          v204 = (__int64 *)v232;
        }
        while ( !v168 );
      }
      v204 = (__int64 *)v232;
    }
    while ( v232 != v203 );
  }
  v243 = (__int64 *)v432;
  n208_15 = n208_35;
  *(_QWORD *)&v457 = &n208_8;
  if ( v432 != &v433 )
  {
LABEL_319:
    v245 = *v203;
    v246 = v243[4];
    if ( !*v203 )
      goto LABEL_346;
    v247 = v243[5];
    v159 = v422 + 1;
    while ( 1 )
    {
      v248 = v245[4];
      if ( v248 >= v246 )
        v249 = 1;
      else
        v249 = -1;
      if ( v248 != v246 )
        goto LABEL_331;
      v250 = v245[5];
      if ( v250 < v247 )
        break;
      v249 = 1;
      if ( v250 == v247 )
        goto LABEL_330;
LABEL_331:
      v251 = (__int64 **)v245;
      if ( v249 < 0 )
        v251 = v159;
      v159 = v251;
      v245 = *(__int64 **)((char *)v245 + ((unsigned __int64)((unsigned __int8)v249 & 0x80) >> 4));
      if ( !v245 )
      {
        if ( v251 == v203 )
          goto LABEL_346;
        v252 = (unsigned __int64)v251[4];
        v253 = v252 == v246;
        if ( v252 <= v246 )
          v254 = 1;
        else
          v254 = -1;
        if ( v253 )
        {
          v255 = (unsigned __int64)v251[5];
          v256 = v255 == v247;
          if ( v255 <= v247 )
            v257 = 1;
          else
            v257 = -1;
          if ( v256 )
            v254 = 0;
          else
            v254 = v257;
        }
        if ( v254 < 0 )
LABEL_346:
          v159 = (__int64 **)sub_4E4904(&v457, v243 + 4);
        v258 = (__int64 *)v243[1];
        if ( v258 )
        {
          do
          {
            v259 = (__int64 **)v258;
            v258 = (__int64 *)*v258;
          }
          while ( v258 );
        }
        else
        {
          do
          {
            v259 = (__int64 **)v243[2];
            v168 = *v259 == v243;
            v243 = (__int64 *)v259;
          }
          while ( !v168 );
        }
        v243 = (__int64 *)v259;
        if ( v259 == &v433 )
          goto LABEL_352;
        goto LABEL_319;
      }
    }
    v249 = -1;
    if ( v250 != v247 )
      goto LABEL_331;
LABEL_330:
    v249 = 0;
    goto LABEL_331;
  }
LABEL_352:
  n208_36 = n208_30;
  if ( n208_30 != &n208 )
  {
    do
    {
      sub_5286DC(v422, n208_36 + 4);
      v159 = (__int64 **)sub_527AFC(a4, n208_36 + 4, n208_36 + 4);
      n208_44 = (__int64 *)n208_36[1];
      if ( n208_44 )
      {
        do
        {
          n208_37 = n208_44;
          n208_44 = (__int64 *)*n208_44;
        }
        while ( n208_44 );
      }
      else
      {
        do
        {
          n208_37 = (__int64 *)n208_36[2];
          v168 = *n208_37 == (_QWORD)n208_36;
          n208_36 = n208_37;
        }
        while ( !v168 );
      }
      n208_36 = n208_37;
    }
    while ( n208_37 != &n208 );
  }
  j_1 = n208_8;
  for ( j = n208_1; j_1 != (long double *)j; ++j_1 )
    v159 = (__int64 **)sub_527AFC(v422, j_1, j_1);
  v263 = atomic_load((unsigned __int8 *)0xE35600);
  if ( (v263 & 1) == 0 )
    goto LABEL_746;
LABEL_356:
  n208_19 = (long double *)sub_C417D4(v159);
  n999999999_1 = (char *)n208_19 - MEMORY[0xE355F8];
  if ( (__int64)n208_19 - MEMORY[0xE355F8] >= 1000000000 )
  {
    n208_19 = (long double *)sub_C417D4(n208_19);
    MEMORY[0xE355F8] = n208_19;
  }
  n208_3 = n208_8;
  n208_2 = (long double *)n208_1;
  v269 = v434;
  *(_QWORD *)n208_15 = 0LL;
  *((_QWORD *)n208_15 + 1) = 0LL;
  *((_QWORD *)n208_15 + 2) = 0LL;
  n208_7 = 0LL;
  n208_4 = 0LL;
  v270 = v269 + n208_2 - n208_3;
  n208_5 = 0LL;
  v427 = 0LL;
  v428 = 0LL;
  v426 = &v427;
  if ( !v270 )
  {
    n208_12 = 0LL;
    n999999999 = (__int64)n999999999_1;
    if ( n208_3 == n208_2 )
      goto LABEL_389;
    while ( 1 )
    {
LABEL_372:
      n208_15 = (char *)n208_5;
      if ( n208_12 < n208_5 )
      {
        v265 = *n208_3;
        *n208_12++ = *n208_3;
      }
      else
      {
        n208_16 = n208_7;
        v275 = n208_12 - n208_7;
        v276 = v275 + 1;
        if ( (unsigned __int64)(v275 + 1) >> 60 )
        {
          if ( *(_QWORD *)(StatusReg_1 + 40) != v466 )
            goto LABEL_761;
          n208_19 = (long double *)sub_4E4368(&n208_7);
LABEL_740:
          if ( *(_QWORD *)(StatusReg_1 + 40) != v466 )
            goto LABEL_761;
          n208_19 = (long double *)sub_4E4320(v265);
LABEL_742:
          if ( *(_QWORD *)(StatusReg_1 + 40) != v466 )
            goto LABEL_761;
          n208_19 = (long double *)sub_4E4368(&n208_7);
LABEL_744:
          if ( *(_QWORD *)(StatusReg_1 + 40) != v466 )
            goto LABEL_761;
          sub_4E4320(v265);
LABEL_746:
          v159 = (__int64 **)sub_C6980C(0xE35600uLL);
          if ( (_DWORD)v159 )
          {
            MEMORY[0xE35E08] = 1065353216;
            MEMORY[0xE35DE8] = 0u;
            MEMORY[0xE35DF8] = 0u;
            sub_C89D30(sub_475E60);
            v159 = (__int64 **)sub_C6993C(0xE35600uLL);
          }
          goto LABEL_356;
        }
        if ( ((char *)n208_5 - (char *)n208_7) >> 3 > v276 )
          v276 = ((char *)n208_5 - (char *)n208_7) >> 3;
        if ( (unsigned __int64)((char *)n208_5 - (char *)n208_7) >= 0x7FFFFFFFFFFFFFF0LL )
          v277 = 0xFFFFFFFFFFFFFFFLL;
        else
          v277 = v276;
        if ( v277 )
        {
          if ( v277 >> 60 )
            goto LABEL_740;
          n208_19 = (long double *)sub_C83A84(16 * v277);
          n208_18 = &n208_19[v275];
          v265 = *n208_3;
          n208_17 = n208_18;
          *n208_18 = *n208_3;
          if ( n208_12 != n208_16 )
          {
            do
            {
LABEL_384:
              v265 = *--n208_12;
              *--n208_17 = v265;
            }
            while ( n208_12 != n208_16 );
            n208_16 = n208_7;
            n208_15 = (char *)n208_5;
            n208_12 = n208_18 + 1;
            n208_7 = n208_17;
            n208_4 = n208_18 + 1;
            n208_5 = &n208_19[v277];
            if ( !n208_16 )
              goto LABEL_371;
LABEL_388:
            n208_19 = (long double *)sub_C83B3C(n208_16, n208_15 - (char *)n208_16);
            goto LABEL_371;
          }
        }
        else
        {
          n208_19 = 0LL;
          n208_18 = (long double *)(16 * v275);
          v265 = *n208_3;
          n208_17 = n208_18;
          *n208_18 = *n208_3;
          if ( n208_12 != n208_16 )
            goto LABEL_384;
        }
        n208_12 = n208_18 + 1;
        n208_7 = n208_17;
        n208_4 = n208_18 + 1;
        n208_5 = &n208_19[v277];
        if ( n208_16 )
          goto LABEL_388;
      }
LABEL_371:
      ++n208_3;
      n208_4 = n208_12;
      if ( n208_3 == n208_2 )
        goto LABEL_389;
    }
  }
  if ( v270 >> 60 )
  {
    if ( *(_QWORD *)(StatusReg_1 + 40) != v466 )
      goto LABEL_761;
    n208_19 = (long double *)sub_4E4368(&n208_7);
LABEL_750:
    if ( *(_QWORD *)(StatusReg_1 + 40) == v466 )
    {
      n208_19 = (long double *)sub_4E4368(&n208_7);
      goto LABEL_752;
    }
LABEL_761:
    v415 = sub_C89D80(n208_19);
    return (long double *)sub_475D40(v415, v416, v417, v418);
  }
  n208_19 = (long double *)sub_C83A84(16 * v270);
  n208_12 = n208_19;
  n208_7 = n208_19;
  n208_4 = n208_19;
  n208_5 = &n208_19[v270];
  n999999999 = (__int64)n999999999_1;
  if ( n208_3 != n208_2 )
    goto LABEL_372;
LABEL_389:
  v280 = (long double *)v432;
  if ( v432 == &v433 )
    goto LABEL_454;
  while ( 2 )
  {
    v281 = *(_QWORD **)(a4 + 8);
    if ( !v281 )
      goto LABEL_449;
    v282 = *((_QWORD *)v280 + 4);
    v283 = *((_QWORD *)v280 + 5);
    while ( 2 )
    {
      v284 = v281[4];
      if ( v282 != v284 )
      {
        if ( v282 >= v284 )
        {
          if ( v284 >= v282 )
            goto LABEL_407;
LABEL_406:
          ++v281;
        }
LABEL_394:
        v281 = (_QWORD *)*v281;
        if ( !v281 )
          goto LABEL_449;
        continue;
      }
      break;
    }
    v285 = v281[5];
    if ( v283 < v285 )
      goto LABEL_394;
    if ( v285 >= v283 )
    {
      v286 = 1;
      if ( v285 != v283 )
        goto LABEL_405;
      goto LABEL_404;
    }
    v286 = -1;
    if ( v285 == v283 )
LABEL_404:
      v286 = 0;
LABEL_405:
    if ( v286 < 0 )
      goto LABEL_406;
LABEL_407:
    if ( MEMORY[0xE35DF0] )
    {
      v287 = v282 ^ (2 * v283);
      *(int8x8_t *)&v265 = vcnt_s8(MEMORY[0xE35DF0]);
      LOWORD(v265) = vaddlv_u8(*(uint8x8_t *)&v265);
      if ( LODWORD(v265) > 1uLL )
      {
        v288 = v282 ^ (2 * v283);
        if ( v287 >= MEMORY[0xE35DF0] )
          v288 = v287 % MEMORY[0xE35DF0];
      }
      else
      {
        v288 = (MEMORY[0xE35DF0] - 1LL) & v287;
      }
      v289 = *(_QWORD **)(MEMORY[0xE35DE8] + 8 * v288);
      if ( v289 )
      {
        v290 = (_QWORD *)*v289;
        if ( v290 )
        {
          if ( LODWORD(v265) < 2uLL )
          {
            while ( 1 )
            {
              v292 = v290[1];
              if ( v287 == v292 )
              {
                if ( v290[2] == v282 && v290[3] == v283 )
                  goto LABEL_449;
              }
              else if ( (v292 & (MEMORY[0xE35DF0] - 1LL)) != v288 )
              {
                goto LABEL_430;
              }
              v290 = (_QWORD *)*v290;
              if ( !v290 )
                goto LABEL_430;
            }
          }
          do
          {
            v291 = v290[1];
            if ( v287 == v291 )
            {
              if ( v290[2] == v282 && v290[3] == v283 )
                goto LABEL_449;
            }
            else
            {
              if ( v291 >= MEMORY[0xE35DF0] )
                v291 %= MEMORY[0xE35DF0];
              if ( v291 != v288 )
                break;
            }
            v290 = (_QWORD *)*v290;
          }
          while ( v290 );
        }
      }
    }
LABEL_430:
    n208_15 = (char *)n208_5;
    if ( n208_12 < n208_5 )
    {
      v265 = v280[2];
      *n208_12++ = v265;
      goto LABEL_448;
    }
    n208_20 = n208_7;
    v294 = n208_12 - n208_7;
    v295 = v294 + 1;
    if ( (unsigned __int64)(v294 + 1) >> 60 )
      goto LABEL_742;
    if ( ((char *)n208_5 - (char *)n208_7) >> 3 > v295 )
      v295 = ((char *)n208_5 - (char *)n208_7) >> 3;
    if ( (unsigned __int64)((char *)n208_5 - (char *)n208_7) >= 0x7FFFFFFFFFFFFFF0LL )
      v296 = 0xFFFFFFFFFFFFFFFLL;
    else
      v296 = v295;
    if ( !v296 )
    {
      n208_19 = 0LL;
      n208_38 = (long double *)(16 * v294);
      v265 = v280[2];
      n208_21 = n208_38;
      *n208_38 = v265;
      if ( n208_12 == n208_20 )
        goto LABEL_446;
      goto LABEL_443;
    }
    if ( v296 >> 60 )
      goto LABEL_744;
    n208_19 = (long double *)sub_C83A84(16 * v296);
    n208_38 = &n208_19[v294];
    v265 = v280[2];
    n208_21 = n208_38;
    *n208_38 = v265;
    if ( n208_12 == n208_20 )
    {
LABEL_446:
      n208_12 = n208_38 + 1;
      n208_7 = n208_21;
      n208_4 = n208_38 + 1;
      n208_5 = &n208_19[v296];
      if ( n208_20 )
        goto LABEL_447;
      goto LABEL_448;
    }
    do
    {
LABEL_443:
      v265 = *--n208_12;
      *--n208_21 = v265;
    }
    while ( n208_12 != n208_20 );
    n208_20 = n208_7;
    n208_15 = (char *)n208_5;
    n208_12 = n208_38 + 1;
    n208_7 = n208_21;
    n208_4 = n208_38 + 1;
    n208_5 = &n208_19[v296];
    if ( n208_20 )
LABEL_447:
      n208_19 = (long double *)sub_C83B3C(n208_20, n208_15 - (char *)n208_20);
LABEL_448:
    n208_4 = n208_12;
LABEL_449:
    v299 = (long double *)*((_QWORD *)v280 + 1);
    if ( v299 )
    {
      do
      {
        v300 = v299;
        v299 = *(long double **)v299;
      }
      while ( v299 );
    }
    else
    {
      do
      {
        v300 = (long double *)*((_QWORD *)v280 + 2);
        v168 = *(_QWORD *)v300 == (_QWORD)v280;
        v280 = v300;
      }
      while ( !v168 );
    }
    v280 = v300;
    if ( v300 != (long double *)&v433 )
      continue;
    break;
  }
LABEL_454:
  if ( n999999999 <= 999999999 )
    goto LABEL_545;
  v301 = (__int64 *)v432;
  if ( v432 == &v433 )
    goto LABEL_545;
  while ( 2 )
  {
    if ( !MEMORY[0xE35DF0] )
      goto LABEL_539;
    v302 = v301[4];
    v303 = v301[5];
    v304 = (long double *)(v301 + 4);
    v306.n64_u64[0] = vcnt_s8(MEMORY[0xE35DF0]).n64_u64[0];
    v305 = v302 ^ (2 * v303);
    v306.n64_u16[0] = vaddlv_u8(v306);
    if ( v306.n64_u32[0] > 1uLL )
    {
      v307 = v302 ^ (2 * v303);
      if ( v305 >= MEMORY[0xE35DF0] )
        v307 = v305 % MEMORY[0xE35DF0];
    }
    else
    {
      v307 = (MEMORY[0xE35DF0] - 1LL) & v305;
    }
    v308 = *(__int64 ***)(MEMORY[0xE35DE8] + 8 * v307);
    if ( !v308 )
      goto LABEL_539;
    v309 = *v308;
    if ( !*v308 )
      goto LABEL_539;
    if ( v306.n64_u32[0] < 2uLL )
    {
      while ( 1 )
      {
        v311 = v309[1];
        if ( v311 == v305 )
        {
          if ( v309[2] == v302 && v309[3] == v303 )
            goto LABEL_480;
        }
        else if ( (v311 & (MEMORY[0xE35DF0] - 1LL)) != v307 )
        {
          goto LABEL_539;
        }
        v309 = (__int64 *)*v309;
        if ( !v309 )
          goto LABEL_539;
      }
    }
    while ( 2 )
    {
      v310 = v309[1];
      if ( v310 != v305 )
      {
        if ( v310 >= MEMORY[0xE35DF0] )
          v310 %= MEMORY[0xE35DF0];
        if ( v310 != v307 )
          goto LABEL_539;
        goto LABEL_468;
      }
      if ( v309[2] != v302 || v309[3] != v303 )
      {
LABEL_468:
        v309 = (__int64 *)*v309;
        if ( !v309 )
          goto LABEL_539;
        continue;
      }
      break;
    }
LABEL_480:
    n3 = *((_DWORD *)v309 + 40);
    if ( n3 == 5 )
    {
      n8748 = v309[5] - v309[4];
      if ( n8748 == 6192 )
      {
        if ( v309[8] - v309[7] != 12288 )
          goto LABEL_539;
      }
      else if ( n8748 == 25632 )
      {
        if ( v309[8] - v309[7] != 41280 )
          goto LABEL_539;
      }
      else if ( n8748 != 8748 || v309[8] - v309[7] != 16224 )
      {
        goto LABEL_539;
      }
      if ( *((_BYTE *)v309 + 80) != 10 )
        goto LABEL_539;
    }
    else if ( n3 != 3 || v309[5] - v309[4] != 96 || v309[8] - v309[7] != 144 || *((_BYTE *)v309 + 80) != 11 )
    {
      goto LABEL_539;
    }
    sub_527AFC(a4, v301 + 4, v301 + 4);
    sub_5286DC(v422, v301 + 4);
    n208_19 = (long double *)sub_5294F4(&v457, 0xE35DE8uLL, v309);
    v315 = (_QWORD *)v457;
    *(_QWORD *)&v457 = 0LL;
    if ( v315 )
    {
      if ( (unsigned __int8)v458 == 1 )
      {
        v316 = v315[7];
        if ( v316 )
        {
          v317 = v315[9];
          v315[8] = v316;
          sub_C83B3C(v316, v317 - v316);
        }
        v318 = v315[4];
        if ( v318 )
        {
          v319 = v315[6];
          v315[5] = v318;
          sub_C83B3C(v318, v319 - v318);
        }
      }
      n208_19 = (long double *)sub_C83B3C(v315, 200LL);
    }
    n208_3 = n208_4;
    n208_9 = (char *)n208_5;
    if ( n208_4 < n208_5 )
    {
      n208_11 = n208_4 + 1;
      *n208_4 = *v304;
      goto LABEL_519;
    }
    n208_6 = n208_7;
    v323 = n208_4 - n208_7;
    v324 = v323 + 1;
    if ( (unsigned __int64)(v323 + 1) >> 60 )
      goto LABEL_750;
    if ( ((char *)n208_5 - (char *)n208_7) >> 3 > v324 )
      v324 = ((char *)n208_5 - (char *)n208_7) >> 3;
    if ( (unsigned __int64)((char *)n208_5 - (char *)n208_7) >= 0x7FFFFFFFFFFFFFF0LL )
      v325 = 0xFFFFFFFFFFFFFFFLL;
    else
      v325 = v324;
    if ( v325 )
    {
      if ( !(v325 >> 60) )
      {
        v326 = sub_C83A84(16 * v325);
        n208_22 = (long double *)(v326 + 16 * v323);
        n208_10 = n208_22;
        *n208_22 = *v304;
        if ( n208_3 == n208_6 )
          goto LABEL_517;
        goto LABEL_515;
      }
LABEL_752:
      if ( *(_QWORD *)(StatusReg_1 + 40) == v466 )
      {
        v414 = sub_4E4320(v314);
        *((_QWORD *)n208_35 + 1) = n208_3;
        sub_47BA2C(&v457);
        sub_527AB4(&v426, v427);
        if ( n208_7 )
        {
          n208_4 = n208_7;
          sub_C83B3C(n208_7, (char *)n208_5 - (char *)n208_7);
        }
        sub_47B728(n208_35);
        sub_527AB4(&v432, v433);
        sub_527AB4(v435, v436[0]);
        if ( n208_8 )
        {
          n208_1 = (__int64)n208_8;
          sub_C83B3C(n208_8, v439 - (_QWORD)n208_8);
        }
        sub_527AB4(&n208_30, n208);
        sub_47BCB8(&v451);
        sub_47BD10(&v454);
        sub_527C40(&i, v444);
        n208_19 = (long double *)n208_23;
        if ( n208_23 )
        {
          n208_24 = n208_23;
          n208_19 = (long double *)sub_C83B3C(n208_23, v448 - (_QWORD)n208_23);
        }
        if ( *(_QWORD *)(StatusReg_1 + 40) == v466 )
          n208_19 = (long double *)sub_C85E3C(v414);
      }
      goto LABEL_761;
    }
    v326 = 0LL;
    n208_22 = (long double *)(16 * v323);
    n208_10 = n208_22;
    *n208_22 = *v304;
    if ( n208_3 == n208_6 )
      goto LABEL_517;
    do
    {
LABEL_515:
      v329 = *((_OWORD *)n208_3-- - 1);
      *((_OWORD *)n208_10-- - 1) = v329;
    }
    while ( n208_3 != n208_6 );
    n208_6 = n208_7;
    n208_9 = (char *)n208_5;
LABEL_517:
    n208_11 = n208_22 + 1;
    n208_7 = n208_10;
    n208_4 = n208_22 + 1;
    n208_5 = (long double *)(v326 + 16 * v325);
    if ( n208_6 )
      sub_C83B3C(n208_6, n208_9 - (char *)n208_6);
LABEL_519:
    v330 = (__int64 *)&v427;
    v331 = v427;
    n208_4 = n208_11;
    v332 = (__int64 *)&v427;
    if ( !v427 )
      goto LABEL_536;
    v333 = v301[4];
    v334 = v301[5];
    while ( 2 )
    {
      while ( 2 )
      {
        v330 = v331;
        v335 = v331[4];
        if ( v333 == v335 )
        {
          v336 = v330[5];
          if ( v334 < v336 )
            goto LABEL_521;
          if ( v336 >= v334 )
          {
            v337 = 1;
            if ( v336 != v334 )
              goto LABEL_533;
          }
          else
          {
            v337 = -1;
            if ( v336 != v334 )
              goto LABEL_533;
          }
          v337 = 0;
          goto LABEL_533;
        }
        if ( v333 < v335 )
        {
LABEL_521:
          v331 = (__int64 *)*v330;
          v332 = v330;
          if ( !*v330 )
            goto LABEL_536;
          continue;
        }
        break;
      }
      if ( v335 >= v333 )
        v337 = 1;
      else
        v337 = -1;
LABEL_533:
      if ( (v337 & 0x80) == 0 )
        goto LABEL_539;
      v331 = (__int64 *)v330[1];
      if ( v331 )
        continue;
      break;
    }
    v332 = v330 + 1;
LABEL_536:
    v338 = sub_C83A84(48LL);
    v339 = *(_OWORD *)v304;
    *(_QWORD *)v338 = 0LL;
    *(_QWORD *)(v338 + 8) = 0LL;
    *(_QWORD *)(v338 + 16) = v330;
    *(_OWORD *)(v338 + 32) = v339;
    *v332 = v338;
    if ( *v426 )
      v426 = (__int64 **)*v426;
    sub_4E4750(v427);
    ++v428;
LABEL_539:
    v340 = (__int64 *)v301[1];
    if ( v340 )
    {
      do
      {
        v341 = (__int64 **)v340;
        v340 = (__int64 *)*v340;
      }
      while ( v340 );
    }
    else
    {
      do
      {
        v341 = (__int64 **)v301[2];
        v168 = *v341 == v301;
        v301 = (__int64 *)v341;
      }
      while ( !v168 );
    }
    v301 = (__int64 *)v341;
    if ( v341 != &v433 )
      continue;
    break;
  }
  n208_12 = n208_4;
LABEL_545:
  if ( n208_7 == n208_12 )
    goto LABEL_604;
  sub_475EFC(&v457, &n208_7);
  v342 = *((_QWORD *)&v457 + 1);
  v343 = v457;
  if ( (_QWORD)v457 == *((_QWORD *)&v457 + 1) )
    goto LABEL_601;
  while ( 2 )
  {
    if ( *(_DWORD *)(v343 + 128) == 5 )
    {
      n516 = 0xAAAAAAAAAAAAAAABLL * ((__int64)(*(_QWORD *)(v343 + 8) - *(_QWORD *)v343) >> 2);
      if ( n516 != 1837 )
      {
        if ( n516 == 729 )
        {
          if ( *(_QWORD *)(v343 + 32) - *(_QWORD *)(v343 + 24) != 16224LL )
            goto LABEL_563;
        }
        else if ( n516 != 516 || *(_QWORD *)(v343 + 32) - *(_QWORD *)(v343 + 24) != 12288LL )
        {
          goto LABEL_563;
        }
        if ( *(_BYTE *)(v343 + 48) != 8 )
          goto LABEL_563;
LABEL_562:
        sub_527AFC(a4, v343 + 88, v343 + 88);
        sub_5286DC(v422, v343 + 88);
        sub_52CBC4(a2, v343 + 88);
        sub_52CD1C(n0xE35E60_1, v343 + 88);
        sub_52CE74(0xE35DE8uLL, v343 + 88);
        goto LABEL_550;
      }
      if ( *(_QWORD *)(v343 + 32) - *(_QWORD *)(v343 + 24) == 39312LL && *(_BYTE *)(v343 + 48) == 11 )
        goto LABEL_562;
    }
LABEL_563:
    v450 = (_QWORD *)(v343 + 88);
    v346 = sub_52D00C(0xE35DE8uLL, v343 + 88, &unk_33A939, &v450, &v449);
    if ( v346 + 32 != v343 )
    {
      sub_4E4A28();
      sub_4E4F2C(v346 + 56);
    }
    v347 = *(_OWORD *)(v343 + 64);
    n208_39 = n208_35;
    *(_OWORD *)(v346 + 80) = *(_OWORD *)(v343 + 48);
    *(_OWORD *)(v346 + 96) = v347;
    v350 = *(_OWORD *)(v343 + 96);
    v349 = *(_OWORD *)(v343 + 112);
    v351 = *(_OWORD *)(v343 + 80);
    *(_DWORD *)(v346 + 160) = *(_DWORD *)(v343 + 128);
    v352 = v427;
    *(_OWORD *)(v346 + 128) = v350;
    *(_OWORD *)(v346 + 144) = v349;
    *(_OWORD *)(v346 + 112) = v351;
    *(_OWORD *)(v346 + 164) = *(_OWORD *)(v343 + 132);
    *(_QWORD *)(v346 + 180) = *(_QWORD *)(v343 + 148);
    *(_DWORD *)(v346 + 188) = *(_DWORD *)(v343 + 156);
    *(_QWORD *)(v346 + 192) = *(_QWORD *)(v343 + 160);
    if ( !v352 )
    {
LABEL_581:
      v358 = *((_QWORD *)n208_35 + 1);
      if ( v358 < *((_QWORD *)n208_35 + 2) )
        goto LABEL_548;
      goto LABEL_582;
    }
    v353 = *(_QWORD *)(v343 + 88);
    v354 = *(_QWORD *)(v343 + 96);
    while ( 2 )
    {
      v356 = v352[4];
      if ( v353 != v356 )
      {
        if ( v353 >= v356 )
        {
          if ( v356 >= v353 )
            v355 = 1;
          else
            v355 = -1;
          goto LABEL_568;
        }
LABEL_570:
        v352 = (__int64 *)*v352;
        if ( !v352 )
          goto LABEL_581;
        continue;
      }
      break;
    }
    v357 = v352[5];
    if ( v354 < v357 )
      goto LABEL_570;
    if ( v357 >= v354 )
    {
      v355 = 1;
      if ( v357 == v354 )
        goto LABEL_580;
    }
    else
    {
      v355 = -1;
      if ( v357 == v354 )
LABEL_580:
        v355 = 0;
    }
LABEL_568:
    if ( v355 < 0 )
    {
      ++v352;
      goto LABEL_570;
    }
    n3_1 = *(_DWORD *)(v343 + 128);
    if ( n3_1 != 5 )
    {
      if ( n3_1 != 3
        || *(_QWORD *)(v343 + 8) - *(_QWORD *)v343 != 96LL
        || *(_QWORD *)(v343 + 32) - *(_QWORD *)(v343 + 24) != 144LL
        || *(_BYTE *)(v343 + 48) != 11 )
      {
        goto LABEL_550;
      }
LABEL_598:
      sub_527AFC(v422, v343 + 88, v343 + 88);
      n208_39 = n208_35;
      v358 = *((_QWORD *)n208_35 + 1);
      if ( v358 < *((_QWORD *)n208_35 + 2) )
      {
LABEL_548:
        sub_47B7CC(*((_QWORD *)n208_35 + 1), v343);
        v344 = v358 + 168;
LABEL_549:
        *((_QWORD *)n208_39 + 1) = v344;
        goto LABEL_550;
      }
LABEL_582:
      v344 = sub_4E5090(n208_39, v343);
      n208_39 = n208_35;
      goto LABEL_549;
    }
    n6192 = *(_QWORD *)(v343 + 8) - *(_QWORD *)v343;
    if ( n6192 == 6192 )
    {
      if ( *(_QWORD *)(v343 + 32) - *(_QWORD *)(v343 + 24) != 12288LL )
        goto LABEL_550;
      goto LABEL_597;
    }
    if ( n6192 == 25632 )
    {
      if ( *(_QWORD *)(v343 + 32) - *(_QWORD *)(v343 + 24) != 41280LL )
        goto LABEL_550;
      goto LABEL_597;
    }
    if ( n6192 == 8748 && *(_QWORD *)(v343 + 32) - *(_QWORD *)(v343 + 24) == 16224LL )
    {
LABEL_597:
      if ( *(_BYTE *)(v343 + 48) != 10 )
        goto LABEL_550;
      goto LABEL_598;
    }
LABEL_550:
    v343 += 168LL;
    if ( v343 != v342 )
      continue;
    break;
  }
  v343 = v457;
LABEL_601:
  if ( v343 )
  {
    v361 = *((_QWORD *)&v457 + 1);
    if ( *((_QWORD *)&v457 + 1) != v343 )
    {
      do
      {
        v391 = *(_QWORD *)(v361 - 144);
        if ( v391 )
        {
          v392 = *(_QWORD *)(v361 - 128);
          *(_QWORD *)(v361 - 136) = v391;
          sub_C83B3C(v391, v392 - v391);
        }
        v393 = v361 - 168;
        v394 = *(_QWORD *)(v361 - 168);
        if ( v394 )
        {
          v395 = *(_QWORD *)(v361 - 152);
          *(_QWORD *)(v361 - 160) = v394;
          sub_C83B3C(v394, v395 - v394);
        }
        v361 -= 168LL;
      }
      while ( v393 != v343 );
    }
    *((_QWORD *)&v457 + 1) = v343;
    sub_C83B3C(v343, v458 - v343);
  }
LABEL_604:
  v362 = (__int64 *)v432;
  if ( v432 != &v433 )
  {
LABEL_607:
    v363 = *(_QWORD **)(a4 + 8);
    if ( !v363 )
      goto LABEL_687;
    v364 = v362[4];
    v365 = v362[5];
    while ( 1 )
    {
      v366 = v363[4];
      if ( v364 == v366 )
      {
        v367 = v363[5];
        if ( v365 >= v367 )
        {
          if ( v367 >= v365 )
          {
            v368 = 1;
            if ( v367 != v365 )
              goto LABEL_620;
          }
          else
          {
            v368 = -1;
            if ( v367 != v365 )
            {
LABEL_620:
              if ( (v368 & 0x80) == 0 )
              {
LABEL_622:
                if ( !MEMORY[0xE35DF0] )
                  goto LABEL_687;
                v369 = v364 ^ (2 * v365);
                v370.n64_u64[0] = vcnt_s8(MEMORY[0xE35DF0]).n64_u64[0];
                v370.n64_u16[0] = vaddlv_u8(v370);
                if ( v370.n64_u32[0] > 1uLL )
                {
                  v371 = v364 ^ (2 * v365);
                  if ( v369 >= MEMORY[0xE35DF0] )
                    v371 = v369 % MEMORY[0xE35DF0];
                }
                else
                {
                  v371 = (MEMORY[0xE35DF0] - 1LL) & v369;
                }
                v372 = *(_QWORD **)(MEMORY[0xE35DE8] + 8 * v371);
                if ( !v372 )
                  goto LABEL_687;
                v373 = (_QWORD *)*v372;
                if ( !*v372 )
                  goto LABEL_687;
                v374 = MEMORY[0xE35DF0] - 1LL;
                if ( v370.n64_u32[0] < 2uLL )
                {
                  while ( 1 )
                  {
                    v375 = v373[1];
                    if ( v369 == v375 )
                    {
                      if ( v373[2] == v364 && v373[3] == v365 )
                        goto LABEL_636;
                    }
                    else if ( (v375 & v374) != v371 )
                    {
                      goto LABEL_687;
                    }
                    v373 = (_QWORD *)*v373;
                    if ( !v373 )
                      goto LABEL_687;
                  }
                }
                while ( 2 )
                {
                  v377 = v373[1];
                  if ( v369 != v377 )
                  {
                    if ( v377 >= MEMORY[0xE35DF0] )
                      v377 %= MEMORY[0xE35DF0];
                    if ( v377 != v371 )
                      goto LABEL_687;
LABEL_639:
                    v373 = (_QWORD *)*v373;
                    if ( !v373 )
                      goto LABEL_687;
                    continue;
                  }
                  break;
                }
                if ( v373[2] != v364 || v373[3] != v365 )
                  goto LABEL_639;
LABEL_636:
                if ( v370.n64_u32[0] > 1uLL )
                {
                  v376 = v364 ^ (2 * v365);
                  if ( v369 >= MEMORY[0xE35DF0] )
                    v376 = v369 % MEMORY[0xE35DF0];
                }
                else
                {
                  v376 = v374 & v369;
                }
                v378 = *(__int64 ***)(MEMORY[0xE35DE8] + 8 * v376);
                if ( !v378 )
                  goto LABEL_687;
                v379 = *v378;
                if ( !v379 )
                  goto LABEL_687;
                if ( v370.n64_u32[0] < 2uLL )
                {
                  while ( 1 )
                  {
                    v380 = v379[1];
                    if ( v380 == v369 )
                    {
                      if ( v379[2] == v364 && v379[3] == v365 )
                        goto LABEL_657;
                    }
                    else if ( (v380 & v374) != v376 )
                    {
                      goto LABEL_687;
                    }
                    v379 = (__int64 *)*v379;
                    if ( !v379 )
                      goto LABEL_687;
                  }
                }
                while ( 2 )
                {
                  v382 = v379[1];
                  if ( v382 != v369 )
                  {
                    if ( v382 >= MEMORY[0xE35DF0] )
                      v382 %= MEMORY[0xE35DF0];
                    if ( v382 != v376 )
                      goto LABEL_687;
LABEL_664:
                    v379 = (__int64 *)*v379;
                    if ( !v379 )
                      goto LABEL_687;
                    continue;
                  }
                  break;
                }
                if ( v379[2] != v364 || v379[3] != v365 )
                  goto LABEL_664;
LABEL_657:
                n5 = *((_DWORD *)v379 + 40);
                if ( n5 == 5 )
                {
                  n8748_1 = v379[5] - v379[4];
                  if ( n8748_1 == 6192 )
                  {
                    if ( v379[8] - v379[7] != 12288 )
                      goto LABEL_680;
                  }
                  else
                  {
                    if ( n8748_1 != 25632 )
                    {
                      if ( n8748_1 != 8748 || v379[8] - v379[7] != 16224 )
                        goto LABEL_680;
                      goto LABEL_679;
                    }
                    if ( v379[8] - v379[7] != 41280 )
                    {
LABEL_680:
                      sub_47B7CC(&v457, v379 + 4);
                      v450 = v362 + 4;
                      v384 = sub_528840(a2, v362 + 4, &unk_33A939, &v450, &v449);
                      *(_OWORD *)((char *)v464 + 4) = *(_OWORD *)(v384 + 32);
                      *(_QWORD *)((char *)&v464[1] + 4) = *(_QWORD *)(v384 + 48);
                      v386 = *((_QWORD *)n208_35 + 1);
                      v385 = *((_QWORD *)n208_35 + 2);
                      HIDWORD(v464[1]) = *(_DWORD *)(v384 + 56);
                      if ( v386 >= v385 )
                      {
                        v387 = sub_4E5090(n208_35, &v457);
                      }
                      else
                      {
                        sub_47B7CC(v386, &v457);
                        v387 = v386 + 168;
                      }
                      v388 = *((_QWORD *)&v458 + 1);
                      *((_QWORD *)n208_35 + 1) = v387;
                      if ( v388 )
                      {
                        *(_QWORD *)&v459[0] = v388;
                        sub_C83B3C(v388, *((_QWORD *)&v459[0] + 1) - v388);
                      }
                      if ( (_QWORD)v457 )
                      {
                        *((_QWORD *)&v457 + 1) = v457;
                        sub_C83B3C(v457, v458 - v457);
                      }
                      goto LABEL_687;
                    }
                  }
LABEL_679:
                  if ( *((_BYTE *)v379 + 80) == 10 )
                    goto LABEL_687;
                  goto LABEL_680;
                }
                if ( n5 != 3 || v379[5] - v379[4] != 96 || v379[8] - v379[7] != 144 || *((_BYTE *)v379 + 80) != 11 )
                  goto LABEL_680;
LABEL_687:
                v389 = (__int64 *)v362[1];
                if ( v389 )
                {
                  do
                  {
                    v390 = (__int64 **)v389;
                    v389 = (__int64 *)*v389;
                  }
                  while ( v389 );
                }
                else
                {
                  do
                  {
                    v390 = (__int64 **)v362[2];
                    v168 = *v390 == v362;
                    v362 = (__int64 *)v390;
                  }
                  while ( !v168 );
                }
                v362 = (__int64 *)v390;
                if ( v390 == &v433 )
                  break;
                goto LABEL_607;
              }
              goto LABEL_621;
            }
          }
          v368 = 0;
          goto LABEL_620;
        }
      }
      else if ( v364 >= v366 )
      {
        if ( v366 >= v364 )
          goto LABEL_622;
LABEL_621:
        ++v363;
      }
      v363 = (_QWORD *)*v363;
      if ( !v363 )
        goto LABEL_687;
    }
  }
  v396 = *(_QWORD *)n208_35;
  if ( *(_QWORD *)n208_35 != *((_QWORD *)n208_35 + 1) )
  {
    do
    {
      while ( (sub_47BA80(v396) & 1) == 0 )
      {
        v396 += 168LL;
        if ( v396 == *((_QWORD *)n208_35 + 1) )
          goto LABEL_709;
      }
      sub_52CE74(0xE35DE8uLL, v396 + 88);
      sub_4E59DC(&v457, v396 + 168, *((_QWORD *)n208_35 + 1), v396);
      v397 = *((_QWORD *)n208_35 + 1);
      v399 = v398;
      if ( v397 != v398 )
      {
        do
        {
          v400 = *(_QWORD *)(v397 - 144);
          if ( v400 )
          {
            v401 = *(_QWORD *)(v397 - 128);
            *(_QWORD *)(v397 - 136) = v400;
            sub_C83B3C(v400, v401 - v400);
          }
          v402 = v397 - 168;
          v403 = *(_QWORD *)(v397 - 168);
          if ( v403 )
          {
            v404 = *(_QWORD *)(v397 - 152);
            *(_QWORD *)(v397 - 160) = v403;
            sub_C83B3C(v403, v404 - v403);
          }
          v397 -= 168LL;
        }
        while ( v402 != v399 );
      }
      *((_QWORD *)n208_35 + 1) = v399;
    }
    while ( v396 != v399 );
  }
LABEL_709:
  n208_40 = n208_30;
  if ( n208_30 != &n208 )
  {
    do
    {
      sub_52CE74(0xE35DE8uLL, n208_40 + 4);
      n208_45 = (__int64 *)n208_40[1];
      if ( n208_45 )
      {
        do
        {
          n208_41 = n208_45;
          n208_45 = (__int64 *)*n208_45;
        }
        while ( n208_45 );
      }
      else
      {
        do
        {
          n208_41 = (__int64 *)n208_40[2];
          v168 = *n208_41 == (_QWORD)n208_40;
          n208_40 = n208_41;
        }
        while ( !v168 );
      }
      n208_40 = n208_41;
    }
    while ( n208_41 != &n208 );
  }
  sub_527AB4(&v426, v427);
  if ( n208_7 )
  {
    n208_4 = n208_7;
    sub_C83B3C(n208_7, (char *)n208_5 - (char *)n208_7);
  }
  sub_527AB4(&v432, v433);
  sub_527AB4(v435, v436[0]);
  if ( n208_8 )
  {
    n208_1 = (__int64)n208_8;
    sub_C83B3C(n208_8, v439 - (_QWORD)n208_8);
  }
  sub_527AB4(&n208_30, n208);
  v408 = (_QWORD *)v452;
  if ( (_QWORD)v452 )
  {
    do
    {
      v409 = (_QWORD *)*v408;
      sub_C83B3C(v408, 288LL);
      v408 = v409;
    }
    while ( v409 );
  }
  v410 = v451;
  *(_QWORD *)&v451 = 0LL;
  if ( v410 )
    sub_C83B3C(v410, 8LL * *((_QWORD *)&v451 + 1));
  v411 = (_QWORD *)v455;
  if ( (_QWORD)v455 )
  {
    do
    {
      v412 = (_QWORD *)*v411;
      sub_C83B3C(v411, 240LL);
      v411 = v412;
    }
    while ( v412 );
  }
  v413 = v454;
  *(_QWORD *)&v454 = 0LL;
  if ( v413 )
    sub_C83B3C(v413, 8LL * *((_QWORD *)&v454 + 1));
  sub_527C40(&i, v444);
  n208_19 = (long double *)n208_23;
  if ( n208_23 )
  {
    n208_24 = n208_23;
    n208_19 = (long double *)sub_C83B3C(n208_23, v448 - (_QWORD)n208_23);
  }
  if ( *(_QWORD *)(StatusReg_1 + 40) != v466 )
    goto LABEL_761;
  return n208_19;
}
