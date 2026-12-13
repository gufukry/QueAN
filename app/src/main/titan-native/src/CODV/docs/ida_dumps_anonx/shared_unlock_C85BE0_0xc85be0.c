// shared_unlock_C85BE0 @ 0xc85be0
unsigned __int64 __fastcall sub_C85BE0(unsigned __int64 a1, atomic_ullong *a2)
{
  unsigned __int64 result; // x0

  if ( MEMORY[0xE5CE80] )
    return atomic_fetch_add(a2, a1);
  do
    result = __ldaxr((unsigned __int64 *)a2);
  while ( __stlxr(result + a1, (unsigned __int64 *)a2) );
  return result;
}
