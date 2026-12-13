// mesh_update_B_48972C @ 0x48972c
__int64 __fastcall sub_48972C(__int64 a1, char a2)
{
  unsigned __int64 StatusReg; // x22
  __int64 result; // x0
  _QWORD *v6; // x21
  __int64 v7; // x8
  __int64 *v8; // x19
  _QWORD *v9; // x0
  _QWORD *v10; // x20
  __int64 v11; // [xsp+30h] [xbp-10h]
  __int64 v12; // [xsp+38h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v12 = *(_QWORD *)(StatusReg + 40);
  if ( !(unsigned int)sub_C85AA0(0LL, 1LL, a1) || (result = 0LL, (a2 & 1) != 0) )
  {
    sub_C44AF8(a1 + 24);
    v6 = *(_QWORD **)(a1 + 8);
    if ( v6 && (*v6 != v6[1] || v6[5]) )
    {
      v7 = *(_QWORD *)(a1 + 16);
      *(_QWORD *)(a1 + 8) = 0LL;
      *(_QWORD *)(a1 + 16) = 0LL;
      v11 = v7;
      sub_C44B24(a1 + 24);
      sub_52EAD8(a1, v6);
      sub_52EE48(a1, v6);
      sub_52F60C(v6);
      result = 1LL;
      atomic_store(0, (unsigned __int8 *)a1);
      if ( v11 )
      {
        if ( !sub_C85BE0(-1LL, v11 + 8) )
        {
          (*(void (__fastcall **)(__int64))(*(_QWORD *)v11 + 16LL))(v11);
          sub_C420BC(v11);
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
  if ( *(_QWORD *)(StatusReg + 40) != v12 )
  {
    v8 = (__int64 *)sub_C89D80(result);
    v9 = (_QWORD *)v8[2];
    if ( v9 )
    {
      do
      {
        v10 = (_QWORD *)*v9;
        sub_C83B3C(v9, 64LL);
        v9 = v10;
      }
      while ( v10 );
    }
    result = *v8;
    *v8 = 0LL;
    if ( result )
      return sub_C83B3C(result, 8 * v8[1]);
  }
  return result;
}
