// sub_48A430_str_[x] HeightFieldUpdat @ 0x48a430
__int64 sub_48A430()
{
  __int64 v0; // x0
  unsigned __int8 v1; // w8
  __int64 v2; // x0
  unsigned __int8 v4; // w8
  __int64 v5; // x19
  __int64 v6; // x20
  __int64 v7; // x24
  __int64 v8; // x0
  __int64 v9; // x21
  __int64 v10; // x19
  __int64 v11; // x24
  __int64 v12; // x28
  __int64 v13; // x19
  _QWORD *v14; // x10
  unsigned __int64 v15; // x22
  __int64 *n0xE359C8_2; // x8
  __int64 *n0xE359C8; // x20
  __int64 *n0xE359C8_1; // x23
  unsigned __int64 v19; // x8
  __int64 v20; // x0
  __int64 v21; // x11
  bool v22; // zf
  _BYTE *v23; // x12
  _QWORD *v24; // x9
  __int64 v25; // x8
  _QWORD *v26; // x10
  _BYTE *v27; // x10
  int v28; // t1
  __int64 v29; // x12
  int v30; // t1
  _QWORD *v31; // x11
  _QWORD *v32; // x10
  __int64 v33; // x12
  __int64 v34; // x9
  _QWORD *v35; // x9
  __int64 v36; // x10
  __int64 *v37; // x9
  __int64 v38; // x10
  __int64 v39; // x11
  __int64 v40; // x24
  __int64 v41; // x20
  __int64 v42; // x0
  __int64 v43; // x0
  __int64 v44; // x8
  __int64 v45; // x22
  __int64 v46; // x0
  __int64 v47; // x8
  __int64 v48; // x0
  __int64 v49; // x0
  __int64 v50; // x1
  __int64 v51; // x2
  unsigned __int64 StatusReg; // [xsp+0h] [xbp-B0h]
  __int64 v53; // [xsp+10h] [xbp-A0h] BYREF
  __int64 v54; // [xsp+18h] [xbp-98h]
  __int64 v55; // [xsp+20h] [xbp-90h]
  __int64 v56; // [xsp+28h] [xbp-88h] BYREF
  __int64 v57; // [xsp+30h] [xbp-80h] BYREF
  __int64 v58; // [xsp+38h] [xbp-78h]
  __int64 v59; // [xsp+40h] [xbp-70h]
  __int64 v60; // [xsp+48h] [xbp-68h]
  _QWORD *v61; // [xsp+50h] [xbp-60h] BYREF
  _QWORD v62[2]; // [xsp+58h] [xbp-58h] BYREF
  _QWORD *v63; // [xsp+68h] [xbp-48h] BYREF
  _QWORD v64[2]; // [xsp+70h] [xbp-40h] BYREF
  _QWORD *v65; // [xsp+80h] [xbp-30h] BYREF
  _QWORD v66[2]; // [xsp+88h] [xbp-28h] BYREF
  __int64 n1000000000; // [xsp+98h] [xbp-18h] BYREF
  __int64 v68; // [xsp+A0h] [xbp-10h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v68 = *(_QWORD *)(StatusReg + 40);
  v0 = sub_C89E10();
  sub_C89E20(v0, "[x] HeightFieldUpdater");
  v66[0] = 0LL;
  v66[1] = 0LL;
  v62[0] = 0LL;
  v62[1] = 0LL;
  v64[1] = 0LL;
  v65 = v66;
  v63 = v64;
  v64[0] = 0LL;
  v61 = v62;
  v1 = atomic_load((unsigned __int8 *)0xE35370);
  if ( (v1 & 1) == 0 )
  {
    while ( 1 )
    {
      v59 = 0LL;
      v60 = 0LL;
      sub_C44C28(0xE3656CuLL);
      v6 = MEMORY[0xE35940];
      v5 = MEMORY[0xE35948];
      if ( MEMORY[0xE35948] )
        sub_C85BB0(1LL, MEMORY[0xE35948] + 8LL);
      v7 = v60;
      v59 = v6;
      v60 = v5;
      if ( v7 && !sub_C85BE0(-1LL, v7 + 8) )
      {
        (*(void (__fastcall **)(__int64))(*(_QWORD *)v7 + 16LL))(v7);
        sub_C420BC(v7);
      }
      v8 = sub_C44CC0(0xE3656CuLL);
      v9 = v59;
      if ( v59 )
        break;
      n1000000000 = 1000000000LL;
      sub_C44E04(&n1000000000);
      v40 = v60;
      if ( v60 )
        goto LABEL_69;
LABEL_4:
      if ( v9 )
      {
        v56 = 15000000000LL;
        sub_C44E04(&v56);
      }
      v4 = atomic_load((unsigned __int8 *)0xE35370);
      if ( (v4 & 1) != 0 )
        goto LABEL_2;
    }
    v57 = 0LL;
    v58 = 0LL;
    v56 = (__int64)&v57;
    sub_47BD70(&v53, v8, &v65, &v63, &v61, &v56);
    v10 = v53;
    if ( v53 != v54 || v58 )
    {
      sub_C44AF8(0xE35E38uLL);
      sub_527C40(0xE359C0uLL, MEMORY[0xE359C8]);
      v11 = v53;
      v12 = v54;
      MEMORY[0xE359C0] = 0xE359C8uLL;
      MEMORY[0xE359D0] = 0LL;
      MEMORY[0xE359C8] = 0LL;
      if ( v53 != v54 )
      {
        v13 = 0LL;
        do
        {
          v15 = *(_QWORD *)(v11 + 160);
          if ( v15 )
          {
            n0xE359C8_2 = (__int64 *)MEMORY[0xE359C8];
            if ( MEMORY[0xE359C8] )
            {
              while ( 1 )
              {
                while ( 1 )
                {
                  n0xE359C8_1 = n0xE359C8_2;
                  v19 = n0xE359C8_2[4];
                  if ( v15 >= v19 )
                    break;
                  n0xE359C8_2 = (__int64 *)*n0xE359C8_1;
                  n0xE359C8 = n0xE359C8_1;
                  if ( !*n0xE359C8_1 )
                    goto LABEL_28;
                }
                if ( v19 >= v15 )
                  break;
                n0xE359C8_2 = (__int64 *)n0xE359C8_1[1];
                if ( !n0xE359C8_2 )
                {
                  n0xE359C8 = n0xE359C8_1 + 1;
                  goto LABEL_28;
                }
              }
            }
            else
            {
              n0xE359C8 = (__int64 *)0xE359C8;
              n0xE359C8_1 = (__int64 *)0xE359C8;
LABEL_28:
              v20 = sub_C83A84(40LL);
              *(_QWORD *)(v20 + 32) = v15;
              *(_QWORD *)v20 = 0LL;
              *(_QWORD *)(v20 + 8) = 0LL;
              *(_QWORD *)(v20 + 16) = n0xE359C8_1;
              *n0xE359C8 = v20;
              if ( *MEMORY[0xE359C0] )
              {
                MEMORY[0xE359C0] = *MEMORY[0xE359C0];
                v20 = *n0xE359C8;
              }
              v21 = MEMORY[0xE359C8];
              v22 = v20 == MEMORY[0xE359C8];
              *(_BYTE *)(v20 + 24) = v20 == MEMORY[0xE359C8];
              if ( !v22 )
              {
                do
                {
                  v24 = *(_QWORD **)(v20 + 16);
                  if ( (v24[3] & 1) != 0 )
                    break;
                  v25 = v24[2];
                  v26 = *(_QWORD **)v25;
                  if ( *(_QWORD **)v25 == v24 )
                  {
                    v29 = *(_QWORD *)(v25 + 8);
                    if ( !v29 || (v30 = *(unsigned __int8 *)(v29 + 24), v23 = (_BYTE *)(v29 + 24), v30 == 1) )
                    {
                      if ( *v24 != v20 )
                      {
                        v31 = (_QWORD *)v24[1];
                        v32 = *(_QWORD **)(v20 + 16);
                        v33 = *v31;
                        v24[1] = *v31;
                        if ( v33 )
                        {
                          *(_QWORD *)(v33 + 16) = v24;
                          v25 = v24[2];
                          v32 = *(_QWORD **)v25;
                        }
                        v31[2] = v25;
                        *(_QWORD *)(v25 + 8LL * (v32 != v24)) = v31;
                        *v31 = v24;
                        v24[2] = v31;
                        v24 = v31;
                        v25 = v31[2];
                        v26 = *(_QWORD **)v25;
                      }
                      *((_BYTE *)v24 + 24) = 1;
                      *(_BYTE *)(v25 + 24) = 0;
                      v34 = v26[1];
                      *(_QWORD *)v25 = v34;
                      if ( v34 )
                        *(_QWORD *)(v34 + 16) = v25;
                      v35 = *(_QWORD **)(v25 + 16);
                      v26[2] = v35;
                      v35[*v35 != v25] = v26;
                      v26[1] = v25;
                      *(_QWORD *)(v25 + 16) = v26;
                      break;
                    }
                  }
                  else
                  {
                    if ( !v26 || (v28 = *((unsigned __int8 *)v26 + 24), v27 = v26 + 3, v28 == 1) )
                    {
                      v36 = *v24;
                      if ( *v24 == v20 )
                      {
                        v39 = *(_QWORD *)(v36 + 8);
                        *v24 = v39;
                        if ( v39 )
                        {
                          *(_QWORD *)(v39 + 16) = v24;
                          v25 = v24[2];
                        }
                        *(_QWORD *)(v36 + 16) = v25;
                        *(_QWORD *)(v25 + 8LL * (*(_QWORD *)v25 != (_QWORD)v24)) = v36;
                        *(_QWORD *)(v36 + 8) = v24;
                        v24[2] = v36;
                        v25 = *(_QWORD *)(v36 + 16);
                        *(_BYTE *)(v36 + 24) = 1;
                        v37 = *(__int64 **)(v25 + 8);
                        *(_BYTE *)(v25 + 24) = 0;
                        v38 = *v37;
                        *(_QWORD *)(v25 + 8) = *v37;
                        if ( !v38 )
                          goto LABEL_17;
                      }
                      else
                      {
                        *((_BYTE *)v24 + 24) = 1;
                        v37 = *(__int64 **)(v25 + 8);
                        *(_BYTE *)(v25 + 24) = 0;
                        v38 = *v37;
                        *(_QWORD *)(v25 + 8) = *v37;
                        if ( !v38 )
                          goto LABEL_17;
                      }
                      *(_QWORD *)(v38 + 16) = v25;
LABEL_17:
                      v14 = *(_QWORD **)(v25 + 16);
                      v37[2] = (__int64)v14;
                      v14[*v14 != v25] = v37;
                      *v37 = v25;
                      *(_QWORD *)(v25 + 16) = v37;
                      break;
                    }
                    v23 = v27;
                  }
                  *((_BYTE *)v24 + 24) = 1;
                  v20 = v25;
                  *(_BYTE *)(v25 + 24) = v25 == v21;
                  *v23 = 1;
                }
                while ( v25 != v21 );
              }
              MEMORY[0xE359D0] = ++v13;
            }
          }
          v11 += 168LL;
        }
        while ( v11 != v12 );
      }
      sub_C44B24(0xE35E38uLL);
      sub_48AA8C(v59, &v53, &v56);
      sub_48ABE0(v59, 0LL);
      v10 = v53;
    }
    if ( v10 )
    {
      v41 = v54;
      v42 = v10;
      if ( v54 != v10 )
      {
        do
        {
          v43 = *(_QWORD *)(v41 - 144);
          if ( v43 )
          {
            v44 = *(_QWORD *)(v41 - 128);
            *(_QWORD *)(v41 - 136) = v43;
            sub_C83B3C(v43, v44 - v43);
          }
          v45 = v41 - 168;
          v46 = *(_QWORD *)(v41 - 168);
          if ( v46 )
          {
            v47 = *(_QWORD *)(v41 - 152);
            *(_QWORD *)(v41 - 160) = v46;
            sub_C83B3C(v46, v47 - v46);
          }
          v41 -= 168LL;
        }
        while ( v45 != v10 );
        v42 = v53;
      }
      v54 = v10;
      sub_C83B3C(v42, v55 - v42);
    }
    sub_527C40(&v56, v57);
    v40 = v60;
    if ( !v60 )
      goto LABEL_4;
LABEL_69:
    if ( !sub_C85BE0(-1LL, v40 + 8) )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v40 + 16LL))(v40);
      sub_C420BC(v40);
    }
    goto LABEL_4;
  }
LABEL_2:
  sub_527C40(&v61, v62[0]);
  sub_527AB4(&v63, v64[0]);
  v2 = sub_527AB4(&v65, v66[0]);
  if ( *(_QWORD *)(StatusReg + 40) == v68 )
    return 0LL;
  v48 = sub_C89D80(v2);
  v49 = sub_4734BC(v48);
  return sub_48AA8C(v49, v50, v51);
}
