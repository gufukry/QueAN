// sub_489930_str_[x] DynamicRigidUpda @ 0x489930
__int64 sub_489930()
{
  __int64 v0; // x0
  unsigned __int8 v1; // w8
  _QWORD *v2; // x0
  _QWORD *v3; // x19
  __int64 v4; // x0
  _QWORD *v5; // x0
  _QWORD *v6; // x19
  __int64 v7; // x0
  unsigned __int64 n0xE359B0; // x20
  unsigned __int64 n0xE35000; // x21
  unsigned __int8 v11; // w8
  unsigned int v12; // w8
  unsigned __int64 n0xE35000_1; // x24
  _QWORD *n0xE359B0_1; // x23
  __int64 v15; // x20
  __int64 v16; // x21
  __int64 v17; // x25
  __int64 v18; // x22
  __int64 v19; // x20
  _QWORD *v20; // x20
  int8x8_t v21; // x9
  int8x8_t v22; // x8
  __int64 v23; // x11
  __int64 v24; // x12
  unsigned __int64 v25; // x10
  uint8x8_t v26; // d0
  __int64 v27; // x13
  _QWORD *v28; // x15
  _QWORD *n0xE35E70_2; // x0
  unsigned __int64 v30; // x14
  __int64 v31; // x15
  __int64 v32; // x8
  unsigned __int64 v33; // x12
  _QWORD *n0xE359B0_2; // x11
  _QWORD *n0xE359B0_3; // x13
  unsigned __int64 v36; // x14
  bool v37; // cf
  __int64 v38; // x14
  unsigned __int64 v39; // x13
  _QWORD *v40; // x25
  _QWORD *n0xE359B0_7; // x10
  _QWORD *n0xE359B0_4; // x9
  bool v43; // zf
  _QWORD *n0xE35E70_3; // x21
  _QWORD *v45; // x8
  uint8x8_t v46; // d0
  _QWORD *n0xE35E70_1; // x14
  _QWORD *n0xE35E70; // x11
  unsigned __int64 v49; // x14
  unsigned __int64 v50; // x14
  unsigned __int64 v51; // x13
  __int64 *v52; // x11
  __int64 *v53; // x10
  __int64 v54; // x20
  __int64 v55; // x25
  _QWORD *v56; // x10
  unsigned __int64 v57; // x28
  __int64 *n0xE359B0_8; // x8
  __int64 *n0xE359B0_5; // x26
  __int64 *n0xE359B0_6; // x21
  unsigned __int64 v61; // x8
  __int64 v62; // x0
  __int64 v63; // x8
  __int64 v64; // x11
  _BYTE *v65; // x12
  _QWORD *v66; // x9
  __int64 v67; // x8
  _QWORD *v68; // x10
  _BYTE *v69; // x10
  int v70; // t1
  __int64 v71; // x12
  int v72; // t1
  _QWORD *v73; // x11
  _QWORD *v74; // x10
  __int64 v75; // x12
  __int64 v76; // x9
  _QWORD *v77; // x9
  __int64 v78; // x10
  __int64 *v79; // x9
  __int64 v80; // x10
  __int64 v81; // x11
  __int64 v82; // x21
  __int64 v83; // x0
  __int64 v84; // x0
  __int64 v85; // x8
  __int64 v86; // x25
  __int64 v87; // x0
  __int64 v88; // x8
  __int64 v89; // x25
  __int64 v90; // x0
  unsigned __int64 StatusReg; // [xsp+10h] [xbp-110h]
  int v92; // [xsp+20h] [xbp-100h]
  __int64 v93; // [xsp+28h] [xbp-F8h] BYREF
  __int64 v94; // [xsp+30h] [xbp-F0h]
  __int64 v95; // [xsp+38h] [xbp-E8h]
  _QWORD *v96; // [xsp+40h] [xbp-E0h] BYREF
  _QWORD v97[2]; // [xsp+48h] [xbp-D8h] BYREF
  __int64 v98; // [xsp+58h] [xbp-C8h] BYREF
  __int64 v99; // [xsp+60h] [xbp-C0h] BYREF
  __int64 v100; // [xsp+68h] [xbp-B8h]
  __int64 v101; // [xsp+70h] [xbp-B0h]
  __int64 v102; // [xsp+78h] [xbp-A8h]
  _QWORD *v103; // [xsp+80h] [xbp-A0h] BYREF
  _QWORD v104[2]; // [xsp+88h] [xbp-98h] BYREF
  _QWORD v105[3]; // [xsp+98h] [xbp-88h] BYREF
  __int128 v106; // [xsp+B0h] [xbp-70h] BYREF
  __int128 v107; // [xsp+C0h] [xbp-60h]
  int n1065353216_1; // [xsp+D0h] [xbp-50h]
  __int128 v109; // [xsp+E0h] [xbp-40h] BYREF
  __int128 v110; // [xsp+F0h] [xbp-30h]
  int n1065353216; // [xsp+100h] [xbp-20h]
  __int64 v112; // [xsp+108h] [xbp-18h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v112 = *(_QWORD *)(StatusReg + 40);
  v0 = sub_C89E10();
  sub_C89E20(v0, "[x] DynamicRigidUpdater");
  v104[0] = 0LL;
  v104[1] = 0LL;
  n1065353216 = 1065353216;
  n1065353216_1 = 1065353216;
  v106 = 0u;
  v107 = 0u;
  v109 = 0u;
  v110 = 0u;
  v103 = v104;
  v1 = atomic_load((unsigned __int8 *)0xE35370);
  if ( (v1 & 1) == 0 )
  {
    n0xE359B0 = 0xE359B0uLL;
    n0xE35000 = 0xE35000uLL;
    do
    {
      v12 = atomic_load((unsigned int *)0xE0A500);
      n0xE35000_1 = n0xE35000;
      n0xE359B0_1 = (_QWORD *)n0xE359B0;
      v101 = 0LL;
      v102 = 0LL;
      v92 = v12;
      sub_C44C28(0xE3656CuLL);
      v16 = MEMORY[0xE35930];
      v15 = MEMORY[0xE35938];
      if ( MEMORY[0xE35938] )
        sub_C85BB0(1LL, MEMORY[0xE35938] + 8LL);
      v17 = v102;
      v101 = v16;
      v102 = v15;
      if ( v17 && !sub_C85BE0(-1LL, v17 + 8) )
      {
        (*(void (__fastcall **)(__int64))(*(_QWORD *)v17 + 16LL))(v17);
        sub_C420BC(v17);
      }
      sub_C44CC0(0xE3656CuLL);
      v18 = v101;
      n0xE359B0 = (unsigned __int64)n0xE359B0_1;
      n0xE35000 = n0xE35000_1;
      if ( !v101 )
      {
        if ( v92 >= 1 )
        {
          v105[0] = 1000000LL * (unsigned int)v92;
          sub_C44E04(v105);
        }
        goto LABEL_157;
      }
      v99 = 0LL;
      v100 = 0LL;
      v98 = (__int64)&v99;
      v97[0] = 0LL;
      v97[1] = 0LL;
      v96 = v97;
      sub_C44AF8(0xE35E38uLL);
      sub_52DCC8(&v96, MEMORY[0xE359A8], 0xE359B0uLL);
      sub_C44B24(0xE35E38uLL);
      sub_4734CC(&v93, &v103, &v109, &v106, &v98);
      v19 = v93;
      if ( v93 == v94 && !v100 )
        goto LABEL_146;
      sub_C44AF8(0xE35E38uLL);
      v20 = (_QWORD *)v98;
      if ( (__int64 *)v98 == &v99 )
        goto LABEL_104;
      v21.n64_u64[0] = MEMORY[0xE35E68];
      v22.n64_u64[0] = MEMORY[0xE35E68];
      while ( 2 )
      {
        if ( !v22.n64_u64[0] )
          goto LABEL_97;
        v23 = v20[4];
        v24 = v20[5];
        v26.n64_u64[0] = vcnt_s8(v22).n64_u64[0];
        v25 = v23 ^ (2 * v24);
        v26.n64_u16[0] = vaddlv_u8(v26);
        if ( v26.n64_u32[0] > 1uLL )
        {
          v27 = v23 ^ (2 * v24);
          if ( v25 >= v22.n64_u64[0] )
            v27 = v25 % v22.n64_u64[0];
        }
        else
        {
          v27 = (v22.n64_u64[0] - 1) & v25;
        }
        v28 = *(_QWORD **)(MEMORY[0xE35E60] + 8 * v27);
        if ( !v28 )
          goto LABEL_97;
        n0xE35E70_2 = (_QWORD *)*v28;
        if ( !*v28 )
          goto LABEL_97;
        if ( v26.n64_u32[0] < 2uLL )
        {
          while ( 1 )
          {
            v31 = n0xE35E70_2[1];
            if ( v31 == v25 )
            {
              if ( n0xE35E70_2[2] == v23 && n0xE35E70_2[3] == v24 )
                goto LABEL_48;
            }
            else if ( (v31 & (v22.n64_u64[0] - 1)) != v27 )
            {
              goto LABEL_97;
            }
            n0xE35E70_2 = (_QWORD *)*n0xE35E70_2;
            if ( !n0xE35E70_2 )
              goto LABEL_97;
          }
        }
        while ( 1 )
        {
          v30 = n0xE35E70_2[1];
          if ( v30 == v25 )
            break;
          if ( v30 >= v22.n64_u64[0] )
            v30 %= v22.n64_u64[0];
          if ( v30 != v27 )
            goto LABEL_97;
LABEL_36:
          n0xE35E70_2 = (_QWORD *)*n0xE35E70_2;
          if ( !n0xE35E70_2 )
            goto LABEL_97;
        }
        if ( n0xE35E70_2[2] != v23 || n0xE35E70_2[3] != v24 )
          goto LABEL_36;
LABEL_48:
        v32 = MEMORY[0xE359B0];
        if ( MEMORY[0xE359B0] )
        {
          v33 = n0xE35E70_2[4];
          n0xE359B0_2 = n0xE359B0_1;
          n0xE359B0_3 = (_QWORD *)MEMORY[0xE359B0];
          do
          {
            v36 = n0xE359B0_3[4];
            v37 = v36 >= v33;
            v38 = v36 < v33;
            if ( v37 )
              n0xE359B0_2 = n0xE359B0_3;
            n0xE359B0_3 = (_QWORD *)n0xE359B0_3[v38];
          }
          while ( n0xE359B0_3 );
          if ( n0xE359B0_2 != n0xE359B0_1 )
          {
            v39 = n0xE359B0_2[4];
            v40 = v33 >= v39 ? n0xE359B0_2 : n0xE359B0_1;
            if ( v33 >= v39 )
            {
              n0xE359B0_7 = (_QWORD *)n0xE359B0_2[1];
              if ( n0xE359B0_7 )
              {
                do
                {
                  n0xE359B0_4 = n0xE359B0_7;
                  n0xE359B0_7 = (_QWORD *)*n0xE359B0_7;
                }
                while ( n0xE359B0_7 );
              }
              else
              {
                do
                {
                  n0xE359B0_4 = (_QWORD *)n0xE359B0_2[2];
                  v43 = *n0xE359B0_4 == (_QWORD)n0xE359B0_2;
                  n0xE359B0_2 = n0xE359B0_4;
                }
                while ( !v43 );
              }
              n0xE35E70_3 = n0xE35E70_2;
              if ( *(_QWORD **)(n0xE35000_1 + 2472) == v40 )
                *(_QWORD *)(n0xE35000_1 + 2472) = n0xE359B0_4;
              --MEMORY[0xE359B8];
              sub_4F267C(v32, v40);
              sub_C83B3C(v40, 40LL);
              v21.n64_u64[0] = MEMORY[0xE35E68];
              v25 = n0xE35E70_3[1];
              n0xE35E70_2 = n0xE35E70_3;
              n0xE35000 = n0xE35000_1;
            }
          }
        }
        v45 = (_QWORD *)*n0xE35E70_2;
        v46.n64_u64[0] = vcnt_s8(v21).n64_u64[0];
        v46.n64_u16[0] = vaddlv_u8(v46);
        if ( v46.n64_u32[0] > 1uLL )
        {
          if ( v25 >= v21.n64_u64[0] )
            v25 %= v21.n64_u64[0];
        }
        else
        {
          v25 &= v21.n64_u64[0] - 1;
        }
        n0xE35E70_1 = *(_QWORD **)(MEMORY[0xE35E60] + 8 * v25);
        do
        {
          n0xE35E70 = n0xE35E70_1;
          n0xE35E70_1 = (_QWORD *)*n0xE35E70_1;
        }
        while ( n0xE35E70_1 != n0xE35E70_2 );
        if ( n0xE35E70 == (_QWORD *)0xE35E70 )
          goto LABEL_87;
        v49 = n0xE35E70[1];
        if ( v46.n64_u32[0] > 1uLL )
        {
          if ( v49 >= v21.n64_u64[0] )
            v49 %= v21.n64_u64[0];
        }
        else
        {
          v49 &= v21.n64_u64[0] - 1;
        }
        if ( v49 == v25 )
        {
LABEL_89:
          if ( v45 )
            goto LABEL_90;
        }
        else
        {
LABEL_87:
          if ( !v45 )
            goto LABEL_88;
          v50 = v45[1];
          if ( v46.n64_u32[0] > 1uLL )
          {
            if ( v50 >= v21.n64_u64[0] )
              v50 %= v21.n64_u64[0];
          }
          else
          {
            v50 &= v21.n64_u64[0] - 1;
          }
          if ( v50 != v25 )
          {
LABEL_88:
            *(_QWORD *)(MEMORY[0xE35E60] + 8 * v25) = 0LL;
            v45 = (_QWORD *)*n0xE35E70_2;
            goto LABEL_89;
          }
LABEL_90:
          v51 = v45[1];
          if ( v46.n64_u32[0] > 1uLL )
          {
            if ( v51 >= v21.n64_u64[0] )
              v51 %= v21.n64_u64[0];
          }
          else
          {
            v51 &= v21.n64_u64[0] - 1;
          }
          if ( v51 != v25 )
          {
            *(_QWORD *)(MEMORY[0xE35E60] + 8 * v51) = n0xE35E70;
            v45 = (_QWORD *)*n0xE35E70_2;
          }
        }
        *n0xE35E70 = v45;
        *n0xE35E70_2 = 0LL;
        --MEMORY[0xE35E78];
        sub_C83B3C(n0xE35E70_2, 40LL);
        v21.n64_u64[0] = MEMORY[0xE35E68];
        v22.n64_u64[0] = MEMORY[0xE35E68];
LABEL_97:
        v52 = (__int64 *)v20[1];
        if ( v52 )
        {
          do
          {
            v53 = v52;
            v52 = (__int64 *)*v52;
          }
          while ( v52 );
        }
        else
        {
          do
          {
            v53 = (__int64 *)v20[2];
            v43 = *v53 == (_QWORD)v20;
            v20 = v53;
          }
          while ( !v43 );
        }
        v20 = v53;
        if ( v53 != &v99 )
          continue;
        break;
      }
LABEL_104:
      v54 = v93;
      v55 = v94;
      while ( v54 != v55 )
      {
        v57 = *(_QWORD *)(v54 + 160);
        if ( v57 )
        {
          n0xE359B0_8 = (__int64 *)*n0xE359B0_1;
          if ( *n0xE359B0_1 )
          {
            while ( 1 )
            {
              while ( 1 )
              {
                n0xE359B0_5 = n0xE359B0_8;
                v61 = n0xE359B0_8[4];
                if ( v57 >= v61 )
                  break;
                n0xE359B0_8 = (__int64 *)*n0xE359B0_5;
                n0xE359B0_6 = n0xE359B0_5;
                if ( !*n0xE359B0_5 )
                  goto LABEL_118;
              }
              if ( v61 >= v57 )
                break;
              n0xE359B0_8 = (__int64 *)n0xE359B0_5[1];
              if ( !n0xE359B0_8 )
              {
                n0xE359B0_6 = n0xE359B0_5 + 1;
                goto LABEL_118;
              }
            }
          }
          else
          {
            n0xE359B0_5 = n0xE359B0_1;
            n0xE359B0_6 = n0xE359B0_1;
LABEL_118:
            v62 = sub_C83A84(40LL);
            *(_QWORD *)(v62 + 32) = v57;
            *(_QWORD *)v62 = 0LL;
            *(_QWORD *)(v62 + 8) = 0LL;
            *(_QWORD *)(v62 + 16) = n0xE359B0_5;
            *n0xE359B0_6 = v62;
            v63 = **(_QWORD **)(n0xE35000_1 + 2472);
            if ( v63 )
            {
              *(_QWORD *)(n0xE35000_1 + 2472) = v63;
              v62 = *n0xE359B0_6;
            }
            v64 = MEMORY[0xE359B0];
            v43 = v62 == MEMORY[0xE359B0];
            *(_BYTE *)(v62 + 24) = v62 == MEMORY[0xE359B0];
            if ( !v43 )
            {
              do
              {
                v66 = *(_QWORD **)(v62 + 16);
                if ( (v66[3] & 1) != 0 )
                  break;
                v67 = v66[2];
                v68 = *(_QWORD **)v67;
                if ( *(_QWORD **)v67 == v66 )
                {
                  v71 = *(_QWORD *)(v67 + 8);
                  if ( !v71 || (v72 = *(unsigned __int8 *)(v71 + 24), v65 = (_BYTE *)(v71 + 24), v72 == 1) )
                  {
                    if ( *v66 != v62 )
                    {
                      v73 = (_QWORD *)v66[1];
                      v74 = *(_QWORD **)(v62 + 16);
                      v75 = *v73;
                      v66[1] = *v73;
                      if ( v75 )
                      {
                        *(_QWORD *)(v75 + 16) = v66;
                        v67 = v66[2];
                        v74 = *(_QWORD **)v67;
                      }
                      v73[2] = v67;
                      *(_QWORD *)(v67 + 8LL * (v74 != v66)) = v73;
                      *v73 = v66;
                      v66[2] = v73;
                      v66 = v73;
                      v67 = v73[2];
                      v68 = *(_QWORD **)v67;
                    }
                    *((_BYTE *)v66 + 24) = 1;
                    *(_BYTE *)(v67 + 24) = 0;
                    v76 = v68[1];
                    *(_QWORD *)v67 = v76;
                    if ( v76 )
                      *(_QWORD *)(v76 + 16) = v67;
                    v77 = *(_QWORD **)(v67 + 16);
                    v68[2] = v77;
                    v77[*v77 != v67] = v68;
                    v68[1] = v67;
                    *(_QWORD *)(v67 + 16) = v68;
                    break;
                  }
                }
                else
                {
                  if ( !v68 || (v70 = *((unsigned __int8 *)v68 + 24), v69 = v68 + 3, v70 == 1) )
                  {
                    v78 = *v66;
                    if ( *v66 == v62 )
                    {
                      v81 = *(_QWORD *)(v78 + 8);
                      *v66 = v81;
                      if ( v81 )
                      {
                        *(_QWORD *)(v81 + 16) = v66;
                        v67 = v66[2];
                      }
                      *(_QWORD *)(v78 + 16) = v67;
                      *(_QWORD *)(v67 + 8LL * (*(_QWORD *)v67 != (_QWORD)v66)) = v78;
                      *(_QWORD *)(v78 + 8) = v66;
                      v66[2] = v78;
                      v67 = *(_QWORD *)(v78 + 16);
                      *(_BYTE *)(v78 + 24) = 1;
                      v79 = *(__int64 **)(v67 + 8);
                      *(_BYTE *)(v67 + 24) = 0;
                      v80 = *v79;
                      *(_QWORD *)(v67 + 8) = *v79;
                      if ( !v80 )
                        goto LABEL_105;
                    }
                    else
                    {
                      *((_BYTE *)v66 + 24) = 1;
                      v79 = *(__int64 **)(v67 + 8);
                      *(_BYTE *)(v67 + 24) = 0;
                      v80 = *v79;
                      *(_QWORD *)(v67 + 8) = *v79;
                      if ( !v80 )
                        goto LABEL_105;
                    }
                    *(_QWORD *)(v80 + 16) = v67;
LABEL_105:
                    v56 = *(_QWORD **)(v67 + 16);
                    v79[2] = (__int64)v56;
                    v56[*v56 != v67] = v79;
                    *v79 = v67;
                    *(_QWORD *)(v67 + 16) = v79;
                    break;
                  }
                  v65 = v69;
                }
                *((_BYTE *)v66 + 24) = 1;
                v62 = v67;
                *(_BYTE *)(v67 + 24) = v67 == v64;
                *v65 = 1;
              }
              while ( v67 != v64 );
            }
            ++MEMORY[0xE359B8];
            v57 = *(_QWORD *)(v54 + 160);
          }
          v105[2] = v54 + 88;
          n0xE35000 = n0xE35000_1;
          *(_QWORD *)(sub_528D64(0xE35E60uLL) + 32) = v57;
        }
        v54 += 168LL;
      }
      sub_C44B24(0xE35E38uLL);
      sub_4895D8(v101, &v93, &v98);
      sub_48972C(v101, 0LL);
      v19 = v93;
LABEL_146:
      if ( v19 )
      {
        v82 = v94;
        v83 = v19;
        if ( v94 != v19 )
        {
          do
          {
            v84 = *(_QWORD *)(v82 - 144);
            if ( v84 )
            {
              v85 = *(_QWORD *)(v82 - 128);
              *(_QWORD *)(v82 - 136) = v84;
              sub_C83B3C(v84, v85 - v84);
            }
            v86 = v82 - 168;
            v87 = *(_QWORD *)(v82 - 168);
            if ( v87 )
            {
              v88 = *(_QWORD *)(v82 - 152);
              *(_QWORD *)(v82 - 160) = v87;
              sub_C83B3C(v87, v88 - v87);
            }
            v82 -= 168LL;
          }
          while ( v86 != v19 );
          v83 = v93;
        }
        v94 = v19;
        sub_C83B3C(v83, v95 - v83);
        n0xE35000 = n0xE35000_1;
      }
      sub_527C40(&v96, v97[0]);
      sub_527AB4(&v98, v99);
      n0xE359B0 = (unsigned __int64)n0xE359B0_1;
LABEL_157:
      v89 = v102;
      if ( v102 && !sub_C85BE0(-1LL, v102 + 8) )
      {
        (*(void (__fastcall **)(__int64))(*(_QWORD *)v89 + 16LL))(v89);
        sub_C420BC(v89);
      }
      if ( v18 && v92 > 0 )
      {
        v98 = 1000000LL * (unsigned int)v92;
        sub_C44E04(&v98);
      }
      v11 = atomic_load((unsigned __int8 *)0xE35370);
    }
    while ( (v11 & 1) == 0 );
  }
  sub_527AB4(&v103, v104[0]);
  v2 = (_QWORD *)v107;
  if ( (_QWORD)v107 )
  {
    do
    {
      v3 = (_QWORD *)*v2;
      sub_C83B3C(v2, 40LL);
      v2 = v3;
    }
    while ( v3 );
  }
  v4 = v106;
  *(_QWORD *)&v106 = 0LL;
  if ( v4 )
    sub_C83B3C(v4, 8LL * *((_QWORD *)&v106 + 1));
  v5 = (_QWORD *)v110;
  if ( (_QWORD)v110 )
  {
    do
    {
      v6 = (_QWORD *)*v5;
      sub_C83B3C(v5, 64LL);
      v5 = v6;
    }
    while ( v6 );
  }
  v7 = v109;
  *(_QWORD *)&v109 = 0LL;
  if ( v7 )
    v7 = sub_C83B3C(v7, 8LL * *((_QWORD *)&v109 + 1));
  if ( *(_QWORD *)(StatusReg + 40) == v112 )
    return 0LL;
  v90 = sub_C89D80(v7);
  sub_4734BC(v90);
  return sub_48A430();
}
