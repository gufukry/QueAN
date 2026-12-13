// HF_commit_48ABE0 @ 0x48ABE0
__int64 __fastcall sub_48ABE0(__int64 a1, char a2)
{
  unsigned __int64 StatusReg; // x22
  __int64 result; // x0
  _QWORD *v6; // x21
  __int64 v7; // x8
  __int64 v8; // x0
  float v9; // s0
  float v10; // s1
  float v11; // s2
  float v12; // s3
  float v13; // s4
  float v14; // s5
  __int64 v15; // [xsp+10h] [xbp-10h]
  __int64 v16; // [xsp+18h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v16 = *(_QWORD *)(StatusReg + 40);
  if ( !(unsigned int)sub_C85AA0(0LL, 1LL, a1) || (result = 0LL, (a2 & 1) != 0) )
  {
    sub_C44AF8(a1 + 24);
    v6 = *(_QWORD **)(a1 + 8);
    if ( v6 && (*v6 != v6[1] || v6[5]) )
    {
      v7 = *(_QWORD *)(a1 + 16);
      *(_QWORD *)(a1 + 8) = 0LL;
      *(_QWORD *)(a1 + 16) = 0LL;
      v15 = v7;
      sub_C44B24(a1 + 24);
      sub_530CE8(a1, v6);
      sub_531050(a1, v6);
      sub_5317E0(v6);
      result = 1LL;
      atomic_store(0, (unsigned __int8 *)a1);
      if ( v15 )
      {
        if ( !sub_C85BE0(-1LL, v15 + 8) )
        {
          (*(void (__fastcall **)(__int64))(*(_QWORD *)v15 + 16LL))(v15);
          sub_C420BC(v15);
        }
        result = 1LL;
      }
    }
    else
    {
      atomic_store(0, (unsigned __int8 *)a1);
      sub_C44B24(a1 + 24);
      result = 0LL;
    }
  }
  if ( *(_QWORD *)(StatusReg + 40) != v16 )
  {
    v8 = sub_C89D80(result);
    return sub_48AD8C(v8, v9, v10, v11, v12, v13, v14);
  }
  return result;
}
