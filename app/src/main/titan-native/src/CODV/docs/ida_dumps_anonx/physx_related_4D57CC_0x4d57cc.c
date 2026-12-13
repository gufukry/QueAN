// physx_related_4D57CC @ 0x4d57cc
__int64 __fastcall sub_4D57CC(__int64 result)
{
  unsigned __int64 StatusReg; // x21
  unsigned __int8 v2; // w8
  unsigned int v3; // w19
  unsigned int v4; // w20
  int v5; // w0
  __int64 v6; // x0
  int v7; // [xsp+4h] [xbp-Ch] BYREF
  __int64 v8; // [xsp+8h] [xbp-8h]

  StatusReg = _ReadStatusReg(ARM64_SYSREG(3, 3, 13, 0, 2));
  v8 = *(_QWORD *)(StatusReg + 40);
  v2 = atomic_load((unsigned __int8 *)0xE3538C);
  if ( (v2 & 1) == 0 )
  {
    v3 = result;
    result = sub_C89EB0(2LL, 2LL, 0LL);
    if ( (result & 0x80000000) != 0 )
    {
      if ( *(_QWORD *)(StatusReg + 40) == v8 )
        return sub_C89DE0(6LL, "EspUdp", "socket() failed");
      goto LABEL_10;
    }
    v4 = result;
    v7 = 1;
    ((void (*)(void))sub_C8A0F0)();
    sub_C8A0F0(v4, 1LL, 2LL, &v7, 4LL);
    v5 = sub_C8A290(v4, 3LL, 0LL);
    if ( (v5 & 0x80000000) == 0 )
      sub_C8A290(v4, 4LL, v5 | 0x800u);
    MEMORY[0xE0A508] = v4;
    MEMORY[0xE35980] = 2;
    MEMORY[0xE35984] = -1;
    MEMORY[0xE35982] = bswap32(v3) >> 16;
    MEMORY[0xE35988] = 0LL;
    atomic_store(1u, (unsigned __int8 *)0xE3538C);
    result = sub_C89DE0(4LL, "EspUdp", "UDP broadcast started port=%d", v3);
  }
  if ( *(_QWORD *)(StatusReg + 40) != v8 )
  {
LABEL_10:
    v6 = sub_C89D80(result);
    return sub_4D5928(v6);
  }
  return result;
}
