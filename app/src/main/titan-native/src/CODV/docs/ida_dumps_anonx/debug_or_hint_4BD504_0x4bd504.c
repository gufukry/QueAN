// debug_or_hint_4BD504 @ 0x4bd504
void __fastcall sub_4BD504(__int64 a1)
{
  unsigned __int64 StatusReg; // x23
  __int64 v3; // x21
  __int64 v4; // x0
  long double v5; // q1
  __int64 *v6; // x24
  const char **v7; // x0
  const char **v8; // x22
  const char *none; // x1
  unsigned __int64 v10; // x28
  const char *none_1; // x22
  unsigned __int64 n0xE35990; // x25
  unsigned __int64 n0xE359B0_2; // x8
  unsigned __int64 n0xE359B0; // x25
  unsigned __int64 n0xE359B0_3; // t1
  unsigned __int64 n0xE359B0_1; // x9
  unsigned __int64 v17; // x11
  bool v18; // cf
  __int64 n8; // x11
  void *v20; // x22
  double v21; // d0
  int n3; // w2
  __int64 *v23; // x9
  int v24; // w10
  __int64 *v25; // x9
  char v26; // w10
  __int64 v27; // x9
  int v28; // w9
  __int16 v29; // w8
  __int64 v30; // x9
  double v31; // d0
  double v32; // d0
  __int64 v33; // x11
  __int64 v34; // x8
  __int64 v35; // x9
  unsigned __int64 n0x3D08FF; // x9
  float v37; // s14
  unsigned __int64 v38; // x9
  unsigned __int64 v39; // x22
  float v40; // s1
  float v41; // s2
  float v42; // s3
  float v43; // s4
  float v44; // s5
  float v45; // s6
  unsigned int *v46; // x28
  __int64 v47; // x27
  float v48; // s15
  float v49; // s9
  float v50; // s8
  float v51; // s11
  float *v52; // x8
  float v53; // s12
  float v54; // s13
  float v55; // s1
  float v56; // s2
  float v57; // s4
  float v58; // s3
  float v59; // s10
  float v60; // s14
  float v61; // s0
  float *v62; // x8
  float v63; // s2
  float v64; // s3
  float v65; // s5
  float *v66; // x8
  float v67; // s5
  float v68; // s2
  float v69; // s3
  float v70; // s6
  float v71; // s1
  float v72; // s16
  float v73; // s4
  float v74; // s2
  float v75; // s3
  float v76; // s17
  float v77; // s2
  float v78; // s6
  float v79; // s7
  float v80; // s18
  float v81; // s19
  float v82; // s2
  float v83; // s3
  float v84; // s6
  float v85; // s4
  float v86; // s0
  float v87; // s5
  float v88; // s0
  unsigned int v89; // w0
  __int64 v90; // x0
  float v91; // s0
  float v92; // s1
  float v93; // s2
  long double v94; // q3
  long double v95; // q4
  float v96; // s5
  float v97; // s6
  float v98; // s7
  float v99; // [xsp+0h] [xbp-C0h]
  float v100; // [xsp+4h] [xbp-BCh]
  float v101; // [xsp+8h] [xbp-B8h]
  float v102; // [xsp+Ch] [xbp-B4h]
  float v103; // [xsp+10h] [xbp-B0h]
  float v104; // [xsp+14h] [xbp-ACh]
  float v105; // [xsp+18h] [xbp-A8h]
  float v106; // [xsp+1Ch] [xbp-A4h]
  _DWORD v107[2]; // [xsp+38h] [xbp-88h] BYREF
  _DWORD v108[2]; // [xsp+40h] [xbp-80h] BYREF
  _DWORD v109[2]; // [xsp+48h] [xbp-78h] BYREF
  __int128 v110; // [xsp+50h] [xbp-70h] BYREF
  __int64 v111; // [xsp+60h] [xbp-60h] BYREF
  __int64 v112; // [xsp+70h] [xbp-50h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v112 = *(_QWORD *)(StatusReg + 40);
  v3 = sub_48B5A8((float *)0xE36694, (float *)0xE3667C);
  v4 = sub_C417D4(v3);
  if ( v3 )
  {
    if ( v4 - MEMORY[0xE339C0] < 1000000000 )
    {
LABEL_53:
      v33 = *(_QWORD *)(v3 + 8);
      if ( *(_QWORD *)v3 != v33 )
      {
        v34 = *(_QWORD *)(v3 + 24);
        v35 = *(_QWORD *)(v3 + 32);
        if ( v34 != v35 && *(_DWORD *)(v3 + 128) <= 9u && 0xAAAAAAAAAAAAAAABLL * ((v33 - *(_QWORD *)v3) >> 2) <= 0xF423F )
        {
          n0x3D08FF = v35 - v34;
          if ( n0x3D08FF <= 0x3D08FF )
          {
            v37 = 1.0;
            v38 = n0x3D08FF >> 2;
            v39 = 0LL;
            do
            {
              if ( v39 + 2 >= v38 )
                break;
              v40 = -1.0;
              v41 = -1.0;
              v42 = -1.0;
              v43 = -1.0;
              v44 = -1.0;
              v45 = -1.0;
              if ( MEMORY[0xE366A0] >= v37 )
              {
                v46 = (unsigned int *)(v34 + 4 * v39);
                v47 = *(_QWORD *)v3;
                v48 = MEMORY[0xE36684];
                v49 = MEMORY[0xE366C4];
                v51 = MEMORY[0xE366B4];
                v50 = MEMORY[0xE366B8];
                v52 = (float *)(*(_QWORD *)v3 + 12LL * *v46);
                v106 = MEMORY[0xE36680];
                v53 = MEMORY[0xE366AC];
                v54 = MEMORY[0xE366B0];
                v104 = MEMORY[0xE366BC];
                v105 = MEMORY[0xE366C0];
                v55 = v52[1] - MEMORY[0xE36680];
                v56 = *v52 - MEMORY[0xE3667C];
                v102 = MEMORY[0xE3667C];
                v103 = MEMORY[0xE366A8];
                v101 = MEMORY[0xE366A4];
                v57 = v52[2] - MEMORY[0xE36684];
                v58 = (float)((float)(v55 * MEMORY[0xE366A8]) + (float)(v56 * MEMORY[0xE366A4]))
                    + (float)(v57 * MEMORY[0xE366AC]);
                v59 = MEMORY[0xE32F34];
                v99 = (float)((float)(v55 * MEMORY[0xE366B4]) + (float)(v56 * MEMORY[0xE366B0]))
                    + (float)(v57 * MEMORY[0xE366B8]);
                v100 = (float)((float)(v55 * MEMORY[0xE366C0]) + (float)(v56 * MEMORY[0xE366BC]))
                     + (float)(v57 * MEMORY[0xE366C4]);
                LODWORD(v5) = 1.0;
                if ( v58 >= v37 )
                  v60 = v58;
                else
                  v60 = 1.0;
                v61 = v59 / sub_C89D90(MEMORY[0xE366A0] * 0.0087266, v5);
                v62 = (float *)(v47 + 12LL * v46[1]);
                v64 = *v62;
                v63 = v62[1];
                v65 = v62[2];
                v66 = (float *)(v47 + 12LL * v46[2]);
                v67 = v65 - v48;
                v68 = v63 - v106;
                v69 = v64 - v102;
                v70 = (float)(v68 * v51) + (float)(v69 * v54);
                v71 = (float)(v99 * v61) / v60;
                v72 = v66[1] - v106;
                v73 = (float)((float)(v68 * v103) + (float)(v69 * v101)) + (float)(v67 * v53);
                v74 = (float)((float)(v68 * v105) + (float)(v69 * v104)) + (float)(v67 * v49);
                v75 = *v66 - v102;
                v76 = v66[2] - v48;
                v77 = v74 * v61;
                v78 = (float)(v70 + (float)(v67 * v50)) * v61;
                v79 = (float)(v100 * v61) / v60;
                v37 = 1.0;
                v80 = (float)(v72 * v51) + (float)(v75 * v54);
                if ( v73 < 1.0 )
                  v73 = 1.0;
                v81 = v77 / v73;
                v82 = (float)((float)(v72 * v103) + (float)(v75 * v101)) + (float)(v76 * v53);
                v83 = (float)(v72 * v105) + (float)(v75 * v104);
                if ( v82 < 1.0 )
                  v82 = 1.0;
                v84 = v78 / v73;
                v85 = (float)(v80 + (float)(v76 * v50)) * v61;
                v86 = (float)(v83 + (float)(v76 * v49)) * v61;
                v42 = v59 + v71;
                v40 = MEMORY[0xE32F38] - v81;
                v87 = v85 / v82;
                v43 = MEMORY[0xE32F38] - v79;
                v88 = v86 / v82;
                v41 = v59 + v84;
                v44 = v59 + v87;
                v45 = MEMORY[0xE32F38] - v88;
              }
              *(float *)v109 = v42;
              *(float *)&v109[1] = v43;
              *(float *)v108 = v41;
              *(float *)&v108[1] = v40;
              *(float *)v107 = v44;
              *(float *)&v107[1] = v45;
              v110 = xmmword_9E620;
              v89 = sub_557714(&v110);
              v4 = sub_577AE0(a1, v109, v108, v107, v89, 0.1);
              v34 = *(_QWORD *)(v3 + 24);
              v39 += 3LL;
              v38 = (*(_QWORD *)(v3 + 32) - v34) >> 2;
            }
            while ( v39 < v38 );
          }
        }
      }
LABEL_70:
      if ( *(_QWORD *)(StatusReg + 40) == v112 )
        return;
      goto LABEL_71;
    }
    MEMORY[0xE339C0] = v4;
    v6 = (__int64 *)((char *)&v110 + 13);
    sub_C89EE0(&unk_BCB83);
    v7 = (const char **)sub_C850F0(0xE0A678uLL);
    v8 = v7;
    if ( *v7 )
      none = *v7;
    else
      none = "none";
    sub_C89E80(byte_BC8E5, none);
    v10 = *(_QWORD *)(v3 + 160);
    if ( *v8 )
      none_1 = *v8;
    else
      none_1 = "none";
    n0xE35990 = 0xE35990uLL;
    sub_C44AF8(0xE35E38uLL);
    if ( (unsigned int)sub_C8A260(none_1, "dynamic_load") )
    {
      if ( !(unsigned int)sub_C8A260(none_1, "dynamic_rigid") )
      {
        n0xE359B0 = 0xE359B0uLL;
        n0xE359B0_2 = MEMORY[0xE359B0];
        if ( !MEMORY[0xE359B0] )
          goto LABEL_29;
        goto LABEL_19;
      }
      if ( (unsigned int)sub_C8A260(none_1, "height_field") )
        goto LABEL_29;
      n0xE35990 = 0xE359C0uLL;
    }
    n0xE359B0_3 = *(_QWORD *)(n0xE35990 + 8);
    n0xE359B0 = n0xE35990 + 8;
    n0xE359B0_2 = n0xE359B0_3;
    if ( !n0xE359B0_3 )
      goto LABEL_29;
LABEL_19:
    n0xE359B0_1 = n0xE359B0;
    do
    {
      v17 = *(_QWORD *)(n0xE359B0_2 + 32);
      v18 = v17 >= v10;
      if ( v17 >= v10 )
        n8 = 0LL;
      else
        n8 = 8LL;
      if ( v18 )
        n0xE359B0_1 = n0xE359B0_2;
      n0xE359B0_2 = *(_QWORD *)(n0xE359B0_2 + n8);
    }
    while ( n0xE359B0_2 );
    if ( n0xE359B0_1 != n0xE359B0 && *(_QWORD *)(n0xE359B0_1 + 32) <= v10 )
    {
      v20 = &unk_ED304;
LABEL_30:
      sub_C44B24(0xE35E38uLL);
      *(_QWORD *)&v21 = sub_C89E80(byte_E0910, v20).n128_u64[0];
      n3 = *(_DWORD *)(v3 + 128);
      if ( n3 <= 2 )
      {
        switch ( n3 )
        {
          case 0:
            v28 = -461139737;
            LOBYTE(v110) = 12;
            v29 = -27715;
            goto LABEL_49;
          case 1:
            v28 = -374097435;
            LOBYTE(v110) = 12;
            v29 = -23907;
            goto LABEL_49;
          case 2:
            v25 = &qword_F02CE;
            v26 = -109;
LABEL_41:
            v27 = *v25;
            v6 = (__int64 *)((char *)&v110 + 10);
            LOBYTE(v110) = 18;
            BYTE9(v110) = v26;
            *(_QWORD *)((char *)&v110 + 1) = v27;
LABEL_50:
            *(_BYTE *)v6 = 0;
            *(_QWORD *)&v31 = sub_C89E80(byte_C6E0E, (char *)&v110 + 1, v21).n128_u64[0];
            if ( (v110 & 1) != 0 )
              sub_C83B3C(v111, v110 & 0xFFFFFFFFFFFFFFFELL);
            *(_QWORD *)&v32 = sub_C89E80(
                                byte_9F3D7,
                                0xAAAAAAAAAAAAAAABLL * ((__int64)(*(_QWORD *)(v3 + 8) - *(_QWORD *)v3) >> 2),
                                v31).n128_u64[0];
            sub_C89E80(byte_C9D07, (__int64)(*(_QWORD *)(v3 + 32) - *(_QWORD *)(v3 + 24)) >> 2, v32);
            sub_C89E80("Flags: 0x%02X\n", *(unsigned __int8 *)(v3 + 48));
            sub_C89E80(
              "QueryFilterData: [%u, %u, %u, %u]\n",
              *(_DWORD *)(v3 + 52),
              *(_DWORD *)(v3 + 56),
              *(_DWORD *)(v3 + 60),
              *(_DWORD *)(v3 + 64));
            sub_C89E80(
              "SimulationFilterData: [%u, %u, %u, %u]\n",
              *(_DWORD *)(v3 + 68),
              *(_DWORD *)(v3 + 72),
              *(_DWORD *)(v3 + 76),
              *(_DWORD *)(v3 + 80));
            sub_C89E80(byte_D30F6, *(float *)(v3 + 148), *(float *)(v3 + 152), *(float *)(v3 + 156));
            sub_C89E80(
              byte_CDB2F,
              *(float *)(v3 + 132),
              *(float *)(v3 + 136),
              *(float *)(v3 + 140),
              *(float *)(v3 + 144));
            sub_C89E80("UniqueKey2: %llu\n", *(_QWORD *)(v3 + 104));
            sub_C89E80("Hash: %zu\n", *(_QWORD *)(v3 + 160));
            sub_C89EE0("===================================");
            v4 = sub_C89EF0(MEMORY[0xCA1990] + 152LL);
            goto LABEL_53;
        }
      }
      else
      {
        if ( n3 <= 4 )
        {
          if ( n3 != 3 )
          {
            v23 = &qword_FEB52;
            v24 = -1130305903;
LABEL_45:
            v30 = *v23;
            LOBYTE(v110) = 24;
            *(_DWORD *)((char *)&v110 + 9) = v24;
            *(_QWORD *)((char *)&v110 + 1) = v30;
            goto LABEL_50;
          }
          v28 = -443376665;
          LOBYTE(v110) = 12;
          v29 = -28499;
LABEL_49:
          *(_DWORD *)((char *)&v110 + 1) = v28;
          v6 = (__int64 *)((char *)&v110 + 7);
          *(_WORD *)((char *)&v110 + 5) = v29;
          goto LABEL_50;
        }
        if ( n3 == 5 )
        {
          LOBYTE(v110) = 30;
          v6 = &v111;
          *(_QWORD *)((char *)&v110 + 1) = 0xBDE592A7E889B8E4LL;
          *((_QWORD *)&v110 + 1) = 0xBCA0E691BDE7A2BDLL;
          goto LABEL_50;
        }
        if ( n3 == 6 )
        {
          v25 = &qword_105BE7;
          v26 = -66;
          goto LABEL_41;
        }
      }
      v23 = &qword_DA40B;
      v24 = -1952520773;
      goto LABEL_45;
    }
LABEL_29:
    v20 = &unk_D32BD;
    goto LABEL_30;
  }
  if ( v4 - MEMORY[0xE339C0] < 1000000000 )
    goto LABEL_70;
  MEMORY[0xE339C0] = v4;
  if ( *(_QWORD *)(StatusReg + 40) == v112 )
  {
    sub_C89EE0(&unk_E6795);
    return;
  }
LABEL_71:
  v90 = sub_C89D80(v4);
  sub_4BDC78(v90, v91, v92, v93, v94, v95, v96, v97, v98);
}
