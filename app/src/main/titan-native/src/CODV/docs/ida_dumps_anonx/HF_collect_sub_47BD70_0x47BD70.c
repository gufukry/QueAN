// HF_collect_sub_47BD70 @ 0x47BD70
__int64 __usercall sub_47BD70@<X0>(
        __int64 **a1@<X1>,
        __int64 a2@<X2>,
        _QWORD *a3@<X3>,
        _QWORD *a4@<X4>,
        _QWORD *a5@<X8>)
{
  unsigned __int64 StatusReg; // x27
  unsigned __int64 *v11; // x24
  unsigned __int64 *v12; // x25
  _QWORD *v13; // x26
  _QWORD *v14; // x28
  _QWORD *v15; // x10
  unsigned __int64 v16; // x8
  unsigned __int64 v17; // x9
  _QWORD *v18; // x0
  unsigned __int64 v19; // x11
  char v20; // w12
  unsigned __int64 v21; // x11
  _QWORD *v22; // x11
  unsigned __int64 v23; // x10
  bool v24; // zf
  char v25; // w10
  unsigned __int64 v26; // x10
  bool v27; // zf
  _QWORD *v28; // x10
  _QWORD *v29; // x0
  unsigned __int64 v30; // x11
  char v31; // w12
  unsigned __int64 v32; // x11
  _QWORD *v33; // x11
  unsigned __int64 v34; // x10
  bool v35; // zf
  char v36; // w9
  unsigned __int64 v37; // x9
  bool v38; // zf
  char v39; // w8
  __int128 *v40; // x19
  __int128 *v41; // x25
  __int64 **v42; // x24
  __int64 *v43; // x26
  __int64 v44; // x1
  __int128 v45; // q0
  __int64 v46; // x8
  __int64 *v47; // x8
  __int64 **v48; // x9
  _QWORD *v49; // x24
  __int64 **v50; // x9
  _QWORD *v51; // x19
  _QWORD *v52; // x8
  _QWORD *v53; // x20
  _QWORD *v54; // x24
  _QWORD *v55; // t1
  _QWORD *v56; // x0
  unsigned __int64 v57; // x9
  _QWORD *v58; // x8
  _QWORD *v59; // x10
  unsigned __int64 v60; // x11
  bool v61; // cf
  __int64 v62; // x11
  unsigned __int64 v63; // x10
  _QWORD *v64; // x22
  _QWORD *v65; // x10
  _QWORD *v66; // x9
  _QWORD *v67; // x9
  _QWORD *v68; // x8
  _QWORD *v69; // x9
  _QWORD *v70; // x8
  __int64 v71; // x8
  __int64 v72; // x21
  __int64 n336; // x19
  unsigned __int64 n2; // x20
  __int64 result; // x0
  __int64 v76; // x0
  __int64 v77; // x1
  __int64 v78; // x2
  _QWORD *v79; // [xsp+0h] [xbp-100h]
  _QWORD v80[3]; // [xsp+10h] [xbp-F0h] BYREF
  __int64 *v81; // [xsp+28h] [xbp-D8h] BYREF
  _QWORD v82[2]; // [xsp+30h] [xbp-D0h] BYREF
  _QWORD *v83; // [xsp+40h] [xbp-C0h] BYREF
  _QWORD v84[2]; // [xsp+48h] [xbp-B8h] BYREF
  __int128 *v85; // [xsp+58h] [xbp-A8h] BYREF
  __int128 *v86; // [xsp+60h] [xbp-A0h]
  __int64 v87; // [xsp+68h] [xbp-98h]
  _QWORD *v88; // [xsp+70h] [xbp-90h] BYREF
  __int64 v89; // [xsp+78h] [xbp-88h] BYREF
  unsigned __int64 *v90; // [xsp+88h] [xbp-78h] BYREF
  unsigned __int64 *v91; // [xsp+90h] [xbp-70h]
  __int64 v92; // [xsp+98h] [xbp-68h]
  char v93; // [xsp+A7h] [xbp-59h] BYREF
  _QWORD v94[3]; // [xsp+A8h] [xbp-58h] BYREF
  _QWORD v95[2]; // [xsp+C0h] [xbp-40h] BYREF
  _QWORD *v96; // [xsp+D0h] [xbp-30h] BYREF
  __int64 *v97; // [xsp+D8h] [xbp-28h] BYREF
  _QWORD *v98; // [xsp+E0h] [xbp-20h] BYREF
  __int64 **v99; // [xsp+E8h] [xbp-18h] BYREF
  __int64 v100; // [xsp+F0h] [xbp-10h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v100 = *(_QWORD *)(StatusReg + 40);
  sub_472948(&v90, 7LL);
  sub_475D40(&v88, v90, v91, v94);
  v11 = v90;
  v12 = v91;
  v85 = 0LL;
  v86 = 0LL;
  v87 = 0LL;
  v94[0] = &v85;
  if ( v90 == v91 )
  {
    v42 = a1 + 1;
    goto LABEL_68;
  }
  v79 = a5;
  v13 = a1 + 1;
  v14 = (_QWORD *)(a2 + 8);
  while ( 2 )
  {
    v15 = (_QWORD *)*v13;
    if ( !*v13 )
    {
LABEL_3:
      sub_4E4904(v94, v11);
      goto LABEL_4;
    }
    v17 = *v11;
    v16 = v11[1];
    v18 = a1 + 1;
    do
    {
      v19 = v15[4];
      if ( v19 >= v17 )
        v20 = 1;
      else
        v20 = -1;
      if ( v19 == v17 )
      {
        v21 = v15[5];
        if ( v21 >= v16 )
        {
          v20 = 1;
          if ( v21 != v16 )
            goto LABEL_17;
LABEL_16:
          v20 = 0;
          goto LABEL_17;
        }
        v20 = -1;
        if ( v21 == v16 )
          goto LABEL_16;
      }
LABEL_17:
      v22 = v15;
      if ( v20 < 0 )
        v22 = v18;
      v18 = v22;
      v15 = *(_QWORD **)((char *)v15 + ((unsigned __int64)((unsigned __int8)v20 & 0x80) >> 4));
    }
    while ( v15 );
    if ( v22 == v13 )
      goto LABEL_3;
    v23 = v22[4];
    v24 = v23 == v17;
    if ( v23 <= v17 )
      v25 = 1;
    else
      v25 = -1;
    if ( v24 )
    {
      v26 = v22[5];
      v27 = v26 == v16;
      v25 = v26 <= v16 ? 1 : -1;
      if ( v27 )
        v25 = 0;
    }
    if ( v25 < 0 )
      goto LABEL_3;
    v28 = (_QWORD *)*v14;
    if ( !*v14 )
      goto LABEL_4;
    v29 = (_QWORD *)(a2 + 8);
    while ( 2 )
    {
      v30 = v28[4];
      if ( v30 >= v17 )
        v31 = 1;
      else
        v31 = -1;
      if ( v30 == v17 )
      {
        v32 = v28[5];
        if ( v32 >= v16 )
        {
          v31 = 1;
          if ( v32 != v16 )
            goto LABEL_43;
        }
        else
        {
          v31 = -1;
          if ( v32 != v16 )
            goto LABEL_43;
        }
        v31 = 0;
      }
LABEL_43:
      v33 = v28;
      if ( v31 < 0 )
        v33 = v29;
      v29 = v33;
      v28 = *(_QWORD **)((char *)v28 + ((unsigned __int64)((unsigned __int8)v31 & 0x80) >> 4));
      if ( v28 )
        continue;
      break;
    }
    if ( v33 != v14 )
    {
      v34 = v33[4];
      v35 = v34 == v17;
      if ( v34 <= v17 )
        v36 = 1;
      else
        v36 = -1;
      if ( v35 )
      {
        v37 = v33[5];
        v38 = v37 == v16;
        if ( v37 <= v16 )
          v39 = 1;
        else
          v39 = -1;
        if ( v38 )
          v36 = 0;
        else
          v36 = v39;
      }
      if ( (v36 & 0x80) == 0 )
        goto LABEL_3;
    }
LABEL_4:
    v11 += 2;
    if ( v11 != v12 )
      continue;
    break;
  }
  v41 = v85;
  v40 = v86;
  v42 = a1 + 1;
  if ( v85 == v86 )
  {
    a5 = v79;
  }
  else
  {
    a5 = v79;
    do
    {
      v43 = (__int64 *)sub_4E4494(a1, a1 + 1, v94, &v83, v41);
      if ( !*v43 )
      {
        v44 = sub_C83A84(48LL);
        v45 = *v41;
        v46 = v94[0];
        *(_QWORD *)v44 = 0LL;
        *(_QWORD *)(v44 + 8) = 0LL;
        *(_OWORD *)(v44 + 32) = v45;
        *(_QWORD *)(v44 + 16) = v46;
        *v43 = v44;
        v47 = (__int64 *)**a1;
        if ( v47 )
          *a1 = v47;
        sub_4E4750(a1[1]);
        a1[2] = (__int64 *)((char *)a1[2] + 1);
      }
      ++v41;
    }
    while ( v41 != v40 );
  }
LABEL_68:
  v48 = (__int64 **)*a1;
  v84[0] = 0LL;
  v84[1] = 0LL;
  v95[0] = v48;
  v83 = v84;
  v98 = v88;
  v99 = v42;
  v97 = &v89;
  v81 = (__int64 *)&v83;
  v82[0] = v84;
  sub_4E5B08(v94, v95, &v99, &v98, &v97, &v81, &v96);
  v49 = v83;
  if ( v83 != v84 )
  {
    do
    {
      sub_5286DC(a1, v49 + 4);
      v69 = (_QWORD *)v49[1];
      if ( v69 )
      {
        do
        {
          v70 = v69;
          v69 = (_QWORD *)*v69;
        }
        while ( v69 );
      }
      else
      {
        do
        {
          v70 = (_QWORD *)v49[2];
          v24 = *v70 == (_QWORD)v49;
          v49 = v70;
        }
        while ( !v24 );
      }
      v49 = v70;
    }
    while ( v70 != v84 );
  }
  v82[0] = 0LL;
  v82[1] = 0LL;
  v80[0] = a3;
  v80[1] = &v81;
  v80[2] = a2;
  v81 = v82;
  sub_47C514(a5, &v85, v80);
  v51 = a3 + 1;
  v50 = (__int64 **)*a3;
  v96 = v82;
  v97 = v81;
  v52 = (_QWORD *)*a4;
  v98 = a3 + 1;
  v99 = v50;
  v95[0] = a4;
  v95[1] = v52;
  sub_4E5EA0(v94, &v99, &v98, &v97, &v96, v95, &v93);
  v55 = (_QWORD *)*a4;
  v53 = a4 + 1;
  v54 = v55;
  if ( v55 != v53 )
  {
    v56 = (_QWORD *)a3[1];
    if ( v56 )
    {
LABEL_71:
      v57 = v54[4];
      v58 = a3 + 1;
      v59 = v56;
      do
      {
        v60 = v59[4];
        v61 = v60 >= v57;
        v62 = v60 < v57;
        if ( v61 )
          v58 = v59;
        v59 = (_QWORD *)v59[v62];
      }
      while ( v59 );
      if ( v58 != v51 )
      {
        v63 = v58[4];
        v64 = v57 >= v63 ? v58 : a3 + 1;
        if ( v57 >= v63 )
        {
          v65 = (_QWORD *)v58[1];
          if ( v65 )
          {
            do
            {
              v66 = v65;
              v65 = (_QWORD *)*v65;
            }
            while ( v65 );
          }
          else
          {
            do
            {
              v66 = (_QWORD *)v58[2];
              v24 = *v66 == (_QWORD)v58;
              v58 = v66;
            }
            while ( !v24 );
          }
          if ( (_QWORD *)*a3 == v64 )
            *a3 = v66;
          --a3[2];
          sub_4F267C(v56, v64);
          sub_C83B3C(v64, 40LL);
        }
      }
      while ( 1 )
      {
        v67 = (_QWORD *)v54[1];
        if ( v67 )
        {
          do
          {
            v68 = v67;
            v67 = (_QWORD *)*v67;
          }
          while ( v67 );
        }
        else
        {
          do
          {
            v68 = (_QWORD *)v54[2];
            v24 = *v68 == (_QWORD)v54;
            v54 = v68;
          }
          while ( !v24 );
        }
        if ( v68 == v53 )
          break;
        v56 = (_QWORD *)*v51;
        v54 = v68;
        if ( *v51 )
          goto LABEL_71;
      }
    }
  }
  v72 = *a5;
  v71 = a5[1];
  if ( *a5 != v71 )
  {
    n336 = v71 - v72;
    n2 = 0xCF3CF3CF3CF3CF3DLL * ((v71 - v72) >> 3);
    sub_C89DE0(4LL, "PhysX", &unk_F76AE, n2);
    sub_C89DE0(4LL, "PhysX", &unk_CDB9E, &qword_105BE7);
    if ( n2 >= 2 )
    {
      sub_C89DE0(4LL, "PhysX", &unk_CDB9E, &qword_105BE7);
      if ( n336 != 336 )
        sub_C89DE0(4LL, "PhysX", &unk_CDB9E, &qword_105BE7);
    }
  }
  sub_527C40(&v81, v82[0]);
  sub_527AB4(&v83, v84[0]);
  if ( v85 )
  {
    v86 = v85;
    sub_C83B3C(v85, v87 - (_QWORD)v85);
  }
  sub_527AB4(&v88, v89);
  result = (__int64)v90;
  if ( v90 )
  {
    v91 = v90;
    result = sub_C83B3C(v90, v92 - (_QWORD)v90);
  }
  if ( *(_QWORD *)(StatusReg + 40) != v100 )
  {
    v76 = sub_C89D80(result);
    return sub_47C514(v76, v77, v78);
  }
  return result;
}
