// post_filter_47BA80 @ 0x47ba80 size=568
__int64 __fastcall sub_47BA80(__int64 a1)
{
  unsigned __int64 StatusReg; // x19
  __int64 result; // x0
  unsigned __int8 v3; // w8
  unsigned __int64 v4; // x8
  uint8x8_t v5; // d0
  unsigned __int64 v6; // x10
  _QWORD *v7; // x11
  _QWORD *v8; // x11
  unsigned __int64 v9; // x12
  __int64 v10; // x12
  __int64 v11; // x20
  int v12; // w8
  __int64 v13; // x0
  _OWORD v14[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v15; // [xsp+68h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v15 = *(_QWORD *)(StatusReg + 40);
  if ( *(_DWORD *)(a1 + 128) == 5 )
  {
    if ( !*(_WORD *)(a1 + 50) && 0xAAAAAAAAAAAAAAABLL * ((__int64)(*(_QWORD *)(a1 + 8) - *(_QWORD *)a1) >> 2) < 0xC9 )
    {
LABEL_4:
      result = 1LL;
      goto LABEL_28;
    }
    v3 = atomic_load((unsigned __int8 *)0xE34DA0);
    if ( (v3 & 1) == 0 )
    {
      v11 = a1;
      v12 = sub_C6980C(0xE34DA0uLL);
      a1 = v11;
      if ( v12 )
      {
        v14[2] = xmmword_33A810;
        v14[3] = unk_33A820;
        v14[4] = xmmword_33A830;
        v14[5] = unk_33A840;
        v14[0] = xmmword_33A7F0;
        v14[1] = unk_33A800;
        sub_4E5410(0xE34D78uLL, v14, 12LL);
        sub_C89D30(sub_488DD8);
        sub_C6993C(0xE34DA0uLL);
        a1 = v11;
      }
    }
    if ( MEMORY[0xE34D80] )
    {
      v5.n64_u64[0] = vcnt_s8(MEMORY[0xE34D80]).n64_u64[0];
      v4 = 0xAAAAAAAAAAAAAAABLL * ((__int64)(*(_QWORD *)(a1 + 8) - *(_QWORD *)a1) >> 2);
      v5.n64_u16[0] = vaddlv_u8(v5);
      if ( v5.n64_u32[0] > 1uLL )
      {
        v6 = 0xAAAAAAAAAAAAAAABLL * ((__int64)(*(_QWORD *)(a1 + 8) - *(_QWORD *)a1) >> 2);
        if ( v4 >= MEMORY[0xE34D80] )
          v6 = v4 % MEMORY[0xE34D80];
      }
      else
      {
        v6 = v4 & (MEMORY[0xE34D80] - 1LL);
      }
      v7 = *(_QWORD **)(MEMORY[0xE34D78] + 8 * v6);
      if ( v7 )
      {
        v8 = (_QWORD *)*v7;
        if ( v8 )
        {
          if ( v5.n64_u32[0] < 2uLL )
          {
            while ( 1 )
            {
              v10 = v8[1];
              if ( v4 == v10 )
              {
                if ( v8[2] == v4 )
                  goto LABEL_4;
              }
              else if ( (v10 & (MEMORY[0xE34D80] - 1LL)) != v6 )
              {
                goto LABEL_27;
              }
              v8 = (_QWORD *)*v8;
              result = 0LL;
              if ( !v8 )
                goto LABEL_28;
            }
          }
          while ( 1 )
          {
            v9 = v8[1];
            if ( v4 == v9 )
            {
              if ( v8[2] == v4 )
                goto LABEL_4;
            }
            else
            {
              if ( v9 >= MEMORY[0xE34D80] )
                v9 %= MEMORY[0xE34D80];
              if ( v9 != v6 )
                break;
            }
            v8 = (_QWORD *)*v8;
            result = 0LL;
            if ( !v8 )
              goto LABEL_28;
          }
        }
      }
    }
  }
LABEL_27:
  result = 0LL;
LABEL_28:
  if ( *(_QWORD *)(StatusReg + 40) != v15 )
  {
    v13 = sub_C89D80(result);
    return sub_47BCB8(v13);
  }
  return result;
}
