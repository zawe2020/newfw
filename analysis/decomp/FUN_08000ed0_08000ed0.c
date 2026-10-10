
bool FUN_08000ed0(void)

{
  bool bVar1;
  
  bVar1 = true;
  if (*DAT_08000ee8 == '\0') {
    bVar1 = *DAT_08000eec == '\x02';
  }
  return bVar1;
}


