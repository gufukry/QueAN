// Raycast_SR_DR_48B078 @ 0x48b078 size=664
_QWORD *__usercall sub_48B078@<X0>(_QWORD *result@<X0>, int *a2@<X1>, _DWORD *a3@<X2>, __int64 a4@<X8>)
{
  unsigned __int64 StatusReg; // x22
  int v5; // w9
  _QWORD *v7; // x23
  float v10; // s1
  float v11; // s0
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x1
  __int64 v16; // x2
  _QWORD *v17; // x8
  _QWORD v18[4]; // [xsp+8h] [xbp-38h] BYREF
  _QWORD *v19; // [xsp+28h] [xbp-18h]
  char v20; // [xsp+30h] [xbp-10h]
  __int64 v21; // [xsp+38h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v21 = *(_QWORD *)(StatusReg + 40);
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
    v19 = result + 34;
    v20 = 1;
    sub_C44C28(result + 34);
    if ( v7[32] && v7[31] )
    {
      sub_5328C8(v7, a4, a2, a3);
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
        v12 = v7[32];
        memset(&v18[1], 0, 24);
        v18[0] = 0xFFFFFFFF00000000LL;
        sub_5E1808(v12, a4, v18);
      }
    }
    else
    {
      *(_DWORD *)(a4 + 32) = -1082130432;
      *(_DWORD *)(a4 + 72) = -1;
    }
    result = (_QWORD *)sub_C44CC0(v19);
  }
  else
  {
    *(_DWORD *)(a4 + 32) = -1082130432;
    *(_DWORD *)(a4 + 72) = -1;
  }
  if ( *(_QWORD *)(StatusReg + 40) != v21 )
  {
    v13 = sub_C89D80(result);
    v14 = sub_4734BC(v13);
    return sub_48B310(v17, v14, v15, v16);
  }
  return result;
}
