// HF_update_mesh_48AA8C @ 0x48AA8C
__int64 __fastcall sub_48AA8C(__int64 result, _QWORD *a2, _QWORD *a3)
{
  __int64 v3; // x19
  __int64 v5; // x0
  __int64 v6; // x21

  v3 = result;
  if ( *a2 != a2[1] || a3[2] )
  {
    sub_C44AF8(result + 24);
    if ( !*(_QWORD *)(v3 + 8) )
    {
      v5 = sub_C83A84(96LL);
      v6 = *(_QWORD *)(v3 + 16);
      *(_QWORD *)v5 = 0xC90708uLL;
      *(_QWORD *)(v5 + 8) = 0LL;
      *(_QWORD *)(v5 + 16) = 0LL;
      *(_QWORD *)(v5 + 80) = 0LL;
      *(_QWORD *)(v5 + 88) = 0LL;
      *(_OWORD *)(v5 + 40) = 0u;
      *(_OWORD *)(v5 + 24) = 0u;
      *(_OWORD *)(v5 + 56) = 0u;
      *(_QWORD *)(v5 + 48) = v5 + 56;
      *(_QWORD *)(v5 + 72) = 0LL;
      *(_QWORD *)(v3 + 8) = v5 + 24;
      *(_QWORD *)(v3 + 16) = v5;
      if ( v6 )
      {
        if ( !sub_C85BE0(-1LL, v6 + 8) )
        {
          (*(void (__fastcall **)(__int64))(*(_QWORD *)v6 + 16LL))(v6);
          sub_C420BC(v6);
        }
      }
    }
    sub_52E338(*(_QWORD *)(v3 + 8), *(_QWORD *)(*(_QWORD *)(v3 + 8) + 8LL));
    sub_530A50(*(_QWORD *)(v3 + 8) + 24LL, *a3, a3 + 1);
    return sub_C44B24(v3 + 24);
  }
  return result;
}
