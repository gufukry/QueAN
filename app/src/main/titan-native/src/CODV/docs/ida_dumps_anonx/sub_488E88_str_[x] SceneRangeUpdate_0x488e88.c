// sub_488E88_str_[x] SceneRangeUpdate @ 0x488e88
__int64 sub_488E88()
{
  __int64 v0; // x0
  unsigned __int8 v1; // w8
  _QWORD *v2; // x0
  _QWORD *v3; // x19
  __int64 v4; // x0
  _QWORD *v5; // x0
  _QWORD *v6; // x19
  __int64 v7; // x0
  unsigned __int8 v9; // w8
  __int64 v10; // x19
  __int64 v11; // x20
  __int64 v12; // x24
  __int64 v13; // x28
  __int64 v14; // x0
  __int64 v15; // x19
  __int64 v16; // x19
  __int64 v17; // x24
  __int64 v18; // x27
  _QWORD *v19; // x10
  unsigned __int64 v20; // x20
  __int64 *n0xE35998_2; // x8
  __int64 *n0xE35998; // x25
  __int64 *n0xE35998_1; // x26
  unsigned __int64 v24; // x8
  __int64 v25; // x0
  __int64 v26; // x11
  bool v27; // zf
  _BYTE *v28; // x12
  _QWORD *v29; // x9
  __int64 v30; // x8
  _QWORD *v31; // x10
  _BYTE *v32; // x10
  int v33; // t1
  __int64 v34; // x12
  int v35; // t1
  _QWORD *v36; // x11
  _QWORD *v37; // x10
  __int64 v38; // x12
  __int64 v39; // x9
  _QWORD *v40; // x9
  __int64 v41; // x10
  __int64 *v42; // x9
  __int64 v43; // x10
  __int64 v44; // x11
  __int64 v45; // x24
  __int64 v46; // x20
  __int64 v47; // x0
  __int64 v48; // x0
  __int64 v49; // x8
  __int64 v50; // x24
  __int64 v51; // x0
  __int64 v52; // x8
  __int64 v53; // x0
  __int64 v54; // x0
  unsigned __int64 StatusReg; // [xsp+0h] [xbp-100h]
  __int64 v56; // [xsp+18h] [xbp-E8h] BYREF
  __int64 v57; // [xsp+20h] [xbp-E0h]
  __int64 v58; // [xsp+28h] [xbp-D8h]
  _QWORD *v59; // [xsp+30h] [xbp-D0h] BYREF
  _QWORD v60[2]; // [xsp+38h] [xbp-C8h] BYREF
  __int64 v61; // [xsp+48h] [xbp-B8h] BYREF
  __int64 v62; // [xsp+50h] [xbp-B0h] BYREF
  __int64 v63; // [xsp+58h] [xbp-A8h]
  __int64 v64; // [xsp+60h] [xbp-A0h]
  __int64 v65; // [xsp+68h] [xbp-98h]
  _QWORD *v66; // [xsp+70h] [xbp-90h] BYREF
  _QWORD v67[2]; // [xsp+78h] [xbp-88h] BYREF
  __int64 n500000000; // [xsp+88h] [xbp-78h] BYREF
  __int128 v69; // [xsp+90h] [xbp-70h] BYREF
  __int128 v70; // [xsp+A0h] [xbp-60h]
  int n1065353216_1; // [xsp+B0h] [xbp-50h]
  __int128 v72; // [xsp+C0h] [xbp-40h] BYREF
  __int128 v73; // [xsp+D0h] [xbp-30h]
  int n1065353216; // [xsp+E0h] [xbp-20h]
  __int64 v75; // [xsp+E8h] [xbp-18h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v75 = *(_QWORD *)(StatusReg + 40);
  v0 = sub_C89E10();
  sub_C89E20(v0, "[x] SceneRangeUpdater");
  v67[0] = 0LL;
  v67[1] = 0LL;
  n1065353216 = 1065353216;
  v66 = v67;
  v72 = 0u;
  v73 = 0u;
  v70 = 0u;
  v69 = 0u;
  n1065353216_1 = 1065353216;
  v1 = atomic_load((unsigned __int8 *)0xE35370);
  if ( (v1 & 1) == 0 )
  {
    while ( 1 )
    {
      v64 = 0LL;
      v65 = 0LL;
      sub_C44C28(0xE3656CuLL);
      v11 = MEMORY[0xE35920];
      v10 = MEMORY[0xE35928];
      if ( MEMORY[0xE35928] )
        sub_C85BB0(1LL, MEMORY[0xE35928] + 8LL);
      v12 = v65;
      v64 = v11;
      v65 = v10;
      if ( v12 && !sub_C85BE0(-1LL, v12 + 8) )
      {
        (*(void (__fastcall **)(__int64))(*(_QWORD *)v12 + 16LL))(v12);
        sub_C420BC(v12);
      }
      sub_C44CC0(0xE3656CuLL);
      v13 = v64;
      if ( v64 )
        break;
      n500000000 = 500000000LL;
      sub_C44E04(&n500000000);
      v45 = v65;
      if ( v65 )
        goto LABEL_77;
LABEL_12:
      if ( v13 )
      {
        v61 = 10000000000LL;
        sub_C44E04(&v61);
      }
      v9 = atomic_load((unsigned __int8 *)0xE35370);
      if ( (v9 & 1) != 0 )
        goto LABEL_2;
    }
    v62 = 0LL;
    v63 = 0LL;
    v61 = (__int64)&v62;
    v60[0] = 0LL;
    v60[1] = 0LL;
    v59 = v60;
    sub_C44AF8(0xE35E38uLL);
    sub_52DCC8(&v59, MEMORY[0xE35990], 0xE35998uLL);
    v14 = sub_C44B24(0xE35E38uLL);
    sub_481A84(&v56, v14, &v72, &v66, &v61, &v69);
    v15 = v56;
    if ( v56 != v57 || v63 )
    {
      sub_C44AF8(0xE35E38uLL);
      sub_527C40(0xE35990uLL, MEMORY[0xE35998]);
      v17 = v56;
      v16 = v57;
      MEMORY[0xE35990] = 0xE35998uLL;
      MEMORY[0xE359A0] = 0LL;
      MEMORY[0xE35998] = 0LL;
      if ( v56 != v57 )
      {
        v18 = 0LL;
        do
        {
          v20 = *(_QWORD *)(v17 + 160);
          if ( v20 )
          {
            n0xE35998_2 = (__int64 *)MEMORY[0xE35998];
            if ( MEMORY[0xE35998] )
            {
              while ( 1 )
              {
                while ( 1 )
                {
                  n0xE35998_1 = n0xE35998_2;
                  v24 = n0xE35998_2[4];
                  if ( v20 >= v24 )
                    break;
                  n0xE35998_2 = (__int64 *)*n0xE35998_1;
                  n0xE35998 = n0xE35998_1;
                  if ( !*n0xE35998_1 )
                    goto LABEL_36;
                }
                if ( v24 >= v20 )
                  break;
                n0xE35998_2 = (__int64 *)n0xE35998_1[1];
                if ( !n0xE35998_2 )
                {
                  n0xE35998 = n0xE35998_1 + 1;
                  goto LABEL_36;
                }
              }
            }
            else
            {
              n0xE35998 = (__int64 *)0xE35998;
              n0xE35998_1 = (__int64 *)0xE35998;
LABEL_36:
              v25 = sub_C83A84(40LL);
              *(_QWORD *)(v25 + 32) = v20;
              *(_QWORD *)v25 = 0LL;
              *(_QWORD *)(v25 + 8) = 0LL;
              *(_QWORD *)(v25 + 16) = n0xE35998_1;
              *n0xE35998 = v25;
              if ( *MEMORY[0xE35990] )
              {
                MEMORY[0xE35990] = *MEMORY[0xE35990];
                v25 = *n0xE35998;
              }
              v26 = MEMORY[0xE35998];
              v27 = v25 == MEMORY[0xE35998];
              *(_BYTE *)(v25 + 24) = v25 == MEMORY[0xE35998];
              if ( !v27 )
              {
                do
                {
                  v29 = *(_QWORD **)(v25 + 16);
                  if ( (v29[3] & 1) != 0 )
                    break;
                  v30 = v29[2];
                  v31 = *(_QWORD **)v30;
                  if ( *(_QWORD **)v30 == v29 )
                  {
                    v34 = *(_QWORD *)(v30 + 8);
                    if ( !v34 || (v35 = *(unsigned __int8 *)(v34 + 24), v28 = (_BYTE *)(v34 + 24), v35 == 1) )
                    {
                      if ( *v29 != v25 )
                      {
                        v36 = (_QWORD *)v29[1];
                        v37 = *(_QWORD **)(v25 + 16);
                        v38 = *v36;
                        v29[1] = *v36;
                        if ( v38 )
                        {
                          *(_QWORD *)(v38 + 16) = v29;
                          v30 = v29[2];
                          v37 = *(_QWORD **)v30;
                        }
                        v36[2] = v30;
                        *(_QWORD *)(v30 + 8LL * (v37 != v29)) = v36;
                        *v36 = v29;
                        v29[2] = v36;
                        v29 = v36;
                        v30 = v36[2];
                        v31 = *(_QWORD **)v30;
                      }
                      *((_BYTE *)v29 + 24) = 1;
                      *(_BYTE *)(v30 + 24) = 0;
                      v39 = v31[1];
                      *(_QWORD *)v30 = v39;
                      if ( v39 )
                        *(_QWORD *)(v39 + 16) = v30;
                      v40 = *(_QWORD **)(v30 + 16);
                      v31[2] = v40;
                      v40[*v40 != v30] = v31;
                      v31[1] = v30;
                      *(_QWORD *)(v30 + 16) = v31;
                      break;
                    }
                  }
                  else
                  {
                    if ( !v31 || (v33 = *((unsigned __int8 *)v31 + 24), v32 = v31 + 3, v33 == 1) )
                    {
                      v41 = *v29;
                      if ( *v29 == v25 )
                      {
                        v44 = *(_QWORD *)(v41 + 8);
                        *v29 = v44;
                        if ( v44 )
                        {
                          *(_QWORD *)(v44 + 16) = v29;
                          v30 = v29[2];
                        }
                        *(_QWORD *)(v41 + 16) = v30;
                        *(_QWORD *)(v30 + 8LL * (*(_QWORD *)v30 != (_QWORD)v29)) = v41;
                        *(_QWORD *)(v41 + 8) = v29;
                        v29[2] = v41;
                        v30 = *(_QWORD *)(v41 + 16);
                        *(_BYTE *)(v41 + 24) = 1;
                        v42 = *(__int64 **)(v30 + 8);
                        *(_BYTE *)(v30 + 24) = 0;
                        v43 = *v42;
                        *(_QWORD *)(v30 + 8) = *v42;
                        if ( !v43 )
                          goto LABEL_25;
                      }
                      else
                      {
                        *((_BYTE *)v29 + 24) = 1;
                        v42 = *(__int64 **)(v30 + 8);
                        *(_BYTE *)(v30 + 24) = 0;
                        v43 = *v42;
                        *(_QWORD *)(v30 + 8) = *v42;
                        if ( !v43 )
                          goto LABEL_25;
                      }
                      *(_QWORD *)(v43 + 16) = v30;
LABEL_25:
                      v19 = *(_QWORD **)(v30 + 16);
                      v42[2] = (__int64)v19;
                      v19[*v19 != v30] = v42;
                      *v42 = v30;
                      *(_QWORD *)(v30 + 16) = v42;
                      break;
                    }
                    v28 = v32;
                  }
                  *((_BYTE *)v29 + 24) = 1;
                  v25 = v30;
                  *(_BYTE *)(v30 + 24) = v30 == v26;
                  *v28 = 1;
                }
                while ( v30 != v26 );
              }
              MEMORY[0xE359A0] = ++v18;
            }
          }
          v17 += 168LL;
        }
        while ( v17 != v16 );
      }
      sub_C44B24(0xE35E38uLL);
      sub_4895D8(v64, &v56, &v61);
      sub_48972C(v64, 0LL);
      v15 = v56;
    }
    if ( v15 )
    {
      v46 = v57;
      v47 = v15;
      if ( v57 != v15 )
      {
        do
        {
          v48 = *(_QWORD *)(v46 - 144);
          if ( v48 )
          {
            v49 = *(_QWORD *)(v46 - 128);
            *(_QWORD *)(v46 - 136) = v48;
            sub_C83B3C(v48, v49 - v48);
          }
          v50 = v46 - 168;
          v51 = *(_QWORD *)(v46 - 168);
          if ( v51 )
          {
            v52 = *(_QWORD *)(v46 - 152);
            *(_QWORD *)(v46 - 160) = v51;
            sub_C83B3C(v51, v52 - v51);
          }
          v46 -= 168LL;
        }
        while ( v50 != v15 );
        v47 = v56;
      }
      v57 = v15;
      sub_C83B3C(v47, v58 - v47);
    }
    sub_527C40(&v59, v60[0]);
    sub_527AB4(&v61, v62);
    v45 = v65;
    if ( !v65 )
      goto LABEL_12;
LABEL_77:
    if ( !sub_C85BE0(-1LL, v45 + 8) )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v45 + 16LL))(v45);
      sub_C420BC(v45);
    }
    goto LABEL_12;
  }
LABEL_2:
  v2 = (_QWORD *)v70;
  if ( (_QWORD)v70 )
  {
    do
    {
      v3 = (_QWORD *)*v2;
      sub_C83B3C(v2, 40LL);
      v2 = v3;
    }
    while ( v3 );
  }
  v4 = v69;
  *(_QWORD *)&v69 = 0LL;
  if ( v4 )
    sub_C83B3C(v4, 8LL * *((_QWORD *)&v69 + 1));
  sub_527AB4(&v66, v67[0]);
  v5 = (_QWORD *)v73;
  if ( (_QWORD)v73 )
  {
    do
    {
      v6 = (_QWORD *)*v5;
      sub_C83B3C(v5, 64LL);
      v5 = v6;
    }
    while ( v6 );
  }
  v7 = v72;
  *(_QWORD *)&v72 = 0LL;
  if ( v7 )
    v7 = sub_C83B3C(v7, 8LL * *((_QWORD *)&v72 + 1));
  if ( *(_QWORD *)(StatusReg + 40) == v75 )
    return 0LL;
  v53 = sub_C89D80(v7);
  v54 = sub_4734BC(v53);
  return sub_4895B0(v54);
}
