// helper_52DCC8 @ 0x52dcc8
_QWORD *__fastcall sub_52DCC8(_QWORD *result, _QWORD *a2, _QWORD *a3)
{
  _QWORD **v4; // x20
  _QWORD *v5; // x21
  _QWORD *i_9; // x9
  __int64 v7; // x8
  _QWORD *v8; // x24
  _QWORD *i_5; // x22
  _QWORD *i_1; // x23
  _QWORD *i_4; // x8
  _QWORD *i_2; // x1
  _QWORD *i_3; // x8
  _QWORD *i_8; // x1
  _QWORD *v15; // x25
  unsigned __int64 v16; // x9
  _QWORD *v17; // x11
  _QWORD *v18; // x8
  _QWORD *v19; // x10
  _QWORD *v20; // x8
  _QWORD *v21; // x8
  bool v22; // zf
  _QWORD *i_7; // x8
  _QWORD *i_6; // x8
  _QWORD *i; // x8
  _QWORD *v26; // x0
  unsigned __int64 v27; // x9
  _QWORD *v28; // x11
  _QWORD *v29; // x8
  _QWORD *v30; // x10
  _QWORD *v31; // x8
  _QWORD *v32; // x9
  _QWORD *v33; // x8

  v4 = (_QWORD **)result;
  v5 = a2;
  if ( result[2] )
  {
    i_9 = (_QWORD *)*result;
    v8 = result + 1;
    v7 = result[1];
    *result = result + 1;
    *(_QWORD *)(v7 + 16) = 0LL;
    result[2] = 0LL;
    result[1] = 0LL;
    if ( i_9[1] )
      i_5 = (_QWORD *)i_9[1];
    else
      i_5 = i_9;
    if ( !i_5 )
    {
      i_2 = 0LL;
LABEL_51:
      result = (_QWORD *)sub_527C40(result, i_2);
      goto LABEL_52;
    }
    i_1 = (_QWORD *)i_5[2];
    if ( i_1 )
    {
      i_4 = (_QWORD *)*i_1;
      if ( (_QWORD *)*i_1 == i_5 )
      {
        i_3 = (_QWORD *)i_1[1];
        for ( *i_1 = 0LL; i_3; i_3 = (_QWORD *)i_1[1] )
        {
          do
          {
            i_1 = i_3;
            i_3 = (_QWORD *)*i_3;
          }
          while ( i_3 );
        }
      }
      else
      {
        for ( i_1[1] = 0LL; i_4; i_4 = (_QWORD *)i_1[1] )
        {
          do
          {
            i_1 = i_4;
            i_4 = (_QWORD *)*i_4;
          }
          while ( i_4 );
        }
      }
    }
    if ( a2 != a3 )
    {
      i_8 = i_5;
      v15 = v5;
      while ( 1 )
      {
        v16 = v15[4];
        v17 = (_QWORD *)*v8;
        i_5 = i_1;
        v18 = v4 + 1;
        v19 = v4 + 1;
        i_8[4] = v16;
        if ( v17 )
          break;
LABEL_19:
        *i_8 = 0LL;
        i_8[1] = 0LL;
        i_8[2] = v18;
        *v19 = i_8;
        v20 = (_QWORD *)**v4;
        if ( v20 )
          goto LABEL_20;
LABEL_21:
        sub_4E4750(v4[1]);
        v4[2] = (_QWORD *)((char *)v4[2] + 1);
        if ( i_1 )
        {
          i_1 = (_QWORD *)i_1[2];
          if ( i_1 )
          {
            i_7 = (_QWORD *)*i_1;
            if ( (_QWORD *)*i_1 == i_5 )
            {
              i_6 = (_QWORD *)i_1[1];
              for ( *i_1 = 0LL; i_6; i_6 = (_QWORD *)i_1[1] )
              {
                do
                {
                  i_1 = i_6;
                  i_6 = (_QWORD *)*i_6;
                }
                while ( i_6 );
              }
            }
            else
            {
              for ( i_1[1] = 0LL; i_7; i_7 = (_QWORD *)i_1[1] )
              {
                do
                {
                  i_1 = i_7;
                  i_7 = (_QWORD *)*i_7;
                }
                while ( i_7 );
              }
            }
          }
        }
        else
        {
          i_1 = 0LL;
        }
        v21 = (_QWORD *)v15[1];
        if ( v21 )
        {
          do
          {
            v5 = v21;
            v21 = (_QWORD *)*v21;
          }
          while ( v21 );
        }
        else
        {
          do
          {
            v5 = (_QWORD *)v15[2];
            v22 = *v5 == (_QWORD)v15;
            v15 = v5;
          }
          while ( !v22 );
        }
        if ( i_5 )
        {
          i_8 = i_5;
          v15 = v5;
          if ( v5 != a3 )
            continue;
        }
        goto LABEL_47;
      }
      do
      {
        while ( 1 )
        {
          v18 = v17;
          if ( v16 >= v17[4] )
            break;
          v17 = (_QWORD *)*v17;
          v19 = v18;
          if ( !*v18 )
            goto LABEL_19;
        }
        v17 = (_QWORD *)v17[1];
      }
      while ( v17 );
      *i_8 = 0LL;
      i_8[1] = 0LL;
      i_8[2] = v18;
      v18[1] = i_8;
      v20 = (_QWORD *)**v4;
      if ( !v20 )
        goto LABEL_21;
LABEL_20:
      *v4 = v20;
      goto LABEL_21;
    }
LABEL_47:
    result = (_QWORD *)sub_527C40(v4, i_5);
    if ( i_1 )
    {
      for ( i = (_QWORD *)i_1[2]; i; i = (_QWORD *)i[2] )
        i_1 = i;
      result = v4;
      i_2 = i_1;
      goto LABEL_51;
    }
  }
LABEL_52:
  if ( v5 != a3 )
  {
    while ( 1 )
    {
      v26 = (_QWORD *)sub_C83A84(40LL);
      v27 = v5[4];
      v28 = v4[1];
      v29 = v4 + 1;
      v30 = v4 + 1;
      v26[4] = v27;
      if ( v28 )
        break;
LABEL_56:
      *v26 = 0LL;
      v26[1] = 0LL;
      v26[2] = v29;
      *v30 = v26;
      v31 = (_QWORD *)**v4;
      if ( v31 )
        goto LABEL_57;
LABEL_58:
      result = (_QWORD *)sub_4E4750(v4[1]);
      v32 = (_QWORD *)v5[1];
      v4[2] = (_QWORD *)((char *)v4[2] + 1);
      if ( v32 )
      {
        do
        {
          v33 = v32;
          v32 = (_QWORD *)*v32;
        }
        while ( v32 );
      }
      else
      {
        do
        {
          v33 = (_QWORD *)v5[2];
          v22 = *v33 == (_QWORD)v5;
          v5 = v33;
        }
        while ( !v22 );
      }
      v5 = v33;
      if ( v33 == a3 )
        return result;
    }
    do
    {
      while ( 1 )
      {
        v29 = v28;
        if ( v27 >= v28[4] )
          break;
        v28 = (_QWORD *)*v28;
        v30 = v29;
        if ( !*v29 )
          goto LABEL_56;
      }
      v28 = (_QWORD *)v28[1];
    }
    while ( v28 );
    *v26 = 0LL;
    v26[1] = 0LL;
    v26[2] = v29;
    v29[1] = v26;
    v31 = (_QWORD *)**v4;
    if ( !v31 )
      goto LABEL_58;
LABEL_57:
    *v4 = v31;
    goto LABEL_58;
  }
  return result;
}
