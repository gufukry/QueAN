// LOS_or_scene_48BACC @ 0x48bacc
__int64 __fastcall sub_48BACC(unsigned __int8 *a1)
{
  unsigned __int64 StatusReg; // x21
  __int64 v3; // x20
  __int64 v4; // x20
  __int64 v5; // x20
  __int64 result; // x0
  __int64 v7; // x0
  __int64 v8; // x0
  __int64 n300000000; // [xsp+0h] [xbp-10h] BYREF
  __int64 v10; // [xsp+8h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v10 = *(_QWORD *)(StatusReg + 40);
  atomic_store(1u, (unsigned __int8 *)0xE35370);
  n300000000 = 300000000LL;
  sub_C44E04(&n300000000);
  sub_C44B64(0xE3656CuLL);
  v3 = MEMORY[0xE35928];
  MEMORY[0xE35920] = 0u;
  if ( v3 && !sub_C85BE0(-1LL, v3 + 8) )
  {
    (*(void (__fastcall **)(__int64))(*(_QWORD *)v3 + 16LL))(v3);
    sub_C420BC(v3);
  }
  v4 = MEMORY[0xE35938];
  MEMORY[0xE35930] = 0LL;
  MEMORY[0xE35938] = 0LL;
  if ( v4 && !sub_C85BE0(-1LL, v4 + 8) )
  {
    (*(void (__fastcall **)(__int64))(*(_QWORD *)v4 + 16LL))(v4);
    sub_C420BC(v4);
  }
  v5 = MEMORY[0xE35948];
  MEMORY[0xE35940] = 0LL;
  MEMORY[0xE35948] = 0LL;
  if ( v5 && !sub_C85BE0(-1LL, v5 + 8) )
  {
    (*(void (__fastcall **)(__int64))(*(_QWORD *)v5 + 16LL))(v5);
    sub_C420BC(v5);
  }
  result = sub_C44BF0(0xE3656CuLL);
  atomic_store(0, a1);
  if ( *(_QWORD *)(StatusReg + 40) != v10 )
  {
    v7 = sub_C89D80(result);
    v8 = sub_4734BC(v7);
    return sub_48BC0C(v8);
  }
  return result;
}
