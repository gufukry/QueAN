// aim_or_trace_4D72D4 @ 0x4d72d4
__int64 __fastcall sub_4D72D4(float *a1)
{
  unsigned __int64 StatusReg; // x23
  unsigned __int8 v2; // w8
  __int64 result; // x0
  __int64 v5; // x21
  __int64 v6; // x22
  __int64 v7; // x19
  __int64 v8; // x20
  __int64 v9; // x22
  __int64 v10; // x25
  int v11; // s0
  BOOL v12; // w20
  __int64 v13; // x8
  __int64 v14; // x19
  __int64 v15; // x8
  __int64 v16; // x19
  __int64 v17; // x8
  __int64 v18; // x0
  __int64 v19; // [xsp+0h] [xbp-180h] BYREF
  int v20; // [xsp+8h] [xbp-178h]
  __int64 v21; // [xsp+10h] [xbp-170h] BYREF
  int v22; // [xsp+18h] [xbp-168h]
  __int64 v23; // [xsp+20h] [xbp-160h]
  __int64 v24; // [xsp+28h] [xbp-158h]
  __int64 v25; // [xsp+30h] [xbp-150h]
  __int64 v26; // [xsp+38h] [xbp-148h]
  __int64 v27; // [xsp+40h] [xbp-140h]
  __int64 v28; // [xsp+48h] [xbp-138h]
  _QWORD v29[9]; // [xsp+50h] [xbp-130h] BYREF
  int v30; // [xsp+98h] [xbp-E8h]
  _QWORD v31[9]; // [xsp+B0h] [xbp-D0h] BYREF
  int v32; // [xsp+F8h] [xbp-88h]
  _QWORD v33[9]; // [xsp+110h] [xbp-70h] BYREF
  int v34; // [xsp+158h] [xbp-28h]
  __int64 v35; // [xsp+178h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v35 = *(_QWORD *)(StatusReg + 40);
  if ( (MEMORY[0xE0A4A8] & 1) == 0
    || (v2 = atomic_load((unsigned __int8 *)0xE35378), (v2 & 1) == 0)
    || (MEMORY[0xE3667C] & 0x7FFFFFFFu) > 0x7F7FFFFF
    || (MEMORY[0xE36680] & 0x7FFFFFFFu) > 0x7F7FFFFF
    || (MEMORY[0xE36684] & 0x7FFFFFFFu) > 0x7F7FFFFF
    || (*(_DWORD *)a1 & 0x7FFFFFFFu) > 0x7F7FFFFF
    || ((_DWORD)a1[1] & 0x7FFFFFFFu) > 0x7F7FFFFF
    || ((_DWORD)a1[2] & 0x7FFFFFFFu) > 0x7F7FFFFF
    || (float)((float)((float)((float)(a1[1] - MEMORY[0xE36680]) * (float)(a1[1] - MEMORY[0xE36680]))
                     + (float)((float)(*a1 - MEMORY[0xE3667C]) * (float)(*a1 - MEMORY[0xE3667C])))
             + (float)((float)(a1[2] - MEMORY[0xE36684]) * (float)(a1[2] - MEMORY[0xE36684]))) > 2.5e11 )
  {
    result = 0LL;
    goto LABEL_11;
  }
  v27 = 0LL;
  v28 = 0LL;
  v25 = 0LL;
  v26 = 0LL;
  v23 = 0LL;
  v24 = 0LL;
  sub_C44C28(0xE3656CuLL);
  v5 = MEMORY[0xE35920];
  v6 = MEMORY[0xE35928];
  if ( MEMORY[0xE35928] )
    sub_C85BB0(1LL, MEMORY[0xE35928] + 8LL);
  v27 = v5;
  v28 = v6;
  v8 = MEMORY[0xE35930];
  v7 = MEMORY[0xE35938];
  if ( MEMORY[0xE35938] )
    sub_C85BB0(1LL, MEMORY[0xE35938] + 8LL);
  v23 = v8;
  v24 = v7;
  v9 = MEMORY[0xE35940];
  v10 = MEMORY[0xE35948];
  if ( MEMORY[0xE35948] )
    sub_C85BB0(1LL, MEMORY[0xE35948] + 8LL);
  v25 = v9;
  v26 = v10;
  sub_C44CC0(0xE3656CuLL);
  result = 0LL;
  if ( !v5 || !v9 || !v8 )
  {
LABEL_25:
    v12 = 0;
    if ( v7 )
      goto LABEL_26;
    goto LABEL_28;
  }
  v19 = *(_QWORD *)a1;
  v21 = MEMORY[0xE3667C];
  v11 = *((_DWORD *)a1 + 2);
  v22 = MEMORY[0xE36684];
  v20 = v11;
  sub_48B078(v33, v5, &v21, &v19);
  if ( v34 != -1 || (sub_48B310(v31, v9, &v21, &v19), v32 != -1) )
  {
    result = 0LL;
    goto LABEL_25;
  }
  sub_48B078(v29, v8, &v21, &v19);
  result = v30 == -1;
  v12 = v30 == -1;
  if ( v7 )
  {
LABEL_26:
    v13 = sub_C85BE0(-1LL, v7 + 8);
    result = v12;
    if ( !v13 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v7 + 16LL))(v7);
      sub_C420BC(v7);
      result = v12;
    }
  }
LABEL_28:
  v14 = v26;
  if ( v26 )
  {
    v15 = sub_C85BE0(-1LL, v26 + 8);
    result = v12;
    if ( !v15 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v14 + 16LL))(v14);
      sub_C420BC(v14);
      result = v12;
    }
  }
  v16 = v28;
  if ( v28 )
  {
    v17 = sub_C85BE0(-1LL, v28 + 8);
    result = v12;
    if ( !v17 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v16 + 16LL))(v16);
      sub_C420BC(v16);
      result = v12;
    }
  }
LABEL_11:
  if ( *(_QWORD *)(StatusReg + 40) != v35 )
  {
    v18 = sub_C89D80(result);
    return sub_4D7634(v18);
  }
  return result;
}
