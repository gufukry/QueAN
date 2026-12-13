// scene_init_532D88 @ 0x532d88
__int64 __fastcall sub_532D88(unsigned __int8 *a1)
{
  unsigned __int64 StatusReg; // x23
  _QWORD *v3; // x22
  _QWORD *v4; // x20
  _QWORD *v5; // x20
  __int64 v6; // x22
  __int64 v7; // x20
  __int64 v8; // x20
  _QWORD *v9; // x19
  _QWORD *v10; // x19
  unsigned __int8 *v11; // x19
  __int64 result; // x0
  __int64 v13; // x0
  const char *v14; // x0
  __int64 v15; // x0
  __int64 v16; // x20
  __int64 v17; // x0
  __int64 v18; // x22
  int v19; // w1
  int v20; // w21
  char v21; // [xsp+Fh] [xbp-41h] BYREF
  char v22[8]; // [xsp+10h] [xbp-40h] BYREF
  _QWORD *v23; // [xsp+18h] [xbp-38h]
  _QWORD *v24; // [xsp+20h] [xbp-30h]
  _QWORD *v25; // [xsp+28h] [xbp-28h] BYREF
  _QWORD *v26; // [xsp+30h] [xbp-20h]
  _QWORD *v27; // [xsp+38h] [xbp-18h] BYREF
  unsigned __int8 *v28; // [xsp+40h] [xbp-10h]
  __int64 v29; // [xsp+48h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v29 = *(_QWORD *)(StatusReg + 40);
  v3 = (_QWORD *)sub_C83A84(440LL);
  v3[1] = 0LL;
  v3[2] = 0LL;
  *v3 = 0xC90740uLL;
  sub_5334E4(v3 + 3, sub_5335A0);
  v27 = v3 + 3;
  v28 = (unsigned __int8 *)v3;
  v4 = (_QWORD *)sub_C83A84(440LL);
  v4[1] = 0LL;
  v4[2] = 0LL;
  *v4 = 0xC90778uLL;
  sub_533AFC(v4 + 3, sub_533BB8);
  v25 = v4 + 3;
  v26 = v4;
  v5 = (_QWORD *)sub_C83A84(440LL);
  v5[1] = 0LL;
  v5[2] = 0LL;
  *v5 = 0xC90778uLL;
  sub_533AFC(v5 + 3, sub_533BB8);
  v23 = v5 + 3;
  v24 = v5;
  sub_C44B64(0xE3656CuLL);
  sub_C85BB0(1LL, v5 + 1);
  v6 = MEMORY[0xE35928];
  MEMORY[0xE35920] = v5 + 3;
  MEMORY[0xE35928] = v5;
  if ( v6 && !sub_C85BE0(-1LL, v6 + 8) )
  {
    (*(void (__fastcall **)(__int64))(*(_QWORD *)v6 + 16LL))(v6);
    sub_C420BC(v6);
  }
  if ( v26 )
    sub_C85BB0(1LL, v26 + 1);
  v7 = MEMORY[0xE35938];
  MEMORY[0xE35930] = v25;
  MEMORY[0xE35938] = v26;
  if ( v7 && !sub_C85BE0(-1LL, v7 + 8) )
  {
    (*(void (__fastcall **)(__int64))(*(_QWORD *)v7 + 16LL))(v7);
    sub_C420BC(v7);
  }
  if ( v28 )
    sub_C85BB0(1LL, v28 + 8);
  v8 = MEMORY[0xE35948];
  MEMORY[0xE35940] = v27;
  MEMORY[0xE35948] = v28;
  if ( v8 && !sub_C85BE0(-1LL, v8 + 8) )
  {
    (*(void (__fastcall **)(__int64))(*(_QWORD *)v8 + 16LL))(v8);
    sub_C420BC(v8);
  }
  sub_C44BF0(0xE3656CuLL);
  atomic_store(0, (unsigned __int8 *)0xE35370);
  sub_5331C0(v22, &v21);
  sub_C44DBC(v22);
  sub_C44D50(v22);
  sub_5332B0(v22, &v21);
  sub_C44DBC(v22);
  sub_C44D50(v22);
  sub_5333A0(v22, &v21);
  sub_C44DBC(v22);
  sub_C44D50(v22);
  atomic_store(1u, a1);
  v9 = v24;
  if ( v24 && !sub_C85BE0(-1LL, v24 + 1) )
  {
    (*(void (__fastcall **)(_QWORD *))(*v9 + 16LL))(v9);
    sub_C420BC(v9);
  }
  v10 = v26;
  if ( v26 && !sub_C85BE0(-1LL, v26 + 1) )
  {
    (*(void (__fastcall **)(_QWORD *))(*v10 + 16LL))(v10);
    sub_C420BC(v10);
  }
  v11 = v28;
  if ( v28 && !sub_C85BE0(-1LL, v28 + 8) )
  {
    (*(void (__fastcall **)(unsigned __int8 *))(*(_QWORD *)v11 + 16LL))(v11);
    sub_C420BC(v11);
  }
  for ( result = 1LL; *(_QWORD *)(StatusReg + 40) != v29; result = 0LL )
  {
LABEL_27:
    v16 = sub_C89D80(result);
    result = ((__int64 (*)(void))sub_C83E48)();
    do
    {
      if ( *(_QWORD *)(StatusReg + 40) != v29 )
        goto LABEL_27;
      v17 = sub_C85E3C(v16);
      v18 = v16;
      v16 = sub_4734BC(v17);
      v20 = v19;
      sub_C420B4(v18);
      sub_C83B3C(v18, 440LL);
      sub_488D08(&v25);
      result = sub_488D58(&v27);
    }
    while ( v20 != 1 );
    v13 = sub_C83C68(v16);
    v14 = (const char *)(*(__int64 (__fastcall **)(__int64))(*(_QWORD *)v13 + 16LL))(v13);
    sub_C89DE0(3LL, "PhysX", "\x1B[38;5;117m[Core] Scene manager init exception: %s\x1B[0m", v14);
    v15 = sub_48BACC(v11);
    sub_C83E48(v15);
  }
  return result;
}
