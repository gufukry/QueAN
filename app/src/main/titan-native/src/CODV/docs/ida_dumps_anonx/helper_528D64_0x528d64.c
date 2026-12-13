// helper_528D64 @ 0x528d64
_QWORD *__fastcall sub_528D64(float *a1, __int64 *a2, __int64 a3, __int128 **a4)
{
  __int64 n3_5; // x24
  __int64 v5; // x8
  __int64 v6; // x9
  unsigned __int64 n3; // x22
  unsigned __int64 n3_1; // x23
  uint8x8_t v11; // d0
  _QWORD *v12; // x11
  _QWORD *v13; // x20
  __int64 n3_3; // x11
  unsigned __int64 n3_4; // x10
  __int64 v17; // x0
  __int64 v18; // x8
  __int128 *v19; // x9
  __int64 v20; // x20
  __int128 v21; // q1
  float v22; // s0
  float v23; // s1
  __int64 v24; // x9
  __int64 *v25; // x8
  _BOOL8 v26; // x9
  unsigned __int64 n2_3; // x10
  unsigned __int64 n2; // x21
  __int64 n2_1; // x0
  unsigned __int64 n2_2; // x0
  uint8x8_t v31; // d0
  __int64 n2_4; // x8
  unsigned __int64 v33; // x8
  __int64 v34; // x10
  unsigned __int64 n3_2; // x8

  v5 = *a2;
  v6 = a2[1];
  n3 = *((_QWORD *)a1 + 1);
  n3_1 = *a2 ^ (2 * v6);
  if ( n3 )
  {
    v11.n64_u64[0] = vcnt_s8((int8x8_t)n3).n64_u64[0];
    v11.n64_u16[0] = vaddlv_u8(v11);
    if ( v11.n64_u32[0] > 1uLL )
    {
      n3_5 = *a2 ^ (2 * v6);
      if ( n3_1 >= n3 )
        n3_5 = n3_1 % n3;
    }
    else
    {
      n3_5 = (n3 - 1) & n3_1;
    }
    v12 = *(_QWORD **)(*(_QWORD *)a1 + 8 * n3_5);
    if ( v12 )
    {
      v13 = (_QWORD *)*v12;
      if ( *v12 )
      {
        if ( v11.n64_u32[0] < 2uLL )
        {
          while ( 1 )
          {
            n3_3 = v13[1];
            if ( n3_3 == n3_1 )
            {
              if ( v13[2] == v5 && v13[3] == v6 )
                return v13;
            }
            else if ( (n3_3 & (n3 - 1)) != n3_5 )
            {
              goto LABEL_24;
            }
            v13 = (_QWORD *)*v13;
            if ( !v13 )
              goto LABEL_24;
          }
        }
        do
        {
          n3_4 = v13[1];
          if ( n3_4 == n3_1 )
          {
            if ( v13[2] == v5 && v13[3] == v6 )
              return v13;
          }
          else
          {
            if ( n3_4 >= n3 )
              n3_4 %= n3;
            if ( n3_4 != n3_5 )
              break;
          }
          v13 = (_QWORD *)*v13;
        }
        while ( v13 );
      }
    }
  }
LABEL_24:
  v17 = sub_C83A84(40LL);
  v18 = *((_QWORD *)a1 + 3);
  v19 = *a4;
  v20 = v17;
  *(_QWORD *)v17 = 0LL;
  *(_QWORD *)(v17 + 8) = n3_1;
  v21 = *v19;
  *(_QWORD *)(v17 + 32) = 0LL;
  v22 = (float)(unsigned __int64)(v18 + 1);
  *(_OWORD *)(v17 + 16) = v21;
  v23 = a1[8];
  if ( n3 && (float)(v23 * (float)n3) >= v22 )
  {
    v24 = *(_QWORD *)a1;
    v25 = *(__int64 **)(*(_QWORD *)a1 + 8 * n3_5);
    if ( v25 )
    {
LABEL_27:
      *(_QWORD *)v20 = *v25;
LABEL_62:
      *v25 = v20;
      goto LABEL_63;
    }
  }
  else
  {
    v26 = n3 < 3 || (n3 & (n3 - 1)) != 0;
    n2_3 = vcvtps_u32_f32(v22 / v23);
    if ( (v26 | (2 * n3)) <= n2_3 )
      n2 = n2_3;
    else
      n2 = v26 | (2 * n3);
    if ( n2 == 1 )
    {
      n2 = 2LL;
    }
    else if ( (n2 & (n2 - 1)) != 0 )
    {
      n2_1 = sub_C41908(n2);
      n3 = *((_QWORD *)a1 + 1);
      n2 = n2_1;
    }
    if ( n2 > n3 )
      goto LABEL_39;
    if ( n2 < n3 )
    {
      n2_2 = vcvtps_u32_f32((float)*((unsigned __int64 *)a1 + 3) / a1[8]);
      if ( n3 < 3
        || (v31.n64_u64[0] = vcnt_s8((int8x8_t)n3).n64_u64[0], v31.n64_u16[0] = vaddlv_u8(v31), v31.n64_u32[0] > 1uLL) )
      {
        n2_2 = sub_C41908(n2_2);
      }
      else
      {
        n2_4 = 1LL << -(char)__clz(n2_2 - 1);
        if ( n2_2 >= 2 )
          n2_2 = n2_4;
      }
      if ( n2 <= n2_2 )
        n2 = n2_2;
      if ( n2 < n3 )
LABEL_39:
        sub_5290B0(a1, n2);
    }
    n3 = *((_QWORD *)a1 + 1);
    v33 = n3 - 1;
    if ( (n3 & (n3 - 1)) != 0 )
    {
      if ( n3_1 >= n3 )
      {
        n3_5 = n3_1 % n3;
        v24 = *(_QWORD *)a1;
        v25 = *(__int64 **)(*(_QWORD *)a1 + 8 * (n3_1 % n3));
        if ( v25 )
          goto LABEL_27;
      }
      else
      {
        n3_5 = n3_1;
        v24 = *(_QWORD *)a1;
        v25 = *(__int64 **)(*(_QWORD *)a1 + 8 * n3_1);
        if ( v25 )
          goto LABEL_27;
      }
    }
    else
    {
      n3_5 = v33 & n3_1;
      v24 = *(_QWORD *)a1;
      v25 = *(__int64 **)(*(_QWORD *)a1 + 8 * (v33 & n3_1));
      if ( v25 )
        goto LABEL_27;
    }
  }
  v34 = *((_QWORD *)a1 + 2);
  *((_QWORD *)a1 + 2) = v20;
  *(_QWORD *)v20 = v34;
  *(_QWORD *)(v24 + 8 * n3_5) = a1 + 4;
  if ( *(_QWORD *)v20 )
  {
    n3_2 = *(_QWORD *)(*(_QWORD *)v20 + 8LL);
    if ( (n3 & (n3 - 1)) != 0 )
    {
      if ( n3_2 >= n3 )
        n3_2 %= n3;
    }
    else
    {
      n3_2 &= n3 - 1;
    }
    v25 = (__int64 *)(*(_QWORD *)a1 + 8 * n3_2);
    goto LABEL_62;
  }
LABEL_63:
  ++*((_QWORD *)a1 + 3);
  return (_QWORD *)v20;
}
