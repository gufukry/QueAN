// Raycast_HF_48B310 @ 0x48b310 size=664
__int64 __usercall sub_48B310@<X0>(__int64 result@<X0>, int *a2@<X1>, _DWORD *a3@<X2>, __int64 a4@<X8>)
{
  unsigned __int64 StatusReg; // x22
  int v5; // w9
  __int64 v7; // x23
  float v10; // s1
  float v11; // s0
  __int64 v12; // x0
  __int64 v13; // x0
  float *n0xE36694; // x0
  float *n0xE3667C; // x1
  _QWORD v16[4]; // [xsp+8h] [xbp-38h] BYREF
  __int64 v17; // [xsp+28h] [xbp-18h]
  char v18; // [xsp+30h] [xbp-10h]
  __int64 v19; // [xsp+38h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v19 = *(_QWORD *)(StatusReg + 40);
  v5 = *a2;
  *(_OWORD *)a4 = 0u;
  *(_OWORD *)(a4 + 16) = 0u;
  *(_OWORD *)(a4 + 32) = 0u;
  *(_OWORD *)(a4 + 48) = 0u;
  *(_OWORD *)(a4 + 64) = 0u;
  *(_OWORD *)(a4 + 80) = 0u;
  if ( (v5 & 0x7FFFFFFFu) <= 0x7F7FFFFF
    && (a2[1] & 0x7FFFFFFFu) <= 0x7F7FFFFF
    && (a2[2] & 0x7FFFFFFFu) <= 0x7F7FFFFF
    && (*a3 & 0x7FFFFFFFu) <= 0x7F7FFFFF
    && (a3[1] & 0x7FFFFFFFu) <= 0x7F7FFFFF
    && (a3[2] & 0x7FFFFFFFu) < 0x7F800000 )
  {
    v7 = result;
    v17 = result + 272;
    v18 = 1;
    sub_C44C28(result + 272);
    if ( *(_QWORD *)(v7 + 256) && *(_QWORD *)(v7 + 248) )
    {
      sub_5329EC(v7, a4, a2, a3);
      if ( (*(_DWORD *)a4 & 0x7FFFFFFFu) > 0x7F7FFFFF
        || (*(_DWORD *)(a4 + 4) & 0x7FFFFFFFu) > 0x7F7FFFFF
        || (v10 = *(float *)(a4 + 20), (*(_DWORD *)(a4 + 8) & 0x7FFFFFFFu) > 0x7F7FFFFF)
        || (*(_DWORD *)(a4 + 16) & 0x7FFFFFFFu) >= 0x7F800000
        || (LODWORD(v10) & 0x7FFFFFFFu) >= 0x7F800000
        || (*(_DWORD *)(a4 + 24) & 0x7FFFFFFFu) > 0x7F7FFFFF
        || (float)((float)((float)(v10 * v10) + (float)(*(float *)(a4 + 16) * *(float *)(a4 + 16)))
                 + (float)(*(float *)(a4 + 24) * *(float *)(a4 + 24))) < 1.0e-12
        || (v11 = *(float *)(a4 + 12), v11 < 0.0)
        || (*(_DWORD *)(a4 + 32) & 0x7FFFFFFFu) > 0x7F7FFFFF
        || *(float *)(a4 + 32) <= v11 )
      {
        *(_DWORD *)(a4 + 72) = -1;
      }
      else
      {
        v12 = *(_QWORD *)(v7 + 256);
        memset(&v16[1], 0, 24);
        v16[0] = 0xFFFFFFFF00000000LL;
        sub_5E1808(v12, a4, v16);
      }
    }
    else
    {
      *(_DWORD *)(a4 + 32) = -1082130432;
      *(_DWORD *)(a4 + 72) = -1;
    }
    result = sub_C44CC0(v17);
  }
  else
  {
    *(_DWORD *)(a4 + 32) = -1082130432;
    *(_DWORD *)(a4 + 72) = -1;
  }
  if ( *(_QWORD *)(StatusReg + 40) != v19 )
  {
    v13 = sub_C89D80(result);
    n0xE36694 = (float *)sub_4734BC(v13);
    return sub_48B5A8(n0xE36694, n0xE3667C);
  }
  return result;
}
