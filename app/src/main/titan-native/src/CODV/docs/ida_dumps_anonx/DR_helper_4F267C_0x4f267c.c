// DR_helper_4F267C @ 0x4f267c
__int64 **__fastcall sub_4F267C(__int64 **result, __int64 *a2)
{
  __int64 v2; // x9
  __int64 *v3; // x10
  __int64 *v4; // x8
  __int64 **v5; // x12
  int v6; // w11
  __int64 *v7; // x8
  int v8; // w12
  __int64 *v9; // x13
  __int64 *v10; // x14
  __int64 v11; // x13
  __int64 v12; // x14
  __int64 *v13; // x10
  __int64 *v14; // x11
  __int64 *v15; // x11
  __int64 v16; // x12
  __int64 *v17; // x12
  __int64 *v18; // x13
  __int64 **v19; // x12
  _QWORD *v20; // x10
  __int64 *v21; // x11
  __int64 v22; // x10
  __int64 v23; // x12
  __int64 *v24; // x12
  __int64 *v25; // x13
  __int64 **v26; // x12
  _QWORD *v27; // x11
  __int64 *v28; // x10
  __int64 v29; // x9
  __int64 **v30; // x9
  __int64 *v31; // x11
  __int64 v32; // x8
  __int64 *v33; // x9
  __int64 v34; // x10
  __int64 *v35; // x10
  __int64 v36; // x11
  __int64 v37; // x9
  __int64 **v38; // x9
  __int64 *v39; // x11
  __int64 *v40; // x8
  __int64 v41; // x9
  __int64 v42; // x10
  __int64 *v43; // x10
  __int64 *v44; // x11

  v2 = *a2;
  v3 = a2;
  if ( *a2 )
  {
    v4 = (__int64 *)a2[1];
    if ( !v4 )
    {
      v3 = a2;
      v5 = (__int64 **)a2[2];
      v6 = 0;
      *(_QWORD *)(v2 + 16) = v5;
      v7 = *v5;
      if ( *v5 == a2 )
        goto LABEL_10;
LABEL_6:
      v5[1] = (__int64 *)v2;
      v8 = *((unsigned __int8 *)v3 + 24);
      if ( v3 == a2 )
        goto LABEL_7;
LABEL_16:
      v9 = (__int64 *)a2[2];
      v10 = (__int64 *)*v9;
      v3[2] = (__int64)v9;
      v9[v10 != a2] = (__int64)v3;
      v12 = *a2;
      v11 = a2[1];
      *(_QWORD *)(v12 + 16) = v3;
      *v3 = v12;
      v3[1] = v11;
      if ( v11 )
        *(_QWORD *)(v11 + 16) = v3;
      if ( result == (__int64 **)a2 )
        result = (__int64 **)v3;
      *((_BYTE *)v3 + 24) = *((_BYTE *)a2 + 24);
      if ( !result )
        return result;
      goto LABEL_21;
    }
    do
    {
      v3 = v4;
      v4 = (__int64 *)*v4;
    }
    while ( v4 );
  }
  v2 = v3[1];
  if ( !v2 )
  {
    v5 = (__int64 **)v3[2];
    v6 = 1;
    v7 = *v5;
    if ( *v5 == v3 )
      goto LABEL_10;
    goto LABEL_6;
  }
  v5 = (__int64 **)v3[2];
  v6 = 0;
  *(_QWORD *)(v2 + 16) = v5;
  v7 = *v5;
  if ( *v5 != v3 )
    goto LABEL_6;
LABEL_10:
  *v5 = (__int64 *)v2;
  if ( v3 == (__int64 *)result )
  {
    v7 = 0LL;
    result = (__int64 **)v2;
    v8 = *((unsigned __int8 *)v3 + 24);
    if ( v3 != a2 )
      goto LABEL_16;
  }
  else
  {
    v7 = v5[1];
    v8 = *((unsigned __int8 *)v3 + 24);
    if ( v3 != a2 )
      goto LABEL_16;
  }
LABEL_7:
  if ( !result )
    return result;
LABEL_21:
  if ( !v8 )
    return result;
  if ( !v6 )
  {
    *(_BYTE *)(v2 + 24) = 1;
    return result;
  }
  while ( 1 )
  {
    v13 = (__int64 *)v7[2];
    v14 = (__int64 *)*v13;
    if ( (__int64 *)*v13 == v7 )
      break;
    if ( (v7[3] & 1) == 0 )
    {
      v15 = (__int64 *)v13[1];
      *((_BYTE *)v7 + 24) = 1;
      *((_BYTE *)v13 + 24) = 0;
      v16 = *v15;
      v13[1] = *v15;
      if ( v16 )
        *(_QWORD *)(v16 + 16) = v13;
      v17 = (__int64 *)v13[2];
      v18 = (__int64 *)*v17;
      v15[2] = (__int64)v17;
      v17[v18 != v13] = (__int64)v15;
      *v15 = (__int64)v13;
      v19 = (__int64 **)*v7;
      v13[2] = (__int64)v15;
      if ( result == v19 )
        result = (__int64 **)v7;
      v7 = v19[1];
    }
    v20 = (_QWORD *)*v7;
    if ( *v7 && *((_BYTE *)v20 + 24) != 1 )
    {
      v21 = (__int64 *)v7[1];
      if ( !v21 )
        goto LABEL_55;
LABEL_54:
      if ( *((_BYTE *)v21 + 24) == 1 )
      {
LABEL_55:
        v29 = v20[1];
        *((_BYTE *)v20 + 24) = 1;
        *((_BYTE *)v7 + 24) = 0;
        *v7 = v29;
        if ( v29 )
          *(_QWORD *)(v29 + 16) = v7;
        v30 = (__int64 **)v7[2];
        v31 = *v30;
        v20[2] = v30;
        v30[v31 != v7] = v20;
        v21 = v7;
        v20[1] = v7;
        v7[2] = (__int64)v20;
      }
      else
      {
        v20 = v7;
      }
      v32 = v20[2];
      v33 = *(__int64 **)(v32 + 8);
      *((_BYTE *)v20 + 24) = *(_BYTE *)(v32 + 24);
      v34 = *v33;
      *(_BYTE *)(v32 + 24) = 1;
      *((_BYTE *)v21 + 24) = 1;
      *(_QWORD *)(v32 + 8) = v34;
      if ( v34 )
        *(_QWORD *)(v34 + 16) = v32;
      v35 = *(__int64 **)(v32 + 16);
      v36 = *v35;
      v33[2] = (__int64)v35;
      v35[v36 != v32] = (__int64)v33;
      *v33 = v32;
      *(_QWORD *)(v32 + 16) = v33;
      return result;
    }
    v21 = (__int64 *)v7[1];
    if ( v21 && *((_BYTE *)v21 + 24) != 1 )
      goto LABEL_54;
    v22 = v7[2];
    *((_BYTE *)v7 + 24) = 0;
    if ( (__int64 **)v22 == result || (*(_BYTE *)(v22 + 24) & 1) == 0 )
      goto LABEL_51;
LABEL_24:
    v7 = *(__int64 **)(*(_QWORD *)(v22 + 16) + 8LL * (**(_QWORD **)(v22 + 16) == v22));
  }
  if ( (v7[3] & 1) == 0 )
  {
    v23 = v14[1];
    *((_BYTE *)v7 + 24) = 1;
    *((_BYTE *)v13 + 24) = 0;
    *v13 = v23;
    if ( v23 )
      *(_QWORD *)(v23 + 16) = v13;
    v24 = (__int64 *)v13[2];
    v25 = (__int64 *)*v24;
    v14[2] = (__int64)v24;
    v24[v25 != v13] = (__int64)v14;
    v14[1] = (__int64)v13;
    v26 = (__int64 **)v7[1];
    v13[2] = (__int64)v14;
    if ( result == v26 )
      result = (__int64 **)v7;
    v7 = *v26;
  }
  v27 = (_QWORD *)*v7;
  if ( *v7 && *((_BYTE *)v27 + 24) != 1 )
  {
    if ( *((_BYTE *)v27 + 24) )
      goto LABEL_63;
LABEL_66:
    v28 = v7;
    goto LABEL_70;
  }
  v28 = (__int64 *)v7[1];
  if ( !v28 || *((_BYTE *)v28 + 24) == 1 )
  {
    v22 = v7[2];
    *((_BYTE *)v7 + 24) = 0;
    if ( *(_BYTE *)(v22 + 24) != 1 || (__int64 **)v22 == result )
    {
LABEL_51:
      *(_BYTE *)(v22 + 24) = 1;
      return result;
    }
    goto LABEL_24;
  }
  if ( v27 )
  {
    if ( (v27[3] & 1) == 0 )
      goto LABEL_66;
LABEL_63:
    v28 = (__int64 *)v7[1];
  }
  v37 = *v28;
  *((_BYTE *)v28 + 24) = 1;
  *((_BYTE *)v7 + 24) = 0;
  v7[1] = v37;
  if ( v37 )
    *(_QWORD *)(v37 + 16) = v7;
  v38 = (__int64 **)v7[2];
  v39 = *v38;
  v28[2] = (__int64)v38;
  v38[v39 != v7] = v28;
  v27 = v7;
  *v28 = (__int64)v7;
  v7[2] = (__int64)v28;
LABEL_70:
  v40 = (__int64 *)v28[2];
  v41 = *v40;
  *((_BYTE *)v28 + 24) = *((_BYTE *)v40 + 24);
  v42 = *(_QWORD *)(v41 + 8);
  *((_BYTE *)v40 + 24) = 1;
  *((_BYTE *)v27 + 24) = 1;
  *v40 = v42;
  if ( v42 )
    *(_QWORD *)(v42 + 16) = v40;
  v43 = (__int64 *)v40[2];
  v44 = (__int64 *)*v43;
  *(_QWORD *)(v41 + 16) = v43;
  v43[v44 != v40] = v41;
  *(_QWORD *)(v41 + 8) = v40;
  v40[2] = v41;
  return result;
}
