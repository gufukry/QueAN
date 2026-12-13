// LOS_or_scene_48B5A8 @ 0x48b5a8
__int64 __fastcall sub_48B5A8(float *a1, float *a2)
{
  unsigned __int64 StatusReg; // x26
  const char **v5; // x0
  float v6; // w8
  __int64 result; // x0
  const char **v8; // x19
  __int64 v9; // x22
  __int64 v10; // x23
  __int64 v11; // x20
  __int64 v12; // x21
  __int64 v13; // x23
  __int64 v14; // x27
  float v15; // s2
  float v16; // s0
  float v17; // s8
  const char *dynamic_rigid; // x8
  float v19; // s8
  __int64 v20; // x21
  __int64 v21; // x8
  __int64 v22; // x19
  __int64 v23; // x8
  __int64 v24; // x19
  __int64 v25; // x8
  __int64 v26; // x0
  unsigned __int64 v27; // [xsp+0h] [xbp-1C0h]
  unsigned __int64 v28; // [xsp+18h] [xbp-1A8h] BYREF
  unsigned __int64 v29; // [xsp+20h] [xbp-1A0h] BYREF
  double v30; // [xsp+28h] [xbp-198h] BYREF
  double v31; // [xsp+30h] [xbp-190h] BYREF
  unsigned __int64 v32; // [xsp+38h] [xbp-188h] BYREF
  float v33; // [xsp+40h] [xbp-180h]
  float32x2_t v34; // [xsp+44h] [xbp-17Ch] BYREF
  float v35; // [xsp+4Ch] [xbp-174h]
  __int64 v36; // [xsp+50h] [xbp-170h]
  __int64 v37; // [xsp+58h] [xbp-168h]
  __int64 v38; // [xsp+60h] [xbp-160h]
  __int64 v39; // [xsp+68h] [xbp-158h]
  __int64 v40; // [xsp+70h] [xbp-150h]
  __int64 v41; // [xsp+78h] [xbp-148h]
  __int64 v42[4]; // [xsp+80h] [xbp-140h] BYREF
  float v43; // [xsp+A0h] [xbp-120h]
  int v44; // [xsp+C8h] [xbp-F8h]
  __int64 v45[4]; // [xsp+E0h] [xbp-E0h] BYREF
  float v46; // [xsp+100h] [xbp-C0h]
  int v47; // [xsp+128h] [xbp-98h]
  __int64 v48[4]; // [xsp+140h] [xbp-80h] BYREF
  float v49; // [xsp+160h] [xbp-60h]
  int v50; // [xsp+188h] [xbp-38h]
  __int64 v51; // [xsp+1A8h] [xbp-18h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v51 = *(_QWORD *)(StatusReg + 40);
  v5 = (const char **)sub_C850F0(0xE0A678uLL);
  v6 = *a2;
  *v5 = 0LL;
  if ( (LODWORD(v6) & 0x7FFFFFFFu) > 0x7F7FFFFF
    || ((_DWORD)a2[1] & 0x7FFFFFFFu) > 0x7F7FFFFF
    || ((_DWORD)a2[2] & 0x7FFFFFFFu) > 0x7F7FFFFF )
  {
    result = 0LL;
    goto LABEL_5;
  }
  v8 = v5;
  v40 = 0LL;
  v41 = 0LL;
  v38 = 0LL;
  v39 = 0LL;
  v36 = 0LL;
  v37 = 0LL;
  sub_C44C28(0xE3656CuLL);
  v9 = MEMORY[0xE35920];
  v10 = MEMORY[0xE35928];
  if ( MEMORY[0xE35928] )
    sub_C85BB0(1LL, MEMORY[0xE35928] + 8LL);
  v40 = v9;
  v41 = v10;
  v12 = MEMORY[0xE35930];
  v11 = MEMORY[0xE35938];
  if ( MEMORY[0xE35938] )
    sub_C85BB0(1LL, MEMORY[0xE35938] + 8LL);
  v36 = v12;
  v37 = v11;
  v13 = MEMORY[0xE35940];
  v14 = MEMORY[0xE35948];
  if ( MEMORY[0xE35948] )
    sub_C85BB0(1LL, MEMORY[0xE35948] + 8LL);
  v38 = v13;
  v39 = v14;
  sub_C44CC0(0xE3656CuLL);
  result = 0LL;
  if ( v9 && v13 && v12 )
  {
    sub_C89DA0(&v29, &v28, a1[1] * 3.14159265 / 180.0);
    v27 = v28;
    sub_C89DA0(&v31, &v30, *a1 * 3.14159265 / 180.0);
    v35 = a2[2];
    v15 = v31;
    v34.n64_u64[0] = *(unsigned __int64 *)a2;
    v33 = v35 + (float)(v15 * 100000.0);
    v32 = vadd_f32(
            v34,
            vmul_f32(vcvt_f32_f64(vmulq_n_f64((float64x2_t)__PAIR128__(v29, v27), v30)), vdup_n_s32(0x47C35000u))).n64_u64[0];
    sub_48B078(v48, v9, &v34, &v32);
    sub_48B310(v45, v13, &v34, &v32);
    sub_48B078(v42, v12, &v34, &v32);
    result = 0LL;
    v16 = 3.4028e38;
    if ( v50 == -1 )
    {
      dynamic_rigid = 0LL;
      if ( v47 == -1 )
      {
LABEL_24:
        if ( v44 != -1 && v16 > v43 )
        {
          result = sub_4E64D4(v12, v16);
          dynamic_rigid = "dynamic_rigid";
        }
        *v8 = dynamic_rigid;
        goto LABEL_28;
      }
    }
    else
    {
      v17 = v49;
      dynamic_rigid = 0LL;
      if ( v49 < 3.4028e38 )
      {
        result = sub_4E64D4(v9, 3.4028e38);
        v16 = v17;
        dynamic_rigid = "dynamic_load";
      }
      if ( v47 == -1 )
        goto LABEL_24;
    }
    v19 = v46;
    if ( v16 > v46 )
    {
      result = sub_4E65DC(v13);
      v16 = v19;
      dynamic_rigid = "height_field";
    }
    goto LABEL_24;
  }
LABEL_28:
  v20 = result;
  if ( v11 )
  {
    v21 = sub_C85BE0(-1LL, v11 + 8);
    result = v20;
    if ( !v21 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v11 + 16LL))(v11);
      sub_C420BC(v11);
      result = v20;
    }
  }
  v22 = v39;
  if ( v39 )
  {
    v23 = sub_C85BE0(-1LL, v39 + 8);
    result = v20;
    if ( !v23 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v22 + 16LL))(v22);
      sub_C420BC(v22);
      result = v20;
    }
  }
  v24 = v41;
  if ( v41 )
  {
    v25 = sub_C85BE0(-1LL, v41 + 8);
    result = v20;
    if ( !v25 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v24 + 16LL))(v24);
      sub_C420BC(v24);
      result = v20;
    }
  }
LABEL_5:
  if ( *(_QWORD *)(StatusReg + 40) != v51 )
  {
    v26 = sub_C89D80(result);
    return sub_48B98C(v26);
  }
  return result;
}
