// SceneRange_collect_481A84 @ 0x481a84
__int64 __usercall sub_481A84@<X0>(
        _QWORD *a1@<X1>,
        _QWORD *a2@<X2>,
        __int64 a3@<X3>,
        _QWORD *n0xE35E60@<X4>,
        _QWORD *a5@<X8>)
{
  _QWORD *v6; // x19
  __int64 *v7; // x20
  unsigned __int64 v8; // x8
  unsigned __int64 n2; // x24
  unsigned __int64 n2_3; // x24
  int8x8_t v11; // x12
  unsigned __int64 v12; // x8
  unsigned __int64 v13; // x9
  unsigned __int64 v14; // x10
  uint8x8_t v15; // d0
  __int64 v16; // x11
  _QWORD *v17; // x13
  _QWORD *v18; // x13
  unsigned __int64 v19; // x12
  unsigned __int64 v20; // x14
  __int64 v21; // x14
  __int64 *v22; // x10
  __int64 *v23; // x22
  __int64 *v24; // x21
  unsigned __int64 v25; // x10
  unsigned __int64 v26; // x11
  char v27; // w10
  __int64 v28; // x0
  __int128 v29; // q0
  _QWORD *v30; // x9
  _QWORD *v31; // x8
  unsigned __int64 v32; // x21
  _QWORD *v33; // x25
  _QWORD *v34; // x22
  _QWORD *v35; // x9
  unsigned __int64 v36; // x9
  _QWORD *v37; // x0
  __int64 *v38; // x10
  __int64 **v39; // x9
  int8x8_t v40; // x20
  bool v41; // cf
  unsigned __int64 n2_5; // x20
  unsigned __int64 n2_4; // x0
  uint8x8_t v44; // d0
  __int64 n2_7; // x8
  unsigned __int64 n2_1; // x0
  unsigned __int64 n2_2; // x0
  uint8x8_t v48; // d0
  __int64 n2_6; // x8
  _QWORD *v50; // x21
  __int64 v51; // x0
  __int128 v52; // q0
  __int128 v53; // q1
  __int128 v54; // q2
  __int128 v55; // q1
  __int128 v56; // q3
  __int128 v57; // q0
  _QWORD *v58; // x9
  _QWORD *v59; // x8
  __int64 **v60; // x19
  __int128 v61; // q0
  __int64 v62; // x0
  __int128 v63; // q0
  __int128 v64; // q1
  __int128 v65; // q0
  __int128 v66; // q2
  __int128 v67; // q1
  __int128 v68; // q2
  int v69; // w8
  __int128 v70; // q0
  __int128 v71; // q2
  __int64 *v72; // x9
  __int64 **v73; // x8
  float *v74; // x26
  __int64 v75; // x0
  float v76; // s0
  float v77; // s1
  float v78; // s11
  float v79; // s14
  float v80; // s9
  float v81; // s12
  float v82; // s13
  float v83; // s15
  float v84; // s8
  float v85; // s10
  float *v86; // x0
  float v87; // s19
  float v88; // s7
  __int64 *v89; // x9
  __int64 **v90; // x8
  _QWORD *v91; // x1
  _QWORD *v92; // x14
  unsigned __int64 v93; // x8
  unsigned __int64 v94; // x10
  _QWORD *v95; // x12
  unsigned __int64 v96; // x13
  unsigned __int64 v97; // x11
  _QWORD *v98; // x9
  bool v99; // zf
  _QWORD *v100; // x11
  char v101; // w13
  unsigned __int64 v102; // x12
  _QWORD *v103; // x14
  unsigned __int64 v104; // x14
  bool v105; // zf
  char v106; // w10
  unsigned __int64 v107; // x9
  bool v108; // zf
  char v109; // w8
  _QWORD *v110; // x8
  _QWORD *v111; // x21
  __int64 v112; // x0
  __int64 *v113; // x20
  __int64 *v114; // x22
  __int64 *v115; // x21
  __int64 *v116; // x10
  unsigned __int64 v117; // x8
  unsigned __int64 v118; // x9
  unsigned __int64 v119; // x10
  unsigned __int64 v120; // x11
  char v121; // w10
  __int64 v122; // x0
  __int128 v123; // q0
  _QWORD *v124; // x24
  _QWORD *v125; // x25
  _QWORD *v126; // x1
  __int64 *v127; // x14
  unsigned __int64 v128; // x9
  unsigned __int64 v129; // x8
  __int64 **v130; // x13
  unsigned __int64 v131; // x12
  unsigned __int64 v132; // x11
  __int64 *v133; // x10
  bool v134; // zf
  __int64 **v135; // x11
  char v136; // w12
  unsigned __int64 v137; // x13
  _QWORD *v138; // x13
  unsigned __int64 v139; // x13
  bool v140; // zf
  char v141; // w9
  _QWORD *v142; // x9
  unsigned __int64 v143; // x9
  bool v144; // zf
  char v145; // w8
  __int64 *v146; // x0
  _QWORD *v147; // x26
  __int64 *v148; // x27
  _QWORD *v149; // x8
  __int64 v150; // x0
  __int128 v151; // q0
  _BYTE *n208_3; // x8
  _QWORD *v153; // x9
  _QWORD *v154; // x8
  __int64 *n208_4; // x27
  _QWORD *v156; // x10
  unsigned __int64 v157; // x8
  unsigned __int64 v158; // x9
  _QWORD *v159; // x0
  unsigned __int64 v160; // x11
  char v161; // w12
  unsigned __int64 v162; // x11
  _QWORD *v163; // x11
  unsigned __int64 v164; // x10
  bool v165; // zf
  char v166; // w10
  unsigned __int64 v167; // x10
  bool v168; // zf
  int8x8_t v169; // x12
  unsigned __int64 v170; // x10
  uint8x8_t v171; // d0
  __int64 v172; // x11
  _QWORD *v173; // x13
  _QWORD *v174; // x13
  unsigned __int64 v175; // x12
  unsigned __int64 v176; // x14
  __int64 v177; // x14
  __int64 *n208_9; // x9
  __int64 **n208_5; // x8
  _OWORD *v180; // x19
  __int64 i_1; // x19
  __int64 i; // x25
  __int128 *j_1; // x20
  __int128 *j; // x24
  _QWORD *v185; // x9
  _OWORD *v186; // x8
  __int64 *v187; // x25
  __int64 v188; // x0
  __int128 v189; // q0
  __int64 v190; // x8
  _QWORD *v191; // x20
  _OWORD *v192; // x8
  _QWORD *v193; // x9
  _QWORD *v194; // x9
  _QWORD *v195; // x8
  unsigned __int64 v196; // x12
  unsigned __int64 v197; // x13
  _QWORD *v198; // x14
  char v199; // w15
  unsigned __int64 v200; // x15
  unsigned __int64 v201; // x16
  _OWORD *v202; // x13
  _OWORD *v203; // x11
  _QWORD *v204; // x12
  _OWORD *v205; // x10
  unsigned __int64 v206; // x9
  unsigned __int64 v207; // x13
  unsigned __int64 v208; // x14
  unsigned __int64 v209; // x15
  char v210; // w14
  __int64 v211; // x20
  __int64 v212; // x21
  __int64 v213; // x3
  __int64 v214; // x1
  __int64 v215; // x22
  __int64 n672; // x19
  unsigned __int64 n4; // x21
  __int64 v218; // x0
  __int64 v219; // x8
  __int64 v220; // x19
  __int64 v221; // x0
  __int64 v222; // x8
  _QWORD *v223; // x0
  _QWORD *v224; // x19
  __int64 v225; // x0
  _QWORD *v226; // x0
  _QWORD *v227; // x19
  __int64 v228; // x0
  __int64 n208_7; // x0
  __int64 p_n208_3; // x0
  __int64 v231; // x1
  __int64 v232; // x2
  unsigned __int64 StatusReg; // [xsp+10h] [xbp-260h]
  float v238; // [xsp+28h] [xbp-248h]
  float v239; // [xsp+2Ch] [xbp-244h]
  float v240; // [xsp+30h] [xbp-240h]
  float v241; // [xsp+34h] [xbp-23Ch]
  float v242; // [xsp+38h] [xbp-238h]
  float v243; // [xsp+3Ch] [xbp-234h]
  _QWORD v244[3]; // [xsp+40h] [xbp-230h] BYREF
  _QWORD *v245; // [xsp+58h] [xbp-218h] BYREF
  _QWORD v246[2]; // [xsp+60h] [xbp-210h] BYREF
  _QWORD p_n208_2[3]; // [xsp+70h] [xbp-200h] BYREF
  _QWORD *v248; // [xsp+88h] [xbp-1E8h] BYREF
  __int64 v249; // [xsp+90h] [xbp-1E0h] BYREF
  __int64 v250; // [xsp+98h] [xbp-1D8h]
  _BYTE *n208_2; // [xsp+A0h] [xbp-1D0h] BYREF
  _BYTE *n208_6; // [xsp+A8h] [xbp-1C8h]
  __int64 v253; // [xsp+B0h] [xbp-1C0h]
  __int64 **n208_1; // [xsp+B8h] [xbp-1B8h] BYREF
  __int64 *v255; // [xsp+C0h] [xbp-1B0h] BYREF
  __int64 v256; // [xsp+C8h] [xbp-1A8h]
  _QWORD *v257; // [xsp+D0h] [xbp-1A0h] BYREF
  _QWORD *v258; // [xsp+D8h] [xbp-198h] BYREF
  __int64 v259; // [xsp+E0h] [xbp-190h]
  _QWORD *v260; // [xsp+E8h] [xbp-188h] BYREF
  _QWORD v261[2]; // [xsp+F0h] [xbp-180h] BYREF
  __int64 **v262; // [xsp+100h] [xbp-170h] BYREF
  __int64 *v263; // [xsp+108h] [xbp-168h] BYREF
  unsigned __int64 v264; // [xsp+110h] [xbp-160h]
  __int64 n208; // [xsp+118h] [xbp-158h] BYREF
  __int64 n208_8; // [xsp+120h] [xbp-150h]
  __int64 v267; // [xsp+128h] [xbp-148h]
  __int128 v268; // [xsp+130h] [xbp-140h] BYREF
  __int128 v269; // [xsp+140h] [xbp-130h]
  float v270; // [xsp+150h] [xbp-120h]
  __int128 v271; // [xsp+160h] [xbp-110h] BYREF
  __int128 v272; // [xsp+170h] [xbp-100h]
  float v273; // [xsp+180h] [xbp-F0h]
  _BYTE p_n208_1[32]; // [xsp+190h] [xbp-E0h] BYREF
  __int128 v275; // [xsp+1B0h] [xbp-C0h]
  _OWORD p_n208[6]; // [xsp+1C0h] [xbp-B0h] BYREF
  __int64 v277; // [xsp+220h] [xbp-50h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v277 = *(_QWORD *)(StatusReg + 40);
  sub_472948(&n208, 7LL);
  v263 = 0LL;
  v264 = 0LL;
  v262 = &v263;
  sub_475D40(&v260, n208, n208_8, p_n208);
  v6 = v260;
  if ( v260 != v261 )
  {
    while ( 1 )
    {
      v11.n64_u64[0] = a1[1];
      v12 = v6[4];
      v13 = v6[5];
      if ( v11.n64_u64[0] )
      {
        v14 = v12 ^ (2 * v13);
        v15.n64_u64[0] = vcnt_s8(v11).n64_u64[0];
        v15.n64_u16[0] = vaddlv_u8(v15);
        if ( v15.n64_u32[0] > 1uLL )
        {
          v16 = v12 ^ (2 * v13);
          if ( v14 >= v11.n64_u64[0] )
            v16 = v14 % v11.n64_u64[0];
        }
        else
        {
          v16 = (v11.n64_u64[0] - 1) & v14;
        }
        v17 = *(_QWORD **)(*a1 + 8 * v16);
        if ( v17 )
        {
          v18 = (_QWORD *)*v17;
          if ( v18 )
          {
            if ( v15.n64_u32[0] < 2uLL )
            {
              v19 = v11.n64_u64[0] - 1;
              while ( 1 )
              {
                v21 = v18[1];
                if ( v21 == v14 )
                {
                  if ( v18[2] == v12 && v18[3] == v13 )
                    goto LABEL_51;
                }
                else if ( (v21 & v19) != v16 )
                {
                  goto LABEL_32;
                }
                v18 = (_QWORD *)*v18;
                if ( !v18 )
                  goto LABEL_32;
              }
            }
            do
            {
              v20 = v18[1];
              if ( v20 == v14 )
              {
                if ( v18[2] == v12 && v18[3] == v13 )
                  goto LABEL_51;
              }
              else
              {
                if ( v20 >= v11.n64_u64[0] )
                  v20 %= v11.n64_u64[0];
                if ( v20 != v16 )
                  break;
              }
              v18 = (_QWORD *)*v18;
            }
            while ( v18 );
          }
        }
      }
LABEL_32:
      v22 = v263;
      v23 = (__int64 *)&v263;
      v24 = (__int64 *)&v263;
      if ( v263 )
        break;
LABEL_48:
      v28 = sub_C83A84(48LL);
      v29 = *((_OWORD *)v6 + 2);
      *(_QWORD *)v28 = 0LL;
      *(_QWORD *)(v28 + 8) = 0LL;
      *(_QWORD *)(v28 + 16) = v24;
      *(_OWORD *)(v28 + 32) = v29;
      *v23 = v28;
      if ( *v262 )
        v262 = (__int64 **)*v262;
      sub_4E4750(v263);
      ++v264;
LABEL_51:
      v30 = (_QWORD *)v6[1];
      if ( v30 )
      {
        do
        {
          v31 = v30;
          v30 = (_QWORD *)*v30;
        }
        while ( v30 );
      }
      else
      {
        do
        {
          v31 = (_QWORD *)v6[2];
          v99 = *v31 == (_QWORD)v6;
          v6 = v31;
        }
        while ( !v99 );
      }
      v6 = v31;
      if ( v31 == v261 )
        goto LABEL_2;
    }
    while ( 1 )
    {
      v24 = v22;
      v25 = v22[4];
      if ( v12 == v25 )
      {
        v26 = v24[5];
        if ( v13 >= v26 )
        {
          if ( v26 >= v13 )
          {
            v27 = 1;
            if ( v26 != v13 )
              goto LABEL_45;
          }
          else
          {
            v27 = -1;
            if ( v26 != v13 )
            {
LABEL_45:
              if ( (v27 & 0x80) == 0 )
                goto LABEL_51;
              goto LABEL_46;
            }
          }
          v27 = 0;
          goto LABEL_45;
        }
LABEL_34:
        v22 = (__int64 *)*v24;
        v23 = v24;
        if ( !*v24 )
          goto LABEL_48;
      }
      else
      {
        if ( v12 < v25 )
          goto LABEL_34;
        if ( v25 >= v12 )
          goto LABEL_51;
LABEL_46:
        v22 = (__int64 *)v24[1];
        if ( !v22 )
        {
          v23 = v24 + 1;
          goto LABEL_48;
        }
      }
    }
  }
LABEL_2:
  v7 = (__int64 *)v262;
  v258 = 0LL;
  v259 = 0LL;
  v8 = 0LL;
  v257 = &v258;
  if ( v262 != &v263 )
  {
    do
    {
      v32 = v7[5];
      v33 = &v258;
      v34 = &v258;
      if ( v258 )
      {
        v35 = v258;
        while ( 1 )
        {
          while ( 1 )
          {
            v34 = v35;
            v36 = v35[4];
            if ( v32 >= v36 )
              break;
            v35 = (_QWORD *)*v34;
            v33 = v34;
            if ( !*v34 )
              goto LABEL_64;
          }
          if ( v36 >= v32 )
            break;
          v35 = (_QWORD *)v34[1];
          if ( !v35 )
          {
            v33 = v34 + 1;
            goto LABEL_64;
          }
        }
      }
      else
      {
LABEL_64:
        v37 = (_QWORD *)sub_C83A84(40LL);
        v37[4] = v32;
        *v37 = 0LL;
        v37[1] = 0LL;
        v37[2] = v34;
        *v33 = v37;
        if ( *v257 )
          v257 = (_QWORD *)*v257;
        sub_4E4750(v258);
        v8 = ++v259;
      }
      v38 = (__int64 *)v7[1];
      if ( v38 )
      {
        do
        {
          v39 = (__int64 **)v38;
          v38 = (__int64 *)*v38;
        }
        while ( v38 );
      }
      else
      {
        do
        {
          v39 = (__int64 **)v7[2];
          v99 = *v39 == v7;
          v7 = (__int64 *)v39;
        }
        while ( !v99 );
      }
      v7 = (__int64 *)v39;
    }
    while ( v39 != &v263 );
  }
  v273 = 1.0;
  v270 = 1.0;
  n2 = (unsigned __int64)(float)v8;
  v268 = 0u;
  v269 = 0u;
  v271 = 0u;
  v272 = 0u;
  if ( n2 == 1 )
  {
    n2 = 2LL;
LABEL_5:
    sub_527C88(&v271, n2);
    goto LABEL_6;
  }
  if ( (n2 & (n2 - 1)) != 0 )
  {
    n2_1 = sub_C41908(n2);
    v40.n64_u64[0] = *(_QWORD *)((unsigned __int64)&v271 + 8);
    n2 = n2_1;
    v41 = n2_1 >= *((_QWORD *)&v271 + 1);
    if ( n2_1 > *((_QWORD *)&v271 + 1) )
      goto LABEL_5;
  }
  else
  {
    v40.n64_u64[0] = 0LL;
    v41 = 1;
    if ( n2 )
      goto LABEL_5;
  }
  if ( !v41 )
  {
    n2_2 = vcvtps_u32_f32((float)*((unsigned __int64 *)&v272 + 1) / v273);
    if ( v40.n64_u64[0] < 3
      || (v48.n64_u64[0] = vcnt_s8(v40).n64_u64[0], v48.n64_u16[0] = vaddlv_u8(v48), v48.n64_u32[0] > 1uLL) )
    {
      n2_2 = sub_C41908(n2_2);
    }
    else
    {
      n2_6 = 1LL << -(char)__clz(n2_2 - 1);
      if ( n2_2 >= 2 )
        n2_2 = n2_6;
    }
    if ( n2 <= n2_2 )
      n2 = n2_2;
    if ( n2 < v40.n64_u64[0] )
      goto LABEL_5;
  }
LABEL_6:
  n2_3 = vcvtps_u32_f32((float)v264 / v270);
  if ( n2_3 == 1 )
  {
    n2_3 = 2LL;
  }
  else if ( (n2_3 & (n2_3 - 1)) != 0 )
  {
    n2_3 = sub_C41908(n2_3);
  }
  n2_5 = *((_QWORD *)&v268 + 1);
  if ( n2_3 > *((_QWORD *)&v268 + 1) )
    goto LABEL_78;
  if ( n2_3 < *((_QWORD *)&v268 + 1) )
  {
    n2_4 = vcvtps_u32_f32((float)*((unsigned __int64 *)&v269 + 1) / v270);
    if ( *((_QWORD *)&v268 + 1) < 3uLL
      || (v44.n64_u64[0] = vcnt_s8(*(int8x8_t *)((char *)&v268 + 8)).n64_u64[0],
          v44.n64_u16[0] = vaddlv_u8(v44),
          v44.n64_u32[0] > 1uLL) )
    {
      n2_4 = sub_C41908(n2_4);
    }
    else
    {
      n2_7 = 1LL << -(char)__clz(n2_4 - 1);
      if ( n2_4 >= 2 )
        n2_4 = n2_7;
    }
    if ( n2_3 <= n2_4 )
      n2_3 = n2_4;
    if ( n2_3 < n2_5 )
LABEL_78:
      sub_527E64(&v268, n2_3);
  }
  v50 = v257;
  if ( v257 != &v258 )
  {
    do
    {
      *(_QWORD *)&p_n208_1[8] = 0LL;
      *(_QWORD *)&p_n208_1[16] = 0LL;
      n208_1 = (__int64 **)(v50 + 4);
      memset(p_n208, 0, sizeof(p_n208));
      v51 = sub_528040(&v271, v50 + 4, &unk_33A939, &n208_1, &n208_2);
      v52 = p_n208[2];
      v53 = p_n208[3];
      *(_QWORD *)(v51 + 136) = 0LL;
      *(_QWORD *)(v51 + 144) = 0LL;
      *(_QWORD *)(v51 + 128) = 0LL;
      *(_DWORD *)(v51 + 204) = 0;
      *(_OWORD *)(v51 + 64) = v52;
      *(_OWORD *)(v51 + 80) = v53;
      v54 = p_n208[1];
      v55 = p_n208[4];
      v56 = p_n208[5];
      *(_OWORD *)(v51 + 32) = p_n208[0];
      *(_OWORD *)(v51 + 48) = v54;
      v57 = *(_OWORD *)&p_n208_1[8];
      *(_OWORD *)(v51 + 96) = v55;
      *(_OWORD *)(v51 + 112) = v56;
      *(_OWORD *)(v51 + 160) = v57;
      v58 = (_QWORD *)v50[1];
      if ( v58 )
      {
        do
        {
          v59 = v58;
          v58 = (_QWORD *)*v58;
        }
        while ( v58 );
      }
      else
      {
        do
        {
          v59 = (_QWORD *)v50[2];
          v99 = *v59 == (_QWORD)v50;
          v50 = v59;
        }
        while ( !v99 );
      }
      v50 = v59;
    }
    while ( v59 != &v258 );
  }
  v60 = v262;
  if ( v262 != &v263 )
  {
    v61 = 0uLL;
    do
    {
      *(_OWORD *)p_n208_1 = v61;
      *(_OWORD *)&p_n208_1[16] = v61;
      v275 = v61;
      *(_OWORD *)((char *)p_n208 + 4) = v61;
      *(_OWORD *)((char *)&p_n208[1] + 4) = v61;
      *(_OWORD *)((char *)&p_n208[2] + 4) = v61;
      *(_OWORD *)((char *)&p_n208[3] + 4) = v61;
      *(_OWORD *)((char *)&p_n208[4] + 4) = v61;
      n208_1 = v60 + 4;
      v62 = sub_52838C(&v268, v60 + 4, &unk_33A939, &n208_1, &n208_2);
      v63 = *(_OWORD *)p_n208_1;
      v64 = *(_OWORD *)&p_n208_1[16];
      *(_QWORD *)(v62 + 80) = 0LL;
      *(_DWORD *)(v62 + 88) = 0;
      *(_QWORD *)(v62 + 96) = 0LL;
      *(_OWORD *)(v62 + 32) = v63;
      *(_OWORD *)(v62 + 48) = v64;
      v65 = v275;
      v66 = p_n208[0];
      *(_QWORD *)(v62 + 172) = 0LL;
      *(_DWORD *)(v62 + 272) = 0;
      *(_OWORD *)(v62 + 180) = v66;
      v67 = p_n208[1];
      v68 = p_n208[2];
      *(_OWORD *)(v62 + 64) = v65;
      v69 = p_n208[5];
      *(_OWORD *)(v62 + 212) = v68;
      v70 = p_n208[3];
      v71 = p_n208[4];
      *(_DWORD *)(v62 + 260) = v69;
      *(_OWORD *)(v62 + 196) = v67;
      *(_OWORD *)(v62 + 228) = v70;
      v61 = 0uLL;
      *(_OWORD *)(v62 + 244) = v71;
      *(_OWORD *)(v62 + 112) = 0u;
      *(_OWORD *)(v62 + 128) = 0u;
      v72 = v60[1];
      if ( v72 )
      {
        do
        {
          v73 = (__int64 **)v72;
          v72 = (__int64 *)*v72;
        }
        while ( v72 );
      }
      else
      {
        do
        {
          v73 = (__int64 **)v60[2];
          v99 = *v73 == (__int64 *)v60;
          v60 = v73;
        }
        while ( !v99 );
      }
      v60 = v73;
    }
    while ( v73 != &v263 );
    v60 = v262;
  }
  if ( v60 != &v263 )
  {
    do
    {
      *(_QWORD *)&p_n208[0] = v60 + 5;
      v74 = (float *)sub_528040(&v271, v60 + 5, &unk_33A939, p_n208, p_n208_1);
      *(_QWORD *)&p_n208[0] = v60 + 4;
      v75 = sub_52838C(&v268, v60 + 4, &unk_33A939, p_n208, p_n208_1);
      v77 = *(float *)(v75 + 160);
      v76 = *(float *)(v75 + 164);
      *(_QWORD *)&p_n208[0] = v60 + 4;
      v79 = v74[44];
      v78 = v74[45];
      v81 = v74[46];
      v80 = v74[47];
      v239 = v76;
      v240 = v77;
      v83 = *(float *)(v75 + 152);
      v82 = *(float *)(v75 + 156);
      v238 = *(float *)(v75 + 168);
      v84 = *(float *)(v75 + 144);
      v85 = *(float *)(v75 + 148);
      v243 = v74[49];
      v241 = v74[48];
      v242 = v74[50];
      v86 = (float *)sub_528840(a1, v60 + 4, &unk_33A939, p_n208, p_n208_1);
      v87 = (float)(v80 * v80) + -0.5;
      v88 = (float)((float)((float)(v239 + v239) * v78) + (float)(v79 * (float)(v240 + v240)))
          + (float)(v81 * (float)(v238 + v238));
      v86[8] = (float)((float)((float)(v79 * v82) + (float)(v80 * v84)) + (float)(v78 * v83)) - (float)(v85 * v81);
      v86[9] = (float)((float)((float)(v78 * v82) + (float)(v80 * v85)) + (float)(v81 * v84)) - (float)(v83 * v79);
      v86[10] = (float)((float)((float)(v81 * v82) + (float)(v80 * v83)) + (float)(v79 * v85)) - (float)(v84 * v78);
      v86[11] = (float)((float)((float)(v80 * v82) - (float)(v79 * v84)) - (float)(v78 * v85)) - (float)(v81 * v83);
      v86[12] = v241
              + (float)((float)((float)(v80
                                      * (float)((float)(v78 * (float)(v238 + v238)) - (float)(v81 * (float)(v239 + v239))))
                              + (float)((float)(v240 + v240) * v87))
                      + (float)(v79 * v88));
      v86[13] = v243
              + (float)((float)((float)(v80
                                      * (float)((float)(v81 * (float)(v240 + v240)) - (float)(v79 * (float)(v238 + v238))))
                              + (float)((float)(v239 + v239) * v87))
                      + (float)(v78 * v88));
      v86[14] = v242
              + (float)((float)((float)(v80
                                      * (float)((float)(v79 * (float)(v239 + v239)) - (float)(v78 * (float)(v240 + v240))))
                              + (float)((float)(v238 + v238) * v87))
                      + (float)(v81 * v88));
      v89 = v60[1];
      if ( v89 )
      {
        do
        {
          v90 = (__int64 **)v89;
          v89 = (__int64 *)*v89;
        }
        while ( v89 );
      }
      else
      {
        do
        {
          v90 = (__int64 **)v60[2];
          v99 = *v90 == (__int64 *)v60;
          v60 = v90;
        }
        while ( !v99 );
      }
      v60 = v90;
    }
    while ( v90 != &v263 );
  }
  v91 = (_QWORD *)a1[2];
  if ( v91 )
  {
    while ( 1 )
    {
      v92 = (_QWORD *)v261[0];
      if ( !v261[0] )
        goto LABEL_158;
      v94 = v91[2];
      v93 = v91[3];
      v95 = v261;
      do
      {
        v97 = v92[4];
        v98 = v92;
        v41 = v97 >= v94;
        v99 = v97 == v94;
        v100 = v95;
        if ( v41 )
          v101 = 1;
        else
          v101 = -1;
        if ( v99 )
        {
          v102 = v92[5];
          if ( v102 >= v93 )
          {
            v101 = 1;
            if ( v102 != v93 )
              goto LABEL_135;
LABEL_134:
            v101 = 0;
            goto LABEL_135;
          }
          v101 = -1;
          if ( v102 == v93 )
            goto LABEL_134;
        }
LABEL_135:
        v95 = v92;
        if ( v101 < 0 )
          v95 = v100;
        v96 = (unsigned __int8)v101 & 0x80;
        v92 = *(_QWORD **)((char *)v92 + (v96 >> 4));
      }
      while ( v92 );
      if ( v95 != v261 )
      {
        if ( v96 )
          v103 = v100;
        else
          v103 = v98;
        v104 = v103[4];
        v105 = v94 == v104;
        if ( v94 >= v104 )
          v106 = 1;
        else
          v106 = -1;
        if ( v105 )
        {
          if ( v96 )
            v98 = v100;
          v107 = v98[5];
          v108 = v93 == v107;
          if ( v93 >= v107 )
            v109 = 1;
          else
            v109 = -1;
          if ( v108 )
            v106 = 0;
          else
            v106 = v109;
        }
        v110 = v106 < 0 ? v261 : v95;
        if ( v261 != v110 )
        {
          v91 = (_QWORD *)*v91;
          if ( !v91 )
            goto LABEL_161;
          continue;
        }
      }
LABEL_158:
      v111 = (_QWORD *)*v91;
      sub_52928C(p_n208, a1);
      v112 = *(_QWORD *)&p_n208[0];
      *(_QWORD *)&p_n208[0] = 0LL;
      if ( v112 )
        sub_C83B3C(v112, 64LL);
      v91 = v111;
      if ( !v111 )
      {
LABEL_161:
        v113 = (__int64 *)a1[2];
        goto LABEL_163;
      }
    }
  }
  v113 = 0LL;
LABEL_163:
  *((_QWORD *)&p_n208[0] + 1) = 0LL;
  *(_QWORD *)&p_n208[1] = 0LL;
  memset(p_n208_1, 0, 24);
  *(_QWORD *)&p_n208[0] = (char *)p_n208 + 8;
  v255 = 0LL;
  v256 = 0LL;
  n208_1 = &v255;
  if ( v113 )
  {
    v114 = (__int64 *)&v255;
    v115 = (__int64 *)&v255;
    do
    {
LABEL_181:
      v122 = sub_C83A84(48LL);
      v123 = *((_OWORD *)v113 + 1);
      *(_QWORD *)v122 = 0LL;
      *(_QWORD *)(v122 + 8) = 0LL;
      *(_QWORD *)(v122 + 16) = v115;
      *(_OWORD *)(v122 + 32) = v123;
      *v114 = v122;
      if ( *n208_1 )
        n208_1 = (__int64 **)*n208_1;
      sub_4E4750(v255);
      ++v256;
LABEL_184:
      v113 = (__int64 *)*v113;
      if ( !v113 )
        goto LABEL_185;
      v116 = v255;
      v114 = (__int64 *)&v255;
      v115 = (__int64 *)&v255;
    }
    while ( !v255 );
    v117 = v113[2];
    v118 = v113[3];
    while ( 1 )
    {
      v115 = v116;
      v119 = v116[4];
      if ( v117 == v119 )
      {
        v120 = v115[5];
        if ( v118 >= v120 )
        {
          if ( v120 >= v118 )
          {
            v121 = 1;
            if ( v120 != v118 )
              goto LABEL_178;
          }
          else
          {
            v121 = -1;
            if ( v120 != v118 )
            {
LABEL_178:
              if ( (v121 & 0x80) == 0 )
                goto LABEL_184;
              goto LABEL_179;
            }
          }
          v121 = 0;
          goto LABEL_178;
        }
LABEL_167:
        v116 = (__int64 *)*v115;
        v114 = v115;
        if ( !*v115 )
          goto LABEL_181;
      }
      else
      {
        if ( v117 < v119 )
          goto LABEL_167;
        if ( v119 >= v117 )
          goto LABEL_184;
LABEL_179:
        v116 = (__int64 *)v115[1];
        if ( !v116 )
        {
          v114 = v115 + 1;
          goto LABEL_181;
        }
      }
    }
  }
LABEL_185:
  v124 = a2 + 1;
  v125 = (_QWORD *)*a2;
  if ( (_QWORD *)*a2 != a2 + 1 )
  {
    v126 = *(_QWORD **)&p_n208[0];
    do
    {
      v127 = v255;
      v128 = v125[4];
      if ( !v255 )
        goto LABEL_222;
      v129 = v125[5];
      v130 = &v255;
      do
      {
        v132 = v127[4];
        v133 = v127;
        v41 = v132 >= v128;
        v134 = v132 == v128;
        v135 = v130;
        if ( v41 )
          v136 = 1;
        else
          v136 = -1;
        if ( v134 )
        {
          v137 = v127[5];
          if ( v137 >= v129 )
          {
            v136 = 1;
            if ( v137 != v129 )
              goto LABEL_201;
LABEL_200:
            v136 = 0;
            goto LABEL_201;
          }
          v136 = -1;
          if ( v137 == v129 )
            goto LABEL_200;
        }
LABEL_201:
        v130 = (__int64 **)v127;
        if ( v136 < 0 )
          v130 = v135;
        v131 = (unsigned __int8)v136 & 0x80;
        v127 = *(__int64 **)((char *)v127 + (v131 >> 4));
      }
      while ( v127 );
      if ( v130 == &v255 )
        goto LABEL_222;
      if ( v131 )
        v138 = v135;
      else
        v138 = v133;
      v139 = v138[4];
      v140 = v139 == v128;
      if ( v139 <= v128 )
        v141 = 1;
      else
        v141 = -1;
      if ( v140 )
      {
        if ( v131 )
          v142 = v135;
        else
          v142 = v133;
        v143 = v142[5];
        v144 = v143 == v129;
        if ( v143 <= v129 )
          v145 = 1;
        else
          v145 = -1;
        if ( v144 )
          v141 = 0;
        else
          v141 = v145;
      }
      if ( v141 < 0 )
      {
LABEL_222:
        v146 = (__int64 *)sub_4E4494(p_n208, v126, &n208_2, &v248, v125 + 4);
        v147 = (_QWORD *)*v146;
        v148 = v146;
        if ( *v146 )
        {
          v149 = (_QWORD *)v147[1];
          if ( !v149 )
            goto LABEL_230;
          do
          {
LABEL_228:
            v126 = v149;
            v149 = (_QWORD *)*v149;
          }
          while ( v149 );
        }
        else
        {
          v150 = sub_C83A84(48LL);
          v151 = *((_OWORD *)v125 + 2);
          n208_3 = n208_2;
          v147 = (_QWORD *)v150;
          *(_QWORD *)v150 = 0LL;
          *(_QWORD *)(v150 + 8) = 0LL;
          *(_OWORD *)(v150 + 32) = v151;
          *(_QWORD *)(v150 + 16) = n208_3;
          *v148 = v150;
          if ( **(_QWORD **)&p_n208[0] )
            *(_QWORD *)&p_n208[0] = **(_QWORD **)&p_n208[0];
          sub_4E4750(*((_QWORD *)&p_n208[0] + 1));
          ++*(_QWORD *)&p_n208[1];
          v149 = (_QWORD *)v147[1];
          if ( v149 )
            goto LABEL_228;
          do
          {
LABEL_230:
            v126 = (_QWORD *)v147[2];
            v99 = *v126 == (_QWORD)v147;
            v147 = v126;
          }
          while ( !v99 );
        }
      }
      v153 = (_QWORD *)v125[1];
      if ( v153 )
      {
        do
        {
          v154 = v153;
          v153 = (_QWORD *)*v153;
        }
        while ( v153 );
      }
      else
      {
        do
        {
          v154 = (_QWORD *)v125[2];
          v99 = *v154 == (_QWORD)v125;
          v125 = v154;
        }
        while ( !v99 );
      }
      v125 = v154;
    }
    while ( v154 != v124 );
  }
  n208_4 = (__int64 *)n208_1;
  n208_2 = p_n208_1;
  if ( n208_1 != &v255 )
  {
LABEL_240:
    v156 = (_QWORD *)*v124;
    v157 = n208_4[4];
    if ( !*v124 )
    {
LABEL_288:
      sub_4E4904(&n208_2, n208_4 + 4);
      goto LABEL_289;
    }
    v158 = n208_4[5];
    v159 = a2 + 1;
    while ( 1 )
    {
      v160 = v156[4];
      if ( v160 >= v157 )
        v161 = 1;
      else
        v161 = -1;
      if ( v160 != v157 )
        goto LABEL_252;
      v162 = v156[5];
      if ( v162 < v158 )
        break;
      v161 = 1;
      if ( v162 == v158 )
        goto LABEL_251;
LABEL_252:
      v163 = v156;
      if ( v161 < 0 )
        v163 = v159;
      v159 = v163;
      v156 = *(_QWORD **)((char *)v156 + ((unsigned __int64)((unsigned __int8)v161 & 0x80) >> 4));
      if ( !v156 )
      {
        if ( v163 == v124 )
          goto LABEL_288;
        v164 = v163[4];
        v165 = v164 == v157;
        if ( v164 <= v157 )
          v166 = 1;
        else
          v166 = -1;
        if ( v165 )
        {
          v167 = v163[5];
          v168 = v167 == v158;
          v166 = v167 <= v158 ? 1 : -1;
          if ( v168 )
            v166 = 0;
        }
        if ( v166 < 0 )
          goto LABEL_288;
        v169.n64_u64[0] = n0xE35E60[1];
        if ( v169.n64_u64[0] )
        {
          v170 = v157 ^ (2 * v158);
          v171.n64_u64[0] = vcnt_s8(v169).n64_u64[0];
          v171.n64_u16[0] = vaddlv_u8(v171);
          if ( v171.n64_u32[0] > 1uLL )
          {
            v172 = v157 ^ (2 * v158);
            if ( v170 >= v169.n64_u64[0] )
              v172 = v170 % v169.n64_u64[0];
          }
          else
          {
            v172 = (v169.n64_u64[0] - 1) & v170;
          }
          v173 = *(_QWORD **)(*n0xE35E60 + 8 * v172);
          if ( v173 )
          {
            v174 = (_QWORD *)*v173;
            if ( v174 )
            {
              if ( v171.n64_u32[0] < 2uLL )
              {
                v175 = v169.n64_u64[0] - 1;
                while ( 1 )
                {
                  v177 = v174[1];
                  if ( v177 == v170 )
                  {
                    if ( v174[2] == v157 && v174[3] == v158 )
                      goto LABEL_288;
                  }
                  else if ( (v177 & v175) != v172 )
                  {
                    goto LABEL_289;
                  }
                  v174 = (_QWORD *)*v174;
                  if ( !v174 )
                    goto LABEL_289;
                }
              }
              do
              {
                v176 = v174[1];
                if ( v176 == v170 )
                {
                  if ( v174[2] == v157 && v174[3] == v158 )
                    goto LABEL_288;
                }
                else
                {
                  if ( v176 >= v169.n64_u64[0] )
                    v176 %= v169.n64_u64[0];
                  if ( v176 != v172 )
                    break;
                }
                v174 = (_QWORD *)*v174;
              }
              while ( v174 );
            }
          }
        }
LABEL_289:
        n208_9 = (__int64 *)n208_4[1];
        if ( n208_9 )
        {
          do
          {
            n208_5 = (__int64 **)n208_9;
            n208_9 = (__int64 *)*n208_9;
          }
          while ( n208_9 );
        }
        else
        {
          do
          {
            n208_5 = (__int64 **)n208_4[2];
            v99 = *n208_5 == n208_4;
            n208_4 = (__int64 *)n208_5;
          }
          while ( !v99 );
        }
        n208_4 = (__int64 *)n208_5;
        if ( n208_5 == &v255 )
          goto LABEL_294;
        goto LABEL_240;
      }
    }
    v161 = -1;
    if ( v162 != v158 )
      goto LABEL_252;
LABEL_251:
    v161 = 0;
    goto LABEL_252;
  }
LABEL_294:
  v180 = *(_OWORD **)&p_n208[0];
  if ( *(_OWORD **)&p_n208[0] != (_OWORD *)((char *)p_n208 + 8) )
  {
    do
    {
      sub_5286DC(a2, v180 + 2);
      sub_52CD1C(n0xE35E60, v180 + 2);
      sub_527AFC(a3, v180 + 2, v180 + 2);
      v185 = (_QWORD *)*((_QWORD *)v180 + 1);
      if ( v185 )
      {
        do
        {
          v186 = v185;
          v185 = (_QWORD *)*v185;
        }
        while ( v185 );
      }
      else
      {
        do
        {
          v186 = (_OWORD *)*((_QWORD *)v180 + 2);
          v99 = *(_QWORD *)v186 == (_QWORD)v180;
          v180 = v186;
        }
        while ( !v99 );
      }
      v180 = v186;
    }
    while ( v186 != (_OWORD *)((char *)p_n208 + 8) );
  }
  i_1 = *(_QWORD *)&p_n208_1[8];
  for ( i = *(_QWORD *)p_n208_1; i != i_1; i += 16LL )
    sub_527AFC(a2, i, i);
  sub_483350(&n208_2, *a2, v124);
  sub_475D40(&v248, n208_2, n208_6, p_n208_2);
  j_1 = *(__int128 **)&p_n208_1[8];
  for ( j = *(__int128 **)p_n208_1; j != j_1; ++j )
  {
    v187 = (__int64 *)sub_4E4494(&v248, &v249, p_n208_2, &v245, j);
    if ( !*v187 )
    {
      v188 = sub_C83A84(48LL);
      v189 = *j;
      v190 = p_n208_2[0];
      *(_QWORD *)v188 = 0LL;
      *(_QWORD *)(v188 + 8) = 0LL;
      *(_OWORD *)(v188 + 32) = v189;
      *(_QWORD *)(v188 + 16) = v190;
      *v187 = v188;
      if ( *v248 )
        v248 = (_QWORD *)*v248;
      sub_4E4750(v249);
      ++v250;
    }
  }
  sub_483350(p_n208_2, v248, &v249);
  sub_48347C(&v245, p_n208_2);
  v191 = v245;
  if ( v245 != v246 )
  {
    do
    {
      sub_527AFC(a3, v191 + 4, v191 + 4);
      sub_5286DC(a2, v191 + 4);
      sub_52CBC4(a1, v191 + 4);
      sub_52CD1C(n0xE35E60, v191 + 4);
      v194 = (_QWORD *)v191[1];
      if ( v194 )
      {
        do
        {
          v195 = v194;
          v194 = (_QWORD *)*v194;
        }
        while ( v194 );
      }
      else
      {
        do
        {
          v195 = (_QWORD *)v191[2];
          v99 = *v195 == (_QWORD)v191;
          v191 = v195;
        }
        while ( !v99 );
      }
      v191 = v195;
    }
    while ( v195 != v246 );
  }
  v192 = *(_OWORD **)&p_n208_1[8];
  v193 = *(_QWORD **)p_n208_1;
  if ( *(_QWORD *)p_n208_1 != *(_QWORD *)&p_n208_1[8] )
  {
    if ( v246[0] )
    {
      v193 = *(_QWORD **)p_n208_1;
      while ( 1 )
      {
        v196 = *v193;
        v197 = v193[1];
        v198 = (_QWORD *)v246[0];
        do
        {
          v200 = v198[4];
          if ( v200 == v196 )
          {
            v201 = v198[5];
            if ( v201 > v197 )
              goto LABEL_325;
            if ( v201 >= v197 )
            {
              v199 = 1;
              if ( v201 == v197 )
LABEL_335:
                v199 = 0;
            }
            else
            {
              v199 = -1;
              if ( v201 == v197 )
                goto LABEL_335;
            }
          }
          else
          {
            if ( v200 > v196 )
              goto LABEL_325;
            if ( v200 >= v196 )
              v199 = 1;
            else
              v199 = -1;
          }
          if ( (v199 & 0x80) == 0 )
            goto LABEL_337;
          ++v198;
LABEL_325:
          v198 = (_QWORD *)*v198;
        }
        while ( v198 );
        v193 += 2;
        if ( v193 == *(_QWORD **)&p_n208_1[8] )
          goto LABEL_360;
      }
    }
    v193 = (_QWORD *)(*(_QWORD *)p_n208_1 + ((*(_QWORD *)&p_n208_1[8] - *(_QWORD *)p_n208_1) & 0xFFFFFFFFFFFFFFF0LL));
  }
LABEL_337:
  if ( v193 != *(_QWORD **)&p_n208_1[8] )
  {
    v202 = v193 + 2;
    if ( v193 + 2 != *(_QWORD **)&p_n208_1[8] )
    {
      v203 = v193;
      while ( 1 )
      {
        v204 = (_QWORD *)v246[0];
        v205 = v202;
        if ( v246[0] )
          break;
LABEL_340:
        *v203++ = *v205;
LABEL_341:
        v202 = v205 + 1;
        v193 = v205;
        if ( v205 + 1 == v192 )
        {
          v192 = *(_OWORD **)&p_n208_1[8];
          v193 = v203;
          goto LABEL_358;
        }
      }
      v207 = v193[2];
      v206 = v193[3];
      while ( 1 )
      {
        v208 = v204[4];
        if ( v208 == v207 )
        {
          v209 = v204[5];
          if ( v209 <= v206 )
          {
            if ( v209 >= v206 )
            {
              v210 = 1;
              if ( v209 != v206 )
                goto LABEL_355;
            }
            else
            {
              v210 = -1;
              if ( v209 != v206 )
              {
LABEL_355:
                if ( (v210 & 0x80) == 0 )
                  goto LABEL_341;
                goto LABEL_356;
              }
            }
            v210 = 0;
            goto LABEL_355;
          }
        }
        else if ( v208 <= v207 )
        {
          if ( v208 >= v207 )
            goto LABEL_341;
LABEL_356:
          ++v204;
        }
        v204 = (_QWORD *)*v204;
        if ( !v204 )
          goto LABEL_340;
      }
    }
LABEL_358:
    if ( v193 != (_QWORD *)v192 )
      *(_QWORD *)&p_n208_1[8] = v193;
  }
LABEL_360:
  sub_527AB4(&v245, v246[0]);
  if ( p_n208_2[0] )
  {
    p_n208_2[1] = p_n208_2[0];
    sub_C83B3C(p_n208_2[0], p_n208_2[2] - p_n208_2[0]);
  }
  sub_527AB4(&v248, v249);
  if ( n208_2 )
  {
    n208_6 = n208_2;
    sub_C83B3C(n208_2, v253 - (_QWORD)n208_2);
  }
  v244[0] = n0xE35E60;
  v244[1] = a3;
  v244[2] = a2;
  sub_483654(a5, p_n208_1, v244);
  v211 = *a5;
  v212 = a5[1];
  v213 = sub_488BC4(*a5, v212, sub_47BA80);
  if ( v212 != v213 )
  {
    sub_4E59DC(&n208_2, v212, v212, v213);
    v215 = v214;
    if ( v212 != v214 )
    {
      do
      {
        v218 = *(_QWORD *)(v212 - 144);
        if ( v218 )
        {
          v219 = *(_QWORD *)(v212 - 128);
          *(_QWORD *)(v212 - 136) = v218;
          sub_C83B3C(v218, v219 - v218);
        }
        v220 = v212 - 168;
        v221 = *(_QWORD *)(v212 - 168);
        if ( v221 )
        {
          v222 = *(_QWORD *)(v212 - 152);
          *(_QWORD *)(v212 - 160) = v221;
          sub_C83B3C(v221, v222 - v221);
        }
        v212 -= 168LL;
      }
      while ( v220 != v215 );
    }
    v212 = v215;
    a5[1] = v215;
  }
  if ( v211 != v212 )
  {
    n672 = v212 - v211;
    n4 = 0xCF3CF3CF3CF3CF3DLL * ((v212 - v211) >> 3);
    sub_C89DE0(4LL, "PhysX", &unk_A9FBE, n4);
    sub_C89DE0(4LL, "PhysX", &unk_CDB9E, &unk_105BE0);
    if ( n4 >= 2 )
    {
      sub_C89DE0(4LL, "PhysX", &unk_CDB9E, &unk_105BE0);
      if ( n672 != 336 )
      {
        sub_C89DE0(4LL, "PhysX", &unk_CDB9E, &unk_105BE0);
        if ( n4 >= 4 )
        {
          sub_C89DE0(4LL, "PhysX", &unk_CDB9E, &unk_105BE0);
          if ( n672 != 672 )
            sub_C89DE0(4LL, "PhysX", &unk_CDB9E, &unk_105BE0);
        }
      }
    }
    if ( n4 > 5 )
      sub_C89DE0(4LL, "PhysX", &unk_DA336, n4 - 5);
  }
  sub_527AB4(&n208_1, v255);
  if ( *(_QWORD *)p_n208_1 )
  {
    *(_QWORD *)&p_n208_1[8] = *(_QWORD *)p_n208_1;
    sub_C83B3C(*(_QWORD *)p_n208_1, *(_QWORD *)&p_n208_1[16] - *(_QWORD *)p_n208_1);
  }
  sub_527AB4(p_n208, *((_QWORD *)&p_n208[0] + 1));
  v223 = (_QWORD *)v269;
  if ( (_QWORD)v269 )
  {
    do
    {
      v224 = (_QWORD *)*v223;
      sub_C83B3C(v223, 288LL);
      v223 = v224;
    }
    while ( v224 );
  }
  v225 = v268;
  *(_QWORD *)&v268 = 0LL;
  if ( v225 )
    sub_C83B3C(v225, 8LL * *((_QWORD *)&v268 + 1));
  v226 = (_QWORD *)v272;
  if ( (_QWORD)v272 )
  {
    do
    {
      v227 = (_QWORD *)*v226;
      sub_C83B3C(v226, 240LL);
      v226 = v227;
    }
    while ( v227 );
  }
  v228 = v271;
  *(_QWORD *)&v271 = 0LL;
  if ( v228 )
    sub_C83B3C(v228, 8LL * *((_QWORD *)&v271 + 1));
  sub_527C40(&v257, v258);
  sub_527AB4(&v260, v261[0]);
  sub_527AB4(&v262, v263);
  n208_7 = n208;
  if ( n208 )
  {
    n208_8 = n208;
    n208_7 = sub_C83B3C(n208, v267 - n208);
  }
  if ( *(_QWORD *)(StatusReg + 40) != v277 )
  {
    p_n208_3 = sub_C89D80(n208_7);
    return sub_483350(p_n208_3, v231, v232);
  }
  return n208_7;
}
