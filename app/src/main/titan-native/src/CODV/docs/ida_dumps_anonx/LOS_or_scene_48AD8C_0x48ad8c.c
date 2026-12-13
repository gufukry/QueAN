// LOS_or_scene_48AD8C @ 0x48ad8c
_QWORD *__fastcall sub_48AD8C(_QWORD *a1, float a2, float a3, float a4, float a5, float a6, float a7)
{
  float32x4_t v7; // q7
  unsigned __int64 StatusReg; // x24
  BOOL v9; // w20
  int32x4_t v10; // q6
  __int64 v13; // x20
  __int64 v14; // x22
  __int64 v15; // x19
  __int64 v16; // x21
  __int64 v17; // x20
  __int64 v18; // x23
  __int64 v19; // x19
  __int64 v20; // x19
  __int64 v22; // x0
  __int64 v23; // x1
  __int64 v24; // x2
  _QWORD *v25; // x8
  _DWORD v30[3]; // [xsp+48h] [xbp-188h] BYREF
  _DWORD v31[3]; // [xsp+54h] [xbp-17Ch] BYREF
  __int64 v32; // [xsp+60h] [xbp-170h]
  __int64 v33; // [xsp+68h] [xbp-168h]
  __int64 v34; // [xsp+70h] [xbp-160h]
  __int64 v35; // [xsp+78h] [xbp-158h]
  __int64 v36; // [xsp+80h] [xbp-150h]
  __int64 v37; // [xsp+88h] [xbp-148h]
  _QWORD v38[9]; // [xsp+90h] [xbp-140h] BYREF
  int v39; // [xsp+D8h] [xbp-F8h]
  _QWORD v40[9]; // [xsp+F0h] [xbp-E0h] BYREF
  int v41; // [xsp+138h] [xbp-98h]
  _QWORD v42[9]; // [xsp+150h] [xbp-80h] BYREF
  int v43; // [xsp+198h] [xbp-38h]
  __int64 v44; // [xsp+1B8h] [xbp-18h]

  v7.n128_u64[0] = 0x7F0000007FLL;
  v7.n128_u64[1] = 0x7F0000007FLL;
  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v9 = 1;
  v44 = *(_QWORD *)(StatusReg + 40);
  v10.n128_u32[0] = LODWORD(a2) & 0x7FFFFFFF;
  v10.n128_u32[1] = LODWORD(a3) & 0x7FFFFFFF;
  v10.n128_u32[2] = LODWORD(a4) & 0x7FFFFFFF;
  v10.n128_u32[3] = LODWORD(a5) & 0x7FFFFFFF;
  if ( (vmaxv_u16(vmovn_s32(vcgeq_s32(v10, vnegq_f32(v7)))) & 1) != 0
    || (LODWORD(a6) & 0x7FFFFFFFu) >= 0x7F800000
    || (LODWORD(a7) & 0x7FFFFFFFu) >= 0x7F800000
    || (float)((float)((float)((float)(a6 - a3) * (float)(a6 - a3)) + (float)((float)(a5 - a2) * (float)(a5 - a2)))
             + (float)((float)(a7 - a4) * (float)(a7 - a4))) > 2.5e11 )
  {
    goto LABEL_26;
  }
  v36 = 0LL;
  v37 = 0LL;
  v34 = 0LL;
  v35 = 0LL;
  v32 = 0LL;
  v33 = 0LL;
  sub_C44C28(0xE3656CuLL);
  v14 = MEMORY[0xE35920];
  v13 = MEMORY[0xE35928];
  if ( MEMORY[0xE35928] )
    sub_C85BB0(1LL, MEMORY[0xE35928] + 8LL);
  v36 = v14;
  v37 = v13;
  v16 = MEMORY[0xE35930];
  v15 = MEMORY[0xE35938];
  if ( MEMORY[0xE35938] )
    sub_C85BB0(1LL, MEMORY[0xE35938] + 8LL);
  v32 = v16;
  v33 = v15;
  v18 = MEMORY[0xE35940];
  v17 = MEMORY[0xE35948];
  if ( MEMORY[0xE35948] )
    sub_C85BB0(1LL, MEMORY[0xE35948] + 8LL);
  v34 = v18;
  v35 = v17;
  a1 = (_QWORD *)sub_C44CC0(0xE3656CuLL);
  v9 = 1;
  if ( !v14 || !v18 || !v16 )
  {
LABEL_17:
    if ( v15 )
      goto LABEL_18;
    goto LABEL_20;
  }
  *(float *)&v30[2] = a7;
  *(float *)v31 = a2;
  *(float *)&v31[1] = a3;
  *(float *)&v31[2] = a4;
  *(float *)v30 = a5;
  *(float *)&v30[1] = a6;
  a1 = sub_48B078(v42, v14, v31, v30);
  if ( v43 != -1 || (a1 = sub_48B310(v40, v18, v31, v30), v41 != -1) )
  {
    v9 = 0;
    goto LABEL_17;
  }
  a1 = sub_48B078(v38, v16, v31, v30);
  v9 = v39 == -1;
  if ( v15 )
  {
LABEL_18:
    a1 = (_QWORD *)sub_C85BE0(-1LL, v15 + 8);
    if ( !a1 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v15 + 16LL))(v15);
      a1 = (_QWORD *)sub_C420BC(v15);
    }
  }
LABEL_20:
  v19 = v35;
  if ( v35 )
  {
    a1 = (_QWORD *)sub_C85BE0(-1LL, v35 + 8);
    if ( !a1 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v19 + 16LL))(v19);
      a1 = (_QWORD *)sub_C420BC(v19);
    }
  }
  v20 = v37;
  if ( v37 )
  {
    a1 = (_QWORD *)sub_C85BE0(-1LL, v37 + 8);
    if ( !a1 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v20 + 16LL))(v20);
      a1 = (_QWORD *)sub_C420BC(v20);
    }
  }
LABEL_26:
  if ( *(_QWORD *)(StatusReg + 40) == v44 )
    return (_QWORD *)v9;
  v22 = sub_C89D80(a1);
  return sub_48B078(v25, v22, v23, v24);
}
